/* Wi-Fi Test and the kit's network, against a pretend module.  tests/wifi_sim.py does it with the K2's own program. */
#include "check.h"
#include "plat_host.h"
#include "../programs/wifi/wifi.c"
#include "../programs/kit/net.c"
#include "../programs/kit/kit.c"

#include <stdlib.h>
#include <string.h>

void kit_tune(u8 which) { (void)which; }

/* ---- the pretend module ---- */
static struct
{
	int silent, noise, old, echo_stays, no_wifi, slow, dribble;
	int plain_no;                           /* its encryption is too old: no connection at all */
	int trusts_all, ignores_names, falls_at;        /* falls_at: restarts at this connection */
	int busy, stops_in_page, commas_too;
} bad;
static char out[1 << 17], in[4096];
static int  out_in, out_out, in_at, mode, root, sending, connections, open_to, pem, echo, joined, gives;
static unsigned long calls;
static char passwords_seen[256];

static void says_more(const char *text)
{
	while (*text)
		out[out_in++] = *text++;
}

static void data(const char *text)              /* in pieces, as it comes */
{
	int n = (int)strlen(text), piece;
	char head[24];

	while (n) {
		piece = n > 1460 ? 1460 : n > 7 && bad.dribble ? 7 : n;
		snprintf(head, sizeof head, "\r\n+IPD,%d:", piece);
		says_more(head);
		memcpy(out + out_in, text, (size_t)piece);
		out_in += piece;
		text += piece;
		n -= piece;
	}
}

static int trusted(const char *host)
{
	if (mode != 2)
		return 1;
	if (bad.trusts_all)
		return 1;
	if (!root || strstr(host, "badssl"))
		return 0;
	return host[0] > '9' || bad.ignores_names;
}

static void boots(void)
{
	echo = 1;
	joined = open_to = sending = pem = 0;
	says_more("\r\n\r\n\001\377garbled\200ready\r\nWIFI DISCONNECT\r\n");
}

static void sent(const char *text)
{
	static char page[13000];
	int i;

	if (!strncmp(text, "EHLO", 4))
		data("250-smtp.gmail.com at your service\r\n250-SIZE 35882577\r\n250-AUTH LOGIN PLAIN XOAUTH2\r\n250 SMTPUTF8\r\n");
	else if (!strncmp(text, "a CAPA", 6))
		data("* CAPABILITY IMAP4rev1 UNSELECT IDLE NAMESPACE QUOTA ID XLIST CHILDREN X-GM-EXT-1 XYZZY SASL-IR AUTH=XOAUTH2 AUTH=PLAIN AUTH=PLAIN-CLIENTTOKEN\r\na OK Thats all she wrote!\r\n");
	else if (!strncmp(text, "GET ", 4)) {
		i = snprintf(page, sizeof page, "HTTP/1.1 200 OK\r\nVary: Accept-Encoding\r\nContent-Length: 12526\r\nX: ");
		memset(page + i, 'x', 200);
		i += 200;
		i += snprintf(page + i, 9, "\r\n\r\n");
		gives = bad.stops_in_page ? 5000 : 12526;
		for (; gives; gives--)
			page[i++] = "User-agent: *\nDisallow: +IPD,5:>\r\nOK\r\n"[gives % 38];
		page[i] = 0;
		data(page);
		says_more("CLOSED\r\n");
		open_to = 0;
	} else {
		data("bye\r\n");
		says_more("CLOSED\r\n");
		open_to = 0;
	}
}

static int is(const char *with) { return !strncmp(in, with, strlen(with)); }

