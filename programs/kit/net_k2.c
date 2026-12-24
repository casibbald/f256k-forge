/* The Wi-Fi module's wires: a serial line of 115200 baud, with a store on either side of it.  Page 0 of the K2's chips. */
#include "net.h"

#define WIFI_CTRL       0xdd80          /* 0 is what the examples write, and 115200 baud */
#define WIFI_DATA       0xdd81
#define WIFI_CAME       0xdd82          /* how many bytes have come; the upper 4 bits of 16 are not used */
#define WIFI_GOES       0xdd84          /* how many are still to go */

static u8  clock_seen;
static u16 clock_sum;
u8 wifi_ctrl_was;

void wifi_on(void)
{
	wifi_ctrl_was = PEEK(WIFI_CTRL);
	POKE(WIFI_CTRL, 0);
	clock_seen = kernelGetTimerAbsolute(TIMER_FRAMES);
	clock_sum = 0;
}

u8 wifi_waiting(void)
{
	if (PEEK(WIFI_CAME + 1) & 15)
		return 255;
	return PEEK(WIFI_CAME);
}

u8 wifi_get(void)
{
	return PEEK(WIFI_DATA);
}

void wifi_put(u8 b)
{
	u16 patience = 20000;           /* far longer than a full store needs; with no module there is no end to it */

	while (PEEK(WIFI_GOES + 1) & 12 && --patience)
		;
	POKE(WIFI_DATA, b);
}

u16 wifi_clock(void)
{
	u8 now = kernelGetTimerAbsolute(TIMER_FRAMES);

	clock_sum += (u8)(now - clock_seen);
	clock_seen = now;
	kernelNextEvent();
	if (!kernelError && kernelEventData.type == (byte)kernelEvent(key.PRESSED) && leaves(key_of()))
		net_stop = 1;
	return clock_sum;
}
