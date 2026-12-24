#include "wifi.h"

#define AT_LOOKING      0               /* for the module, then for networks: at the next tick */
#define AT_NONE         1               /* there is no module */
#define AT_NETWORKS     2
#define AT_NAME         3
#define AT_PASSWORD     4
#define AT_CHECKS       5               /* at the next tick */
#define AT_END          6
static u8 at;

/* ---- the checks ---- */
#define IT_ANSWERS      0
#define IT_JOINS        1
#define IT_KNOWS_TIME   2
#define IT_SENDS        3
#define IT_FETCHES      4
#define IT_TRUSTS       5
#define IT_REFUSES      6
#define IT_MINDS_NAMES  7
#define IT_IS_FAST      8
#define CHECKS          9

#define NOT_YET         0
#define NOW             1
#define YES             2
#define NO              3
#define UNKNOWN         4

static const char *const check_name[CHECKS] = {
	"The Wi-Fi module answers", "It joins the Wi-Fi", "It fetches the time",
	"Encrypted, to where letters are sent", "Encrypted, to where letters are fetched",
	"It accepts Google's certificate", "It refuses a false certificate", "It refuses a certificate with another name",
	"It fetches a page, and nothing is lost"
};
static const char *const how_name[5] = { "not tried", "...", "yes", "NO", "not known" };
static u8   how[CHECKS], took[CHECKS];
#define DETAIL          64
static char detail[CHECKS][DETAIL];
static u8   check_now;
static u16  began;

static char wifi_name[NET_NAME_MAX + 1], wifi_pass[NET_PASS_MAX + 1], reply[220], number_of[16];
static char home_is[PATH_MAX_LEN];
static u8   chosen, saved, pass_tried;

/* ---- small things ---- */
static __noinline void put(char *to, const char *from, u8 room)
{
	while (--room && *from)
		*to++ = *from++;
	*to = 0;
}

static __noinline void more(char *to, const char *from, u8 room)
{
	while (*to) {
		to++;
		room--;
	}
	put(to, from, room);
}

static __noinline u8 has(const char *text, const char *word)
{
	u8 i;

	for (; *text; text++) {
		for (i = 0; word[i] && text[i] == word[i]; i++)
			;
		if (!word[i])
			return 1;
	}
	return 0;
}

static __noinline void wipe(char *text, u8 room)
{
	while (room--)
		text[room] = 0;
}

/* ---- the screens ---- */
#define PAPER           INK(C_INK, C_WHITE)
#define FAINT           INK(C_DIM, C_WHITE)

static __noinline void page(void)
{
	clear_rows(3, ROWS);
	title_bar("Wi-Fi Test");
}

static __noinline void paper(u8 y, u8 height)
{
	ui_box(4, y, 72, height, C_WHITE);
	ui_shadow(4, y, 72, height);
}

static __noinline void check_row(u8 i)
{
	u8 y = (u8)(6 + i * 4), k = how[i];
	u8 colour = k == YES ? INK(C_GREEN, C_WHITE) : k == NO ? INK(C_RED, C_WHITE) : k == NOT_YET ? FAINT : INK(C_BLUE, C_WHITE);

	plat_fill(6, y, ' ', 68, PAPER);
	plat_fill(6, (u8)(y + 2), ' ', 68, PAPER);
	plat_fill(6, y, k == NOT_YET ? G_RING : G_DOT, 1, colour);
	ui_text(9, y, check_name[i], k == NOT_YET ? FAINT : PAPER);
	ui_text(55, y, how_name[k], colour);
	if (k > NOW) {
		number(66, y, took[i], FAINT);
		ui_text(70, y, "s", FAINT);
	}
	ui_text(9, (u8)(y + 2), detail[i], FAINT);
}

static __noinline void checks_page(void)
{
	u8 i;

	page();
	paper(4, 38);
	for (i = 0; i < CHECKS; i++)
		check_row(i);
	hint(1, "RUN STOP", "Stop");
}