static void told(void)
{
	char host[80] = "";

	if (echo) {
		says_more(in);
		says_more("\r\n");
	}
	if (bad.busy && !(calls % 3)) {
		says_more("busy p...\r\n");
		return;
	}
	if (!strcmp(in, "AT") || is("AT+CWMODE_CUR=1") || is("AT+CIPMUX=0") || is("AT+CIPSSLSIZE=4096") || is("AT+CIPSNTPCFG=1,0,"))
		;
	else if (is("ATE0"))
		echo = bad.echo_stays;
	else if (is("AT+RST")) {
		says_more("\r\nOK\r\n");
		boots();
		return;
	} else if (is("AT+GMR"))
		says_more(bad.old ? "AT version:1.0.4.1(Jun 6 2019)\r\n" : "AT version:1.1.1.7(Jun 6 2021 10:12:13)\r\nSDK version:3.2.0(a0ffff9f)\r\ncompile time:Jun 6 2021\r\n");
	else if (is("AT+CWLAP") && !bad.no_wifi)
		says_more("+CWLAP:(3,\"Neighbour\",-81,\"00:08:dc:6a:46:2e\",1,1)\r\n+CWLAP:(4,\"Our \"home\", up\",-42,\"00:08:dc:6a:46:2e\",1,1)\r\n"
			"+CWLAP:(0,\"Cafe\",-70,\"00:08:dc:6a:46:2e\",1,1)\r\n+CWLAP:(3,\"\",-30,\"00:08:dc:6a:46:2e\",1,1)\r\n+CWLAP:(3,\"Neighbour\",-60,\"00:08:dc:6a:46:2f\",1,1)\r\n"
			"+CWLAP:(3,\"a\",-90,\"x\",1,1)\r\n+CWLAP:(3,\"b\",-91,\"x\",1,1)\r\n+CWLAP:(3,\"c\",-92,\"x\",1,1)\r\n+CWLAP:(3,\"d\",-93,\"x\",1,1)\r\n+CWLAP:(3,\"e\",-94,\"x\",1,1)\r\n"
			"+CWLAP:(3,\"f\",-95,\"x\",1,1)\r\n+CWLAP:(3,\"g\",-41,\"x\",1,1)\r\n+CWLAP:(3,\"broken");
	else if (is("AT+CWJAP_CUR=")) {
		strcpy(passwords_seen, in + 13);
		if (strcmp(in + 13, bad.commas_too ? "\"Our \\\"home\\\"\\, up\",\"pass\\\\word 1\\,\"" : "\"Our \\\"home\\\", up\",\"pass\\\\word 1,\"")
		    && strcmp(in + 13, "\"Cafe\",\"\"")) {
			says_more(strstr(in, "Hidden") ? "+CWJAP_CUR:3\r\n\r\nFAIL\r\n" : "WIFI DISCONNECT\r\n+CWJAP_CUR:2\r\n\r\nFAIL\r\n");
			return;
		}
		says_more("WIFI CONNECTED\r\nWIFI GOT IP\r\n");
		joined = 1;
	} else if (is("AT+CIPSNTPTIME?"))
		says_more(calls % 2 ? "+CIPSNTPTIME:Thu Jan  1 00:00:00 1970\r\n" : "+CIPSNTPTIME:Thu Dec 24 21:03:03 2026\r\n");
	else if (is("AT+CIPDOMAIN="))
		says_more("+CIPDOMAIN:\"142.251.127.108\"\r\n");
	else if (is("AT+CIPSSLCONF=") && !bad.old)
		mode = in[14] - '0';
	else if (is("AT+CASEND=0") && !bad.old)
		root = 0;
	else if (is("AT+CASEND=1") && !bad.old) {
		pem = 1;
		in_at = 0;
		says_more("\r\n> ");
		return;
	} else if (is("AT+CIPSTART=\"SSL\",\"")) {
		sscanf(in + 19, "%79[^\"]", host);
		if (++connections == bad.falls_at) {
			boots();
			return;
		}
		if (!joined || bad.plain_no || !trusted(host)) {
			says_more("\r\nERROR\r\nCLOSED\r\n");
			return;
		}
		open_to = 1;
		says_more("CONNECT\r\n\r\nOK\r\n");
		if (strstr(in, ",465"))
			data("220 smtp.gmail.com ESMTP a1-20020a gsmtp\r\n");
		if (strstr(in, ",993"))
			data("* OK Gimap ready for requests from 1.2.3.4 a1mb\r\n");
		return;
	} else if (is("AT+CIPSEND=") && open_to) {
		sending = atoi(in + 11);
		says_more("\r\nOK\r\n> ");
		return;
	} else if (is("AT+CIPCLOSE") && open_to) {
		open_to = 0;
		says_more("CLOSED\r\n");
	} else if (is("AT+CWQAP"))
		joined = 0;
	else {
		says_more("\r\nERROR\r\n");
		return;
	}
	says_more("\r\nOK\r\n");
}

