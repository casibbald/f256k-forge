/* Running a Pascal program, on the K2: github.com/casibbald/f256k-pascal, whose build/pascal.k2 is on the card.  It goes where a
 * page has the looks of its letters, which a program has not, and stays there; its docs/EDITOR.md says what is where.  A program
 * that runs has blocks 11 to 15 for itself, and the page of the K2's memory that begins at $0200, which comes back afterwards. */
#define PASCAL_PATH     "/Applications/Programming/Pascal/pascal.k2"
#define SESSION_BLOCK   44
#define S_WHAT          0xa706u
#define S_LINE          0xa708u
#define S_COLUMN        0xa70au
#define S_SAYS          0xa70bu
#define S_FOLDER        0xa714u         /* its length, and 65 letters */
#define S_TILES         0xa756u
#define S_GIVEN         0xa75au

u8  run_kept;
u16 run_line;
u8  run_column;
static u16 run_words;
static u8 load_have, load_at;
#define folder_bytes file_bytes    /* from plat_k2.c (what is copied from may lie at $A000 and up) */

static __noinline u8 load_byte(void)
{
	if (load_at == load_have) {
		load_at = 0;
		load_have = plat_read((char *)run, READ_ROOM);
		if (!load_have || load_have == READ_TROUBLE) {
			load_have = 0;
			return 255;                     /* (which ends the file) */
		}
	}
	return run[load_at++];
}

static __noinline u16 load_word(void)
{
	u8 low = load_byte();

	return (u16)load_byte() << 8 | low;
}

static u8 load_pascal(u8 language)
{
	u8  who, part, some, i, last = 0;
	u16 at, n;

	run_kept = load_have = load_at = clip_looks = 0;        /* (a page's looks in the clipboard make room too) */
	if (!plat_open(PASCAL_PATH))
		return 0;
	for (i = 0; i < 4; i++)
		last = load_byte();
	if (last == '2')
		for (;;) {
			who = load_byte();
			if (who == 255) {
				run_kept = load_have ? language : 0;
				break;
			}
			part = (u8)(load_byte() - FAR_BLOCK / 8);       /* 64 KB each */
			at = load_word();
			n = load_word();
			while (n) {
				if (load_at == load_have) {
					load_byte();
					load_at = 0;
					if (!load_have)
						break;
				}
				some = load_have - load_at;
				if (some > n)
					some = (u8)n;
				if (!who || who == language)
					far_write(part, at, run + load_at, some);
				load_at += some;
				at += some;
				n -= some;
			}
		}
	plat_shut();
	return run_kept;
}

/* These two are above $2000 (the Makefile looks): what is below goes away while they wait. */
static __noinline void call_compile(void)
{
	__asm volatile {
		lda $0d
		pha
		lda #SESSION_BLOCK
		sta $0d
		jsr $a700
		pla
		sta $0d
	}
}

static __noinline void call_run(void)
{
	__asm volatile {
		lda $0d
		pha
		lda #SESSION_BLOCK
		sta $0d
		jsr $a703
		pla
		sta $0d
	}
}

static __noinline void call_make(void)
{
	__asm volatile {
		lda $0d
		pha
		lda #SESSION_BLOCK
		sta $0d
		jsr $a757
		pla
		sta $0d
	}
}

/* The tutor's panel (tutor_main.c) has $8000 to $BFFF while it does something, so this must be below $8000. */
#define TUTOR_BLOCK     62
__noinline void tutor(u8 what, u8 x, u8 y)
{
	__asm volatile {
		lda $0c
		pha
		lda $0d
		pha
		ldx x
		ldy y
		lda what
		pha
		lda #TUTOR_BLOCK
		sta $0c
		lda #TUTOR_BLOCK + 1
		sta $0d
		pla
		jsr $8000
		pla
		sta $0d
		pla
		sta $0c
	}
}

static __noinline u8 what_came(void)
{
	u8 was = PEEK(MMU_MEM_BANK_5), what;

	POKE(MMU_MEM_BANK_5, SESSION_BLOCK);
	what = PEEK(S_WHAT);
	run_line = PEEKW(S_LINE);
	run_column = PEEK(S_COLUMN);
	run_words = PEEKW(S_SAYS);
	POKE(MMU_MEM_BANK_5, was);
	return what;
}

static __noinline void tell_path(u16 at, const char *path, u8 n)       /* its length, and itself */
{
	u8 was = PEEK(MMU_MEM_BANK_5), i;
	volatile u8 *to = (volatile u8 *)at;

	if (n > 65)
		n = 0;
	for (i = 0; i < n; i++)
		folder_bytes[i] = path[i];
	POKE(MMU_MEM_BANK_5, SESSION_BLOCK);
	*to = n;
	for (i = 0; i < n; i++) {
		to++;
		*to = folder_bytes[i];
	}
	POKE(MMU_MEM_BANK_5, was);
}

u8 run_compile(u8 language, const char *path, u8 n)
{
	if (run_kept != language && !load_pascal(language))
		return RUN_NO_PASCAL;
	tell_path(S_FOLDER, path, n);
	doc_whole();
	call_compile();
	return what_came();
}

u8 run_make(const char *path)
{
	tell_path(S_GIVEN, path, text_length(path));
	call_make();
	return what_came();
}

u8 run_compiled(void)
{
	screen_end();
	load_font();
	POKE(VKY_TM0_CTRL, 0);
	POKE(VKY_MSTR_CTRL_1, VKY_DBL_Y | VKY_FON_SET);         /* 80 x 30, in our letters */
	call_run();
	POKE_MEMMAP(MMU_IO_CTRL, MMU_IO_PAGE_0);
	POKE(VKY_CRSR_CTRL, 0);
	key_mods = key_held = kept_in = kept_out = 0;           /* the program has had them */
	return what_came();
}

void run_back(void)
{
	u8 was = PEEK(MMU_MEM_BANK_5), tiles;
	u16 at;

	POKE(MMU_MEM_BANK_5, SESSION_BLOCK);
	tiles = PEEK(S_TILES);
	POKE(MMU_MEM_BANK_5, was);
	for (at = 0xd900u; at != 0xdb00u; at += 8)              /* no sprites, no picture */
		POKE(at, 0);
	POKE(VKY_BM0_CTRL, 0);
	screen_start();
	sheet_again(tiles);
}

void run_tell(u8 x, u8 y, u8 colour)
{
	u8 was = PEEK(MMU_MEM_BANK_5), letter;
	const volatile u8 *at = (const volatile u8 *)run_words;

	for (;;) {
		POKE(MMU_MEM_BANK_5, SESSION_BLOCK);
		letter = *at;
		at++;
		POKE(MMU_MEM_BANK_5, was);
		if (!letter)
			return;
		plat_fill(x, y, letter, 1, colour);
		x++;
	}
}
