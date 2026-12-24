# Forge for the Foenix F256K2.  "make" tests and builds; "make help" lists the rest.
HOSTCC  ?= cc
PYTHON  ?= python3
OSCAR64 ?= third_party/oscar64/bin/oscar64
F256LIB ?= third_party/f256lib-oscar64/f256lib
# The K2's USB debug port.  A K2 on a Mac has four: this is the one ending in 2.
PORT    ?= $(firstword $(wildcard /dev/cu.usbserial-*2))
HOSTFLAGS := -std=c99 -D_DEFAULT_SOURCE -Wall -Wextra -pedantic -Werror -g -fsanitize=address,undefined

CORE    := src/card.c src/names.c src/ui.c src/desk.c
HEADERS := $(wildcard src/*.h) src/gen_assets.h tests/check.h tests/plat_host.h tests/sample_card.h
SOURCES := $(wildcard src/*.c) $(HEADERS)
TESTS   := card names desk
KEYS    ?=

.PHONY: all help deps toolchain test test-cart pictures run try cartridge cart-info clean
all: test build/forge.pgz build/forge-cartridge.pgz

help:
	@echo "make            test, then build build/forge.pgz"
	@echo "make toolchain  fetch and build the compiler (once)"
	@echo "make test       the tests, on this computer"
	@echo "make pictures   docs/images, from the program itself"
	@echo "make run        start it on the K2 over the USB cable (in memory: nothing is changed)"
	@echo "make cartridge  write it to the flash cartridge in the K2, over the cable"
	@echo "make cart-info  show what is on the cartridge (changes nothing)"
	@echo "make test-cart  try the cartridge's loader and installer in a simulated 6502"
	@echo "make try KEYS='stop down right'   the same, pressing keys by itself"

deps:
	scripts/deps.sh

toolchain: deps
	$(MAKE) -C third_party/oscar64/make compiler

src/gen_assets.h: assets/font.txt assets/icons.txt tools/make_assets.py
	$(PYTHON) tools/make_assets.py

test: $(TESTS:%=build/%_test)
	@for t in $(TESTS); do build/$${t}_test || exit 1; done

build/%_test: tests/%_test.c tests/plat_host.c $(CORE) $(HEADERS)
	@mkdir -p build
	$(HOSTCC) $(HOSTFLAGS) -o $@ $< tests/plat_host.c $(CORE)

build/pictures: tests/pictures.c tests/plat_host.c $(CORE) $(HEADERS)
	@mkdir -p build
	$(HOSTCC) $(HOSTFLAGS) -o $@ $< tests/plat_host.c $(CORE)

pictures: build/pictures
	build/pictures
	@mkdir -p docs/images
	$(PYTHON) tools/ppm2png.py docs/images build/*.ppm

build/forge.pgz: $(SOURCES) tools/pgz_split.py
	@mkdir -p build
	$(OSCAR64) -tm=f256k -n -i=$(F256LIB) -o=build/forge.raw.pgz src/main.c
	$(PYTHON) tools/pgz_split.py build/forge.raw.pgz $@

build/forge-try.pgz: $(SOURCES) tools/pgz_split.py tools/test_keys.py FORCE
	@mkdir -p build
	$(PYTHON) tools/test_keys.py $(KEYS) > build/test_keys.h
	$(OSCAR64) -tm=f256k -n -dTEST_KEYS -i=$(F256LIB) -o=build/forge-try.raw.pgz src/main.c
	$(PYTHON) tools/pgz_split.py build/forge-try.raw.pgz $@
FORCE:

# The cartridge: an installer to copy to the card, which asks first, and one for the cable, which does not.
build/cart_%.raw.pgz: tools/k2/cart_%.c
	@mkdir -p build
	$(OSCAR64) -tm=f256k -n -i=$(F256LIB) -o=$@ $<

build/cart_install_now.raw.pgz: tools/k2/cart_install.c
	@mkdir -p build
	$(OSCAR64) -tm=f256k -n -dNO_ASK -i=$(F256LIB) -o=$@ $<

build/forge-cartridge.pgz: build/forge.pgz build/cart_install.raw.pgz tools/make_cart.py
	$(PYTHON) tools/make_cart.py build/forge.pgz build/cart_install.raw.pgz build/forge-cartridge.bin $@

build/cartridge-now.pgz: build/forge.pgz build/cart_install_now.raw.pgz tools/make_cart.py
	$(PYTHON) tools/make_cart.py build/forge.pgz build/cart_install_now.raw.pgz build/forge-cartridge.bin $@

cartridge: build/cartridge-now.pgz .venv
	scripts/run_on_k2.sh "$(PORT)" $<

cart-info: build/cart_info.raw.pgz .venv
	scripts/run_on_k2.sh "$(PORT)" $<

test-cart: build/cartridge-now.pgz .venv
	.venv/bin/python tests/cart_test.py build/forge.pgz build/cartridge-now.pgz

# The uploader talks to the port through pyserial, in an environment of the project's own.
.venv: requirements.txt
	python3 -m venv .venv
	.venv/bin/python -m pip install -q -r requirements.txt
	touch .venv

run: build/forge.pgz .venv
	scripts/run_on_k2.sh "$(PORT)" $<

try: build/forge-try.pgz .venv
	scripts/run_on_k2.sh "$(PORT)" $<

clean:
	rm -rf build
