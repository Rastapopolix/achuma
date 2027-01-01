WASM = build/achuma.wasm
all: web/index.html
$(WASM): src/achuma.c src/screen.c src/row.h src/land.c src/ui.c src/help.c src/save.c src/scene.c src/midi.c src/travel.c src/phrase.c src/crow.c src/menu.c src/host.c src/faders.c src/look.c src/about.h src/font.h
	mkdir -p build
	clang --target=wasm32 -O2 -std=c11 -Wall -Wextra -Werror -Wdouble-promotion -fno-builtin -nostdlib -ffreestanding -Wl,--no-entry -Wl,-z,stack-size=16384 -o $@ src/achuma.c
web/index.html: $(WASM) web/page.html web/mk.py web/try.src.html web/shell.js web/record.js
	python3 web/mk.py
test: all
	node tests/engine.mjs
	node tests/ui.mjs
	node tests/breed.mjs
	node tests/midi.mjs
	node tests/midirec_test.mjs
	node tests/tunes.mjs
	node tests/own.mjs
	node tests/clean.mjs
	node tests/voices.mjs
	node tests/rest.mjs
	node tests/crow.mjs
	node tests/lfo.mjs
	node tests/verb.mjs
	node tests/scales.mjs
	node tests/swing.mjs
	node tests/scene.mjs
	node tests/menu.mjs
	node tests/look.mjs
	node tests/manual.mjs
	node tests/graft.mjs
	node tests/travel.mjs
screens: $(WASM)
	rm -f build/*.raw; node tests/ui.mjs build && python3 tests/png.py build
.PHONY: screens
arm:                                    # does it compile for a 32-bit ARM, as a rough guide to its size on the FM-1
	clang --target=arm-none-eabi -mcpu=cortex-m4 -mfpu=fpv4-sp-d16 -mfloat-abi=hard -O2 -std=c11 -Wdouble-promotion -Wno-unknown-attributes -Werror -ffreestanding -fno-builtin -c -o build/arm.o src/achuma.c
	llvm-size build/arm.o; ! llvm-nm -u build/arm.o | grep -v 'mem\(cpy\|set\|clr\)'
.PHONY: all test arm

manual: $(WASM)                         # the manual's screens, again (docs/img/m-*.png)
	python3 tools/manual_screens.py
.PHONY: manual
