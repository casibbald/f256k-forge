/* Running a Pascal program, on the K2: github.com/casibbald/f256k-pascal, whose build/pascal.k2 is on the card.  It goes where a
 * page has the looks of its letters, which a program has not, and stays there; its docs/EDITOR.md says what is where.  A program
 * that runs has blocks 11 to 15 for itself, and the page of the K2's memory that begins at $0200, which comes back afterwards. */
#define PASCAL_PATH     "/Applications/Programming/Pascal/pascal.k2"
#define SESSION_BLOCK   44
#define S_WHAT          0xae06u
#define S_LINE          0xae08u
#define S_COLUMN        0xae0au
#define S_SAYS          0xae0bu

u8  run_kept;
u16 run_line;
u8  run_column;
static u16 run_words;
static u8 load_have, load_at;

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
	u8  who, some, i, last = 0;
	u16 at, n;

	run_kept = load_have = load_at = 0;
	if (!plat_open(PASCAL_PATH))
		return 0;
	for (i = 0; i < 4; i++)
		last = load_byte();
	if (last == '1')
		for (;;) {
			who = load_byte();
			if (who == 255) {
				run_kept = load_have ? language : 0;
				break;
			}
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
					far_write(PART_LOOKS, at, run + load_at, some);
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
		jsr $ae00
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
		jsr $ae03
		pla
		sta $0d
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

u8 run_compile(u8 language)
{
	if (run_kept != language && !load_pascal(language))
		return RUN_NO_PASCAL;
	doc_whole();
	call_compile();
	return what_came();
}

u8 run_compiled(void)
{
	screen_end();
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
	screen_start();
	sheet_again();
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