/* ---- its wires ---- */
u8 wifi_ctrl_was;
void wifi_on(void) { }

u8 wifi_waiting(void)
{
	if (bad.noise)
		return (u8)(rand() % 40);
	if (bad.slow && rand() % bad.slow)
		return 0;
	return out_in - out_out > 255 ? 255 : (u8)(out_in - out_out);
}

u8 wifi_get(void)
{
	if (bad.noise)
		return (u8)("OK\r\nERROR+IPD,>:\"5 -(),#"[rand() % 24] ^ (rand() % 9 ? 0 : rand()));
	return (u8)out[out_out++];
}

void wifi_put(u8 b)
{
	if (bad.silent || bad.noise)
		return;
	if (out_out == out_in)
		out_out = out_in = 0;
	if (in_at > 4000)
		in_at = 0;
	in[in_at++] = (char)b;
	in[in_at] = 0;
	if (pem) {
		if (strstr(in, "-----END CERTIFICATE-----\n")) {
			root = strncmp(in, root_rsa, 200) ? 0 : 1;
			pem = in_at = 0;
			says_more("\r\nOK\r\n");
		}
	} else if (sending) {
		if (in_at == sending) {
			sending = in_at = 0;
			says_more("\r\nRecv 20 bytes\r\n\r\nSEND OK\r\n");
			sent(in);
		}
	} else if (b == '\n') {
		in[in_at - 2] = 0;
		in_at = 0;
		calls++;
		if (*in)
			told();
	}
}

static unsigned long clock_calls;
u16 wifi_clock(void) { return (u16)(clock_calls++ / 40); }

/* ---- the program ---- */
static const struct host_file card[] = { { "/Applications", 1, 0 }, { "/Applications/Wi-Fi Test", 1, 0 }, { 0, 0, 0 } };
#define ENTER   "\015"
#define DOWN    "\016"
#define BREAK   "\003"
static void keys(const char *k) { for (; *k; k++) prog_key((u8)*k); }

static void begins_new(void)
{
	out_in = out_out = in_at = mode = root = connections = open_to = pem = sending = joined = 0;
	echo = 1;
	host_clear();
	host_forget_files();
	prog_start("/Applications/Wi-Fi Test", 1);
	CHECK(host_sees("Looking for the Wi-Fi"));
	prog_tick();
}

static const char *report(void)
{
	const char *r = host_file_text("/Applications/Wi-Fi Test/report.txt");
	return r ? r : "";
}

static void run(const char *password)           /* our own network is the second in strength */
{
	begins_new();
	CHECK(at == AT_NETWORKS);
	keys(DOWN ENTER);
	CHECK(at == AT_PASSWORD && !strcmp(wifi_name, "Our \"home\", up"));
	keys(password);
	keys(ENTER);
	prog_tick();
}

static int all(const char *wanted)              /* y n ? and - for each check */
{
	int i;

	for (i = 0; i < CHECKS; i++)
		if ("-.yn?"[how[i]] != wanted[i]) {
			printf("  check %d (%s) is %s, not %c: %s\n", i, check_name[i], how_name[how[i]], wanted[i], detail[i]);
			return 0;
		}
	return 1;
}

#define PASS    "pass\\word 1,"

