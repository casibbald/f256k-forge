#include "net.h"
#include "page.h"              /* __noinline */
#include <stddef.h>

struct net_found net_place[NET_NAMES];
u8   net_places, net_stop, net_fell;
char net_said[NET_SAID], net_version[NET_SAID];
u16  net_heard, net_lost;

/* What a line from the module means */
#define SAYS_NOTHING    0
#define SAYS_OK         1
#define SAYS_NO         2
#define SAYS_BUSY       4
#define SAYS_READY      8               /* it has started again */
#define SAYS_GO_ON      16              /* ">": what is to be sent can come */
#define SAYS_SENT       32
static u8 says;                         /* all that have come since the last command */

#define LINE_ROOM       128
static char line[LINE_ROOM];
static u8   line_at, join_why;

#define KEPT            2048            /* a power of two: what has come over the network and is not read yet */
static char kept[KEPT];
static u16  kept_in, kept_out, coming;  /* coming: how many bytes of the network's are next */
static u8   is_open;

/* ---- small things ---- */
static __noinline u8 begins(const char *text, const char *with)
{
	while (*with)
		if (*text++ != *with++)
			return 0;
	return 1;
}

static __noinline void copy(char *to, const char *from, u8 room)
{
	while (--room && *from)
		*to++ = *from++;
	*to = 0;
}

static __noinline u16 value_of(const char *text)
{
	u16 n = 0;

	while (*text >= '0' && *text <= '9')
		n = (u16)(n * 10 + (*text++ - '0'));
	return n;
}

/* ---- listening ---- */
/* +CWLAP:(3,"the name",-57,...  The strongest first, each name once. */
static __noinline u8 place_for(u8 weak)
{
	u8 i, at;

	for (i = 0; i < net_places; i++)
		if (net_place[i].weak > weak)
			break;
	if (i == NET_NAMES)
		return NET_NAMES;
	if (net_places < NET_NAMES)
		net_places++;
	for (at = (u8)(net_places - 1); at > i; at--)
		net_place[at] = net_place[at - 1];
	return i;
}

static __noinline void place_out(u8 i)
{
	net_places--;
	for (; i < net_places; i++)
		net_place[i] = net_place[i + 1];
}

static __noinline u8 same_name(const char *a, const char *b)
{
	while (*a && *a == *b) {
		a++;
		b++;
	}
	return *a == *b;
}

static __noinline void place_line(void)
{
	char *name, *end;
	u8 i = 7, open, weak;

	while (line[i] == ' ' || line[i] == '(' || line[i] == ':')
		i++;
	open = line[i] == '0';
	while (line[i] && line[i] != '"')
		i++;
	if (!line[i])
		return;
	name = line + i + 1;
	for (end = name; *end; end++)
		if (end[0] == '"' && end[1] == ',' && end[2] == '-')
			break;
	if (!*end || end == name || end - name > NET_NAME_MAX)
		return;
	*end = 0;
	weak = (u8)value_of(end + 3);
	for (i = 0; i < net_places; i++)
		if (same_name(net_place[i].name, name)) {
			if (net_place[i].weak <= weak)
				return;
			place_out(i);
			break;
		}
	i = place_for(weak);
	if (i == NET_NAMES)
		return;
	copy(net_place[i].name, name, NET_NAME_MAX + 1);
	net_place[i].weak = weak;
	net_place[i].open = open;
}

static __noinline u8 ends_ready(void)
{
	u8 n = 0;

	while (line[n])
		n++;
	return n >= 5 && same_name(line + n - 5, "ready");
}

static __noinline u8 meaning(void)
{
	if (same_name(line, "OK"))
		return SAYS_OK;
	if (same_name(line, "ERROR") || same_name(line, "FAIL") || same_name(line, "SEND FAIL"))
		return SAYS_NO;
	if (same_name(line, "SEND OK"))
		return SAYS_SENT;
	if (ends_ready())                       /* noise of its starting may stand before it on the line */
		return SAYS_READY;
	if (begins(line, "busy "))
		return SAYS_BUSY;
	return SAYS_NOTHING;
}

