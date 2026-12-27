// Ticket, ported from matcha-reader's end-of-book screen as a dessen app: the finished book as a
// ticket torn in two -- the cover and title on one half with a 読了 stamp, the reading stats on the
// stub -- and under it a Home button beside "Continue with" the next book in the folder.
//
// device.json opens the app on reader.end in place of the firmware's end-of-book menu. Launched on
// an older firmware's reader.exit, it exits unless the book was read to the end. Opened from the plugin list, it shows the last
// finished book, with a Settings button for the ticket style. On matcha the numbers are the firmware's own reading
// history. Elsewhere they come from the Insights plugin's stats.db plus the sessions still queued for it.
//
// Like matcha, each half, the stub and the stamp are composed first -- with matcha's own fonts,
// packed into fonts.bin -- then turned and drawn as bitmaps, a band of rows at a time.
//
// A board without PSRAM has to find the app's memory in one piece, so there are two phases that share
// it (ticket.ld): LOAD code gathers the reading data, its listings lying where the DRAW code goes;
// then main() reads the DRAW code back from app.bin, and drawing uses the LOAD code's place.
#include "dessen.h"
#include "assets.h"

#define PATH_MAX_LEN 256
#define TITLE_MAX 128

// Ticket geometry, as in matcha's EndOfBookOptions.cpp.
#define CORNER 18
#define TEAR 6
#define TEAR_PERIOD 24
#define BORDER 3
#define BUTTON_H 80
#define MIN_TOP_W 280
#define TEAR_GAP 16

static int W, H, hasTouch, hasCovers;
static char dir[128];
static int dirLen;

// Shared code has no mark. LOAD and DRAW code must not call each other.
#define LOAD __attribute__((section(".load")))
#define DRAW __attribute__((section(".draw")))
extern char __draw_start[], __draw_end[], __load_end[];
extern unsigned __late_start[], __late_end[];

// While loading: listings, book.bin and the files read through a Stream, one at a time.
#define buf __draw_start
#define BUF_BYTES (int)(__draw_end - __draw_start)
// The finished books in the order they were finished.
#define MAX_FINISHED 600
#define PATH_IN_CACHE 96
typedef struct { unsigned path; char lang[4]; } Finished;
typedef struct {
  Finished done[MAX_FINISHED];
  unsigned short seenDays[64];
  char dbLangs[16][8];
  char lastFinished[PATH_MAX_LEN];
  char bookDir[PATH_IN_CACHE], nextDir[PATH_IN_CACHE];  // in the reader's cache
} Loading;
#define loading (*(Loading *)__load_end)
#define done loading.done
#define seenDays loading.seenDays
#define dbLangs loading.dbLangs
#define lastFinished loading.lastFinished

// ---------------------------------------------------------------- helpers
static int slen(const char *s) { const char *e = s; while (*e) e++; return (int)(e - s); }
static int seq(const char *a, const char *b) { while (*a && *a == *b) a++, b++; return *a == *b; }
static void scpy(char *d, const char *s, int cap) { int i = 0; for (; s[i] && i < cap - 1; i++) d[i] = s[i]; d[i] = 0; }
static char *utoa(unsigned v, char *p) {
  char t[12]; int n = 0;
  do { t[n++] = (char)('0' + v % 10); v /= 10; } while (v);
  while (n) *p++ = t[--n];
  *p = 0;
  return p;
}
static char *sput(char *p, const char *s) { while (*s) *p++ = *s++; *p = 0; return p; }
static unsigned parseu(const char **s) {
  unsigned v = 0;
  while (**s == ' ' || **s == ',') (*s)++;
  while (**s >= '0' && **s <= '9') v = v * 10 + (unsigned)(*(*s)++ - '0');
  return v;
}
static int imin(int a, int b) { return a < b ? a : b; }
static int imax(int a, int b) { return a > b ? a : b; }
static int iabs(int a) { return a < 0 ? -a : a; }
static int lower(int c) { return c >= 'A' && c <= 'Z' ? c + 32 : c; }

LOAD static int jstr(const char *line, const char *key, char *out, int cap) {
  int kl = slen(key);
  for (const char *s = line; *s; s++) {
    if (*s != '"') continue;
    int i = 0;
    while (i < kl && s[1 + i] == key[i]) i++;
    if (i < kl || s[1 + kl] != '"') continue;
    s += kl + 2;
    while (*s == ':' || *s == ' ') s++;
    if (*s != '"') return 0;
    s++;
    int n = 0;
    while (*s && *s != '"' && n < cap - 1) {
      if (*s == '\\' && s[1]) s++;
      out[n++] = *s++;
    }
    out[n] = 0;
    return 1;
  }
  return 0;
}

// ---------------------------------------------------------------- files
#define STREAM_BYTES 4096
typedef struct { char path[64]; unsigned at; int n, pos, bad; } Stream;  // read through buf, one at a time

LOAD static void openStream(Stream *f, const char *sysDir, const char *name) {
  sput(sput(f->path, sysDir), name);
  f->at = 0; f->n = f->pos = f->bad = 0;
}
LOAD static int next8(Stream *f) {
  if (f->pos == f->n) {
    f->at += (unsigned)f->n;
    f->pos = f->n = 0;
    const int n = f->bad ? 0 : dsn_fs_read_at(f->path, slen(f->path), f->at, buf, STREAM_BYTES);
    if (n <= 0) { f->bad = 1; return 0; }
    f->n = n;
  }
  return (unsigned char)buf[f->pos++];
}
// The next line, without its end; 0 after the last. What is over cap is dropped.
LOAD static int nextLine(Stream *f, char *out, int cap) {
  int i = 0, any = 0;
  for (int c = 0; c != '\n';) {
    c = next8(f);
    if (f->bad) break;
    any = 1;
    const char *s = buf + f->pos - 1, *const e = buf + f->n;
    while (s < e && (c = *s++) != '\n') if (i < cap - 1) out[i++] = (char)c;
    f->pos = (int)(s - buf);
  }
  out[i] = 0;
  return any;
}
static char *const line = buf + STREAM_BYTES;  // for nextLine: the longest are a path, a title and a book's days
#define LINE_MAX 2048
// The path of a file in the app's folder; its length.
static int inDir(char *out, const char *name) {
  char *q = out;
  for (int i = 0; i < dirLen; i++) *q++ = dir[i];
  if (q == out || q[-1] != '/') *q++ = '/';
  return (int)(sput(q, name) - out);
}

// ---------------------------------------------------------------- dates
LOAD static unsigned daysFromCivil(int y, int m, int d) {
  y -= m <= 2;
  const int era = y / 400, yoe = y - era * 400;
  const int doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1;
  return (unsigned)(era * 146097 + yoe * 365 + yoe / 4 - yoe / 100 + doy - 719468);
}
DRAW static void civilFromDays(unsigned z, int *y, int *m, int *d) {
  int zz = (int)z + 719468;
  const int era = zz / 146097, doe = zz - era * 146097;
  const int yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;
  const int doy = doe - (365 * yoe + yoe / 4 - yoe / 100);
  const int mp = (5 * doy + 2) / 153;
  *d = doy - (153 * mp + 2) / 5 + 1;
  *m = mp + (mp < 10 ? 3 : -9);
  *y = yoe + era * 400 + (*m <= 2);
}
DRAW static char *two(unsigned v, char *p) { if (v < 10) *p++ = '0'; return utoa(v, p); }
// The stamp's date, "MM/DD/YYYY" like matcha's English UI.
DRAW static void fmtStampDate(unsigned day, char *p) {
  int y, m, d;
  civilFromDays(day, &y, &m, &d);
  p = two((unsigned)m, p); *p++ = '/'; p = two((unsigned)d, p); *p++ = '/'; utoa((unsigned)y, p);
}
static unsigned today;
static int tzOffset;

// ---------------------------------------------------------------- languages
static void normLang(const char *in, int n, char *out) {
  int k = 0;
  for (int i = 0; i < n && k < 7; i++) {
    char c = in[i];
    if (c == '-' || c == '_' || c == ' ') break;
    if (c >= 'A' && c <= 'Z') c = (char)(c - 'A' + 'a');
    out[k++] = c;
  }
  out[k] = 0;
}
DRAW static const char *langName(const char *code) {
  static const char *const names[][2] = {
      {"en", "English"}, {"de", "Deutsch"}, {"fr", "Français"}, {"es", "Español"}, {"it", "Italiano"},
      {"pt", "Português"}, {"nl", "Nederlands"}, {"hu", "Magyar"}, {"pl", "Polski"}, {"cs", "Čeština"},
      {"sv", "Svenska"}, {"da", "Dansk"}, {"fi", "Suomi"}, {"no", "Norsk"}, {"nb", "Norsk"},
      {"tr", "Türkçe"}, {"ro", "Română"}, {"ru", "Русский"}, {"uk", "Українська"}, {"el", "Ελληνικά"},
      {"ja", "日本語"}, {"zh", "中文"}, {"yue", "粵語"}, {"ko", "한국어"},
  };
  for (unsigned i = 0; i < sizeof names / sizeof names[0]; i++) if (seq(names[i][0], code)) return names[i][1];
  return 0;
}
DRAW static int hasCI(const char *s, const char *sub) {  // case-insensitive substring
  for (; *s; s++) {
    int i = 0;
    for (; sub[i]; i++) {
      char a = s[i], b = sub[i];
      if (a >= 'A' && a <= 'Z') a = (char)(a + 32);
      if (!a || a != b) break;
    }
    if (!sub[i]) return 1;
  }
  return 0;
}
// 読了 for Japanese and every non-Chinese book, 读完 / 讀完 for Chinese, 睇完 for Cantonese.
enum { STAMP_JA, STAMP_HANS, STAMP_HANT, STAMP_YUE };  // the order in stamps.bin
DRAW static int stampFor(const char *tag) {
  char code[8];
  normLang(tag, slen(tag), code);
  if (seq(code, "yue")) return STAMP_YUE;
  if (seq(code, "zh"))
    return hasCI(tag, "hant") || hasCI(tag, "-tw") || hasCI(tag, "-hk") || hasCI(tag, "-mo") || hasCI(tag, "_tw") ||
                   hasCI(tag, "_hk")
               ? STAMP_HANT
               : STAMP_HANS;
  return STAMP_JA;
}

// ---------------------------------------------------------------- the book
static char bookPath[PATH_MAX_LEN], title[TITLE_MAX], author[TITLE_MAX], langTag[24], langCode[8];
static char nextName[PATH_MAX_LEN];  // the next book, in the same folder

// libstdc++'s std::hash<std::string> on a 32-bit target: MurmurHash2, seed 0xc70f6907.
static unsigned murmur2(const char *s, unsigned len) {
  const unsigned m = 0x5bd1e995u;
  unsigned h = 0xc70f6907u ^ len;
  const unsigned char *b = (const unsigned char *)s;
  const int aligned = !((unsigned long)b & 3);
  while (len >= 4) {
    unsigned k = aligned ? *(const unsigned *)b : b[0] | b[1] << 8 | b[2] << 16 | (unsigned)b[3] << 24;
    k *= m; k ^= k >> 24; k *= m;
    h *= m; h ^= k;
    b += 4; len -= 4;
  }
  switch (len) {
    case 3: h ^= (unsigned)b[2] << 16; /* fallthrough */
    case 2: h ^= (unsigned)b[1] << 8; /* fallthrough */
    case 1: h ^= b[0]; h *= m;
  }
  h ^= h >> 13; h *= m; h ^= h >> 15;
  return h;
}
static void utf8cpy(char *d, const char *s, unsigned n, int cap) {
  unsigned k = n < (unsigned)cap - 1 ? n : (unsigned)cap - 1;
  while (k > 0 && k < n && ((unsigned char)s[k] & 0xC0) == 0x80) k--;
  for (unsigned i = 0; i < k; i++) d[i] = s[i];
  d[k] = 0;
}
static const char *baseName(const char *path) {
  const char *n = path;
  for (const char *c = path; *c; c++) if (*c == '/' && c[1]) n = c + 1;
  return n;
}
static int nextPath(char *out) {  // its length
  const int fl = (int)(baseName(bookPath) - bookPath);
  utf8cpy(out, bookPath, (unsigned)fl, PATH_MAX_LEN);
  scpy(out + fl, nextName, PATH_MAX_LEN - fl);
  return slen(out);
}
static void stripExt(const char *name, char *out, int cap) {
  int len = slen(name), dot = len;
  for (int i = len - 1; i > 0; i--) if (name[i] == '.') { dot = i; break; }
  utf8cpy(out, name, (unsigned)dot, cap);
}
// The book's folder in the reader's cache: epub_<hash of its path>, on matcha followed by _<size>_<date>.
// The newest one in the listing of ROOT in buf counts: a replaced file leaves its old folder behind.
static const char ROOT[] = "/.crosspoint";
LOAD static void cacheDir(char *out, const char *book) {
  char name[24];
  const int len = (int)(utoa(murmur2(book, (unsigned)slen(book)), sput(name, "epub_")) - name);
  char *const at = sput(sput(out, ROOT), "/"), *end = sput(at, name);
  unsigned newest = 0;
  for (const char *e = buf; *e;) {
    int k = 0;
    while (k < len && e[k] == name[k]) k++;
    if (k == len && e[k] == '_') {
      const char *c = e + k + 1;
      while (*c >= '0' && *c <= '9') c++;
      const char *digits = *c == '_' ? c + 1 : c;
      const unsigned date = parseu(&digits);
      if (*digits == '/' && digits - e < 60 && date >= newest) {
        newest = date;
        end = at;
        for (c = e; c < digits; c++) *end++ = *c;
        *end = 0;
      }
    }
    while (*e && *e != '\n') e++;
    if (*e) e++;
  }
}
LOAD static void findCacheDirs(void) {
  const int n = dsn_fs_list(ROOT, slen(ROOT), buf, BUF_BYTES - 1);
  buf[n > 0 ? n : 0] = 0;
  cacheDir(loading.bookDir, bookPath);
  if (nextName[0] && !hasCovers) {
    char next[PATH_MAX_LEN];
    nextPath(next);
    cacheDir(loading.nextDir, next);
  }
}
// Title and language from the reader's cache: book.bin is u8 version, u32 lut, u16 spine, u16 toc,
// then u32-length strings title, author, language.
LOAD static void lookupBook(void) {
  char p[PATH_IN_CACHE + 12];
  sput(sput(p, loading.bookDir), "/book.bin");
  int n = dsn_fs_read_at(p, slen(p), 0, buf, 4096);  // the texts are at its start
  unsigned off = 9;
  for (int field = 0; n >= 9 && field < 3; field++) {
    if (off + 4 > (unsigned)n) break;
    const unsigned char *u = (const unsigned char *)buf + off;
    unsigned len = u[0] | u[1] << 8 | u[2] << 16 | (unsigned)u[3] << 24;
    off += 4;
    if (len > (unsigned)n - off) break;
    if (field == 0 && len) utf8cpy(title, buf + off, len, TITLE_MAX);
    if (field == 1 && len) utf8cpy(author, buf + off, len, TITLE_MAX);
    if (field == 2) utf8cpy(langTag, buf + off, len, sizeof langTag);
    off += len;
  }
  if (!title[0]) stripExt(baseName(bookPath), title, TITLE_MAX);
  normLang(langTag, slen(langTag), langCode);
}

