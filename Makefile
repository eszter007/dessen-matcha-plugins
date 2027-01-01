# Builds every plugin under plugins/ into dist/<name>/, ready to copy to /plugins/ on the SD card.
RISCV ?= $(HOME)/.platformio/tools/toolchain-riscv32-esp/bin/riscv32-esp-elf-
SDK = dessen/sdk
APPFLAGS = -march=rv32im -mabi=ilp32 -Os -ffreestanding -nostdlib -mno-relax \
           -fno-tree-loop-distribute-patterns -Wall -I$(SDK) -Wl,--no-warn-rwx-segments
comma = ,
PLUGINS = $(notdir $(wildcard plugins/*))
# App memory per plugin, when it needs more than the SDK's 64 KB (PSRAM boards allow up to 4 MB;
# Flashcards has its own in .cargo/config.toml).
APP_MEM_home = 262144
# Ticket runs on the X3 and X4 too, where the memory must be free in one piece: its own linker script
# shares it between loading and drawing, and shared register saving makes the code smaller.
APP_LD_ticket = plugins/ticket/ticket.ld
APP_FLAGS_ticket = -msave-restore -Wl,--defsym=APP_STACK=4864 -Wl,--defsym=LATE=14848
# Insights too: its loading and drawing share WORK bytes, enough to save the largest stats.db.
APP_LD_insights = plugins/insights/insights.ld
APP_FLAGS_insights = -msave-restore -DWORK=26000 -Wl,--defsym=WORK=26000 -Wl,--defsym=APP_STACK=3584
CARGO ?= cargo

all: $(PLUGINS:%=dist/%/app.bin)

dist/%/app.bin: plugins/%/*.c plugins/%/*.h plugins/%/*.json plugins/%/README.md $(SDK)/crt0.S $(SDK)/rt.c $(SDK)/app.ld
	@mkdir -p build dist/$*
	$(RISCV)gcc $(APPFLAGS) -T $(or $(APP_LD_$*),$(SDK)/app.ld) $(if $(APP_MEM_$*),-Wl$(comma)--defsym=APP_MEM=$(APP_MEM_$*)) $(SDK)/crt0.S $(SDK)/rt.c plugins/$*/$*.c $(if $(APP_FLAGS_$*),$(APP_FLAGS_$*) -lgcc) -o build/$*.elf
	$(RISCV)objcopy -O binary build/$*.elf $@
	cp plugins/$*/*.json plugins/$*/README.md dist/$*/
	if [ $* = ticket ]; then python3 tools/pack_ticket.py plugins/ticket dist/ticket; cp plugins/ticket/fonts/LICENSE.txt dist/ticket/; fi

# A Rust plugin (plugins/<name>/Cargo.toml): a Dessen CLI app (`dsn build` in its folder makes the
# same app.bin), whose data files are packed into a few big ones for the card.
dist/%/app.bin: plugins/%/Cargo.toml plugins/%/.cargo/config.toml plugins/%/src/*.rs plugins/%/*.json plugins/%/README.md \
                tools/pack_data.py $(SDK)/dessen.rs $(SDK)/app.ld
	@mkdir -p build
	cd plugins/$* && $(CARGO) build --release --target-dir ../../build/rust
	rm -rf dist/$* && mkdir -p dist/$*
	python3 tools/pack_data.py plugins/$* dist/$*
	cp plugins/$*/app.json dist/$*/manifest.json
	cp plugins/$*/device.json plugins/$*/README.md dist/$*/
	$(RISCV)objcopy -O binary build/rust/riscv32im-unknown-none-elf/release/$* $@

# Reading Goal: three files on the card. Its pictures are one file, made by plugins/reading-goal/tools.
# The X3 and X4 have little memory in one piece. Linked from the assembly with -mrelax, a call takes one instruction
# instead of two, 2.5 KB less. Rust's own `relax` feature brings back the library's panic texts, which cost as much.
dist/reading-goal/app.bin: $(wildcard plugins/reading-goal/src/*.rs) plugins/reading-goal/Cargo.toml plugins/reading-goal/.cargo/config.toml \
                           plugins/reading-goal/app.json plugins/reading-goal/art.bin
	@mkdir -p build dist/reading-goal
	cd plugins/reading-goal && $(CARGO) rustc --release --target-dir ../../build/rust -- --emit=link,asm=../../build/reading-goal.s
	sed -E '/^[[:space:]]*\.(file|loc)[[:space:]]/d' build/reading-goal.s > build/reading-goal.nodebug.s
	$(RISCV)as -march=rv32im -mabi=ilp32 -mrelax build/reading-goal.nodebug.s -o build/reading-goal.o
	$(RISCV)ld -m elf32lriscv --gc-sections --no-warn-rwx-segments -T $(SDK)/app.ld build/reading-goal.o \
	  $$(cd plugins/reading-goal && rustc --print sysroot)/lib/rustlib/riscv32im-unknown-none-elf/lib/libcompiler_builtins-*.rlib \
	  -o build/reading-goal.elf
	cp plugins/reading-goal/app.json dist/reading-goal/manifest.json
	cp plugins/reading-goal/art.bin dist/reading-goal/
	$(RISCV)objcopy -O binary build/reading-goal.elf $@

dist/ticket/app.bin: plugins/ticket/ticket.ld tools/pack_ticket.py
dist/insights/app.bin: plugins/insights/insights.ld

# The screen tests of Ticket and Insights: `dsn` is the Dessen CLI, https://github.com/Free-Ink/dessen-cli.
# After a wanted change of the screens: make test DSN_TEST=--update, and look at the pictures.
TESTED = ticket insights
test: $(TESTED:%=test-%)
$(TESTED:%=test-%): test-%: dist/%/app.bin
	rm -rf build/tests/$* && mkdir -p build/tests/$* && cp -R dist/$* build/tests/$*/app
	dsn test --app build/tests $(DSN_TEST) dist/$*/app.bin plugins/$*/tests/$*.scenarios

clean:
	rm -rf build dist

.PHONY: all test $(TESTED:%=test-%) clean