static __noinline void line_ends(void)
{
	u8 what;

	while (line_at && (line[line_at - 1] == '\r' || line[line_at - 1] == ' '))
		line_at--;
	line[line_at] = 0;
	if (!line_at)
		return;
	line_at = 0;
	what = meaning();
	if (what) {
		says |= what;
		if (what == SAYS_READY)
			is_open = 0;
		return;
	}
	if (same_name(line, "CLOSED")) {
		is_open = 0;
		return;
	}
	if (begins(line, "+CWLAP:")) {
		place_line();
		return;
	}
	if (begins(line, "AT+") || begins(line, "ATE"))         /* our own words come back: a password may be in them */
		return;
	if (begins(line, "+CWJAP"))
		for (what = 6; line[what]; what++)
			if (line[what] == ':')
				join_why = (u8)value_of(line + what + 1);
	if (begins(line, "AT version:"))
		copy(net_version, line + 11, NET_SAID);
	copy(net_said, line, NET_SAID);
}

static __noinline void data_begins(void)                /* the line is "+IPD,120" */
{
	line[line_at] = 0;
	coming = value_of(line + 5);
	line_at = 0;
}

static __noinline void take_letter(u8 b)
{
	if (b == '\n') {
		line_ends();
		return;
	}
	if (!line_at) {
		if (b == ' ' || b == '\r' || !b)
			return;
		if (b == '>') {
			says |= SAYS_GO_ON;
			return;
		}
	}
	if (b == ':' && line_at > 5 && begins(line, "+IPD,")) {
		data_begins();
		return;
	}
	if (line_at < LINE_ROOM - 1)
		line[line_at++] = (char)b;
}

static __noinline void keep(u8 b)
{
	u16 next = (kept_in + 1) & (KEPT - 1);

	coming--;
	if (next == kept_out) {
		net_lost++;
		return;
	}
	kept[kept_in] = (char)b;
	kept_in = next;
}

static __noinline u16 room_left(void)
{
	return (u16)(KEPT - 1 - ((kept_in - kept_out) & (KEPT - 1)));
}

static __noinline void listen(void)             /* what has come from the module by now */
{
	u8 n = wifi_waiting(), b;

	if (net_heard > 65000u)
		net_heard = 65535u;
	else
		net_heard += n;
	for (; n; n--) {
		b = wifi_get();
		if (coming)
			keep(b);
		else
			take_letter(b);
	}
}

/* ---- waiting ---- */
static u16 shown_at;

u16 net_now(void)
{
	return wifi_clock();
}

static __noinline u8 waits(u8 for_module)       /* once round; NET_STOPPED: RUN STOP */
{
	u16 now;

	if (for_module || room_left() >= 255)           /* else it can stay in the module's store until there is room */
		listen();
	now = wifi_clock();
	if ((u16)(now - shown_at) >= 15) {
		shown_at = now;
		net_waits();
	}
	return net_stop ? NET_STOPPED : NET_OK;
}

u8 net_wait(u8 sixtieths)
{
	u16 since = wifi_clock();

	while ((u16)(wifi_clock() - since) < sixtieths)
		if (waits(0))
			return NET_STOPPED;
	return NET_OK;
}

static __noinline u8 wait_for(u8 what, u8 seconds)
{
	u16 since = wifi_clock(), most = (u16)seconds * 60;

	for (;;) {
		if (waits(1))
			return NET_STOPPED;
		if (says & what)
			return NET_OK;
		if (says & SAYS_NO)
			return NET_NO;
		if (says & SAYS_READY) {
			net_fell = 1;
			return NET_NO;
		}
		if (says & SAYS_BUSY && what != SAYS_SENT)
			return SAYS_BUSY | 128;
		if ((u16)(wifi_clock() - since) >= most)
			return NET_LATE;
	}
}

/* ---- speaking: a command is put together first, for it may have to be said again ---- */
#define COMMAND_ROOM    240
static char command[COMMAND_ROOM];
static u8   command_at;

static __noinline void command_letter(char c)
{
	if (command_at < COMMAND_ROOM - 1)
		command[command_at++] = c;
}

static __noinline void command_more(const char *text)
{
	while (*text)
		command_letter(*text++);
}

static __noinline void command_is(const char *text)
{
	command_at = 0;
	command_more(text);
}