// ---------------------------------------------------------------- stats (from Insights)
// stats.db lines: "L code" per language index, "B secs end_bp lang sessions first finish ndays
// d1,d2,...<TAB>title<TAB>path" per book (older "B secs end_bp lang path" lines have no days).
static const char *const STATS_DIRS[] = {"/.crosspoint/plugins/insights/", "/plugins/stats/", "/plugins/insights/",
                                         "/.plugins/insights/"};
#define N_STATS_DIRS (int)(sizeof STATS_DIRS / sizeof STATS_DIRS[0])
static int statsDir = -1;
static unsigned bookSecs, bookFirst, bookFinish, bookDays, bookSessions, booksFinished, langFinished;
static int nSeen;
static int nDbLangs;

LOAD static void addDay(unsigned d) {
  for (int i = 0; i < nSeen; i++) if (seenDays[i] == d) return;
  if (nSeen < 64) seenDays[nSeen++] = (unsigned short)d;
  bookDays++;
}
LOAD static int statsPath(char *out, const char *name) {
  char *p = sput(out, STATS_DIRS[statsDir]);
  p = sput(p, name);
  return (int)(p - out);
}
LOAD static void readField(const char **s, char *out, int cap, char stop) {
  int i = 0;
  while (**s && **s != '\n' && **s != stop) { if (i < cap - 1) out[i++] = **s; (*s)++; }
  out[i] = 0;
}
LOAD static void loadInsights(int wantLast) {
  char p[64];
  Stream f;
  statsDir = -1;
  for (int i = 0; i < N_STATS_DIRS && statsDir < 0; i++) {  // the first Insights folder with a db or a queue
    statsDir = i;
    if (dsn_fs_read_at(p, statsPath(p, "stats.db"), 0, buf, 1) <= 0 &&
        dsn_fs_read(p, statsPath(p, "app-events.jsonl"), buf, 0) == DSN_ERR_IO) statsDir = -1;
  }
  unsigned lastDay = 0;
  int finishedHere = 0;
  if (statsDir >= 0) openStream(&f, STATS_DIRS[statsDir], "stats.db");
  while (statsDir >= 0 && nextLine(&f, line, LINE_MAX)) {
    const char *s = line;
    const char k = *s ? *s++ : 0;
    if (k == 'L' && nDbLangs < 16) {
      if (*s == ' ') s++;
      readField(&s, dbLangs[nDbLangs++], 8, '\n');
    } else if (k == 'B') {
      unsigned secs = parseu(&s), endbp = parseu(&s), lang = parseu(&s);
      unsigned first = 0, finish = 0, nd = 0, sessions = 0;
      int tabbed = 0;
      for (const char *e = s; *e && *e != '\n'; e++) if (*e == '\t') { tabbed = 1; break; }
      unsigned short days[24];
      int ndl = 0;
      if (tabbed) {
        sessions = parseu(&s); first = parseu(&s); finish = parseu(&s); nd = parseu(&s);
        while (*s == ' ') s++;
        while (*s >= '0' && *s <= '9') { unsigned d = parseu(&s); if (ndl < 24) days[ndl++] = (unsigned short)d; if (*s == ',') s++; }
        if (*s == '\t') s++;
        while (*s && *s != '\t' && *s != '\n') s++;
        if (*s == '\t') s++;
      } else if (*s == ' ') s++;
      char path[PATH_MAX_LEN];
      readField(&s, path, PATH_MAX_LEN, '\n');
      const int isDone = finish || endbp >= 10000;
      if (isDone) {
        booksFinished++;
        if (lang < (unsigned)nDbLangs && langCode[0] && seq(dbLangs[lang], langCode)) langFinished++;
        if (wantLast && finish >= lastDay) { lastDay = finish; scpy(lastFinished, path, PATH_MAX_LEN); }
      }
      if (!wantLast && seq(path, bookPath)) {
        finishedHere = isDone;
        bookSecs = secs; bookFirst = first; bookFinish = finish; bookDays = nd; bookSessions = sessions;
        for (int i = 0; i < ndl; i++) if (nSeen < 64) seenDays[nSeen++] = days[i];
      }
    }
  }
  if (wantLast || statsDir < 0) return;
  // Sessions Insights has not folded in yet: the one that just ended is still in its queue.
  if (dsn_fs_read_at(p, statsPath(p, "app-events.jsonl"), 0, buf, 1) <= 0) return;
  openStream(&f, STATS_DIRS[statsDir], "app-events.jsonl");
  while (nextLine(&f, line, LINE_MAX)) {
    char v[PATH_MAX_LEN];
    if (jstr(line, "e", v, sizeof v) && seq(v, "reader.session") && jstr(line, "book", v, sizeof v) && seq(v, bookPath)) {
      const char *q;
      unsigned start = 0, dur = 0, endbp = 0;
      if (jstr(line, "start_time", v, sizeof v)) { q = v; start = parseu(&q); }
      if (jstr(line, "duration_seconds", v, sizeof v)) { q = v; dur = parseu(&q); }
      if (jstr(line, "end_progress_bp", v, sizeof v)) { q = v; endbp = parseu(&q); }
      if (start && dur) {
        unsigned day = (unsigned)((int)start + tzOffset) / 86400u;
        bookSecs += dur;
        bookSessions++;
        addDay(day);
        if (!bookFirst || day < bookFirst) bookFirst = day;
        if (endbp >= 10000 && !bookFinish) bookFinish = (unsigned)((int)(start + dur) + tzOffset) / 86400u;
      }
    }
  }
  if (!finishedHere) { booksFinished++; if (langCode[0]) langFinished++; }
}

// ---------------------------------------------------------------- stats (matcha's own)
// The layouts are those of matcha-reader's BookStats.cpp and ReadingStatsStore.cpp. The firmware records the
// last minutes and the finish before it opens this app.
LOAD static unsigned next16(Stream *f) { const unsigned lo = (unsigned)next8(f); return lo | (unsigned)next8(f) << 8; }
LOAD static unsigned next32(Stream *f) { const unsigned lo = next16(f); return lo | next16(f) << 16; }
LOAD static void skip(Stream *f, unsigned n) {
  const unsigned here = (unsigned)(f->n - f->pos);
  if (n <= here) { f->pos += (int)n; return; }
  f->at += (unsigned)f->n + (n - here);
  f->pos = f->n = 0;
}
LOAD static int nextText(Stream *f, unsigned len, char *out, int cap) {  // 0 when it does not fit
  if (len >= (unsigned)cap) { f->bad = 1; len = 0; }
  char *const end = out + len;
  *end = 0;
  while (out < end) {
    *out++ = (char)next8(f);
    const char *s = buf + f->pos;
    for (int n = imin((int)(end - out), f->n - f->pos); n > 0; n--) *out++ = *s++;
    f->pos = (int)(s - buf);
  }
  return !f->bad;
}
LOAD static unsigned nextDay(Stream *f) {  // 0 for a day recorded before the clock was set
  const int y = (int)next16(f), m = next8(f), d = next8(f);
  return y >= 2020 ? daysFromCivil(y, m, d) : 0;
}

LOAD static int onMatcha(void) {  // CrossPoint does not save this key
  static const char KEY[] = "\"textProfiles\"";
  Stream f;
  openStream(&f, "/.crosspoint/", "settings.json");
  int k = 0;
  while (k < (int)sizeof KEY - 1) {
    next8(&f);
    if (f.bad) return 0;
    const char *c = buf + f.pos - 1, *const e = buf + f.n;
    for (; c < e && k < (int)sizeof KEY - 1; c++) k = *c == KEY[k] ? k + 1 : *c == KEY[0];
    f.pos = f.n;
  }
  return 1;
}

#define FNV_BASIS 2166136261u
LOAD static unsigned fnv1a(unsigned h, unsigned char c) { return (h ^ c) * 16777619u; }

#define STORED_PATH 501
static char *const storedPath = buf + STREAM_BYTES, *const storedFinish = buf + STREAM_BYTES + STORED_PATH;
static int nDone, anyRemote;
static unsigned doneTotal;

LOAD static int doneAt(unsigned path) {
  const Finished *const end = done + nDone;
  for (const Finished *f = done; f < end; f++) if (f->path == path) return (int)(f - done);
  return -1;
}
LOAD static int dropDone(unsigned path) {
  const int at = doneAt(path);
  if (at < 0) return 0;
  nDone--;
  for (int i = at; i < nDone; i++) done[i] = done[i + 1];
  return 1;
}
LOAD static unsigned pathId(const char *path) { return murmur2(path, (unsigned)slen(path)); }
// A book finished on another device is listed as "remote:" and the hash of its file name.
LOAD static unsigned remoteId(const char *path) {
  char id[20], *p = sput(id, "remote:");
  unsigned h = FNV_BASIS;
  for (const char *c = baseName(path); *c; c++) h = fnv1a(h, (unsigned char)*c);
  for (int i = 28; i >= 0; i -= 4) *p++ = "0123456789abcdef"[h >> i & 15];
  *p = 0;
  return pathId(id);
}
LOAD static void bookLang(const char *tag, char out[4]) {
  static const char *const ALIASES[][2] = {{"jp", "ja"}, {"cn", "zh"}, {"kr", "ko"}};
  char code[8];
  normLang(tag, slen(tag), code);
  code[3] = 0;
  for (int i = 0; i < 3; i++) if (seq(code, ALIASES[i][0])) scpy(code, ALIASES[i][1], sizeof code);
  scpy(out, code, 4);
}
LOAD static void addDone(const char *path) {
  const unsigned id = pathId(path);
  if (doneAt(id) >= 0) return;
  if (path[0] != '/') anyRemote = 1;
  else if (anyRemote) dropDone(remoteId(path));
  if (nDone == MAX_FINISHED) return;
  done[nDone].path = id;
  done[nDone++].lang[0] = 0;
  if (doneTotal < (unsigned)nDone) doneTotal = (unsigned)nDone;
  if (path[0] == '/') scpy(lastFinished, path, PATH_MAX_LEN);
}

// The finished list: reading_stats.bin, then what reading_stats.log adds to it.
LOAD static void loadFinished(const char *sysDir) {
  char *const path = storedPath, *const finished = storedFinish, lang[16];
  unsigned foldedBytes = 0, foldedHash = 0;
  Stream f;
  nDone = 0; doneTotal = 0; lastFinished[0] = 0;

  openStream(&f, sysDir, "reading_stats.bin");
  const int version = next8(&f);
  if (!f.bad && version >= 2 && version <= 31) {
    const unsigned days = next16(&f), total = next16(&f);
    skip(&f, days * 6);
    const unsigned paths = next16(&f);
    for (unsigned i = 0; i < paths && !f.bad; i++) if (nextText(&f, next16(&f), path, STORED_PATH)) addDone(path);
    if (doneTotal < total) doneTotal = total;
    if (version >= 3) {
      const unsigned books = next16(&f);
      for (unsigned i = 0; i < books && !f.bad; i++) {
        nextText(&f, next16(&f), path, STORED_PATH);
        nextText(&f, (unsigned)next8(&f), lang, sizeof lang);
        skip(&f, 8);
        const int at = f.bad ? -1 : doneAt(pathId(path));
        if (at >= 0) bookLang(lang, done[at].lang);
      }
    }
    if (version >= 4) {
      skip(&f, next16(&f) * 10);
      foldedBytes = next32(&f);
      foldedHash = next32(&f);
      if (f.bad) foldedBytes = 0;
    }
  }

  // The start of the log can be in the file already: it then has this length and hash.
  openStream(&f, sysDir, "reading_stats.log");
  unsigned h = FNV_BASIS;
  for (unsigned i = 0; i < foldedBytes && !f.bad; i++) h = fnv1a(h, (unsigned char)next8(&f));
  if (!foldedBytes || f.bad || h != foldedHash) {
    openStream(&f, sysDir, "reading_stats.log");
    skip(&f, 5);
  }
  while (next8(&f) == 0xA5 && !f.bad) {
    skip(&f, 4);
    const unsigned minutes = next16(&f);
    nextText(&f, next16(&f), lang, sizeof lang);
    nextText(&f, next16(&f), path, STORED_PATH);
    nextText(&f, next16(&f), finished, STORED_PATH);
    if (f.bad) break;
    if (finished[0] == 1) {  // marked as unread
      const int gone = dropDone(pathId(finished + 1)) + dropDone(remoteId(finished + 1));
      doneTotal = doneTotal > (unsigned)gone ? doneTotal - (unsigned)gone : 0;
      if (doneTotal < (unsigned)nDone) doneTotal = (unsigned)nDone;
      if (seq(finished + 1, lastFinished)) lastFinished[0] = 0;
    } else if (finished[0]) {
      addDone(finished);
    }
    const int at = path[0] && (minutes || finished[0] > 1) ? doneAt(pathId(path)) : -1;
    if (at >= 0 && (lang[0] || !done[at].lang[0])) bookLang(lang, done[at].lang);
  }
}

