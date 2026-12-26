// What the C apps' tab bars need to know: which apps are installed, and whether the bar is shown.
// (A change here needs `make -B`: the Makefile does not list this file.)
#pragma once

static int taLen(const char *s) { int n = 0; while (s[n]) n++; return n; }
static char taLower(char c) { return c >= 'A' && c <= 'Z' ? (char)(c + 32) : c; }
static char *taPut(char *d, const char *s) { while (*s) *d++ = *s++; *d = 0; return d; }

// A file into buf with its NUL; 0 when it is missing or too long.
static int taRead(const char *path, char *buf, int cap) {
  const int n = dsn_fs_read(path, taLen(path), buf, cap - 1);
  buf[n > 0 ? n : 0] = 0;
  return n > 0;
}
static int taIsApp(const char *path) {
  char one[1];
  const int n = dsn_fs_read(path, taLen(path), one, 1);
  return n == DSN_ERR_TOO_BIG || n == 1;
}
// Where the value of "key" starts in some JSON, or 0.
static const char *taValue(const char *json, const char *key) {
  for (const char *p = json; *p; p++) {
    if (*p != '"') continue;
    int i = 0;
    while (key[i] && p[1 + i] == key[i]) i++;
    if (key[i] || p[1 + i] != '"') continue;
    p += i + 2;
    while (*p == ' ' || *p == '\n' || *p == '\r' || *p == '\t') p++;
    if (*p != ':') { p--; continue; }  // a value, not a key
    p++;
    while (*p == ' ' || *p == '\n' || *p == '\r' || *p == '\t') p++;
    return p;
  }
  return 0;
}
// Whether the string value at v is `name`, in any case.
static int taIs(const char *v, const char *name) {
  if (!v || *v++ != '"') return 0;
  while (*name && taLower(*v) == *name) v++, name++;
  return !*name && *v == '"';
}

// Whether this board has what the manifest's "requires" asks for.
static int taBoardRuns(const char *manifest) {
  const char *v = taValue(manifest, "requires");
  dsn_device_info di;
  if (!v || *v != '[' || (int)dsn_device(&di, sizeof di) <= 0) return 1;
  for (; *v && *v != ']'; v++) {
    if (*v != '"') continue;
    if ((taIs(v, "psram") && !di.has_psram) || (taIs(v, "touch") && !di.has_touch)) return 0;
    while (v[1] && *++v != '"') {}
  }
  return 1;
}

// The app called `name` (lower case), as the firmware finds it: by its folder, or else by the title
// in its manifest.json. Its app.bin goes into out (128 bytes); 0 without
// one. buf holds the folder names and a manifest meanwhile.
__attribute__((unused)) static int findApp(const char *name, char *out, char *buf, int cap) {
  static const char *const ROOTS[3] = {"/.crosspoint/plugins/", "/plugins/", "/.plugins/"};
  char *const list = buf, *const manifest = buf + cap / 2;
  for (int r = 0; r < 3; r++) {
    char *tail = taPut(taPut(out, ROOTS[r]), name);
    taPut(tail, "/manifest.json");
    if (!taRead(out, manifest, cap - cap / 2) || !taBoardRuns(manifest)) continue;
    taPut(tail, "/app.bin");
    if (taIsApp(out)) return 1;
  }
  for (int r = 0; r < 3; r++) {
    const int n = dsn_fs_list(ROOTS[r], taLen(ROOTS[r]) - 1, list, cap / 2 - 1);
    if (n <= 0) continue;
    list[n] = 0;
    for (char *e = list; *e;) {  // one name a line, folders with a '/' at the end
      char *end = e;
      while (*end && *end != '\n') end++;
      const int more = *end == '\n';
      *end = 0;
      if (end > e && end[-1] == '/' && end - e < 90) {
        char *tail = taPut(taPut(out, ROOTS[r]), e);
        taPut(tail, "manifest.json");
        if (taRead(out, manifest, cap - cap / 2) && taIs(taValue(manifest, "title"), name) &&
            taBoardRuns(manifest)) {
          taPut(tail, "app.bin");
          if (taIsApp(out)) return 1;
        }
      }
      e = end + more;
    }
  }
  out[0] = 0;
  return 0;
}

// Whether matcha's bar has a Plugins tab (Settings -> Plugins -> Show in Tab Bar). CrossPoint does not
// save this key. buf holds the settings file meanwhile.
__attribute__((unused)) static int hasPluginsTab(char *buf, int cap) {
  const char *v = taRead("/.crosspoint/settings.json", buf, cap) ? taValue(buf, "pluginsInTabBar") : 0;
  return v && (*v == '1' || *v == 't');
}

// Where matcha's bar is (components/HomeTabBar.cpp): it is laid out on the whole screen, which reaches
// past the app's own area by the insets. All in the app's coordinates.
#define TAB_H 72      // the Cover Grid theme's coverGridTabBarHeight
#define TAB_MARGIN 10  // its headerSidePadding, after the theme's side trim
static int barLeft, barWidth, barTop;
static void placeBar(void) {
  dsn_device_info di;
  barLeft = TAB_MARGIN;
  barWidth = dsn_screen_width() - 2 * TAB_MARGIN;
  barTop = dsn_screen_height() - TAB_H;
  if ((int)dsn_device(&di, sizeof di) <= 0) return;
  barLeft -= di.inset_left;
  barWidth += di.inset_left + di.inset_right;
  // Button hints, where the board shows them, go below the bar.
  barTop += di.hint_height ? -di.hint_height : di.inset_bottom;
}

// Whether Home has matcha's tab bar, so that an app shows it too: with the Matcha launcher, or with
// matcha's built-in Home in the Cover Grid theme. buf holds the settings file meanwhile.
__attribute__((unused)) static int homeHasTabBar(char *buf, int cap) {
  if (!taRead("/.crosspoint/settings.json", buf, cap)) return 0;
  const char *home = taValue(buf, "customHomeApp");
  if (home && *home == '"' && home[1] != '"') {
    char path[160];
    int n = 0, slash = 0;
    for (home++; *home && *home != '"' && n < 130; home++) {
      if (*home == '/') slash = n;
      path[n++] = *home;
    }
    path[n] = 0;
    if (taIsApp(path)) {
      taPut(path + slash, "/manifest.json");
      if (taRead(path, buf, cap)) return taIs(taValue(buf, "title"), "matcha");
    }
    // The launcher is gone: the firmware shows its built-in Home.
    if (!taRead("/.crosspoint/settings.json", buf, cap)) return 0;
  }
  // CrossPoint has a Cover Grid theme too (4), without the bar; only matcha saves "textProfiles".
  const char *theme = taValue(buf, "uiTheme");
  return theme && theme[0] == '4' && !(theme[1] >= '0' && theme[1] <= '9') && taValue(buf, "textProfiles");
}