static __noinline void command_quoted(const char *text, u8 commas)
{
	command_letter('"');
	for (; *text; text++) {
		if (*text == '"' || *text == '\\' || (commas && *text == ','))
			command_letter('\\');
		command_letter(*text);
	}
	command_letter('"');
}

static __noinline void command_forget(void)
{
	u8 i;

	for (i = 0; i < COMMAND_ROOM - 1; i++)
		command[i] = 0;
	for (i = 0; i < LINE_ROOM - 1; i++)
		line[i] = 0;
	command_at = line_at = 0;
}

static __noinline void put_text(const char *text)
{
	while (*text)
		wifi_put((u8)*text++);
}

static __noinline u8 command_go(u8 what, u8 seconds)
{
	u8 tries, r = NET_LATE;

	command[command_at] = 0;
	for (tries = 0; tries < 20; tries++) {
		listen();
		says = 0;
		put_text(command);
		put_text("\r\n");
		r = wait_for(what, seconds);
		if (!(r & 128))
			return r;
		if (net_wait(30))                       /* it is still at the last one */
			return NET_STOPPED;
	}
	return NET_LATE;
}

static __noinline u8 say(const char *text, u8 seconds)
{
	command_is(text);
	return command_go(SAYS_OK, seconds);
}

/* ---- the module ---- */
static __noinline u8 wake(void)
{
	u8 i, r = NET_LATE;

	for (i = 0; i < 3; i++) {
		r = say("AT", 1);
		if (r == NET_OK || r == NET_STOPPED)
			return r;
	}
	put_text("+++");                                /* perhaps it takes all we say for something to send */
	if (net_wait(80))
		return NET_STOPPED;
	return say("AT", 2);
}

u8 net_start(void)
{
	u8 r;

	net_stop = net_places = net_fell = line_at = is_open = 0;
	net_heard = net_lost = coming = kept_in = kept_out = 0;
	net_said[0] = net_version[0] = 0;
	wifi_on();
	shown_at = wifi_clock();
	r = wake();
	if (r)
		return r;
	command_is("AT+RST");                           /* from the beginning, whatever it was at */
	if (command_go(SAYS_READY, 8) == NET_STOPPED)
		return NET_STOPPED;
	if (net_wait(30))
		return NET_STOPPED;
	r = wake();
	if (r)
		return r;
	say("ATE0", 2);
	say("AT+GMR", 3);
	say("AT+CWMODE_CUR=1", 5);
	say("AT+CIPMUX=0", 3);
	say("AT+CIPSSLSIZE=4096", 3);
	return net_stop ? NET_STOPPED : NET_OK;
}

u8 net_look(void)
{
	net_places = 0;
	return say("AT+CWLAP", 20);
}

static __noinline u8 join_once(const char *name, const char *password, u8 commas)
{
	u8 r;

	join_why = 0;
	command_is("AT+CWJAP_CUR=");
	command_quoted(name, commas);
	command_letter(',');
	command_quoted(password, commas);
	r = command_go(SAYS_OK, 40);
	command_forget();
	if (r != NET_NO)
		return r;
	if (join_why == 2)
		return NET_PASSWORD;
	return join_why == 3 ? NET_MISSING : NET_NO;
}

static __noinline u8 has_comma(const char *text)
{
	for (; *text; text++)
		if (*text == ',')
			return 1;
	return 0;
}

u8 net_join(const char *name, const char *password)
{
	u8 r = join_once(name, password, 0);

	if (r == NET_OK || r == NET_STOPPED)
		return r;
	if (has_comma(name) || has_comma(password))     /* its manual does not say whether a comma needs a \ */
		return join_once(name, password, 1);
	return r;
}

void net_leave(void)
{
	net_stop = 0;
	say("AT+CWQAP", 5);
}

/* What stands behind the first ":" of what it said last, without quotation marks. */
static __noinline void said_value(char *into, u8 room)
{
	const char *at = net_said;

	while (*at && *at != ':')
		at++;
	if (*at)
		at++;
	while (*at == '"' || *at == ' ')
		at++;
	copy(into, at, room);
	for (; *into; into++)
		if (*into == '"') {
			*into = 0;
			return;
		}
}