// One book's days up to its finish, as on matcha's own ticket.
LOAD static void loadHistory(const char *sysDir) {
  char *const path = storedPath;
  char name[32], *p = sput(name, "bookstats/");
  unsigned len = (unsigned)slen(bookPath);
  static const char EXT[] = ".matcha";  // a packed volume shares its folder's history
  if (len > 7) {
    unsigned i = 0;
    while (i < 7 && lower(bookPath[len - 7 + i]) == EXT[i]) i++;
    if (i == 7) len -= 7;
  }
  const unsigned h = murmur2(bookPath, len);
  for (int i = 28; i >= 0; i -= 4) *p++ = "0123456789abcdef"[h >> i & 15];
  sput(p, ".bin");

  Stream f;
  unsigned finish = 0;
  for (int pass = 0; pass < 2; pass++) {  // the finish day comes after the days it limits
    openStream(&f, sysDir, name);
    if (next32(&f) != 0x54534B42u) return;  // "BKST"
    const int version = next8(&f);
    if (version < 2 || version > 3) return;
    const unsigned sessions = next32(&f), days = next32(&f), pathLen = next16(&f);
    if (version >= 3) skip(&f, 8);
    nextText(&f, pathLen, path, STORED_PATH);
    if (f.bad) return;
    for (unsigned i = 0; i < len; i++) if (path[i] != bookPath[i]) return;  // another book with this hash
    if (!pass) {
      skip(&f, days * 6);
      finish = nextDay(&f);
      if (f.bad) finish = 0;
      continue;
    }
    bookSessions = sessions;
    bookFinish = finish;
    for (unsigned i = 0; i < days; i++) {
      const unsigned day = nextDay(&f), minutes = next16(&f);
      if (f.bad) break;
      if (!day || (finish && day > finish)) continue;
      if (!bookFirst || day < bookFirst) bookFirst = day;
      bookSecs += minutes * 60;
      if (minutes) bookDays++;
    }
  }
}

LOAD static void loadMatcha(int wantLast) {
  static const char *sysDir;
  if (!sysDir) {  // the finished list serves both calls
    const char *const probe = "/.system";
    sysDir = dsn_fs_list(probe, slen(probe), buf, BUF_BYTES) == DSN_ERR_IO ? "/system/" : "/.system/";
    loadFinished(sysDir);
  }
  if (wantLast) return;
  loadHistory(sysDir);
  const int at = doneAt(pathId(bookPath)), last = nDone - 1;
  booksFinished = at >= 0 && at < last ? (unsigned)at + 1 : doneTotal;
  char code[4];
  bookLang(langTag, code);
  langFinished = 0;
  for (int i = 0; code[0] && i <= (at >= 0 ? at : last); i++) langFinished += (unsigned)seq(done[i].lang, code);
  if (code[0] && !langFinished) langFinished = 1;  // the one just finished
}

LOAD static void loadStats(int wantLast) {
  static int matcha;  // 1: yes, -1: no
  if (!matcha) matcha = onMatcha() ? 1 : -1;
  if (matcha > 0) loadMatcha(wantLast);
  else loadInsights(wantLast);
}

// ---------------------------------------------------------------- next book in the folder
// Natural order, case-insensitive: digit runs compare as numbers ("2" < "10").
LOAD static int naturalLess(const char *a, const char *b) {
  while (*a && *b) {
    if (*a >= '0' && *a <= '9' && *b >= '0' && *b <= '9') {
      while (*a == '0') a++;
      while (*b == '0') b++;
      int la = 0, lb = 0;
      while (a[la] >= '0' && a[la] <= '9') la++;
      while (b[lb] >= '0' && b[lb] <= '9') lb++;
      if (la != lb) return la < lb;
      for (int i = 0; i < la; i++) if (a[i] != b[i]) return a[i] < b[i];
      a += la; b += lb;
      continue;
    }
    int ca = lower((unsigned char)*a), cb = lower((unsigned char)*b);
    if (ca != cb) return ca < cb;
    a++, b++;
  }
  return !*a && *b;
}
LOAD static int endsWithCI(const char *s, const char *ext) {
  int n = slen(s), e = slen(ext);
  if (n < e) return 0;
  for (int i = 0; i < e; i++) if (lower((unsigned char)s[n - e + i]) != ext[i]) return 0;
  return 1;
}
LOAD static int isBook(const char *name) {
  return endsWithCI(name, ".epub") || endsWithCI(name, ".xtc") || endsWithCI(name, ".xtch") || endsWithCI(name, ".txt") ||
         endsWithCI(name, ".md") || endsWithCI(name, ".matcha");
}
LOAD static void findNext(void) {
  const char *name = baseName(bookPath);
  char folder[PATH_MAX_LEN];
  int fl = (int)(name - bookPath);
  if (fl <= 0) return;
  utf8cpy(folder, bookPath, (unsigned)fl, PATH_MAX_LEN);
  int n = dsn_fs_list(folder, fl, buf, BUF_BYTES - 1);
  if (n <= 0) return;
  buf[n] = 0;
  for (char *e = buf; *e;) {
    char *end = e;
    while (*end && *end != '\n') end++;
    char save = *end; *end = 0;
    if (e[0] != '.' && end > e && end[-1] != '/' && isBook(e) && naturalLess(name, e) &&
        (!nextName[0] || naturalLess(e, nextName)))
      scpy(nextName, e, PATH_MAX_LEN);
    *end = save;
    e = *end ? end + 1 : end;
  }
}

// ---------------------------------------------------------------- covers
// Without PSRAM the firmware makes no cover for an app. The thumbnails it keeps for its own screens
// are 1-bit BMPs, thumb_<height>.bmp in the book's cache folder: the best of those stands in.
#define COVER_H 300
typedef struct { char path[PATH_IN_CACHE + 20]; } Thumb;
static Thumb bookThumb, nextThumbFile;
LOAD static void findThumb(const char *d, int want, Thumb *t) {
  if (hasCovers || !d[0]) return;
  char file[24];
  const int n = dsn_fs_list(d, slen(d), buf, BUF_BYTES - 1);
  buf[n > 0 ? n : 0] = 0;
  int best = 0;
  for (const char *e = buf; *e;) {
    int k = 0;
    while (k < 6 && e[k] == "thumb_"[k]) k++;
    const char *c = e + k;
    const int h = k == 6 ? (int)parseu(&c) : 0;
    if (h > 0 && *c == '.' && (best < want ? h > best : h >= want && h < best)) best = h;
    while (*e && *e != '\n') e++;
    if (*e) e++;
  }
  if (!best) return;
  sput(utoa((unsigned)best, sput(file, "/thumb_")), ".bmp");
  sput(sput(t->path, d), file);
}
// What drawing needs besides the shared data. It takes the LOAD code's place, so main() clears it.
#define TITLE_LINE (TITLE_MAX + 8)
enum { F_S, F_B10, F_B12, F_J8, F_J12, F_C8, F_C12, F_D16, FACES };
#define GLYPH_MAX 192  // the most bytes a glyph takes
typedef struct {
  char magic[4];
  unsigned blocks[FACES], letters[FACES];  // where they start; letters: + 1, 0 when it has none
  unsigned char has[FACES][32];            // bit per 256 codepoints
} FontHead;
typedef struct {
  FontHead font;
  unsigned short glyphAt[256];     // hash -> where in heap the glyph is, in words + 1
  unsigned cold[GLYPH_MAX / 4];    // for a glyph read after closeFonts()
  struct { int w, h, coverW, coverH, lines; char l1[TITLE_LINE], l2[TITLE_LINE]; } top;
  struct { char count[96], time[16], days[16]; } stub;
  unsigned heap[];  // the glyphs read so far, then fonts.bin windows, or the cover and the canvases
} Drawing;
#define drawing (*(Drawing *)__late_start)
#define heap drawing.heap
static unsigned *pool;  // the free part of heap, for canvases
static int poolUsed;    // in words
static unsigned char *cover;  // {u16 w, u16 h} + 1-bit rows, set bit = ink, as dsn_book_cover gives it
#define COVER_BYTES 9000

DRAW static unsigned le32(const unsigned char *b) { return b[0] | b[1] << 8 | b[2] << 16 | (unsigned)b[3] << 24; }
// The thumbnail as dsn_book_cover gives a cover, at most `want` high: smaller by counting the ink
// under each pixel, dithered again. What follows the cover in heap is used on the way.
typedef struct { unsigned char at, shift, mask, width; } Field;  // up to 8 bits of a row; width: of the whole pixel, in its last field
DRAW static int thumbCover(const Thumb *t, int want, unsigned char *out, int cap) {
  static const unsigned char BAYER[4][4] = {{0, 8, 2, 10}, {12, 4, 14, 6}, {3, 11, 1, 9}, {15, 7, 13, 5}};
  unsigned char b[64];
  const int pl = slen(t->path);
  if (!pl || dsn_fs_read_at(t->path, pl, 0, b, 62) != 62 || b[0] != 'B' || b[1] != 'M' || (le32(b + 28) & 0xffff) != 1 ||
      le32(b + 30)) return 0;
  const int w = (int)le32(b + 18), rawH = (int)le32(b + 22), h = iabs(rawH), stride = (w + 31) / 32 * 4;
  const unsigned at = le32(b + 10), flip = b[58] > 127 ? ~0u : 0;  // the second colour is white: a clear bit is ink
  if (w < 8 || h < 8 || w > 1000 || h > 1000) return 0;
  const int oh = imin(want, h), ow = imax(w * oh / h, 1), os = (ow + 7) / 8, need = 4 + os * oh;
  if (need > cap || ow > 400) return DSN_ERR_TOO_BIG;
  unsigned char *o = out + 4;
  out[0] = (unsigned char)ow; out[1] = (unsigned char)(ow >> 8); out[2] = (unsigned char)oh; out[3] = (unsigned char)(oh >> 8);

  const int same = ow == w && oh == h, words = stride / 4;
  unsigned *const planes = heap + ((unsigned char *)out - (unsigned char *)heap + need + 3) / 4;  // per bit of a count, a row
  unsigned char *const pop = (unsigned char *)(planes + 5 * words + 1);
  Field *f = (Field *)(pop + 256);
  if (!same) {
    if ((unsigned)(f + ow + w / 8) > (unsigned)__late_end) return 0;
    pop[0] = 0;
    for (int i = 1; i < 256; i++) pop[i] = (unsigned char)(pop[i >> 1] + (i & 1));
    for (int x = 0, from = 0; x < ow; x++) {
      const int to = x == ow - 1 ? w : ((x + 1) * w + ow - 1) / ow;
      for (int k = from; k < to; k += 8, f++) {
        const int bits = imin(to - k, 8);
        f->at = (unsigned char)(k >> 3); f->shift = (unsigned char)(16 - (k & 7) - bits);
        f->mask = (unsigned char)((1 << bits) - 1); f->width = (unsigned char)(k + 8 >= to ? to - from : 0);
      }
      from = to;
    }
  }
  unsigned char *const in = same ? (unsigned char *)planes : (unsigned char *)f;
  const int perRead = (int)((unsigned char *)__late_end - in) / stride;
  if (perRead < 1) return 0;
  int first = 0, held = 0;  // file rows in memory
  for (int y = 0; y < oh; y++, o += os) {
    const int from = y * h / oh, to = imax((y + 1) * h / oh, from + 1);
    if (!same) for (int i = 0; i <= 5 * words; i++) planes[i] = 0;
    for (int sy = from; sy < to; sy++) {
      const int fileRow = rawH < 0 ? sy : h - 1 - sy;
      if (fileRow < first || fileRow >= first + held) {
        first = rawH < 0 ? fileRow : imax(fileRow - perRead + 1, 0);
        held = imin(perRead, h - first);
        if (dsn_fs_read_at(t->path, pl, at + (unsigned)(first * stride), in, held * stride) != held * stride) return 0;
      }
      const unsigned char *src = in + (fileRow - first) * stride;
      if (same) {
        for (int i = 0; i < os; i++) o[i] = (unsigned char)(src[i] ^ flip);
        if (w & 7) o[os - 1] &= (unsigned char)(0xff00 >> (w & 7));
        continue;
      }
      const unsigned *s = (const unsigned *)src;
      for (int i = 0; i < words; i++) {  // adds the row to the counts, 32 columns at once
        unsigned v = s[i] ^ flip;
        for (unsigned *p = planes + i; v; p += words) { const unsigned carry = *p & v; *p ^= v; v = carry; }
      }
    }
    if (same) continue;
    const int rows = to - from, top = (rows > 15 ? 4 : rows > 7 ? 3 : rows > 3 ? 2 : rows > 1) * stride;
    f = (Field *)(pop + 256);
    unsigned bits = 0;
    for (int x = 0; x < ow; x++) {
      int ink = 0, width;
      do {
        int n = 0;
        for (int k = top; k >= 0; k -= stride) {
          const unsigned char *p = (const unsigned char *)planes + k + f->at;
          n = n * 2 + pop[(p[0] << 8 | p[1]) >> f->shift & f->mask];
        }
        ink += n;
        width = f++->width;
      } while (!width);
      const int all = width * rows;
      bits = bits << 1 | (unsigned)(ink * 16 > all * BAYER[y & 3][x & 3] + all / 2);
      if ((x & 7) == 7) o[x >> 3] = (unsigned char)bits;
    }
    if (ow & 7) o[ow >> 3] = (unsigned char)(bits << (8 - (ow & 7)));
  }
  return need;
}
DRAW static int bookCover(const char *book, const Thumb *t, int want, unsigned char *out, int cap) {
  return hasCovers ? dsn_book_cover(book, slen(book), want, out, cap) : thumbCover(t, want, out, cap);
}