void net_waits(void)                            /* so that one sees it is still at it */
{
	u16 s;

	if (at != AT_CHECKS || how[check_now] != NOW)
		return;
	s = (net_now() - began) / 60;
	plat_fill(66, (u8)(6 + check_now * 4), ' ', 4, FAINT);
	number(66, (u8)(6 + check_now * 4), s, FAINT);
}

/* ---- the report: a small text file next to the program ---- */
static __noinline void report_words(const char *words)
{
	if (saved)
		saved = plat_write(words, text_length(words));
}

static __noinline void report_line(const char *what, const char *value)
{
	report_words(what);
	report_words(": ");
	if (*value)
		report_words(value);
	report_words("\n");
}

static __noinline void report_check(u8 i)
{
	report_words(check_name[i]);
	report_line("", how_name[how[i]]);
	if (how[i] <= NOW)
		return;
	report_words("    ");
	report_words(digits(took[i]));
	report_words(" s");
	if (*detail[i]) {
		report_words(". ");
		report_words(detail[i]);
	}
	report_words("\n");
}

static const char *verdict[3];

static __noinline void report_save(void)
{
	char path[PATH_MAX_LEN];
	u8 i;

	put(path, home_is, PATH_MAX_LEN);
	more(path, "/report.txt", PATH_MAX_LEN);
	saved = plat_create(path);
	if (!saved)
		return;
	report_words("Wi-Fi Test 1\n");
	report_line("Firmware", net_version);
	report_line("Bytes heard", digits(net_heard));
	report_line("Control register", digits(wifi_ctrl_was));
	if (how[IT_ANSWERS] != YES)
		report_line("Said last", net_said);
	for (i = 0; i < CHECKS; i++)
		report_check(i);
	for (i = 0; i < 3; i++)
		if (verdict[i])
			report_line("So", verdict[i]);
	plat_shut();
}

/* ---- what it comes to ---- */
static __noinline void judge(void)
{
	verdict[0] = verdict[1] = verdict[2] = NULL;
	if (how[IT_JOINS] != YES) {
		verdict[0] = "It did not come as far as the internet.";
		return;
	}
	if (how[IT_SENDS] != YES || how[IT_FETCHES] != YES) {
		verdict[0] = "Post cannot reach Gmail with this module as it is.";
		verdict[1] = "Next: newer firmware for the module.";
		return;
	}
	verdict[0] = "Letters can be sent and fetched, encrypted.";
	if (how[IT_TRUSTS] != YES || how[IT_REFUSES] != YES)
		verdict[1] = "But whom it talks to is not certain: see the certificates.";
	else if (how[IT_MINDS_NAMES] != YES)
		verdict[1] = "But it is not shown that it compares names: Post must be careful there.";
	else
		verdict[1] = "And it makes sure whom it talks to.";
	if (how[IT_IS_FAST] != YES)
		verdict[2] = "Something was lost or did not come: fetch in small pieces.";
}

static __noinline void end_page(void)
{
	u8 i;

	checks_page();
	paper(44, 11);
	for (i = 0; i < 3; i++)
		if (verdict[i])
			ui_text(6, (u8)(46 + i * 2), verdict[i], PAPER);
	ui_text(6, 52, saved ? "This is on the card too: report.txt, next to the program." : "It could not be written to the card.", FAINT);
	clear_rows(HINT_ROW, (u8)(HINT_ROW + 1));
	i = hint(1, "RETURN", "Once more");
	hint(i, "RUN STOP", "Back to Forge");
}

static __noinline void finish(void)
{
	judge();
	report_save();
	at = AT_END;
	end_page();
}

/* ---- doing them ---- */
static __noinline void check_begin(u8 i)
{
	check_now = i;
	how[i] = NOW;
	detail[i][0] = 0;
	began = net_now();
	check_row(i);
}

