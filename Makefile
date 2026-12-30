# Forge for the Foenix F256K2.  "make" tests and builds; "make help" lists the rest.
HOSTCC  ?= cc
PYTHON  ?= python3
OSCAR64 ?= third_party/oscar64/bin/oscar64
# It can go round and round for ever: stop it, or what was built before is taken for the new one.
IN_TIME  = perl -e 'alarm 120; exec @ARGV'
F256LIB ?= third_party/f256lib-oscar64/f256lib
# The K2's USB debug port.  A K2 on a Mac has four: this is the one ending in 2.
PORT    ?= $(firstword $(wildcard /dev/cu.usbserial-*2))
HOSTFLAGS := -std=c99 -D_DEFAULT_SOURCE -Wall -Wextra -pedantic -Werror -g -fsanitize=address,undefined

CORE    := src/card.c src/names.c src/ui.c src/desk.c
HEADERS := $(wildcard src/*.h) programs/kit/page.h tests/script.h src/gen_assets.h tests/check.h tests/plat_host.h tests/sample_card.h
SOURCES := $(wildcard src/*.c) $(HEADERS)
TESTS   := card names desk
KEYS    ?=

.PHONY: all programs test-k2 test-random test-wifi screen-test colour-test card help deps toolchain test test-cart pictures run try cartridge cart-info slot-test clean
all: test build/forge.pgz build/forge-cartridge.pgz programs

help:
	@echo "make            test, then build build/forge.pgz"
	@echo "make toolchain  fetch and build the compiler (once)"
	@echo "make test       the tests, on this computer"
	@echo "make pictures   docs/images, from the program itself"
	@echo "make card       back up the K2's SD card, then put the programs on it"
	@echo "make screen-test  six numbered pictures on the K2, for a television that does not show Forge"
	@echo "make run        start it on the K2 over the USB cable (in memory: nothing is changed)"
	@echo "make cartridge  write it to the flash cartridge in the K2, over the cable"
	@echo "make cart-info  show what is on the cartridge (changes nothing)"
	@echo "make test-k2    the programs as the K2 gets them, on a simulated 6502, screen by screen"
	@echo "make test-wifi  Wi-Fi Test on a simulated K2, connected to the real mail servers through this computer"
	@echo "make test-cart  try the cartridge's loader and installer in a simulated 6502"
	@echo "make try KEYS='stop down right'   the same, pressing keys by itself"

# The programs for children.  Each has a folder in programs/, a test, and a folder as it goes on a card, in
# build/card.  They share programs/kit.
KIT       := $(wildcard programs/kit/*.[ch])
PROGRAMS  := spelling sums drafts turtle chess paint memory four typing editor wifi
DIR_spelling := programs/spelling-b
DIR_sums     := programs/sums
DIR_drafts   := programs/drafts
DIR_turtle   := programs/turtle
DIR_chess    := programs/chess
DIR_paint    := programs/paint
DIR_memory   := programs/memory
DIR_four     := programs/four
DIR_typing   := programs/typing
DIR_editor   := programs/editor
DIR_wifi     := programs/wifi
FLAGS_editor := -Os

programs/%/gen_assets.h: programs/%/icons.txt assets/font.txt assets/icons.txt tools/make_assets.py
	$(PYTHON) tools/make_assets.py $@ assets/icons.txt $<
programs/memory/gen_assets.h: programs/paint/icons.txt
programs/typing/gen_assets.h: programs/paint/icons.txt programs/sums/icons.txt
programs/typing/gen_words.h: programs/typing/words.txt tools/make_words.py
	$(PYTHON) tools/make_words.py $< $@
programs/%/gen_says.h: programs/%/says.txt tools/make_says.py
	$(PYTHON) tools/make_says.py $< $@

# These are short of room: the loader puts their icons where only the start of the program looks.
APART := editor turtle
define PROGRAM
build/$(1)_prog_test: tests/$(1)_test.c tests/plat_host.c src/names.c src/ui.c $$(KIT) $$(wildcard $(2)/*.[ch]) $(2)/gen_assets.h $(3) $$(HEADERS)
	@mkdir -p build
	$$(HOSTCC) $$(HOSTFLAGS) -DSHOW_CYRILLIC -DHOST_ASSETS='"../$(2)/gen_assets.h"' -Isrc -Iprograms/kit -o $$@ $$< tests/plat_host.c src/names.c src/ui.c

build/$(1).pgz: $(4) $$(KIT) $$(wildcard $(2)/*.[ch]) $(2)/gen_assets.h $(3) $$(SOURCES) tools/pgz_split.py
	@mkdir -p build
	$(IN_TIME) $$(OSCAR64) -tm=f256k -n $(FLAGS_$(1)) -i=$$(F256LIB) -i=src -i=programs/kit -o=build/$(1).raw.pgz $(2)/main.c
	$$(PYTHON) tools/pgz_split.py build/$(1).raw.pgz $$@ $(if $(filter $(1),$(APART)),$(2)/gen_assets.h) $(4)
endef
$(eval $(call PROGRAM,spelling,$(DIR_spelling),))
$(eval $(call PROGRAM,sums,$(DIR_sums),$(DIR_sums)/gen_says.h))
$(eval $(call PROGRAM,drafts,$(DIR_drafts),$(DIR_drafts)/gen_says.h))
$(eval $(call PROGRAM,turtle,$(DIR_turtle),$(DIR_turtle)/gen_says.h))
$(eval $(call PROGRAM,chess,$(DIR_chess),$(DIR_chess)/gen_says.h))
$(eval $(call PROGRAM,paint,$(DIR_paint),$(DIR_paint)/gen_says.h))
$(eval $(call PROGRAM,memory,$(DIR_memory),$(DIR_memory)/gen_says.h))
$(eval $(call PROGRAM,four,$(DIR_four),$(DIR_four)/gen_says.h))
$(eval $(call PROGRAM,typing,$(DIR_typing),$(DIR_typing)/gen_says.h $(DIR_typing)/gen_words.h))
$(DIR_editor)/gen_tutor.h: $(DIR_editor)/tutor_says.txt tools/make_says.py
	$(PYTHON) tools/make_says.py $< $@ TUTOR
build/tutor.raw.pgz: $(addprefix $(DIR_editor)/,tutor_main.c tutor.c tutor.h gen_tutor.h) $(KIT) $(HEADERS)
	@mkdir -p build
	$(IN_TIME) $(OSCAR64) -tm=f256k -n -Os -dNOBSSCLEAR -i=src -i=programs/kit -o=$@ $<
$(eval $(call PROGRAM,editor,$(DIR_editor),$(DIR_editor)/gen_says.h $(DIR_editor)/gen_tutor.h,build/tutor.raw.pgz))
$(eval $(call PROGRAM,wifi,$(DIR_wifi),))

# Where each goes on the card.  The folders are what the menus Games and Applications show.
GAMES     := build/card/Games
APPS      := build/card/Applications
programs: $(PROGRAMS:%=build/%.pgz) build/forge-cartridge.pgz
	rm -rf build/card
	mkdir -p "$(GAMES)/Educational/Spelling B" "$(GAMES)/Educational/Sums" "$(GAMES)/Educational/Typing" \
		"$(GAMES)/Board Games/Chess" "$(GAMES)/Board Games/Drafts" "$(GAMES)/Board Games/Four in a Row" "$(GAMES)/Puzzles/Memory" \
		"$(APPS)/Creativity/Paint" "$(APPS)/Productivity/Editor" "$(APPS)/Programming/Turtle" \
		"$(APPS)/Utilities/Update Forge" "$(APPS)/Utilities/Wi-Fi Test"
	cp build/spelling.pgz "$(GAMES)/Educational/Spelling B/"
	cp -R $(DIR_spelling)/languages/. "$(GAMES)/Educational/Spelling B/"
	cp build/sums.pgz "$(GAMES)/Educational/Sums/"
	cp build/typing.pgz "$(GAMES)/Educational/Typing/"
	cp build/chess.pgz "$(GAMES)/Board Games/Chess/"
	cp build/drafts.pgz "$(GAMES)/Board Games/Drafts/"
	cp build/four.pgz "$(GAMES)/Board Games/Four in a Row/"
	cp build/memory.pgz "$(GAMES)/Puzzles/Memory/"
	cp build/paint.pgz "$(APPS)/Creativity/Paint/"
	cp build/editor.pgz "$(APPS)/Productivity/Editor/"
	cp build/turtle.pgz "$(APPS)/Programming/Turtle/"
	cp build/forge-cartridge.pgz "$(APPS)/Utilities/Update Forge/"
	cp build/wifi.pgz "$(APPS)/Utilities/Wi-Fi Test/"

# The programs as the K2 gets them, on a simulated 6502: is every screen what this computer's tests make of it?
SIM       := .venv/bin/python tests/k2_sim.py
PAINT_SIM := $(SIM) build/paint.pgz build/paint_prog_test
MEMORY_SIM := $(SIM) build/memory.pgz build/memory_prog_test
TYPING_SIM := $(SIM) build/typing.pgz build/typing_prog_test
EDITOR_SIM := $(SIM) build/editor.pgz build/editor_prog_test
FOUR_SIM  := $(SIM) build/four.pgz build/four_prog_test
CHESS_SIM := $(SIM) build/chess.pgz build/chess_prog_test
TURTLE_SIM := $(SIM) build/turtle.pgz build/turtle_prog_test
DRAFTS_SIM := $(SIM) build/drafts.pgz build/drafts_prog_test
SUMS_SIM  := $(SIM) build/sums.pgz build/sums_prog_test
SPELL_SIM := $(SIM) build/spelling.pgz build/spelling_prog_test
SPELL_AT  := /Games/Educational/Spelling B
SPELL_CARD := "$(SPELL_AT)=$(DIR_spelling)/languages"
CHILD     := /System/names.txt=tests/child/names.txt
SUMS_KEYS := 1<enter><enter>2<bs>30<enter><enter>9<enter><enter><20>8<enter><20>99<enter><enter><stop>
test-k2: programs $(PROGRAMS:%=build/%_prog_test) .venv
	@awk '/ : call_(compile|run), NATIVE/ { if ($$1 < "2000") { print "run_k2.c: " $$5 " must be above 2000"; exit 1 } n++ } END { exit n < 2 }' build/editor.raw.map
	.venv/bin/python tests/wifi_sim.py
	$(SUMS_SIM) "<up><up><up><up><up><right><right><left><up><right><up><right><right><right><down><down><right><up><up><up><down><enter><enter><down><down><enter><down><enter><enter><up><up><up><enter><up><up><enter>12<40><enter><enter><stop><stop>"
	for k in "" "<right>" "<right><right>" "<right><right><right>" "<right><right><right><right>"; do for l in "" "<right>" "<right><right>" "<left>"; do \
		$(SUMS_SIM) "<down><down>$$k<down>$$l<up><up><up><enter>$(SUMS_KEYS)" || exit 1; done; done
	$(EDITOR_SIM) "<enter>My book<c-b> is good<c-b>.<enter><tab>It has <c-i>pages<c-i>.<c-z><c-z><s-home><c-c><right><c-v><c-s>Whales<enter><s-left><s-left><c-x><c-up><c-v><c-a><c-u><right><c-s><stop><down><right><stop><stop><up><enter><stop>"
	$(EDITOR_SIM) "<down><down><enter>for i=1 to 3<enter><tab>print \"a\"; i<enter><bs>next<enter>rem end<c-k><up><up><c-k><c-r><c-f>print<enter>cls<c-s>count<enter><c-l>1<enter><del><del><stop><up><enter><stop>"
	$(EDITOR_SIM) "<down><down><down><enter>begin<enter>  x:=1; {no}<enter><stop><right><right><right><enter><stop><down><enter><down><down><enter><up><enter><stop><up><enter><down><enter><stop>" $(CHILD) /Documents/whales.rtf=tests/child/whales.rtf /Projects/hello.bas=tests/child/hello.bas
	$(EDITOR_SIM) "<down><down><down><enter>begin<c-h>how do i draw<enter><60>more<enter><60>i still dont get it<enter><60>and<enter><60>who did it<enter><40><up><up><up><c-up><c-down><stop>x<c-h><c-h><stop><up><up><enter><stop>"
	$(TYPING_SIM) "<enter>fff jjj ffjf fjf <4>q<enter><stop><up><enter><31><31>fjfjfj<31><31>jf<31><31><31><31><31><31><31><31><31><31><31><31><enter><stop><stop>"
	$(TYPING_SIM) "<enter>AaKkRr <stop><up><up><up><left><left><left><down><down><down><enter>asdfjkl; <stop><up><up><up><up><right><up><enter><stop>" $(CHILD) /System/1-typing.txt=tests/child/1-typing.txt
	$(FOUR_SIM) "<enter><enter><30><left><enter><30>h<enter><30>tt<30>1<enter><stop><enter><30><stop><stop>"
	$(FOUR_SIM) "<up><up><up><up><right><right><right><up><up><enter><enter><30><left><enter><30><right><right><enter><30><stop><stop>" $(CHILD) /System/1-four.txt=tests/child/1-four.txt
	$(FOUR_SIM) "<enter>1<enter><12><12><12><enter><stop>" $(CHILD) /System/1-four.txt=tests/child/1-four.txt
	$(MEMORY_SIM) "<enter><enter><right><enter><31><down><enter><left><enter><31><right><enter><up><enter><stop><stop>"
	$(MEMORY_SIM) "<enter><enter><right><enter><31><31><31><31><31><31><31><31><31><31><31><31><31><31><31><31><31><31><31><31><stop><stop>" $(CHILD) /System/1-memory.txt=tests/child/1-memory.txt
	$(PAINT_SIM) "<enter><space><+space><+right><30><-right><-space><1><tab><right><right><right><enter><space><tab><right><enter>...<space><+up><+right><20><-up><-right><space><tab><right><enter>.6<space><tab><down><enter>7<space>uu<tab><left><enter><space><+left><30><-left><space><tab><up><down><down><right><down><right>m<right><enter><stop><up><enter><enter>9<space><stop><up><up><left><enter><stop><stop>"
	$(PAINT_SIM) "<enter><tab><down><left><left><enter>hello<enter>5a<bs><tab><up><enter><stop><up><up><enter><stop><down><right><stop>" $(CHILD) /System/1-paint.txt=tests/child/1-paint.txt
	$(CHESS_SIM) "<enter><right><right><enter><bs><tab><enter><enter><12>h<enter><enter><12>tb<tab><enter><enter><12><stop><up><up><right><up><up><up><up><right><stop>"
	$(CHESS_SIM) "<up><up><right><right><right><right><right><enter><enter><up><enter><enter><down><enter><stop><right><right><enter><enter><enter>b<tab><enter><enter>t<stop><stop>"
	$(CHESS_SIM) "<enter><tab><enter><enter><12><stop><stop>" $(CHILD) /System/1-chess.txt=tests/child/1-chess.txt
	$(TURTLE_SIM) "<up><enter><enter><stop><up><enter><down><enter><stop><up><enter><down><enter><stop><up><enter><down><enter><stop><up><enter><down><enter>forward 5<enter><4><stop><stop>"
	$(TURTLE_SIM) "<up><enter><up><enter><stop><up><enter><up><enter><stop><up><enter><up><enter><stop><up><enter><up><enter><stop><up><enter><up><enter><stop><stop>"
	$(TURTLE_SIM) "<enter>fast<enter>repeat 4 [fd 20 rt 90]<enter>foward 5<enter><up><bs><bs><enter>to box size n<enter>repeat 4 [forward size left 90]<enter>if n > 1 [right 20 box size - 3 n - 1]<enter>end<enter>clear width 2 colour red box 60 9<enter>box<enter><up>words<enter><enter><tab><enter>let a 7 * 6 - 100 / 3 forward a home<enter>slow<enter>back 30 left 45<enter><12><stop><stop>" $(CHILD) /Projects/1-Anna-turtle.txt=tests/child/1-Anna-turtle.txt /System/1-turtle.txt=tests/child/1-turtle.txt
	$(DRAFTS_SIM) "<enter><right><right><enter><bs><enter><enter><30>h<enter><enter><30>tb<tab><enter><enter><30><stop><up><up><right><up><up><right><up><right><stop>" $(CHILD) /System/1-drafts.txt=tests/child/1-drafts.txt
	$(DRAFTS_SIM) "<up><up><up><up><left><up><right><up><right><up><up><enter><enter><enter><tab><enter><enter>b<tab><enter><tab><enter>tt<stop>" $(CHILD) /System/1-drafts.txt=tests/child/1-drafts.txt
	$(SUMS_SIM) "<enter>56<enter><enter>1<enter><enter><stop><up><enter><stop><stop>" $(CHILD) /System/1-sums.txt=tests/child/1-sums.txt
	$(SPELL_SIM) "<enter><100>aeioustrnlhdcmpbgkwyfvjxqz<enter><100>aeioustrnlhdcmpbgkwyfvjxqz<enter><80>aeioustrnlhdcmpbgkwyfvjxqz<enter><stop><up><up><right><enter><80>aeioustrnlhdcmpbgkwyfvjxqz<enter><80><right>aeioustrnlhdcmpbgkwyfvjxqz<enter><stop>" $(SPELL_CARD) $(CHILD) /System/1-spelling.txt=tests/child/1-spelling.txt
	$(SPELL_SIM) "<up><up><up><up><left><up><enter><right><enter><enter>aeiou<bs><bs><space><space><space><space><space><space><space><space><space><space><space><space><space><space><space><space><space><space><space><space><space><space><space><space><space><space><space><space><space><space><enter>zz<down><right><space><space><space><space><space><space><space><space><space><space><space><space><space><space><space><space><space><space><space><space><space><space><enter><space><space><space><space><space><space><space><space><space><space><space><space><space><space><left><tab><space><space><space><space><space><space><space><space><space><space><space><space><space><space><enter><enter><stop>" $(SPELL_CARD) $(CHILD) /System/1-spelling.txt=tests/child/1-spelling.txt
	$(SPELL_SIM) "<up><up><up><up><right><right><down><down><down><down><enter>aeioustrnlhdcmpbgkwyfvjxqz<enter><30><right>zq<bs><bs><up><down><enter><stop><up><up><up><up><right><up><up><right><down><down><down><down><down><down><enter><80>aeioustrnlhdcmpbgkwyfvjxqz<enter><stop><stop>" $(SPELL_CARD)
	$(SPELL_SIM) "<up><up><up><up><left><down><down><down><down><enter>eeaq<bs><right>x<right>iaou<enter><stop><up><up><up><up><left><down><down><down><down><enter>aeioustrnlhdcmpbgkwyfvjxqzaeioustrnlhdcmpbgkwyfvjxqz<enter><stop><stop>" $(SPELL_CARD)
	$(SPELL_SIM) "<up><up><up><up><left><left><down><down><down><down><enter><space>zq<bs><bs>aeioustrnlhdcmpbgkwyfvjxqzaeioustrnlhdcmpbgkwyfvjxqz<enter><30><space>aeioustrnlhdcmpbgkwyfvjxqz<20><enter><20><stop><up><up><up><up><up><up><right><down><down><down><down><down><down><enter><space>e<space>aeioustrnlhdcmpbgkwyfvjxqz<enter><stop><stop>" $(SPELL_CARD)

# The same with random keys.
test-random: programs $(PROGRAMS:%=build/%_prog_test) .venv
	for p in $(filter-out wifi,$(PROGRAMS)) chess-lessons chess-promotes memory-letters memory-sums four-two typing-bds typing-rain editor-tutor editor-basic editor-pascal editor-open; do .venv/bin/python tests/k2_random.py $$p 16 || exit 1; done

deps:
	scripts/deps.sh

toolchain: deps
	$(MAKE) -C third_party/oscar64/make compiler

src/gen_assets.h: assets/font.txt assets/icons.txt programs/chess/icons.txt programs/drafts/icons.txt programs/turtle/icons.txt tools/make_assets.py
	$(PYTHON) tools/make_assets.py

test: $(TESTS:%=build/%_test) $(PROGRAMS:%=build/%_prog_test)
	@for t in $^; do $$t || exit 1; done

build/%_test: tests/%_test.c tests/plat_host.c $(CORE) $(HEADERS)
	@mkdir -p build
	$(HOSTCC) $(HOSTFLAGS) -Isrc -o $@ $< tests/plat_host.c $(CORE)

build/pictures: tests/pictures.c tests/plat_host.c $(CORE) $(HEADERS)
	@mkdir -p build
	$(HOSTCC) $(HOSTFLAGS) -Isrc -o $@ $< tests/plat_host.c $(CORE)

pictures: build/pictures build/desk_test $(PROGRAMS:%=build/%_prog_test)
	build/pictures
	build/desk_test pictures
	build/spelling_prog_test $(DIR_spelling)/languages pictures
	build/sums_prog_test pictures
	build/drafts_prog_test pictures
	build/turtle_prog_test pictures
	build/chess_prog_test pictures
	build/paint_prog_test pictures
	build/memory_prog_test pictures
	build/four_prog_test pictures
	build/typing_prog_test pictures
	build/editor_prog_test pictures
	build/wifi_prog_test pictures
	@mkdir -p docs/images
	$(PYTHON) tools/ppm2png.py docs/images build/*.ppm

build/forge.pgz: $(SOURCES) tools/pgz_split.py
	@mkdir -p build
	$(IN_TIME) $(OSCAR64) -tm=f256k -n -i=$(F256LIB) -o=build/forge.raw.pgz src/main.c
	$(PYTHON) tools/pgz_split.py build/forge.raw.pgz $@

build/forge-try.pgz: $(SOURCES) tools/pgz_split.py tools/test_keys.py FORCE
	@mkdir -p build
	$(PYTHON) tools/test_keys.py $(KEYS) > build/test_keys.h
	$(IN_TIME) $(OSCAR64) -tm=f256k -n -dTEST_KEYS -i=$(F256LIB) -o=build/forge-try.raw.pgz src/main.c
	$(PYTHON) tools/pgz_split.py build/forge-try.raw.pgz $@
FORCE:

# The cartridge: an installer to copy to the card, which asks first, and one for the cable, which does not.
build/cart_%.raw.pgz: tools/k2/cart_%.c
	@mkdir -p build
	$(IN_TIME) $(OSCAR64) -tm=f256k -n -i=$(F256LIB) -o=$@ $<

build/cart_install_now.raw.pgz: tools/k2/cart_install.c
	@mkdir -p build
	$(IN_TIME) $(OSCAR64) -tm=f256k -n -dNO_ASK -i=$(F256LIB) -o=$@ $<

build/forge-cartridge.pgz: build/forge.pgz build/cart_install.raw.pgz tools/make_cart.py
	$(PYTHON) tools/make_cart.py build/forge.pgz build/cart_install.raw.pgz build/forge-cartridge.bin $@

build/cartridge-now.pgz: build/forge.pgz build/cart_install_now.raw.pgz tools/make_cart.py
	$(PYTHON) tools/make_cart.py build/forge.pgz build/cart_install_now.raw.pgz build/forge-cartridge.bin $@

cartridge: build/cartridge-now.pgz .venv
	scripts/run_on_k2.sh "$(PORT)" $<

# The SD card, when it is in this Mac: a backup of it, then all the programs.
card: programs
	scripts/to_card.sh

# Six numbered pictures, for a television that does not show Forge.  Over the cable: nothing is changed.
tools/k2/screen/gen_assets.h: tools/k2/screen/icons.txt assets/font.txt assets/icons.txt tools/make_assets.py
	$(PYTHON) tools/make_assets.py $@ assets/icons.txt $<
build/screen.pgz: tools/k2/screen/main.c tools/k2/screen/gen_assets.h $(KIT) $(SOURCES)
	@mkdir -p build
	$(IN_TIME) $(OSCAR64) -tm=f256k -n -i=$(F256LIB) -i=src -i=programs/kit -o=build/screen.raw.pgz $<
	$(PYTHON) tools/pgz_split.py build/screen.raw.pgz $@
screen-test: build/screen.pgz .venv
	scripts/run_on_k2.sh "$(PORT)" $<

# A colour chart, to photograph.
tools/k2/colours/gen_assets.h: tools/k2/colours/icons.txt assets/font.txt assets/icons.txt tools/make_assets.py
	$(PYTHON) tools/make_assets.py $@ assets/icons.txt $<
build/colours.pgz: tools/k2/colours/main.c tools/k2/colours/gen_assets.h $(KIT) $(SOURCES)
	$(IN_TIME) $(OSCAR64) -tm=f256k -n -i=$(F256LIB) -i=src -i=programs/kit -o=build/colours.raw.pgz $<
	$(PYTHON) tools/pgz_split.py build/colours.raw.pgz $@
colour-test: build/colours.pgz .venv
	scripts/run_on_k2.sh "$(PORT)" $<

cart-info: build/cart_info.raw.pgz .venv
	scripts/run_on_k2.sh "$(PORT)" $<

# Does the K2's slot feel the card, does the card answer, and has it a table?  Again and again, on the screen; it only reads.
build/slot_test.pgz: tools/k2/slot_test.s tools/bigload/carddata.s tools/make_slot_test.sh
	tools/make_slot_test.sh $@
slot-test: build/slot_test.pgz .venv
	scripts/run_on_k2.sh "$(PORT)" $<

# Wi-Fi Test on the simulated K2 with real connections, which this computer makes for it.
test-wifi: build/wifi.pgz .venv
	.venv/bin/python tests/wifi_sim.py real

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