// ---------------------------------------------------------------- canvases
// 1-bit images in app memory, set bit = ink, 32 pixels to a word (pixel x is bit 31 - x % 32).
// The X4 runs an app at about 1.2 million instructions a second, so everything here works on whole
// words, and what the firmware can draw itself is left to it.
// A canvas can hold only a band of its rows, y0 to y0 + rows: what is drawn elsewhere drops out.
typedef struct { unsigned *b; int w, h, stride, y0, rows; } Canvas;  // stride in words
DRAW static void wclear(unsigned *p, int n) {
  for (; n >= 4; n -= 4, p += 4) p[0] = p[1] = p[2] = p[3] = 0;
  while (n-- > 0) *p++ = 0;
}
DRAW static int poolLeft(void) { return (int)(__late_end - pool) - poolUsed; }
DRAW static int canvasBand(Canvas *c, int w, int h, int y0, int rows) {
  c->w = w; c->h = h; c->stride = (w + 31) / 32; c->y0 = y0; c->rows = rows;
  const int n = c->stride * rows;
  if (n > poolLeft()) { c->b = 0; return 0; }
  c->b = pool + poolUsed;
  poolUsed += n;
  wclear(c->b, n);
  return 1;
}
// How many of `most` rows a band from row y of a picture takes: up to a multiple of BAND_STEP where
// that leaves enough. Where the firmware enlarges what an app draws (by 1.2 or 1.5), such bands
// come out as the whole picture would.
#define BAND_STEP 20
DRAW static int bandRows(int y, int most) {
  const int end = (y + most) / BAND_STEP * BAND_STEP;
  return end - y > most / 4 ? end - y : most;
}
DRAW static unsigned *row(const Canvas *c, int y) { return c->b + (y - c->y0) * c->stride; }
DRAW static int hasRow(const Canvas *c, int y) { return y >= c->y0 && y < c->y0 + c->rows && y < c->h; }
DRAW static int hasLine(const Canvas *c, int y) { return y + 64 > c->y0 && y - 16 < c->y0 + c->rows; }  // of text, its top at y
DRAW static void cvSet(Canvas *c, int x, int y) {
  if (x >= 0 && x < c->w && hasRow(c, y)) row(c, y)[x >> 5] |= 0x80000000u >> (x & 31);
}
// Moves n words of pixels k to the right (left when k < 0); what leaves either end drops out.
DRAW static void shiftRow(unsigned *d, int n, int k) {
  unsigned *const end = d + n;
  if (k < 0) {
    const int q = -k >> 5, r = -k & 31;
    for (unsigned *p = d; p < end; p++) {
      const unsigned v = *p;
      if (!v) continue;  // most of a ticket is blank
      unsigned *const to = p - q;
      *p = 0;
      if (to >= d) *to |= v << r;
      if (r && to > d) to[-1] |= v >> (32 - r);
    }
  } else {
    const int q = k >> 5, r = k & 31;
    for (unsigned *p = end; p > d;) {
      const unsigned v = *--p;
      if (!v) continue;
      unsigned *const to = p + q;
      *p = 0;
      if (to < end) *to |= v >> r;
      if (r && to + 1 < end) to[1] |= v << (32 - r);
    }
  }
}
DRAW static void bits(int x, int y, int w, int h, const void *data, int color) {  // bytes, set bit = ink
  dsn_bitmap(x, y, w, h, data, (w + 7) / 8 * h, w, h, DSN_BITMAP_BW, DSN_BITMAP_STRETCH, color, 0);
}
// Draws a canvas's ink in `color`, cropped to the screen (older firmware refuses a bitmap that
// leaves it). (x, y) is where the whole canvas starts, also when it holds a band. The canvas is used
// up: its words are put into the byte order dsn_bitmap takes.
DRAW static void blit(const Canvas *c, int x, int y, int color) {
  y += c->y0;
  const int y0 = imax(y, 0), n = c->stride, h = imin(y + c->rows, H) - y0;
  if (h <= 0) return;
  unsigned *const b = c->b + (y0 - y) * n, *const end = b + h * n;
  if (x < 0) {
    for (unsigned *r = b; r < end; r += n) shiftRow(r, n, x);
    x = 0;
  }
  for (unsigned *p = b; p < end; p++) {
    const unsigned v = *p;
    if (v) *p = v << 24 | (v & 0xff00) << 8 | (v >> 8 & 0xff00) | v >> 24;
  }
  int w = n * 32;
  if (x + w > W) {
    w = W - x;
    if (w <= 0) return;
    const int bs = (w + 7) / 8;
    unsigned char *o = (unsigned char *)b;
    for (const unsigned *r = b; r < end; r += n) for (int i = 0; i < bs; i++) *o++ = ((const unsigned char *)r)[i];
  }
  bits(x, y0, w, h, b, color);
}

// ---------------------------------------------------------------- matcha's fonts
// fonts.bin, made by tools/pack_ticket.py (its layout is described there) from what
// tools/matcha_fonts.py extracted. The UI faces fall back to the Japanese subsets, as in matcha, then
// to Chinese ideographs (GB2312 and Big5) the Japanese subsets lack.
//
// Every read opens the file again, so between openFonts() and closeFonts() most of heap holds parts
// of it: all plain letters a ticket needs come with one read. Glyphs are kept in heap, so what is
// measured before closeFonts() can be drawn after it without the file.
static const signed char FACE_ASC[FACES] = {16, 20, 24, 20, 29, 20, 29, 31};
// Text styles: matcha's SMALL, UI_10 bold and UI_12 bold.
typedef struct { signed char face, fallback, fallback2, bold, lineH; } Style;
static const Style SMALL = {F_S, F_J8, F_C8, 0, 19}, UI10B = {F_B10, F_J8, F_C8, 1, 24},
                   UI12B = {F_B12, F_J12, F_C12, 1, 29},
                   DATE = {F_D16, F_J12, F_C12, 1, 37},  // Ubuntu Bold 16 pt, the flight ticket's dates
                   ROW = {F_B12, F_J12, F_C12, 0, 29};   // button labels and settings rows

// As in pack_ticket.py: the flight ticket's letters are the first LETTERS_FLIGHT bytes, the torn one's
// the LETTERS_TORN from HEAD_AT.
#define HEAD_AT 2560
#define LETTERS_FLIGHT 9240
#define LETTERS_TORN 7264
#define WHERE_BYTES 1024
#define BLOCK_BYTES 320
#define GLYPHS_KEPT 200
enum { LETTERS, WHERE, BLOCK, WINDOWS };
static struct { unsigned at; int n, cap; unsigned char *b; } win[WINDOWS];  // parts of fonts.bin in memory
static int fontOpen, keepLetters;  // letters are drawn from their window, unless they are to be kept
static int glyphCount, glyphUsed, glyphRoom;  // used, room: bytes of heap

DRAW static int readFont(unsigned at, void *out, int cap) {
  char p[160];
  return dsn_fs_read_at(p, inDir(p, "fonts.bin"), at, out, cap);
}
// n bytes of fonts.bin through a window, which takes on as much as it holds from there; 0 when they
// can't be read. They stay until the next peek().
DRAW static const unsigned char *peek(int w, unsigned at, int n) {
  if (at < win[w].at || at + (unsigned)n > win[w].at + (unsigned)win[w].n) {
    if (!fontOpen) for (int i = 0; i < WINDOWS; i++) win[i].n = 0;  // they share one buffer
    win[w].n = 0;
    const int got = readFont(at, win[w].b, win[w].cap);
    if (got < n) return 0;
    win[w].at = at;
    win[w].n = got;
  }
  return win[w].b + (at - win[w].at);
}
DRAW static int le16(const unsigned char *b) { return b[0] | b[1] << 8; }
DRAW static int glyphBytes(const unsigned char *g) { return 6 + (g[0] + 7) / 8 * g[1]; }
DRAW static const unsigned char *wholeGlyph(int w, unsigned at) {
  const unsigned char *g = peek(w, at, 6);
  return g ? peek(w, at, glyphBytes(g)) : 0;
}
DRAW static const unsigned char *letter(int face, unsigned cp) {
  const unsigned at = drawing.font.letters[face] - 1;
  if (cp - 32 >= 96 || at == ~0u) return 0;
  const unsigned char *p = peek(LETTERS, at + 2 * (cp - 32), 2);
  const int start = p ? le16(p) : 0;
  return start ? wholeGlyph(LETTERS, at + (unsigned)start) : 0;
}
DRAW static const unsigned char *readGlyph(int face, unsigned cp) {
  const unsigned char *p = letter(face, cp);
  if (p) return p;
  const unsigned base = drawing.font.blocks[face], where = base + (cp >> 5) * 2;
  p = peek(WHERE, fontOpen ? base + ((where - base) & ~(WHERE_BYTES - 1u)) : where, 2);
  if (p) p = peek(WHERE, where, 2);
  const unsigned at = p ? base + 32u * (unsigned)le16(p) : base;
  if (at == base || !(p = peek(BLOCK, at, 6))) return 0;
  const unsigned have = le32(p), bit = 1u << (cp & 31);
  if (!(have & bit)) return 0;
  unsigned n = 4;
  for (unsigned below = have & (bit - 1); below; below &= below - 1) n += 2;
  if (!(p = peek(BLOCK, at + n, 2))) return 0;
  return wholeGlyph(BLOCK, at + (unsigned)le16(p));
}
DRAW static void forgetGlyphs(void) {
  for (int i = 0; i < 256; i++) drawing.glyphAt[i] = 0;
  glyphCount = glyphUsed = 0;
}
DRAW static void openFonts(unsigned at, int n) {
  unsigned char *b = (unsigned char *)__late_end;
  static const short CAPS[WINDOWS] = {0, WHERE_BYTES, BLOCK_BYTES};
  for (int i = 0; i < WINDOWS; i++) {
    win[i].cap = i ? CAPS[i] : n;
    win[i].n = 0;
    win[i].b = b -= win[i].cap;
  }
  glyphRoom = (int)(b - (unsigned char *)heap);
  fontOpen = keepLetters = 1;
  const unsigned char *p = peek(LETTERS, at, 6);
  if (drawing.font.magic[0] || !p || !(p = peek(LETTERS, HEAD_AT, sizeof(FontHead))) || p[0] != 'T' || p[3] != '2') return;
  unsigned char *head = (unsigned char *)&drawing.font;
  for (int i = 0; i < (int)sizeof(FontHead); i++) head[i] = p[i];
}
// Gives the windows' memory to the pool. A glyph that was not measured before is read on its own.
DRAW static void closeFonts(void) {
  fontOpen = 0;
  for (int i = 0; i < WINDOWS; i++) { win[i].n = 0; win[i].cap = sizeof drawing.cold; win[i].b = (unsigned char *)drawing.cold; }
  glyphRoom = imin(glyphUsed + GLYPH_MAX + 4, glyphRoom);
  pool = heap + (glyphRoom + 3) / 4;
  poolUsed = 0;
}
// w, h, left, top, u16 advance, then the rows; 0 when the face lacks it. Good until the next one.
DRAW static const unsigned char *glyphIn(int face, unsigned cp) {
  if (cp > 0xFFFF || !(drawing.font.has[face][cp >> 11] >> (cp >> 8 & 7) & 1)) return 0;
  if (!keepLetters) {
    const unsigned char *g = letter(face, cp);
    if (g) return g;
  }
  const unsigned key = cp | (unsigned)face << 16, first = (cp * 31 + (unsigned)face * 67) & 255;
  unsigned h = first;
  for (int at; (at = drawing.glyphAt[h]); h = (h + 1) & 255) {
    const unsigned *e = heap + at - 1;
    if ((*e & 0xffffff) == key) return *e >> 24 ? (const unsigned char *)(e + 1) : 0;
  }
  const unsigned char *g = readGlyph(face, cp);
  const int n = g ? glyphBytes(g) : 0;
  if (glyphCount == GLYPHS_KEPT || glyphUsed + 4 + n > glyphRoom) {  // full: start over
    forgetGlyphs();
    h = first;
  }
  unsigned *e = heap + glyphUsed / 4;
  *e = key | (g ? 1u << 24 : 0);
  unsigned char *d = (unsigned char *)(e + 1);
  for (int i = 0; i < n; i++) d[i] = g[i];
  drawing.glyphAt[h] = (unsigned short)(glyphUsed / 4 + 1);
  glyphCount++;
  glyphUsed += 4 + ((n + 3) & ~3);
  return g ? d : 0;
}
// The glyph for cp in a style; *twice: a bold style thickens the borrowed glyphs by a pixel.
DRAW static const unsigned char *glyphFor(const Style *st, unsigned cp, int *twice) {
  *twice = 0;
  const unsigned char *g = glyphIn(st->face, cp);
  if (g) return g;
  *twice = st->bold;
  g = glyphIn(st->fallback, cp);
  return g ? g : glyphIn(st->fallback2, cp);
}
DRAW static unsigned utf8next(const char **s) {
  const unsigned char *p = (const unsigned char *)*s;
  unsigned c = *p++;
  if (c >= 0xC0) {
    int extra = c >= 0xF0 ? 3 : c >= 0xE0 ? 2 : 1;
    c &= 0x3Fu >> extra;
    while (extra-- && (*p & 0xC0) == 0x80) c = c << 6 | (*p++ & 0x3F);
  }
  *s = (const char *)p;
  return c;
}
static int tracking;  // extra px between letters, for spaced-out labels
typedef struct { int acc, extra; } Width;  // of a text so far, in 1/16 px; a thickened last glyph adds a pixel
DRAW static void widen(Width *w, const Style *st, unsigned cp) {
  int twice;
  const unsigned char *g = glyphFor(st, cp, &twice);
  if (g) { w->acc += le16(g + 4) + tracking * 16; w->extra = twice; }
}
DRAW static int px(const Width *w) { return ((w->acc + 8) >> 4) + w->extra; }
DRAW static int textWidth(const Style *st, const char *s) {
  Width w = {0, 0};
  while (*s) widen(&w, st, utf8next(&s));
  return px(&w);
}
// ORs a glyph into the canvas with its top left corner at (x, y).
DRAW static void orGlyph(Canvas *c, int x, int y, const unsigned char *g) {
  const int bs = (g[0] + 7) / 8, last = (c->w - 1) >> 5;
  for (int r = imax(y, c->y0), end = imin(imin(y + g[1], c->y0 + c->rows), c->h); r < end; r++) {
    const unsigned char *p = g + 6 + (r - y) * bs;
    unsigned *d = row(c, r);
    for (int i = 0; i < bs; i++) {
      const int at = x + 8 * i, wi = at >> 5, o = at & 31;
      const unsigned v = (unsigned)p[i] << 24;
      if (!v) continue;
      if (wi >= 0 && wi <= last) d[wi] |= v >> o;
      if (o > 24 && wi + 1 >= 0 && wi < last) d[wi + 1] |= v << (32 - o);
    }
  }
}
// Draws one line with its top at y: into a canvas, or without one on the screen.
DRAW static void drawText(Canvas *c, int x, int y, const Style *st, const char *s, int color) {
  int acc = 0;
  while (*s) {
    int twice;
    const unsigned char *g = glyphFor(st, utf8next(&s), &twice);
    if (!g) continue;
    const int gx = x + ((acc + 8) >> 4) + (signed char)g[2], gy = y + FACE_ASC[(int)st->face] - (signed char)g[3];
    for (int i = 0; i <= twice && g[0] && g[1]; i++)
      if (c) orGlyph(c, gx + i, gy, g); else bits(gx + i, gy, g[0], g[1], g + 6, color);
    acc += le16(g + 4) + tracking * 16;
  }
}
DRAW static void drawLine(int x, int y, const Style *st, const char *s, int color) { drawText(0, x, y, st, s, color); }
DRAW static void drawCentered(Canvas *c, int x, int y, int w, const Style *st, const char *s) {
  if (hasLine(c, y)) drawText(c, x + (w - textWidth(st, s)) / 2, y, st, s, 0);
}
// Cuts s to fit maxW, ending in "…" when it had to cut.
DRAW static void truncated(const Style *st, const char *s, int maxW, char *out, int cap) {
  Width w = {0, 0}, dots = {0, 0};
  int best = 0;
  widen(&dots, st, 0x2026);
  for (const char *p = s; px(&w) <= maxW;) {
    if (!*p) { scpy(out, s, cap); return; }
    const unsigned cp = utf8next(&p);
    widen(&w, st, cp);
    const Width cut = {w.acc + dots.acc, dots.extra};
    if (cp != ' ' && *p && p - s + 4 <= cap && px(&cut) <= maxW) best = (int)(p - s);
  }
  utf8cpy(out, s, (unsigned)best, cap);
  sput(out + best, "…");
}
DRAW static int isWide(unsigned cp) { return cp >= 0x2E80; }
// Up to two lines: breaks at spaces, or between characters where either side is CJK. The second
// line ends in "…" when the rest does not fit.
DRAW static int wrap2(const Style *st, const char *s, int maxW, char *l1, char *l2, int cap) {
  Width w = {0, 0};
  int best = 0;
  unsigned prev = 0;
  l2[0] = 0;
  for (const char *p = s; *p;) {
    const char *at = p;
    const unsigned cp = utf8next(&p);
    if (at > s && at - s < cap && (cp == ' ' || isWide(cp) || isWide(prev))) best = (int)(at - s);
    widen(&w, st, cp);
    prev = cp;
    if (px(&w) <= maxW) continue;
    if (!best) best = (int)(at - s);  // one long word: cut it where it fills the line
    utf8cpy(l1, s, (unsigned)best, cap);
    s += best;
    while (*s == ' ') s++;
    truncated(st, s, maxW, l2, cap);
    return 2;
  }
  scpy(l1, s, cap);
  return 1;
}