static __noinline void check_end(u8 result)
{
	u16 s = (net_now() - began + 30) / 60;

	how[check_now] = result;
	took[check_now] = s > 255 ? 255 : (u8)s;
	check_row(check_now);
}

static __noinline void say_detail(const char *text)
{
	put(detail[check_now], text, DETAIL);
}

static __noinline void why(u8 r)                /* what a "no" was */
{
	if (net_fell)
		say_detail("The module started again by itself");
	else if (r == NET_LATE)
		say_detail("No answer in time");
	else if (r == NET_PASSWORD)
		say_detail("The password is wrong");
	else if (r == NET_MISSING)
		say_detail("There is no network of that name");
	else if (r == NET_STOPPED)
		say_detail("Stopped");
	else if (r == NET_CLOSED)
		say_detail("The other side ended it");
	else
		say_detail("It said no");
}

static __noinline u8 on_feet(void)              /* after a fall: from the beginning, and join again */
{
	if (net_stop)
		return 0;
	if (!net_fell)
		return 1;
	if (net_start())
		return 0;
	return net_join(wifi_name, wifi_pass) == NET_OK;
}

static __noinline u8 check_join(void)
{
	u8 r;

	check_begin(IT_JOINS);
	r = net_join(wifi_name, wifi_pass);
	if (r) {
		why(r);
		check_end(NO);
		return r;
	}
	check_end(YES);
	return NET_OK;
}

static __noinline void check_time(void)
{
	char now[NET_SAID];
	u8 r;

	check_begin(IT_KNOWS_TIME);
	r = net_time(now);
	if (r)
		why(r);
	else
		say_detail(now);
	check_end(r ? NO : YES);
}

static __noinline void greeting(void)          /* without " from <our own address>": the report may be shown to others */
{
	char *d = detail[check_now];

	say_detail(reply);
	for (; *d; d++)
		if (d[0] == ' ' && d[1] == 'f' && d[2] == 'r' && d[3] == 'o' && d[4] == 'm' && d[5] == ' ') {
			*d = 0;
			return;
		}
}

/* A mail server: it greets, says how one signs in, and is left again.  Nobody signs in. */
static __noinline u8 mail_talk(const char *greets, const char *ask, const char *last, const char *signs, const char *bye)
{
	u8 r = net_line(reply, sizeof(reply), 20), n, found = 0;

	if (r)
		return r;
	greeting();
	if (!has(reply, greets))
		return NET_NO;
	r = net_send(ask);
	if (r)
		return r;
	for (n = 0; n < 30; n++) {
		r = net_line(reply, sizeof(reply), 15);
		if (r)
			return r;
		if (has(reply, signs))
			found = 1;
		if (reply[0] == last[0] && reply[1] == last[1] && (last[2] == 0 || (reply[2] == last[2] && reply[3] == last[3])))
			break;
	}
	net_send(bye);
	if (!found)
		say_detail("It does not take a password");
	return found ? NET_OK : NET_NO;
}

static __noinline void check_mail(u8 which)
{
	u8 r;

	if (!on_feet())
		return;
	check_begin(which);
	r = net_open(which == IT_SENDS ? "smtp.gmail.com" : "imap.gmail.com", which == IT_SENDS ? "465" : "993");
	if (r)
		why(r);
	else {
		r = which == IT_SENDS ? mail_talk("220", "EHLO [127.0.0.1]\r\n", "250 ", "AUTH", "QUIT\r\n")
			: mail_talk("* OK", "a CAPABILITY\r\n", "a ", "AUTH=PLAIN", "b LOGOUT\r\n");
		if (r && !*detail[which])
			why(r);
	}
	check_end(r ? NO : YES);
	if (!net_fell)
		net_close();
}

static __noinline u8 opens(const char *host, const char *port)
{
	u8 r = net_open(host, port);

	if (!net_fell)
		net_close();
	return r;
}

static __noinline u8 trust_one(const char *pem)
{
	u8 r = net_trust(pem);

	if (r)
		return r;
	r = net_check(2);
	if (r)
		return r;
	return opens("smtp.gmail.com", "465");
}

