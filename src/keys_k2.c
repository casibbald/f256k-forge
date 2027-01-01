/* What Forge and its programs share of the machine: keys, and the way back.  Included after f256lib.h and keys.h. */
/* Start the K2 afresh, by the kernel's own way in: a cartridge first, then SuperBASIC.  Not f256Reset(): on
 * a K2 its reset does nothing, and it then puts memory where the kernel is and jumps to what lies there. */
#ifdef PROG_KEYS
static u8 key_came_up(void);                    /* programs/kit/kit_k2.c: it has the keys in its own queue */
#else
static u8 key_came_up(void)
{
	return 0;
}
#endif

static void restart(void)
{
	u8 from = kernelGetTimerAbsolute(TIMER_FRAMES), up = key_came_up();

	while (!up && (u8)(kernelGetTimerAbsolute(TIMER_FRAMES) - from) < 60) {
		kernelNextEvent();                      /* the key must be up, or what starts next gets it too */
		up = kernelEventData.type == (byte)kernelEvent(key.RELEASED);
	}
	/* PascalOS, the kernel that is to come (f256k-pascal, folder pascalos), ends the program here, and Forge comes back.
	 * For the K2's own kernel this place in its list is "reserved": it does nothing, and the K2 starts afresh below. */
	__asm volatile { jsr $ff1c }
	__asm volatile { sei }
	POKE_MEMMAP(MMU_IO_CTRL, MMU_IO_PAGE_0);
	POKE(VKY_MSTR_CTRL_1, 0);
	POKE(VKY_MSTR_CTRL_0, 1);                 /* letters only */
	POKE_MEMMAP(MMU_MEM_CTRL, 0xb3);
	POKE_MEMMAP(MMU_MEM_BANK_7, 0x7f);        /* the kernel's start, in flash */
	__asm volatile { jmp ($fffc) }
}

/* Keys that come without a letter, by the kernel's own numbers. */
static u8 key_of(void)
{
	if (!kernelEventData.u.key.flags && kernelEventData.u.key.ascii)
		return kernelEventData.u.key.ascii;
	switch (kernelEventData.u.key.raw) {
	case 0x06:                              /* the Foenix key, left of SHIFT: the menu, as RUN STOP */
	case 0x07: return KEY_ESC;
	case 0x92: return KEY_BACKSPACE;
	case 0x93: return KEY_TAB;
	case 0x94: return KEY_ENTER;
	case 0x95: return KEY_ESC;
	case 0xb3: return KEY_HOME;
	case 0xb4: return KEY_END;
	case 0xb6: return KEY_UP;
	case 0xb7: return KEY_DOWN;
	case 0xb8: return KEY_LEFT;
	case 0xb9: return KEY_RIGHT;
	}
	return 0;
}