// ---------------------------------------------------------------- shapes
enum { SHAPE_TOP, SHAPE_STUB };

DRAW static int tearAt(int x) {
  const int t = ((x % TEAR_PERIOD) + TEAR_PERIOD) % TEAR_PERIOD;
  return iabs(t - TEAR_PERIOD / 2) * TEAR * 2 / TEAR_PERIOD;
}
DRAW static int outsideCorner(int x, int y, int cx, int cy) {
  const int dx = x - cx, dy = y - cy;
  return dx * dx + dy * dy > CORNER * CORNER;
}
// The top half has round top corners and a torn bottom edge, the stub a torn top edge and round
// bottom corners.
DRAW static int inShape(int shape, int w, int h, int x, int y) {
  if (x < 0 || y < 0 || x >= w || y >= h) return 0;
  if (x >= CORNER && x < w - CORNER && y >= TEAR && y < h - TEAR) return 1;  // the bulk: no edge near
  if (shape == SHAPE_TOP) {
    if (y > h - 1 - TEAR + tearAt(x)) return 0;
    if (y < CORNER && x < CORNER && outsideCorner(x, y, CORNER, CORNER)) return 0;
    if (y < CORNER && x >= w - CORNER && outsideCorner(x, y, w - 1 - CORNER, CORNER)) return 0;
    return 1;
  }
  if (y < tearAt(x)) return 0;
  if (y >= h - CORNER && x < CORNER && outsideCorner(x, y, CORNER, h - 1 - CORNER)) return 0;
  if (y >= h - CORNER && x >= w - CORNER && outsideCorner(x, y, w - 1 - CORNER, h - 1 - CORNER)) return 0;
  return 1;
}
// One row of a piece's paper: every pixel inShape(). The tear repeats every 3 words; elsewhere only
// the corners are tested.
DRAW static void paperRow(unsigned *r, int shape, int w, int h, int y) {
  const int n = (w + 31) / 32, tearRow = shape == SHAPE_TOP ? y >= h - 1 - TEAR : y < TEAR;
  for (int i = 0; i < n; i++) r[i] = ~0u;
  if (tearRow) {
    unsigned p = 0;  // one period
    for (int x = 0; x < TEAR_PERIOD; x++) p = p << 1 | (shape == SHAPE_TOP ? y <= h - 1 - TEAR + tearAt(x) : y >= tearAt(x));
    for (int i = 0; i < n; i++) r[i] = i % 3 == 0 ? p << 8 | p >> 16 : i % 3 == 1 ? p << 16 | p >> 8 : p << 24 | p;
  } else if (shape == SHAPE_TOP ? y < CORNER : y >= h - CORNER) {
    for (int x = 0; x < CORNER; x++) {
      const int o = w - 1 - x;
      if (!inShape(shape, w, h, x, y)) r[x >> 5] &= ~(0x80000000u >> (x & 31));
      if (!inShape(shape, w, h, o, y)) r[o >> 5] &= ~(0x80000000u >> (o & 31));
    }
  }
  if (w & 31) r[n - 1] &= ~0u << (32 - (w & 31));
}
// Adds the piece's outline to ink: paper whose neighbourhood (3 px across, 2 px diagonally)
// leaves the paper. Rows away from the corners and the tear are solid, so only their ends ink.
DRAW static void outline(Canvas *ink, int shape) {
  Canvas paper;  // the last 7 rows, row y at y % 7
  const int mark = poolUsed, w = ink->w, h = ink->h, n = (w + 31) / 32, M = CORNER + BORDER + TEAR;
  if (n > 32 || !canvasBand(&paper, w, 7, 0, 7)) return;
  int held[7] = {-1, -1, -1, -1, -1, -1, -1};
  for (int y = imax(ink->y0, 0); y < imin(ink->y0 + ink->rows, h); y++) {
    unsigned *d = row(ink, y);
    if (y >= M && y < h - M) {
      d[0] |= ~(~0u >> BORDER);
      for (int x = w - BORDER; x < w; x++) d[x >> 5] |= 0x80000000u >> (x & 31);
      continue;
    }
    for (int sy = imax(y - 3, 0); sy <= imin(y + 3, h - 1); sy++)
      if (held[sy % 7] != sy) { paperRow(row(&paper, sy % 7), shape, w, h, sy); held[sy % 7] = sy; }
    const unsigned *p = row(&paper, y % 7);
    if (y < 3 || y > h - 4) { for (int i = 0; i < n; i++) d[i] |= p[i]; continue; }
    const unsigned *u3 = row(&paper, (y - 3) % 7), *d3 = row(&paper, (y + 3) % 7), *u2 = row(&paper, (y - 2) % 7),
                   *d2 = row(&paper, (y + 2) % 7);
    unsigned pb = 0, ub = 0, db = 0;  // the words before
    for (int i = 0; i < n; i++) {
      const int more = i + 1 < n;
      const unsigned pv = p[i], uv = u2[i], dv = d2[i];
      const unsigned in = (pv >> 3 | pb << 29) & (pv << 3 | (more ? p[i + 1] >> 29 : 0)) & u3[i] & d3[i] &
                          (uv >> 2 | ub << 30) & (uv << 2 | (more ? u2[i + 1] >> 30 : 0)) &
                          (dv >> 2 | db << 30) & (dv << 2 | (more ? d2[i + 1] >> 30 : 0));
      d[i] |= pv & ~in;
      pb = pv; ub = uv; db = dv;
    }
  }
  poolUsed = mark;
}

// ---------------------------------------------------------------- turning
typedef struct { int c, s, t; } Turn;  // Q16 cos, sin and tan(angle / 2), clockwise on screen
static const Turn TOP_TURN = {TOP_COS, TOP_SIN, TOP_TAN2}, STUB_TURN = {STUB_COS, STUB_SIN, STUB_TAN2},
                  STAMP_TURN = {STAMP_COS, STAMP_SIN, STAMP_TAN2};

// Turns local (x, y) of a w x h piece about its centre, which sits at (cx, cy).
DRAW static void turnPoint(int x, int y, int w, int h, Turn t, int cx, int cy, int *ox, int *oy) {
  const int px = 2 * x - w, py = 2 * y - h;  // doubled, to keep the half pixel
  *ox = cx + (t.c * px - t.s * py + 65536) / 131072;
  *oy = cy + (t.s * px + t.c * py + 65536) / 131072;
}
DRAW static int rnd16(int v) { return (v + 32768) >> 16; }

// The canvas a w x h piece needs once turned: a margin for what the tilt pushes out.
// tools/make_stamps.py mirrors this and turnCanvas() for the pre-turned stamps.
DRAW static void turnDims(int w, int h, Turn t, int *dw, int *dh) {
  const int as = iabs(t.s);
  *dw = (w + ((as * h) >> 16) + 16 + 7) & ~7;
  *dh = (h + ((as * *dw) >> 16) + 16 + 7) & ~7;
}