static __noinline void check_trust(void)
{
	u8 r;

	if (how[IT_SENDS] != YES || !on_feet())
		return;
	check_begin(IT_TRUSTS);
	r = trust_one(root_rsa);
	if (r == NET_OK)
		say_detail("With Google's root R1");
	else if (!net_stop && on_feet()) {
		r = trust_one(root_curve);
		if (r == NET_OK)
			say_detail("With Google's root R4");
	}
	if (r) {
		why(r);
		if (r == NET_NO && !net_fell && net_check(2) == NET_NO)
			say_detail("It has no such command: firmware before 1.0.5.1");
	}
	check_end(r ? NO : YES);
}

/* Refusing means something only if it does connect when it is not to look at the certificate. */
static __noinline u8 refuses(const char *host, const char *port)
{
	if (!on_feet() || net_check(0))
		return UNKNOWN;
	if (opens(host, port)) {
		say_detail("It does not connect there at all");
		return UNKNOWN;
	}
	if (!on_feet() || net_check(2))
		return UNKNOWN;
	switch (opens(host, port)) {
	case NET_OK:
		say_detail("It connects all the same");
		return NO;
	case NET_NO:
		if (net_fell)
			break;
		return YES;
	}
	why(NET_LATE);
	return UNKNOWN;
}

static __noinline void check_refuses(void)
{
	if (how[IT_TRUSTS] != YES || !on_feet())
		return;
	check_begin(IT_REFUSES);
	check_end(refuses("self-signed.badssl.com", "443"));
}

static __noinline void check_names(void)
{
	u8 r;

	if (how[IT_TRUSTS] != YES || !on_feet())
		return;
	check_begin(IT_MINDS_NAMES);
	r = net_number("smtp.gmail.com", number_of);    /* asked for by number, the certificate has another name on it */
	if (r) {
		why(r);
		check_end(UNKNOWN);
		return;
	}
	check_end(refuses(number_of, "465"));
}

/* A page of some 12 KB: how long it is, it says itself. */
static u16 page_long, page_came;

static __noinline u16 length_said(const char *text)
{
	u16 n = 0;
	u8 i;

	for (i = 0; i < 15; i++)
		if ((text[i] | 32) != ("content-length:"[i] | 32))
			return 0;
	while (text[i] == ' ')
		i++;
	for (; text[i] >= '0' && text[i] <= '9'; i++)
		n = n * 10 + (u16)(text[i] - '0');
	return n;
}

static __noinline u8 page_head(void)
{
	u8 r, n;
	u16 said;

	page_long = 0;
	for (n = 0; n < 60; n++) {
		r = net_line(reply, sizeof(reply), 20);
		if (r)
			return r;
		if (!*reply)
			return page_long ? NET_OK : NET_NO;
		said = length_said(reply);
		if (said)
			page_long = said;
	}
	return NET_NO;
}

static __noinline u8 page_body(void)
{
	u16 heard = net_now();
	u8 n;

	page_came = 0;
	while (page_came < page_long) {
		if (net_byte() >= 0) {
			page_came++;
			heard = net_now();
			continue;
		}
		if (!net_open_still())
			return NET_CLOSED;
		n = net_wait(1);
		if (n)
			return n;
		if ((u16)(net_now() - heard) > 600)
			return NET_LATE;
	}
	return NET_OK;
}

static __noinline void page_detail(u16 since)
{
	u16 tenths = (net_now() - since) / 6;

	say_detail(digits(page_came));
	more(detail[IT_IS_FAST], " of ", DETAIL);
	more(detail[IT_IS_FAST], digits(page_long), DETAIL);
	more(detail[IT_IS_FAST], " bytes in ", DETAIL);
	more(detail[IT_IS_FAST], digits(tenths / 10), DETAIL);
	more(detail[IT_IS_FAST], ".", DETAIL);
	more(detail[IT_IS_FAST], digits(tenths % 10), DETAIL);
	more(detail[IT_IS_FAST], " s. Lost on the K2: ", DETAIL);
	more(detail[IT_IS_FAST], digits(net_lost), DETAIL);
}

