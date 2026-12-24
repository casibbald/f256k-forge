/* The K2's Wi-Fi, for any program: join, connect, send, read.  net.c is the module's language (WizFi360, "AT" commands);
 * net_k2.c its wires.  Everything here waits until it is done, or until RUN STOP is pressed. */
#ifndef NET_H
#define NET_H

#include "plat.h"

#define NET_OK          0
#define NET_NO          1               /* the module, or the other side, said no */
#define NET_LATE        2               /* no answer in time */
#define NET_STOPPED     3               /* RUN STOP */
#define NET_PASSWORD    4               /* net_join: the wrong one */
#define NET_MISSING     5               /* net_join: there is no such network */
#define NET_CLOSED      6               /* net_line: the other side has ended it */

#define NET_NAME_MAX    32
#define NET_PASS_MAX    64
#define NET_NAMES       8               /* as many networks as are kept: the strongest */
#define NET_SAID        80

struct net_found
{
	char name[NET_NAME_MAX + 1];
	u8   weak;                      /* 57 is -57 dBm: less is stronger */
	u8   open;                      /* it has no password */
};

extern struct net_found net_place[NET_NAMES];
extern u8   net_places;
extern char net_said[NET_SAID];         /* the last thing the module said besides yes and no; never a password */
extern char net_version[NET_SAID];      /* its firmware */
extern u16  net_heard;                  /* how many bytes have come from the module (65535: or more) */
extern u16  net_lost;                   /* how many came too fast for us, in this connection */
extern u8   net_fell;                   /* the module has started again by itself: net_start() and net_join() are next */
extern u8   net_stop;                   /* RUN STOP was pressed while it waited */

u8   net_start(void);                                   /* NET_LATE: there is no module, or it is silent */
u8   net_look(void);                                    /* which networks are there: net_place[] */
u8   net_join(const char *name, const char *password);
void net_leave(void);
u8   net_time(char *into);                              /* "Thu Dec 24 21:03:03 2026", in Greenwich; NET_SAID long */
u8   net_number(const char *host, char *into);          /* its address in numbers, 16 long */
u8   net_check(u8 how);                                 /* 0: any certificate will do; 2: only a good one */
u8   net_trust(const char *pem);                        /* whose certificates are good.  The module keeps it.  NULL: nobody's */
u8   net_open(const char *host, const char *port);      /* encrypted */
u8   net_send(const char *text);                        /* 250 bytes at most */
u8   net_line(char *into, u8 room, u8 seconds);         /* the next line without its end; what does not fit is left out */
int  net_byte(void);                                    /* the next byte, or -1: there is none just now */
u8   net_open_still(void);
void net_close(void);
u8   net_wait(u8 sixtieths);                            /* NET_STOPPED or NET_OK */
u16  net_now(void);                                     /* a clock of 1/60 s */

/* ---- what the machine does ---- */
extern u8 wifi_ctrl_was;                                /* what its control register held */
void wifi_on(void);
u8   wifi_waiting(void);                                /* how many bytes can be fetched, 255 at most */
u8   wifi_get(void);
void wifi_put(u8 b);
u16  wifi_clock(void);                                  /* 1/60 s; looks at the keyboard too, and sets net_stop */

/* ---- what the program does ---- */
void net_waits(void);                                   /* called about four times a second while it waits */

#endif