// Turns a w x h piece about its centre by three shears -- rows, columns, rows:
// x -= tan(a/2) y, then y += sin(a) x, then x -= tan(a/2) y again. compose() draws the rows of the
// piece a canvas holds; it is asked for each row once, from the top. use() gets the turned piece,
// as bands of a dw x dh canvas.
typedef void (*Bands)(Canvas *c);
typedef struct { unsigned mask; int down; } Run;  // down: how far, in words of a canvas
DRAW static void turned(Bands compose, int w, int h, Turn t, Bands use) {
  int dw, dh;
  turnDims(w, h, t, &dw, &dh);
  const int n = (dw + 31) / 32, cx = dw / 2, cy = dh / 2, ox = cx - w / 2, oy = cy - h / 2, mark = poolUsed;
  const int ka = rnd16(t.s * -cx), kb = rnd16(t.s * (n * 32 - 1 - cx));  // how far the columns move, from end to end
  const int kmin = imin(ka, kb), kmax = imax(ka, kb), span = kmax - kmin, end = imin(dh, oy + h + kmax);
  const int room = 7 * n;  // for outline()
  if (n > 32 || poolLeft() < 2 * 9 * n) return;
  // The columns that move alike: those of word bx are runs first[bx] to first[bx + 1].
  Run *const runs = (Run *)(pool + poolUsed);
  short first[33];
  int nRuns = 0;
  for (int bx = 0; bx < n; bx++) {
    first[bx] = (short)nRuns;
    for (int bit = 0, stop; bit < 32; bit = stop) {
      const int k = rnd16(t.s * (bx * 32 + bit - cx));
      stop = bit + 1;
      while (stop < 32 && rnd16(t.s * (bx * 32 + stop - cx)) == k) stop++;
      runs[nRuns].mask = stop - bit == 32 ? ~0u : ((1u << (stop - bit)) - 1) << (32 - stop);
      runs[nRuns++].down = k * n;
    }
  }
  first[n] = (short)nRuns;
  poolUsed += nRuns * 2;
  const int most = imin(((poolLeft() - room) / n - span) / 2, 64);
  int y = imax(0, oy + kmin) / BAND_STEP * BAND_STEP;
  // Rows of the piece, sheared once, and the turned rows they reach: a is done with its first `rows`.
  Canvas a, b;
  if (most < 1 || !canvasBand(&a, dw, dh, y, most + span) || !canvasBand(&b, dw, dh, y - kmin, most)) { poolUsed = mark; return; }
  for (int rows; y < end; y += rows) {
    rows = bandRows(y, most);
    b.y0 = y - kmin;
    const int from = imax(b.y0, oy), to = imin(b.y0 + rows, oy + h);
    if (from < to) {
      Canvas piece = {row(&b, from), w, h, n, from - oy, to - from};
      wclear(piece.b, n * (to - from));
      compose(&piece);
    }
    for (int r = from; r < to; r++) {
      const unsigned *s = row(&b, r);
      unsigned *d = a.b + (r - y) * n;
      shiftRow(row(&b, r), n, ox + rnd16(-t.t * (r - cy)));
      for (int bx = 0; bx < n; bx++, d++) {  // columns
        const unsigned word = s[bx];
        if (!word) continue;
        for (const Run *u = runs + first[bx], *const e = runs + first[bx + 1]; u < e; u++)
          if (word & u->mask) d[u->down] |= word & u->mask;
      }
    }
    Canvas band = {a.b, dw, dh, n, y, imin(rows, end - y)};
    for (int r = y; r < y + band.rows; r++) shiftRow(row(&band, r), n, rnd16(-t.t * (r - cy)));
    use(&band);
    for (int i = 0; i < n * span; i++) a.b[i] = a.b[i + n * rows];
    wclear(a.b + n * span, n * rows);
  }
  poolUsed = mark;
}

// Draws a composed piece turned about its centre (cx, cy). The screen under the ticket is
// blank, so only the ink is drawn.
static int turnedX, turnedY;
DRAW static void blitTurned(Canvas *c) { blit(c, turnedX - c->w / 2, turnedY - c->h / 2, DSN_BLACK); }
DRAW static void drawTurned(Bands compose, int w, int h, Turn t, int cx, int cy) {
  turnedX = cx; turnedY = cy;
  turned(compose, w, h, t, blitTurned);
}
// Draws a 2 px halo around a canvas's ink, white, with the canvas at (x, y).
DRAW static void blitHalo(const Canvas *k, int x, int y) {
  const int n = k->stride, h = k->h, mark = poolUsed, most = poolLeft() / n;
  Canvas o;
  for (int y0 = 0, rows; y0 < h && most > 0; y0 += rows) {
    rows = bandRows(y0, most);
    if (!canvasBand(&o, k->w, h, y0, imin(rows, h - y0))) break;
    for (int s = imax(y0 - 2, 0); s < imin(y0 + o.rows + 2, h); s++) {
      const unsigned *p = row(k, s);
      const int from = imax(s - 2, y0), to = imin(s + 3, y0 + o.rows);
      for (int i = 0; i < n; i++) {
        const unsigned v = p[i], a = i ? p[i - 1] : 0, b = i + 1 < n ? p[i + 1] : 0;
        const unsigned wide = v | v >> 1 | v >> 2 | v << 1 | v << 2 | a << 31 | a << 30 | b >> 31 | b >> 30;
        if (wide) for (int r = from; r < to; r++) row(&o, r)[i] |= wide;
      }
    }
    blit(&o, x, y, DSN_WHITE);
    poolUsed = mark;
  }
}

// ---------------------------------------------------------------- the ticket
// ---------------------------------------------------------------- the ticket
// "1st", "2nd", "3rd", "11th", "22nd"
DRAW static char *ordinal(unsigned n, char *p) {
  p = utoa(n, p);
  const unsigned lastTwo = n % 100;
  const char *suffix = "th";
  if (lastTwo < 11 || lastTwo > 13) {
    if (n % 10 == 1) suffix = "st";
    if (n % 10 == 2) suffix = "nd";
    if (n % 10 == 3) suffix = "rd";
  }
  return sput(p, suffix);
}
// "4h 32m", or "45m" under an hour.
DRAW static void fmtMinutes(unsigned minutes, char *p) {
  if (minutes >= 60) { p = utoa(minutes / 60, p); p = sput(p, "h "); }
  p = utoa(minutes % 60, p);
  sput(p, "m");
}

DRAW static int stubHeight(void) {
  return TEAR + 10 + (booksFinished ? SMALL.lineH + 8 : 0) + UI12B.lineH + SMALL.lineH + 14 + CORNER / 2;
}
#define STUB_PAD 18
// The stub: the read in numbers. The milestone across the top, then time and days.
DRAW static void stubTexts(int w) {
  drawing.stub.count[0] = 0;
  if (booksFinished) {  // "Your 14th book · 6th in 日本語"
    char text[96], *p = sput(text, "Your ");
    p = ordinal(booksFinished, p);
    p = sput(p, " book");
    const char *ln = langName(langCode);
    if (langFinished && ln) { p = sput(p, " · "); p = ordinal(langFinished, p); p = sput(p, " in "); sput(p, ln); }
    truncated(&SMALL, text, w - 2 * STUB_PAD, drawing.stub.count, sizeof drawing.stub.count);
  }
  fmtMinutes(bookSecs / 60, drawing.stub.time);
  utoa(bookDays ? bookDays : 1, drawing.stub.days);  // a book finished the day it was started still took a day
  textWidth(&UI12B, drawing.stub.time);  // reads the glyphs
  textWidth(&UI12B, drawing.stub.days);
  textWidth(&SMALL, "readys");
}
DRAW static void composeStub(Canvas *c) {
  const int w = c->w, valueY = TEAR + 10 + (booksFinished ? SMALL.lineH + 8 : 0), colW = (w - 2 * STUB_PAD) / 2;
  outline(c, SHAPE_STUB);
  if (hasLine(c, TEAR + 10)) drawText(c, STUB_PAD, TEAR + 10, &SMALL, drawing.stub.count, 0);
  for (int i = 0; i < 2; i++) {
    const int x = STUB_PAD + colW * i;
    drawCentered(c, x, valueY, colW, &UI12B, i ? drawing.stub.days : drawing.stub.time);
    drawCentered(c, x, valueY + UI12B.lineH, colW, &SMALL, i ? "days" : "read");
  }
}

// The stamps, pre-turned by tools/make_stamps.py: stamps.bin holds for each the turned ink and its
// 2 px halo, as dsn_bitmap takes them.
#define STAMP_BOX 224
#define STAMP_BYTES (STAMP_BOX / 8 * STAMP_BOX)
DRAW static void blitStamp(int part, int cx, int cy, int color) {  // part 0: the ink, 1: the halo
  char p[160];
  const int pl = inDir(p, "stamps.bin"), most = imin(poolLeft() * 4 / (STAMP_BOX / 8), STAMP_BOX);
  const unsigned at = (unsigned)((stampFor(langTag) * 2 + part) * STAMP_BYTES);
  unsigned *const b = pool + poolUsed;
  for (int y = 0, rows; y < STAMP_BOX && most > 0; y += rows) {
    rows = imin(bandRows(y, most), STAMP_BOX - y);
    const int n = STAMP_BOX / 8 * rows;
    if (dsn_fs_read_at(p, pl, at + (unsigned)(STAMP_BOX / 8 * y), b, n) == n)
      bits(cx - STAMP_BOX / 2, cy - STAMP_BOX / 2 + y, STAMP_BOX, rows, b, color);
  }
}

// The stamp's dates under 読了, inside the inner ring: the start day in the small face, joined by
// a short tick to the finish day in bold. A book read within one day shows the finish only. They
// are turned on their own and placed where they sit on the turned stamp.
static char stampStarted[16], stampFinished[16];
static Canvas turnedDates;
DRAW static void stampTexts(void) {
  stampStarted[0] = stampFinished[0] = 0;
  const unsigned fin = bookFinish ? bookFinish : today;
  if (fin) fmtStampDate(fin, stampFinished);
  if (bookFirst && bookFirst < fin) fmtStampDate(bookFirst, stampStarted);
  textWidth(&SMALL, stampStarted);
  textWidth(&UI10B, stampFinished);
}
DRAW static void composeDates(Canvas *c) {
  int y = 0;
  if (stampStarted[0]) {
    drawCentered(c, 0, 0, STAMP_SIZE, &SMALL, stampStarted);
    for (y = SMALL.lineH + 1; y <= SMALL.lineH + 6; y++) cvSet(c, STAMP_SIZE / 2, y);
  }
  drawCentered(c, 0, y, STAMP_SIZE, &UI10B, stampFinished);
}
DRAW static void keepDates(Canvas *c) {
  const unsigned *s = c->b;
  unsigned *d = row(&turnedDates, c->y0);
  for (int n = c->stride * c->rows; n > 0; n--) *d++ = *s++;
}
DRAW static void drawStamp(int cx, int cy) {
  const int mark = poolUsed;
  const int top = STAMP_SIZE * (stampStarted[0] ? 56 : 60) / 100;
  const int h = (stampStarted[0] ? SMALL.lineH + 7 : 0) + UI10B.lineH;
  int dw, dh, dx = cx, dy = cy;
  turnDims(STAMP_SIZE, h, STAMP_TURN, &dw, &dh);
  const int haveDates = stampFinished[0] && canvasBand(&turnedDates, dw, dh, 0, dh);
  if (haveDates) turned(composeDates, STAMP_SIZE, h, STAMP_TURN, keepDates);
  turnPoint(STAMP_SIZE / 2, top + h / 2, STAMP_SIZE, STAMP_SIZE, STAMP_TURN, cx, cy, &dx, &dy);
  // Halos first, so neither the stamp's nor the dates' blanks the other's ink.
  blitStamp(1, cx, cy, DSN_WHITE);
  if (haveDates) blitHalo(&turnedDates, dx - dw / 2, dy - dh / 2);
  blitStamp(0, cx, cy, DSN_BLACK);
  if (haveDates) blit(&turnedDates, dx - dw / 2, dy - dh / 2, DSN_BLACK);
  poolUsed = mark;
}

// The top half: the cover and the title.
#define COVER_Y 12
#define top drawing.top
DRAW static void composeTop(Canvas *c) {
  const int coverX = (top.w - top.coverW) / 2, coverW = top.coverW, coverH = top.coverH, n = (top.w + 31) / 32;
  outline(c, SHAPE_TOP);
  const int bs = cover ? (le16(cover) + 7) / 8 : 0;
  for (int y = imax(0, c->y0 - COVER_Y); y < imin(coverH, c->y0 + c->rows - COVER_Y); y++) {
    if (cover && n <= 32) {  // the cover's bytes, as words, shifted into place
      unsigned tmp[32], *d = row(c, COVER_Y + y);
      const unsigned char *src = cover + 4 + y * bs;
      wclear(tmp, n);
      for (int i = 0; i < bs && (i >> 2) < n; i++) if (src[i]) tmp[i >> 2] |= (unsigned)src[i] << (24 - 8 * (i & 3));
      if (coverW < n * 32) {
        const int wi = coverW >> 5;
        if (coverW & 31) tmp[wi] &= ~0u << (32 - (coverW & 31)); else if (wi < n) tmp[wi] = 0;
        for (int i = wi + 1; i < n; i++) tmp[i] = 0;
      }
      shiftRow(tmp, n, coverX);
      for (int i = 0; i < n; i++) d[i] |= tmp[i];
    }
    cvSet(c, coverX, COVER_Y + y); cvSet(c, coverX + coverW - 1, COVER_Y + y);
    if (!y || y == coverH - 1) for (int x = 0; x < coverW; x++) cvSet(c, coverX + x, COVER_Y + y);
  }
  const int ty = COVER_Y + coverH + 8;
  drawCentered(c, 0, ty, top.w, &UI12B, top.l1);
  if (top.lines > 1) drawCentered(c, 0, ty + UI12B.lineH, top.w, &UI12B, top.l2);
}