static __noinline void check_speed(void)
{
	u8 r;
	u16 since;

	if (how[IT_SENDS] != YES || !on_feet())
		return;
	check_begin(IT_IS_FAST);
	net_check(0);
	r = net_open("www.google.com", "443");
	if (r == NET_OK)
		r = net_send("GET /robots.txt HTTP/1.1\r\nHost: www.google.com\r\nConnection: close\r\n\r\n");
	if (r == NET_OK)
		r = page_head();
	if (r)
		why(r);
	else {
		since = net_now();
		r = page_body();
		page_detail(since);
	}
	check_end(r || net_lost ? NO : YES);
	if (!net_fell)
		net_close();
}

static __noinline void leave_clean(void)        /* the module keeps these two when it is off: not after a test */
{
	net_stop = 0;
	if (net_fell && net_start())
		return;
	net_check(0);
	net_trust(NULL);
	net_leave();
}

static __noinline void do_checks(void)
{
	u8 r = check_join();

	if (r == NET_PASSWORD && !pass_tried) {         /* the most likely thing to go wrong: say it, and ask again */
		pass_tried = 1;
		return;
	}
	if (r == NET_OK) {
		check_time();
		check_mail(IT_SENDS);
		check_mail(IT_FETCHES);
		check_trust();
		check_refuses();
		check_names();
		check_speed();
	}
	leave_clean();
	wipe(wifi_pass, sizeof(wifi_pass));
	finish();
}

/* ---- which network ---- */
static __noinline void networks_page(void)
{
	u8 i;

	page();
	centre(8, "Which Wi-Fi is yours?", INK(C_INK, C_CLEAR));
	menu_box((u8)(net_places + 1));
	for (i = 0; i < net_places; i++)
		menu_row(i, i == chosen, net_place[i].name, NULL);
	menu_row(net_places, chosen == net_places, "Another: type its name", NULL);
	hint(hint(1, "RETURN", "This one"), "RUN STOP", "Back to Forge");
}

static __noinline char *typed(void)
{
	return at == AT_NAME ? wifi_name : wifi_pass;
}

static __noinline void type_line(void)
{
	const char *text = typed();
	u8 n = text_length(text);

	plat_fill(6, 22, ' ', 68, INK(C_INK, C_PALE));
	ui_text(7, 22, text, INK(C_INK, C_PALE));
	plat_fill((u8)(7 + n), 22, G_FULL, 1, INK(C_BLUE, C_PALE));
}

static __noinline void type_page(void)
{
	page();
	paper(14, 17);
	ui_text(6, 17, at == AT_NAME ? "The Wi-Fi's name" : "The password for", PAPER);
	if (at == AT_PASSWORD)
		ui_text(23, 17, wifi_name, INK(C_BLUE, C_WHITE));
	plat_fill(6, 21, ' ', 68, INK(C_INK, C_PALE));
	plat_fill(6, 23, ' ', 68, INK(C_INK, C_PALE));
	type_line();
	if (at == AT_PASSWORD)
		ui_text(6, 27, pass_tried ? "That one was wrong. Once more, please: capitals matter."
			: "It is forgotten when the test is over, and written nowhere.", pass_tried ? INK(C_RED, C_WHITE) : FAINT);
	hint(hint(1, "RETURN", "Go on"), "RUN STOP", "Back");
}

static __noinline void go_to(u8 where)
{
	at = where;
	if (at == AT_NETWORKS)
		networks_page();
	else if (at == AT_NAME || at == AT_PASSWORD)
		type_page();
	else if (at == AT_CHECKS)
		checks_page();
}