u8 net_time(char *into)
{
	u8 i, r, n;

	*into = 0;
	r = say("AT+CIPSNTPCFG=1,0,\"pool.ntp.org\",\"time.google.com\"", 5);
	for (i = 0; i < 12 && r != NET_STOPPED; i++) {
		if (net_wait(60))
			return NET_STOPPED;
		r = say("AT+CIPSNTPTIME?", 3);
		if (r || !begins(net_said, "+CIPSNTPTIME:"))
			continue;
		said_value(into, NET_SAID);
		for (n = 0; into[n]; n++)
			;
		if (n > 4 && into[n - 4] == '2')        /* not yet known, it is 1970 */
			return NET_OK;
	}
	*into = 0;
	return r == NET_OK ? NET_LATE : r;
}

u8 net_number(const char *host, char *into)
{
	u8 r;

	*into = 0;
	command_is("AT+CIPDOMAIN=");
	command_quoted(host, 0);
	r = command_go(SAYS_OK, 15);
	if (r)
		return r;
	if (!begins(net_said, "+CIPDOMAIN:"))
		return NET_NO;
	said_value(into, 16);
	return *into >= '0' && *into <= '9' ? NET_OK : NET_NO;
}

u8 net_check(u8 how)
{
	u8 r;

	command_is("AT+CIPSSLCCONF=");                  /* the manual spells it in two ways */
	command_letter((char)('0' + how));
	r = command_go(SAYS_OK, 4);
	if (r != NET_NO)
		return r;
	command_is("AT+CIPSSLCONF=");
	command_letter((char)('0' + how));
	return command_go(SAYS_OK, 4);
}

u8 net_trust(const char *pem)
{
	u8 r = say("AT+CASEND=0", 5);

	if (pem == NULL || r == NET_STOPPED)
		return r;
	command_is("AT+CASEND=1");
	r = command_go(SAYS_GO_ON, 5);
	if (r)
		return r;
	says = 0;
	put_text(pem);
	return wait_for(SAYS_OK, 8);
}

/* ---- a connection ---- */
u8 net_open(const char *host, const char *port)
{
	u8 r;

	kept_in = kept_out = net_lost = 0;
	is_open = 1;
	command_is("AT+CIPSTART=\"SSL\",");
	command_quoted(host, 0);
	command_letter(',');
	command_more(port);
	r = command_go(SAYS_OK, 45);
	if (r)
		is_open = 0;
	return r;
}

static __noinline u8 length_of(const char *text)
{
	u8 n = 0;

	while (text[n])
		n++;
	return n;
}

static __noinline void command_number(u8 n)
{
	if (n >= 100)
		command_letter((char)('0' + n / 100));
	if (n >= 10)
		command_letter((char)('0' + n / 10 % 10));
	command_letter((char)('0' + n % 10));
}

u8 net_send(const char *text)
{
	u8 r;

	if (!is_open)
		return NET_CLOSED;
	command_is("AT+CIPSEND=");
	command_number(length_of(text));
	r = command_go(SAYS_GO_ON, 8);
	if (r)
		return r;
	says = 0;
	put_text(text);
	return wait_for(SAYS_SENT, 20);
}

int net_byte(void)
{
	u8 b;

	if (kept_in == kept_out)                        /* (not at every byte: looking takes longer than a byte does to come) */
		listen();
	if (kept_in == kept_out)
		return -1;
	b = (u8)kept[kept_out];
	kept_out = (kept_out + 1) & (KEPT - 1);
	return b;
}

u8 net_open_still(void)
{
	return is_open || coming || kept_in != kept_out;
}

u8 net_line(char *into, u8 room, u8 seconds)
{
	u16 since = wifi_clock(), most = (u16)seconds * 60;
	u8  at = 0;
	int b;

	into[0] = 0;
	for (;;) {
		b = net_byte();
		if (b < 0) {
			if (!net_open_still())
				return NET_CLOSED;
			if (waits(0))
				return NET_STOPPED;
			if ((u16)(wifi_clock() - since) >= most)
				return NET_LATE;
			continue;
		}
		if (b == '\n')
			return NET_OK;
		if (b != '\r' && at < room - 1) {
			into[at++] = (char)b;
			into[at] = 0;
		}
	}
}

void net_close(void)
{
	say("AT+CIPCLOSE", 5);                          /* it says no if there is none */
	is_open = 0;
	coming = 0;
}
