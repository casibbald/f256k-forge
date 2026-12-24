/* The K2's side of a program: include this first.  See kit_k2.c.
 *
 * Memory: the program has $0280-$9FFF; $A000-$BFFF is for tables (#pragma bss(tables)).  The pictures are unpacked
 * to $010000 (src/plat_k2.c). */
#define WITHOUT_BITMAP
#define WITHOUT_TILE
#define WITHOUT_SPRITE
#define WITHOUT_TEXT
#define WITHOUT_FILE
#define WITHOUT_RANDOM
#define WITHOUT_VGMPLAY
#define WITHOUT_FILEPICKER
#define WITHOUT_MIDIPLAY
#define WITHOUT_MIDIIN
#define WITHOUT_MIDI
#define WITHOUT_DISPATCH
#define WITHOUT_SID
#define WITHOUT_OPL3
#define WITHOUT_PSG
#define WITHOUT_PADS
#define WITHOUT_MOUSE
#define WITHOUT_LEDS
#define WITHOUT_LCD
#define WITHOUT_TIMER0
#define WITHOUT_VS1053B
#define WITHOUT_UART
#define WITHOUT_RTC
#define WITHOUT_GENERAL
#define WITHOUT_PLATFORM
#define WITHOUT_KEYBOARD
#include "f256lib.h"

#pragma region(main, 0x0280, 0xa000, , , {code, data, bss, heap, stack})
#pragma section(tables, 0, , , bss)
#pragma region(tables, 0xa000, 0xc000, , , {tables})
#pragma heapsize(0)
#pragma stacksize(768)

#define SHOW_CYRILLIC
