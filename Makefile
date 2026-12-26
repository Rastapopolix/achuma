WASM = build/achuma.wasm
all: web/index.html
$(WASM): src/achuma.c src/screen.c src/font.h
	mkdir -p build
	clang --target=wasm32 -O2 -std=c11 -Wall -Wextra -Werror -Wdouble-promotion -fno-builtin -nostdlib -ffreestanding -Wl,--no-entry -Wl,-z,stack-size=16384 -Wl,--export-memory -o $@ src/achuma.c
web/index.html: $(WASM) web/page.html web/mk.py
	python3 web/mk.py
test: $(WASM)
	node tests/engine.mjs
screens: $(WASM)
	node tests/screens.mjs build && python3 tests/png.py build
.PHONY: screens
.PHONY: all test