static int buttonsY, buttonsX, buttonsW;
DRAW static void buttonTexts(void);
DRAW static void drawTicket(int bottom) {
  const int lineH = UI12B.lineH;
  const int stubH = stubHeight(), stubW = imin(380, W - 40);
  // The title comes first, then the cover: it needs most of the memory until the top half is drawn.
  openFonts(HEAD_AT, LETTERS_TORN);
  // Wrapped to the narrowest the top half gets, so the lines fit whatever the cover's width.
  const int tl = wrap2(&UI12B, title, MIN_TOP_W - 24, top.l1, top.l2, sizeof top.l1), titleH = lineH * tl;
  closeFonts();
  const int topChrome = COVER_Y + 8 + titleH + 10 + TEAR;
  const int maxCoverH = bottom - 8 - topChrome - TEAR_GAP - stubH - 28;

  int coverW = 0, coverH = 0;
  int want = imin(maxCoverH, COVER_H);
  cover = (unsigned char *)pool;
  for (int tries = 0; tries < 3 && want >= 40; tries++) {
    const int n = bookCover(bookPath, &bookThumb, want, cover, COVER_BYTES);
    if (n == DSN_ERR_TOO_BIG) { want = want * 3 / 4; continue; }
    if (n <= 4) break;
    coverW = le16(cover);
    coverH = le16(cover + 2);
    poolUsed = (n + 3) / 4;
    if (coverW > W - 90 && tries < 2) { want = want * (W - 90) / coverW; continue; }
    break;
  }
  if (!coverW) { cover = 0; coverH = imin(maxCoverH, 200); coverW = coverH * 2 / 3; }
  if (coverW > W - 90) coverW = W - 90;

  const int topW = imax(coverW + 24, MIN_TOP_W);
  const int topH = COVER_Y + coverH + 8 + titleH + 10 + TEAR;
  const int groupH = topH + TEAR_GAP + stubH;
  const int topY = imax(8, (bottom - groupH) / 2);
  const int topX = (W - topW) / 2 - 12;
  const int stubX = (W - stubW) / 2 + 14, stubY = topY + topH + TEAR_GAP;
  const int coverX = (topW - coverW) / 2;
  const int topCx = topX + topW / 2, topCy = topY + topH / 2;

  top.w = topW; top.h = topH; top.coverW = coverW; top.coverH = coverH; top.lines = tl;
  drawTurned(composeTop, topW, topH, TOP_TURN, topCx, topCy);
  openFonts(HEAD_AT, LETTERS_TORN);
  stubTexts(stubW);
  stampTexts();
  buttonTexts();
  closeFonts();
  drawTurned(composeStub, stubW, stubH, STUB_TURN, stubX + stubW / 2, stubY + stubH / 2);

  // Pressed on the cover's lower right corner, wherever the tilt carried it, hanging off the
  // cover's right edge but never off the screen.
  int sx, sy;
  turnPoint(coverX + coverW - 40, COVER_Y + coverH - STAMP_SIZE / 2 + 30, topW, topH, TOP_TURN, topCx, topCy, &sx, &sy);
  drawStamp(imin(sx + 92, W - STAMP_SIZE / 2 - 4), sy);
}
#undef top

// ---------------------------------------------------------------- buttons (both tickets)
enum { HOME, CONTINUE, SETTINGS, BUTTONS };  // left to right
static int shown[BUTTONS];  // Continue: a next book; Home: a ticket; Settings: opened by hand
static int btnX[BUTTONS], btnW[BUTTONS];
static int selected;
DRAW static void step(int d) {
  do selected = (selected + BUTTONS + d) % BUTTONS; while (!shown[selected]);
}

DRAW static void iconAt(int x, int y, const unsigned char *bmp, int len, int color) {
  dsn_bitmap(x, y, 32, 32, bmp, len, 32, 32, DSN_BITMAP_MASK, DSN_BITMAP_CENTER, color, 0);
}
// The button's box, filled when selected; returns the colour for what goes on it.
DRAW static int buttonBox(int i, int x, int w) {
  btnX[i] = x;
  btnW[i] = w;
  if (selected != i) { dsn_stroke(x, buttonsY, w, BUTTON_H, DSN_BLACK, 2, 10, DSN_CORNERS_ALL); return DSN_BLACK; }
  dsn_fill_round(x, buttonsY, w, BUTTON_H, DSN_BLACK, 10, DSN_CORNERS_ALL);
  return DSN_WHITE;
}
// An icon button; a wide one has its label beside the icon, centred together.
DRAW static void iconButton(int i, int x, int w, const char *text, const unsigned char *icon, int len) {
  const int ink = buttonBox(i, x, w);
  int iconX = x + (w - 32) / 2;
  if (w > BUTTON_H) {
    iconX = x + (w - 32 - 12 - textWidth(&ROW, text)) / 2;
    drawLine(iconX + 44, buttonsY + (BUTTON_H - ROW.lineH) / 2, &ROW, text, ink);
  }
  iconAt(iconX, buttonsY + (BUTTON_H - 32) / 2, icon, len, ink);
}
static const char CONTINUE_WITH[] = "Continue with:", GO_HOME[] = "Go to Home", SETTINGS_TEXT[] = "Settings";
DRAW static int continueX(void) { return buttonsX + BUTTON_H + 12; }
DRAW static int continueW(void) { return buttonsW - BUTTON_H - 12 - (shown[SETTINGS] ? BUTTON_H + 12 : 0); }
// The next book's name as it fits right of textX.
DRAW static void nextTitle(int textX, char *out) {
  char name[PATH_MAX_LEN];
  stripExt(nextName, name, sizeof name);
  truncated(&UI12B, name, continueX() + continueW() - 16 - 32 - 10 - textX, out, PATH_MAX_LEN);
}
// Measures what the buttons say, to have the glyphs.
DRAW static void buttonTexts(void) {
  if (shown[CONTINUE]) {
    char fitted[PATH_MAX_LEN];
    textWidth(&SMALL, CONTINUE_WITH);
    nextTitle(continueX() + 16, fitted);
  } else {
    textWidth(&ROW, GO_HOME);
  }
}
static int nextThumbSize;  // -1: not fetched yet. It stays at the start of the pool
DRAW static void drawButtons(void) {
  int x = buttonsX, w = buttonsW;
  const int y = buttonsY, h = BUTTON_H;
  dsn_fill(x, y, w, h, DSN_WHITE);
  if (shown[SETTINGS]) {  // a square at the right end, or the whole row without a ticket
    const int sw = shown[HOME] ? h : w;
    iconButton(SETTINGS, x + w - sw, sw, SETTINGS_TEXT, SettingsIcon, (int)sizeof SettingsIcon);
    w -= sw + 12;
  }
  if (!shown[HOME]) return;
  const int homeW = shown[CONTINUE] ? h : w;
  iconButton(HOME, x, homeW, GO_HOME, HomeIcon, (int)sizeof HomeIcon);
  if (!shown[CONTINUE]) return;

  const int cx = continueX(), cw = continueW(), ink = buttonBox(CONTINUE, cx, cw);
  int textX = cx + 16;
  const unsigned char *const thumb = (const unsigned char *)pool;
  if (nextThumbSize < 0) {  // a selection change redraws only the buttons
    char next[PATH_MAX_LEN];
    nextPath(next);
    nextThumbSize = bookCover(next, &nextThumbFile, h - 14, (unsigned char *)pool, 1600);
    if (nextThumbSize < 0) nextThumbSize = 0;
  }
  if (nextThumbSize > 4) {
    const int tw = le16(thumb), th = le16(thumb + 2);
    dsn_fill(cx + 10, y + 7, tw, th, DSN_WHITE);  // on the black button the cover's ink would vanish
    dsn_bitmap(cx + 10, y + 7, tw, th, thumb + 4, nextThumbSize - 4, tw, th, DSN_BITMAP_BW, DSN_BITMAP_CENTER, DSN_BLACK, 0);
    textX = cx + 10 + tw + 14;
  }
  const int top = y + (h - SMALL.lineH - UI12B.lineH) / 2;
  char fitted[PATH_MAX_LEN];
  drawLine(textX, top, &SMALL, CONTINUE_WITH, ink);
  nextTitle(textX, fitted);
  drawLine(textX, top + SMALL.lineH, &UI12B, fitted, ink);
  iconAt(cx + cw - 10 - 32, y + (h - 32) / 2, ChevronIcon, (int)sizeof ChevronIcon, ink);
}


// ---------------------------------------------------------------- the flight ticket
// The same read as a boarding pass: STARTED and FINISHED dates with a plane between them, the
// book, five figures, then a perforated stub with a barcode patterned from the title and the
// book's number overall and in its language. Drawn upright, straight onto the screen.
static int themeFlight = 1;  // 0 = the torn ticket; chosen in Settings, kept in "theme"
static const char *const MONTHS[12] = {"JAN", "FEB", "MAR", "APR", "MAY", "JUN", "JUL", "AUG", "SEP", "OCT", "NOV", "DEC"};

// The plane (nose to the right, in px from its centre) turned by (c, s) in Q16 and scaled by k/16.
DRAW static void plane(int cx, int cy, int c, int s, int k, int color) {
  static const signed char QUADS[5][4][2] = {
      {{-20, -2}, {16, -2}, {16, 2}, {-20, 2}},     {{16, -2}, {20, 0}, {16, 2}, {16, 2}},
      {{3, -2}, {-6, -16}, {-10, -16}, {-4, -2}},   {{3, 2}, {-6, 16}, {-10, 16}, {-4, 2}},
      {{-14, -2}, {-18, -8}, {-21, -8}, {-19, -2}},
  };
  static const signed char TAIL2[4][2] = {{-14, 2}, {-18, 8}, {-21, 8}, {-19, 2}};
  for (int q = 0; q < 6; q++) {
    const signed char (*p)[2] = q < 5 ? QUADS[q] : TAIL2;
    int x[4], y[4];
    for (int i = 0; i < 4; i++) {
      const int px = p[i][0] * k * 4 + k * 184 / 10, py = p[i][1] * k * 4;  // x shifted to the wings' weight
      x[i] = cx + ((px * c - py * s) >> 22);
      y[i] = cy + ((px * s + py * c) >> 22);
    }
    dsn_triangle(x[0], y[0], x[1], y[1], x[2], y[2], color);
    dsn_triangle(x[0], y[0], x[2], y[2], x[3], y[3], color);
  }
}
DRAW static void dateText(unsigned day, char *date, char *year) {
  int y, m, d;
  civilFromDays(day, &y, &m, &d);
  char *p = sput(date, MONTHS[(m - 1) % 12]);
  *p++ = ' ';
  utoa((unsigned)d, p);
  utoa((unsigned)y, year);
}
static int passX, passY;
DRAW static void put(int x, int y, const Style *st, const char *s, int align, int w, int track) {
  tracking = track;
  drawLine(passX + (align == DSN_ALIGN_RIGHT ? x + w - textWidth(st, s) : x), passY + y, st, s, DSN_BLACK);
  tracking = 0;
}
DRAW static void box(int x, int y, int w, int h) { dsn_fill(passX + x, passY + y, w, h, DSN_BLACK); }
DRAW static void drawFlight(int bottom) {
  const int cw = imin(W - 40, 440), ch = 594, pad = 26, inner = cw - 2 * pad;
  const int cx = (W - cw) / 2, cy = imax(8, (bottom - ch) / 2);
  passX = cx; passY = cy;
  dsn_stroke(cx, cy, cw, ch, DSN_BLACK, 2, 18, DSN_CORNERS_ALL);
  openFonts(0, LETTERS_FLIGHT);
  keepLetters = 0;

  // The two dates and the plane's dotted arc between them.
  const unsigned first = bookFirst ? bookFirst : (bookFinish ? bookFinish : today);
  const unsigned finish = bookFinish ? bookFinish : today;
  char d1[12], y1[8], d2[12], y2[8];
  dateText(first, d1, y1);
  dateText(finish, d2, y2);
  const int labelY = 78, dateY = labelY + SMALL.lineH + 2, yearY = dateY + DATE.lineH + 2;
  const int a0 = pad + textWidth(&DATE, d1) + 14, a1 = pad + inner - textWidth(&DATE, d2) - 14, mid = (a0 + a1) / 2;
  const int baseY = dateY + DATE.lineH / 2, rise = 22, half = (a1 - a0) / 2;
  const int arc = a1 - a0 > 60;
  const int bookY = 210, coverW = 64, coverH = 96, perfY = 485, barY = 508;
  put(pad + 36, 22 + (26 - UI12B.lineH) / 2 + 1, &UI12B, "READING PASS", DSN_ALIGN_LEFT, 0, 2);
  put(pad, labelY, &SMALL, "STARTED", DSN_ALIGN_LEFT, inner, 2);
  put(pad, labelY, &SMALL, "FINISHED", DSN_ALIGN_RIGHT, inner, 2);
  put(pad, dateY, &DATE, d1, DSN_ALIGN_LEFT, inner, 0);
  put(pad, dateY, &DATE, d2, DSN_ALIGN_RIGHT, inner, 0);
  put(pad, yearY, &SMALL, y1, DSN_ALIGN_LEFT, inner, 0);
  put(pad, yearY, &SMALL, y2, DSN_ALIGN_RIGHT, inner, 0);
  if (arc)
    for (int x = a0; x <= a1; x += 7) {  // a parabola, dotted, with a gap for the plane
      const int t = x - mid;
      if (iabs(t) > 24) box(x, baseY - rise + rise * t / half * t / half, 2, 2);
    }
  box(pad, 188, inner, 1);

  // The book.
  const int tx = pad + coverW + 18, tw = pad + inner - tx;
  const int blockH = SMALL.lineH + 6 + UI12B.lineH + 4 + SMALL.lineH, ty = bookY + (coverH - blockH) / 2;
  char shown[TITLE_LINE];
  put(tx, ty, &SMALL, "BOOK", DSN_ALIGN_LEFT, tw, 2);
  truncated(&UI12B, title, tw, shown, sizeof shown);
  put(tx, ty + SMALL.lineH + 6, &UI12B, shown, DSN_ALIGN_LEFT, tw, 0);
  if (author[0]) {
    truncated(&SMALL, author, tw, shown, sizeof shown);
    put(tx, ty + SMALL.lineH + 6 + UI12B.lineH + 4, &SMALL, shown, DSN_ALIGN_LEFT, tw, 0);
  }

  // Five figures, three to a row.
  char v[5][16];
  const unsigned sessions = bookSessions ? bookSessions : 1;
  fmtMinutes(bookSecs / 60, v[0]);
  utoa(finish >= first ? finish - first + 1 : 1, v[1]);
  utoa(bookDays ? bookDays : 1, v[2]);
  utoa(sessions, v[3]);
  fmtMinutes(bookSecs / 60 / sessions, v[4]);
  static const char *const NAMES[5] = {"READING TIME", "DAYS TO FINISH", "DAYS READ", "SESSIONS", "AVG. SESSION"};
  const int rowH = SMALL.lineH + 6 + UI12B.lineH + 22;
  for (int i = 0; i < 5; i++) {
    static const int COL[4] = {0, 35, 72, 100};  // % of the width: the long labels get the room
    const int c = i % 3, x = pad + inner * COL[c] / 100, y = 336 + rowH * (i / 3);
    const int colW = inner * (COL[c + 1] - COL[c]) / 100;
    int track = 2;  // spaced out like the other labels, as far as the column allows
    while (track > 0 && (tracking = track, textWidth(&SMALL, NAMES[i])) > colW - 8) track--;
    put(x, y, &SMALL, NAMES[i], DSN_ALIGN_LEFT, colW, track);
    put(x, y + SMALL.lineH + 6, &UI12B, v[i], DSN_ALIGN_LEFT, colW, 0);
  }

  // The perforation's 6 px dots, the barcode from the title, and the book's number overall and in its language.
  for (int i = 0; i < 24; i++) {
    const int x = pad + 3 + (inner - 6) * i / 23;
    box(x - 2, perfY - 3, 4, 6);
    box(x - 3, perfY - 2, 6, 4);
  }
  unsigned st = murmur2(title, (unsigned)slen(title)) | 1;
  int on = 1;
  for (int x = pad; x < pad + inner; on = !on) {
    st ^= st << 13; st ^= st >> 17; st ^= st << 5;
    const int w = imin(imax(1, (int)(st & 3)), pad + inner - x);
    if (on) box(x, barY, w, 40);
    x += w;
  }
  char text[64], *p = sput(text, "BOOK NO. ");
  utoa(booksFinished ? booksFinished : 1, p);
  put(pad, barY + 46, &SMALL, text, DSN_ALIGN_LEFT, inner, 2);
  const char *ln = langName(langCode);
  if (langFinished && ln) {
    p = ordinal(langFinished, text);
    for (char *q = text; q < p; q++) if (*q >= 'a' && *q <= 'z') *q -= 32;
    p = sput(p, " IN ");
    sput(p, ln);
    put(pad, barY + 46, &SMALL, text, DSN_ALIGN_RIGHT, inner, 2);
  }
  keepLetters = 1;
  buttonTexts();
  closeFonts();

  // The cover, the logo, the planes and the notches.
  cover = (unsigned char *)pool;
  const int n = bookCover(bookPath, &bookThumb, coverH, cover, COVER_BYTES);
  if (n > 4) {
    dsn_bitmap(cx + pad, cy + bookY, coverW, coverH, cover + 4, n - 4, le16(cover), le16(cover + 2), DSN_BITMAP_BW,
               DSN_BITMAP_STRETCH, DSN_BLACK, 0);
  } else {
    dsn_fill(cx + pad, cy + bookY, coverW, coverH, DSN_BLACK);
  }
  dsn_stroke(cx + pad, cy + bookY, coverW, coverH, DSN_BLACK, 1, 0, 0);
  dsn_fill_round(cx + pad, cy + 22, 26, 26, DSN_BLACK, 13, DSN_CORNERS_ALL);
  plane(cx + pad + 13, cy + 35, 53687, -37594, 6, DSN_WHITE);  // -35°, a bit over a third of full size
  if (arc) plane(cx + mid, cy + baseY - rise, 65536, 0, 16, DSN_BLACK);
  for (int side = 0; side < 2; side++) {
    const int ncx = side ? cx + cw - 1 : cx + 1;
    dsn_fill_round(ncx - 15, cy + perfY - 15, 30, 30, DSN_WHITE, 15, DSN_CORNERS_ALL);
    dsn_stroke(ncx - 15, cy + perfY - 15, 30, 30, DSN_BLACK, 2, 15, DSN_CORNERS_ALL);
    dsn_fill(side ? cx + cw : cx - 17, cy + perfY - 17, 17, 34, DSN_WHITE);  // the half outside the pass
  }
}