int main(int argc, char **argv)
{
	int i;
	(void)argv;
	host_card = card;

	run(PASS);
	CHECK(at == AT_END && all("yyyyyyyyy"));
	CHECK(host_sees("And it makes sure whom it talks to."));
	CHECK(strstr(report(), "12526 of 12526") && strstr(report(), "Firmware: 1.1.1.7") && strstr(report(), "Thu Dec 24 21:03:03 2026"));
	CHECK(!strstr(report(), "1.2.3.4") && strstr(report(), "Gimap ready for requests\n"));
	CHECK(!strstr(report(), "word 1") && !strstr(report(), "home") && !*wifi_pass && !strstr(net_said, "word 1"));
	for (i = 0; i < COMMAND_ROOM; i++)
		CHECK(strncmp(command + i, "word", 4) != 0);
	CHECK(mode == 0 && !root && !joined);           /* the module is left as it was */
	CHECK(net_places == NET_NAMES && !strcmp(net_place[0].name, "g") && !strcmp(net_place[2].name, "Neighbour") && net_place[2].weak == 60);
	CHECK(net_place[3].open && !strcmp(net_place[7].name, "d"));
	if (argc > 1) {
		host_picture("build/wifi-end.ppm");
		begins_new();
		host_picture("build/wifi-networks.ppm");
		keys(DOWN ENTER "correct horse");
		host_picture("build/wifi-password.ppm");
	}

	/* a wrong password: once more, and then it is said */
	run("wrong");
	CHECK(at == AT_PASSWORD && host_sees("That one was wrong") && !*wifi_pass);
	keys(PASS ENTER);
	prog_tick();
	CHECK(all("yyyyyyyyy"));
	run("wrong");
	keys("wrong" ENTER);
	prog_tick();
	CHECK(at == AT_END && all("yn-------") && host_sees("The password is wrong"));
	keys(ENTER);
	CHECK(at == AT_LOOKING);

	/* a name that is typed, and a network without a password */
	begins_new();
	for (i = 0; i < 8; i++)
		keys(DOWN);
	keys(ENTER "Hiddem\bn" ENTER ENTER);
	prog_tick();
	CHECK(all("yn-------") && host_sees("no network of that name"));
	begins_new();
	keys(DOWN DOWN DOWN ENTER);
	prog_tick();
	CHECK(all("yyyyyyyyy"));

	/* modules that are worse */
#define WITH(what, value, wanted) do { memset(&bad, 0, sizeof bad); bad.what = value; run(PASS); CHECK(all(wanted)); CHECK(at == AT_END); } while (0)
	WITH(dribble, 1, "yyyyyyyyy");
	WITH(slow, 20, "yyyyyyyyy");
	WITH(echo_stays, 1, "yyyyyyyyy");
	CHECK(!strstr(net_said, "word"));
	WITH(busy, 1, "yyyyyyyyy");
	WITH(commas_too, 1, "yyyyyyyyy");
	WITH(plain_no, 1, "yyynn----");
	CHECK(host_sees("Post cannot reach Gmail") && host_sees("newer firmware"));
	WITH(old, 1, "yyyyyn--y");
	CHECK(host_sees("firmware before 1.0.5.1") && host_sees("not certain"));
	WITH(trusts_all, 1, "yyyyyynny");
	WITH(ignores_names, 1, "yyyyyyyny");
	CHECK(host_sees("Post must be careful there") && host_sees("It connects all the same"));
	WITH(stops_in_page, 1, "yyyyyyyyn");
	CHECK(host_sees("5000 of 12526") && host_sees("fetch in small pieces"));
	WITH(falls_at, 1, "yyyny----");
	CHECK(host_sees("started again by itself"));
	WITH(falls_at, 2, "yyyynyyyy");
	WITH(falls_at, 5, "yyyyyy?yy");
	WITH(falls_at, 8, "yyyyyyyyn");

	/* none, and one that talks nonsense */
	memset(&bad, 0, sizeof bad);
	bad.silent = 1;
	begins_new();
	CHECK(at == AT_NONE && host_sees("does not answer") && strstr(report(), "Bytes heard: 0\n"));
	if (argc > 1)
		host_picture("build/wifi-none.ppm");
	CHECK(prog_key(KEY_BREAK) == KIT_LEAVE);
	bad.silent = 0;
	bad.noise = 1;
	for (i = 0; i < 40; i++) {
		srand((unsigned)i);
		begins_new();
		CHECK(at == AT_NONE || at == AT_NETWORKS);
		if (at == AT_NETWORKS) {
			keys(ENTER "x" ENTER "y" ENTER);
			prog_tick();
			prog_tick();
		}
		CHECK(host_wild == 0);
	}
	memset(&bad, 0, sizeof bad);
	bad.no_wifi = 1;
	begins_new();
	CHECK(at == AT_NETWORKS && net_places == 0 && host_sees("Another: type its name"));

	/* random keys */
	memset(&bad, 0, sizeof bad);
	begins_new();
	for (i = 0; i < 20000; i++) {
		prog_key((u8)("\016\020\015\010abc ,\"\\\003~"[rand() % 13]));
		if (at == AT_LOOKING || (at == AT_CHECKS && !(rand() % 4)))
			prog_tick();
		if (at == AT_CHECKS)
			prog_tick();
	}
	CHECK(host_wild == 0);
	CHECK_DONE("wifi");
}