static __noinline void looking_page(void)
{
	page();
	centre(26, "Looking for the Wi-Fi ...", INK(C_INK, C_CLEAR));
	hint(1, "RUN STOP", "Stop");
	at = AT_LOOKING;
}

static __noinline void none_page(void)
{
	at = AT_NONE;
	page();
	paper(18, 15);
	ui_text(6, 21, "The Wi-Fi module does not answer.", PAPER);
	ui_text(6, 24, "Bytes heard from it:", FAINT);
	number(27, 24, net_heard, FAINT);
	ui_text(6, 27, saved ? "This is on the card too: report.txt, next to the program." : "It could not be written to the card.", FAINT);
	hint(hint(1, "RETURN", "Once more"), "RUN STOP", "Back to Forge");
}

static __noinline void look(void)
{
	u8 i, r;

	for (i = 0; i < CHECKS; i++) {
		how[i] = NOT_YET;
		detail[i][0] = 0;
	}
	check_now = IT_ANSWERS;
	pass_tried = 0;
	r = net_start();
	began = 0;
	took[0] = (u8)(net_now() / 60);
	how[0] = r ? NO : YES;
	put(detail[0], net_version, DETAIL);
	if (r) {
		judge();
		verdict[0] = "The Wi-Fi module does not answer.";
		report_save();
		none_page();
		return;
	}
	net_look();
	chosen = 0;
	go_to(AT_NETWORKS);
}

/* ---- the program ---- */
void prog_start(const char *home, u16 seed)
{
	(void)seed;
	family.now = KID_NONE;
	put(home_is, home, PATH_MAX_LEN);
	wipe(wifi_name, sizeof(wifi_name));
	wipe(wifi_pass, sizeof(wifi_pass));
	saved = 0;
	looking_page();
}

void prog_tick(void)
{
	if (at == AT_LOOKING)
		look();
	else if (at == AT_CHECKS) {
		do_checks();
		if (at == AT_CHECKS) {                  /* the password was wrong */
			wipe(wifi_pass, sizeof(wifi_pass));
			how[IT_JOINS] = NOT_YET;
			go_to(AT_PASSWORD);
		}
	}
}

static __noinline u8 network_key(u8 key)
{
	if (leaves(key))
		return KIT_LEAVE;
	if (key == KEY_ENTER) {
		if (chosen == net_places) {
			go_to(AT_NAME);
			return KIT_STAY;
		}
		put(wifi_name, net_place[chosen].name, sizeof(wifi_name));
		go_to(net_place[chosen].open ? AT_CHECKS : AT_PASSWORD);
		return KIT_STAY;
	}
	key = menu_move(chosen, (u8)(net_places + 1), key);
	if (key != chosen) {
		chosen = key;
		networks_page();
	}
	return KIT_STAY;
}

static __noinline void type_key(u8 key)
{
	char *text = typed();
	u8 n = text_length(text), most = at == AT_NAME ? NET_NAME_MAX : NET_PASS_MAX;

	if (leaves(key)) {
		wipe(wifi_pass, sizeof(wifi_pass));
		go_to(AT_NETWORKS);
		return;
	}
	if (key == KEY_ENTER) {
		if (n || at == AT_PASSWORD)
			go_to(at == AT_NAME ? AT_PASSWORD : AT_CHECKS);
		return;
	}
	if ((key == KEY_BACKSPACE || key == KEY_DELETE) && n)
		text[n - 1] = 0;
	else if (key >= ' ' && key <= '~' && n < most) {
		text[n] = (char)key;
		text[n + 1] = 0;
	} else
		return;
	type_line();
}

u8 prog_key(u8 key)
{
	switch (at) {
	case AT_NETWORKS:
		return network_key(key);
	case AT_NAME:
	case AT_PASSWORD:
		type_key(key);
		break;
	case AT_NONE:
	case AT_END:
		if (leaves(key))
			return KIT_LEAVE;
		if (key == KEY_ENTER)
			looking_page();
		break;
	}
	return KIT_STAY;
}
