# Builds every plugin under plugins/ into dist/<name>/, ready to copy to /plugins/ on the SD card.
RISCV ?= $(HOME)/.platformio/tools/toolchain-riscv32-esp/bin/riscv32-esp-elf-
SDK = dessen/sdk
APPFLAGS = -march=rv32im -mabi=ilp32 -Os -ffreestanding -nostdlib -mno-relax \
           -fno-tree-loop-distribute-patterns -Wall -I$(SDK) -T $(SDK)/app.ld -Wl,--no-warn-rwx-segments
comma = ,
PLUGINS = $(notdir $(wildcard plugins/*))
# App memory per plugin, when it needs more than the SDK's 64 KB (PSRAM boards allow up to 4 MB).
# Ticket: not above 1 MB, the most `dsn test` gives an app.
APP_MEM_ticket = 1048576
APP_MEM_home = 262144
APP_MEM_flashcards = 2621440
CARGO ?= cargo
RUST_TARGET = riscv32im-unknown-none-elf

all: $(PLUGINS:%=dist/%/app.bin)

dist/%/app.bin: plugins/%/*.c plugins/%/*.h plugins/%/*.json plugins/%/README.md $(SDK)/crt0.S $(SDK)/rt.c $(SDK)/app.ld
	@mkdir -p build dist/$*
	$(RISCV)gcc $(APPFLAGS) $(if $(APP_MEM_$*),-Wl$(comma)--defsym=APP_MEM=$(APP_MEM_$*)) $(SDK)/crt0.S $(SDK)/rt.c plugins/$*/$*.c -o build/$*.elf
	$(RISCV)objcopy -O binary build/$*.elf $@
	cp plugins/$*/*.json plugins/$*/README.md dist/$*/
	for d in fonts stamps hyph i18n; do if [ -d plugins/$*/$$d ]; then rm -rf dist/$*/$$d && cp -R plugins/$*/$$d dist/$*/; fi; done

# A Rust plugin (plugins/<name>/Cargo.toml): a staticlib exporting main(), linked like a C app.
dist/%/app.bin: plugins/%/Cargo.toml plugins/%/src/*.rs plugins/%/*.json plugins/%/README.md $(SDK)/dessen.rs $(SDK)/crt0.S $(SDK)/app.ld
	@mkdir -p build dist/$*
	cd plugins/$* && $(CARGO) build --release --target $(RUST_TARGET) --target-dir ../../build/rust
	$(RISCV)gcc -march=rv32im -mabi=ilp32 -nostdlib -mno-relax -I$(SDK) -T $(SDK)/app.ld -Wl,--no-warn-rwx-segments \
	  -Wl,--gc-sections $(if $(APP_MEM_$*),-Wl$(comma)--defsym=APP_MEM=$(APP_MEM_$*)) $(SDK)/crt0.S \
	  build/rust/$(RUST_TARGET)/release/lib$*.a -o build/$*.elf
	$(RISCV)objcopy -O binary build/$*.elf $@
	cp plugins/$*/*.json plugins/$*/README.md dist/$*/
	for d in fonts stamps hyph i18n; do if [ -d plugins/$*/$$d ]; then rm -rf dist/$*/$$d && cp -R plugins/$*/$$d dist/$*/; fi; done

# Ticket's screen tests: `dsn` is the Dessen CLI, https://github.com/Free-Ink/dessen-cli.
# After a wanted change of the screens: make test DSN_TEST=--update, and look at the pictures.
test: dist/ticket/app.bin
	rm -rf build/tests/ticket && mkdir -p build/tests/ticket && cp -R dist/ticket build/tests/ticket/app
	dsn test --app build/tests $(DSN_TEST) dist/ticket/app.bin plugins/ticket/tests/ticket.scenarios

clean:
	rm -rf build dist

.PHONY: all test clean