DRAW static void drawAll(void) {
  dsn_clear();
  forgetGlyphs();
  nextThumbSize = -1;
  buttonsX = 16;
  buttonsY = H - BUTTON_H - 10;
  buttonsW = W - 32;
  if (!shown[HOME]) {
    static const char m[] = "Finish a book to get its ticket.";
    openFonts(HEAD_AT, LETTERS_TORN);
    textWidth(&ROW, SETTINGS_TEXT);
    closeFonts();
    dsn_text_box(20, H / 2 - 20, W - 40, 40, m, sizeof m - 1, DSN_FONT_BODY, DSN_ALIGN_CENTER, 2, 0);
  } else if (themeFlight) {
    drawFlight(buttonsY - 12);
  } else {
    drawTicket(buttonsY - 12);
  }
  drawButtons();
  static const char hints[] = "Back\nSelect\nUp\nDown";
  dsn_button_hints(hints, sizeof hints - 1);
  dsn_refresh();
}

// ---------------------------------------------------------------- input
// Opened by reader.end the app lies on top of the book, so closing it shows the last page again.
// Dessen has no call for Home. Opening an app does close the book, so for Home the app opens
// itself with a "gohome" file in its folder, and that second run ends at once.
static int launched;  // by reader.end, not by hand
DRAW static void goHome(void) {
  char p[160];
  if (launched && dsn_fs_write(p, inDir(p, "gohome"), "1", 1) == 0) {
    dsn_open_app(p, inDir(p, "app.bin"));
    dsn_fs_delete(p, inDir(p, "gohome"));  // it could not open
  }
  dsn_exit(0);
}
LOAD static int takeGoHome(void) {
  char p[160], one[2];
  const int n = inDir(p, "gohome");
  if (dsn_fs_read(p, n, one, sizeof one) <= 0) return 0;
  dsn_fs_delete(p, n);
  return 1;
}

// ---------------------------------------------------------------- the settings
#define SETTINGS_ROW_Y 84
#define SETTINGS_ROW_H 56
LOAD static void readTheme(void) {
  char p[160], t[8];
  if (dsn_fs_read(p, inDir(p, "theme"), t, sizeof t) > 0 && t[0] == 't') themeFlight = 0;
}
DRAW static void writeTheme(void) {
  char p[160];
  const char *v = themeFlight ? "flight" : "torn";
  dsn_fs_write(p, inDir(p, "theme"), v, slen(v));
}
DRAW static void drawSettings(void) {
  const int x = 28, right = W - 28, ty = SETTINGS_ROW_Y + (SETTINGS_ROW_H - ROW.lineH) / 2;
  const char *value = themeFlight ? "Flight ticket" : "Torn ticket";
  dsn_clear();
  openFonts(HEAD_AT, LETTERS_TORN);
  drawLine(x, 28, &UI12B, "Settings", DSN_BLACK);
  dsn_fill(x, 68, right - x, 2, DSN_BLACK);
  dsn_fill_round(x - 8, SETTINGS_ROW_Y, right - x + 16, SETTINGS_ROW_H, DSN_LIGHT_GRAY, 6, DSN_CORNERS_ALL);
  drawLine(x, ty, &ROW, "Ticket style", DSN_BLACK);
  drawLine(right - textWidth(&ROW, value), ty, &ROW, value, DSN_BLACK);
  static const char hints[] = "Back\nChange\n\n";
  dsn_button_hints(hints, sizeof hints - 1);
  dsn_refresh();
}
DRAW static void runSettings(void) {
  drawSettings();
  for (;;) {
    const unsigned e = dsn_wait_event();
    const int t = DSN_EV_TYPE(e), y = (int)DSN_EV_Y(e);
    if (t == DSN_EV_BACK || t == DSN_EV_SWIPE_RIGHT) return;
    if (t != DSN_EV_CONFIRM && !(t == DSN_EV_TAP && y >= SETTINGS_ROW_Y && y < SETTINGS_ROW_Y + SETTINGS_ROW_H)) continue;
    themeFlight = !themeFlight;
    writeTheme();
    drawSettings();
  }
}

DRAW static void activate(int i) {
  if (i == SETTINGS) { runSettings(); drawAll(); return; }
  if (i == HOME) goHome();
  char next[PATH_MAX_LEN];
  dsn_open_book(next, nextPath(next));
  dsn_exit(0);
}
DRAW static void backToBook(void) {
  if (launched || !bookPath[0]) dsn_exit(0);
  dsn_open_book(bookPath, slen(bookPath));
  dsn_exit(0);
}

// The newest reader.end (or older firmware's reader.exit) this app was launched for; 0 when there is none or it was not the end.
LOAD static int takeExitEvent(int *sawExit) {
  char p[160];
  const int pl = inDir(p, "app-events.jsonl");
  int n = dsn_fs_read(p, pl, buf, BUF_BYTES - 1);
  if (n == DSN_ERR_TOO_BIG) { dsn_fs_delete(p, pl); return 0; }
  if (n <= 0) return 0;
  buf[n] = 0;
  int end = 0;
  for (char *ev = buf; *ev;) {
    char *e = ev;
    while (*e && *e != '\n') e++;
    char save = *e; *e = 0;
    char v[PATH_MAX_LEN];
    if (jstr(ev, "e", v, sizeof v) && (seq(v, "reader.end") || seq(v, "reader.exit"))) {
      const int atEnd = seq(v, "reader.end");  // reader.end fires on reaching the last page
      if (jstr(ev, "book", v, sizeof v)) {
        scpy(bookPath, v, PATH_MAX_LEN);
        *sawExit = 1;
        end = atEnd || (jstr(ev, "end_percent", v, sizeof v) && seq(v, "100"));
      }
    }
    *e = save;
    ev = *e ? e + 1 : e;
  }
  dsn_fs_delete(p, pl);
  return end;
}

// Gathers what the ticket shows; 0 when there is nothing to show.
LOAD static int gather(void) {
  int sawExit = 0;
  const int goingHome = takeGoHome();
  const int finishedNow = takeExitEvent(&sawExit);
  if (goingHome && !sawExit) return 0;
  launched = finishedNow;
  if (sawExit && !finishedNow) return 0;  // left a book before its end: nothing to show

  unsigned now = dsn_time();
  dsn_clock_t c;
  if (now > 1600000000u && dsn_clock(&c, sizeof c) == 0) {
    unsigned local = daysFromCivil(c.year, c.month, c.day) * 86400u + c.hour * 3600u + c.minute * 60u + c.second;
    tzOffset = (int)(local - now);
    tzOffset = (tzOffset + (tzOffset >= 0 ? 450 : -450)) / 900 * 900;
    today = local / 86400u;
  }

  if (!finishedNow) {  // opened by hand: the last finished book
    loadStats(1);
    scpy(bookPath, lastFinished, PATH_MAX_LEN);
    booksFinished = 0; nDbLangs = 0;
  }
  readTheme();
  if (bookPath[0]) {
    findNext();
    findCacheDirs();
    lookupBook();
    loadStats(0);
    findThumb(loading.bookDir, COVER_H, &bookThumb);
    findThumb(loading.nextDir, BUTTON_H - 14, &nextThumbFile);
  }
  return 1;
}

DRAW static void show(void) {
  shown[CONTINUE] = nextName[0] != 0;
  shown[HOME] = bookPath[0] != 0;
  shown[SETTINGS] = !launched;
  selected = shown[HOME] ? HOME : SETTINGS;
  drawAll();

  for (;;) {
    const unsigned e = dsn_wait_event();
    const int t = DSN_EV_TYPE(e), old = selected;
    switch (t) {
      case DSN_EV_CONFIRM: activate(selected); break;
      case DSN_EV_BACK: case DSN_EV_SWIPE_RIGHT: backToBook(); break;
      case DSN_EV_PREV: step(-1); break;
      case DSN_EV_NEXT: step(1); break;
      case DSN_EV_TAP: {
        const int x = DSN_EV_X(e), y = DSN_EV_Y(e);
        if (y < buttonsY || y >= buttonsY + BUTTON_H) break;
        for (int i = 0; i < BUTTONS; i++)
          if (shown[i] && x >= btnX[i] && x < btnX[i] + btnW[i]) { activate(i); break; }
        break;
      }
      default: break;
    }
    if (selected != old) { drawButtons(); dsn_refresh(); }
  }
}

int main(void) {
  W = dsn_screen_width();
  H = dsn_screen_height();
  dirLen = dsn_fs_app_dir(dir, sizeof dir);
  if (dirLen < 0) dirLen = 0;
  dsn_device_info di;
  if ((int)dsn_device(&di, sizeof di) > 0) {
    hasTouch = di.has_touch;
    hasCovers = di.has_psram;
    H -= di.hint_height;  // the firmware's button hints go below
  }
  if (!gather()) return 0;
  // The listings are done with: the DRAW code again, from app.bin, where it lies as in memory.
  char p[160];
  if (dsn_fs_read_at(p, inDir(p, "app.bin"), (unsigned)__draw_start, __draw_start, BUF_BYTES) != BUF_BYTES) return 1;
  for (unsigned *q = __late_start; q < heap; q++) *q = 0;
  show();
  return 0;
}
