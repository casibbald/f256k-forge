"""Wi-Fi Test as the K2 gets it, on the simulated K2 of k2_sim.py, with a Wi-Fi module at $DD80 that is pretended here.

usage: wifi_sim.py            the pretend mail servers: this is part of "make test-k2"
       wifi_sim.py real       the module is pretended, the connections are real: this computer makes them, with TLS 1.2
"""
import pathlib
import random
import re
import socket
import ssl
import sys
import time

sys.path.insert(0, str(pathlib.Path(__file__).parent))
from k2_sim import K2, KEY, RELEASED, Left, shown  # noqa: E402

HOME = "/Applications/Utilities/Wi-Fi Test/"
NETWORK, PASSWORD = 'Our "home"', "pass\\word 1"
REAL = "real" in sys.argv
STORE = 4095                    # what the K2's store for the module's bytes holds
CYCLES_A_BYTE = 6_290_000 * 10 // 115_200


class Module:
    def __init__(self, k2, **bad):
        self.k2, self.bad = k2, bad
        self.wire, self.store, self.typed, self.at = bytearray(), bytearray(), bytearray(), 0
        self.echo, self.joined, self.mode, self.root, self.link, self.want, self.lost = True, False, 0, None, None, None, 0
        self.log = []

    # ---- the serial line: a byte takes its time, and a full store loses what comes
    def flows(self):
        now = self.k2.cpu.processorCycles
        n = (now - self.at) // CYCLES_A_BYTE
        if n:
            self.at += n * CYCLES_A_BYTE
            self.poll()
            part = self.wire[:n]
            del self.wire[:n]
            room = STORE - len(self.store)
            self.lost += max(0, len(part) - room)
            self.store += part[:room]

    def read(self, at):
        self.flows()
        if at == 1:
            return self.store.pop(0) if self.store else 0
        if at in (2, 3):
            return (len(self.store) | 0xF000) >> (8 * (at - 2)) & 255   # the upper bits are not used
        return 0

    def say(self, text):
        self.wire += text.encode() if isinstance(text, str) else text

    def data(self, data):
        for i in range(0, len(data), 1460):
            part = data[i:i + 1460]
            self.say(b"\r\n+IPD,%d:" % len(part) + part)

    # ---- connections
    def poll(self):
        if REAL and self.link and len(self.wire) < 3000:        # as the real one: it takes no more than it can hold
            try:
                got = self.link.recv(2048)
            except (ssl.SSLWantReadError, BlockingIOError):
                return
            except OSError:
                got = b""
            if got:
                self.data(got)
            else:
                self.link = None
                self.say("CLOSED\r\n")

    def connect(self, host, port):
        if not REAL:
            good = self.mode != 2 or (self.root and "badssl" not in host and (not host[0].isdigit() or self.bad.get("ignores_names")))
            if self.joined and good:
                self.link = host
                return {465: b"220 smtp.gmail.com ESMTP a1 - gsmtp\r\n", 993: b"* OK Gimap ready for requests from 1.2.3.4 a1mb\r\n"}.get(port, b"")
            return None
        context = ssl.create_default_context(cadata=self.root) if self.root else ssl.create_default_context()
        context.maximum_version = ssl.TLSVersion.TLSv1_2
        context.check_hostname = self.mode == 2
        context.verify_mode = ssl.CERT_REQUIRED if self.mode == 2 else ssl.CERT_NONE
        try:
            self.link = context.wrap_socket(socket.create_connection((host, port), 15), server_hostname=host)
        except (OSError, ValueError) as e:
            self.log.append(f"{host}: {e}")
            return None
        self.log.append(f"{host}: {self.link.version()} {self.link.cipher()[0]}")
        self.link.setblocking(False)
        return b""

    def sent(self, body):
        self.say("\r\nRecv bytes\r\n\r\nSEND OK\r\n")
        if REAL:
            self.link.setblocking(True)
            self.link.sendall(body)
            self.link.setblocking(False)
            return
        if body.startswith(b"EHLO"):
            self.data(b"250-smtp.gmail.com at your service\r\n250-SIZE 35882577\r\n250-AUTH LOGIN PLAIN XOAUTH2\r\n250 SMTPUTF8\r\n")
        elif body.startswith(b"a CAP"):
            self.data(b"* CAPABILITY IMAP4rev1 AUTH=XOAUTH2 AUTH=PLAIN\r\na OK Thats all she wrote!\r\n")
        else:
            if body.startswith(b"GET"):
                self.data(b"HTTP/1.1 200 OK\r\nContent-Length: 12526\r\n\r\n" + bytes(random.Random(1).choices(b"+IPD,5:>\r\nOK Disallow", k=12526)))
            self.say("CLOSED\r\n")
            self.link = None

    # ---- its language
    def write(self, at, value):
        if at != 1:
            return
        self.typed.append(value)
        if self.want == "pem":
            if self.typed.endswith(b"-----END CERTIFICATE-----\n"):
                self.root, self.want, self.typed = self.typed.decode(), None, bytearray()
                self.say("\r\nOK\r\n")
        elif self.want:
            if len(self.typed) == self.want:
                body, self.want, self.typed = bytes(self.typed), None, bytearray()
                self.sent(body)
        elif self.typed.endswith(b"\r\n"):
            text, self.typed = self.typed[:-2].decode("latin-1"), bytearray()
            self.told(text)

    def told(self, text):
        if self.echo:
            self.say(text + "\r\r\n")
        ok, say = "\r\nOK\r\n", self.say
        self.log.append("AT+CWJAP..." if "CWJAP" in text else text)
        if text == "AT+RST":
            say(ok + "\r\n\0\xff\x81ready\r\n")
            self.echo, self.joined, self.link = True, False, None
            return
        if text == "ATE0":
            self.echo = False
        elif text == "AT+GMR":
            say("AT version:1.1.1.7(Jun 6 2021 10:12:13)\r\nSDK version:3.2.0(a0ffff9f)\r\ncompile time:Jun 6 2021\r\n")
        elif text == "AT+CWLAP":
            say(f'+CWLAP:(3,"Neighbour",-81,"00:08:dc:6a:46:2e",1,1)\r\n+CWLAP:(4,"{NETWORK}",-42,"00:08:dc:6a:46:2e",1,1)\r\n')
        elif text.startswith("AT+CWJAP_CUR="):
            if text[13:] != '"Our \\"home\\"","pass\\\\word 1"':
                say("+CWJAP_CUR:2\r\n\r\nFAIL\r\n")
                return
            self.joined = True
            say("WIFI CONNECTED\r\nWIFI GOT IP\r\n")
        elif text == "AT+CIPSNTPTIME?":
            say(f"+CIPSNTPTIME:{time.asctime(time.gmtime()) if REAL else 'Thu Dec 24 21:03:03 2026'}\r\n")
        elif text.startswith("AT+CIPDOMAIN="):
            say(f"+CIPDOMAIN:{socket.gethostbyname(text[14:-1]) if REAL else '142.251.127.108'}\r\n")
        elif text.startswith("AT+CIPSSLCCONF="):
            self.mode = int(text[15:])
        elif text == "AT+CASEND=0":
            self.root = None
        elif text == "AT+CASEND=1":
            self.want = "pem"
            say("\r\n> ")
            return
        elif text.startswith("AT+CIPSTART="):
            host, port = re.fullmatch(r'AT\+CIPSTART="SSL","([^"]+)",(\d+)', text).groups()
            greets = self.connect(host, int(port))
            if greets is None:
                say("\r\nERROR\r\nCLOSED\r\n")
            else:
                say("CONNECT\r\n" + ok)
                if greets:
                    self.data(greets)
            return
        elif text.startswith("AT+CIPSEND="):
            if not self.link:
                say("link is not valid\r\n\r\nERROR\r\n")
                return
            self.want = int(text[11:])
            say(ok + "> ")
            return
        elif text == "AT+CIPCLOSE":
            if not self.link:
                say("\r\nERROR\r\n")
                return
            self.link = None
            say("CLOSED\r\n")
        elif text == "AT+CWQAP":
            self.joined = False
        elif text not in ("AT", "AT+CWMODE_CUR=1", "AT+CIPMUX=0", "AT+CIPSSLSIZE=4096") and not text.startswith("AT+CIPSNTPCFG=1,0,"):
            sys.exit(f"the program told the module {text!r}")
        say(ok)


def wired(k2, module):
    """The module at $DD80, and a clock that goes with the processor."""
    memory, kernel = k2.m, k2.kernel
    kind = type(memory)

    class Wired(kind):
        def __getitem__(self, at):
            if 0xDD80 <= at < 0xDD86 and self.io & 7 == 0:
                return module.read(at - 0xDD80) if module else 0
            return kind.__getitem__(self, at)

        def __setitem__(self, at, value):
            if 0xDD80 <= at < 0xDD86 and self.io & 7 == 0:
                if module:
                    module.write(at - 0xDD80, value)
                return
            kind.__setitem__(self, at, value)

    memory.__class__ = Wired
    old = kernel.call

    def call(number):
        kernel.frames = k2.cpu.processorCycles // 104_800
        return old(number)
    kernel.call = call


def rows(k2):
    chars = k2.screen()[0]
    return [shown(chars[y * 80:y * 80 + 80]).rstrip() for y in range(60)]


def press(k2, text):
    for c in text:
        raw = ord(c)
        k2.kernel.events += [(bytes([KEY, 0, 0, 0, raw, raw & 127, 0]), b"", b""), (bytes([RELEASED, 0, 0, 0, raw, raw & 127, 0]), b"", b"")]
        k2.settle()


def ticks(k2, seconds):
    end = k2.cpu.processorCycles + int(seconds * 6_290_000)
    while k2.cpu.processorCycles < end:
        k2.cpu.processorCycles += 104_800       # nothing happens between two looks at the clock
        k2.settle(2_000_000_000)


def run(password=PASSWORD, module=True, **bad):
    files = {HOME + "wifi.pgz": b"x"}
    k2 = K2(pathlib.Path("build/wifi.pgz").read_bytes(), files)
    m = Module(k2, **bad) if module else None
    wired(k2, m)
    k2.settle()
    ticks(k2, 0.2)
    if module:
        assert any(NETWORK in r for r in rows(k2)), "\n".join(rows(k2))
        press(k2, "\r" + password + "\r")
        ticks(k2, 0.2)
    return k2, m, files.get(HOME + "report.txt", b"").decode()


def expect(name, report, wanted):
    got = "".join("y" if ": yes\n" in r else "n" if ": NO\n" in r else "?" if ": not known\n" in r else "-"
                  for r in (line + "\n" for line in report.splitlines()) if re.search(r": (yes|NO|not known|not tried)\n$", r))
    if got != wanted:
        sys.exit(f"wifi, {name}: {got}, not {wanted}\n{report}")
    print(f"wifi, {name}: right")


def main():
    k2, m, report = run()
    if REAL:
        print(report)
        print("\n".join(line for line in m.log if ": " in line))
        print("lost on the wire:", m.lost)
        return
    expect("a good module", report, "yyyyyyyyy")
    assert m.lost == 0, "the K2 is too slow for the wire"
    assert "word 1" not in report and "home" not in report and "1.2.3.4" not in report
    memory = bytes(k2.m.ram)
    assert b"word 1" not in memory, "the password is still in memory"
    assert (m.mode, m.root, m.joined) == (0, None, False), "the module is not left as it was"
    try:
        press(k2, "\x03")
        sys.exit("RUN STOP does not leave")
    except Left:
        pass
    expect("one that does not compare names", run(ignores_names=True)[2], "yyyyyyyny")
    k2, m, report = run("wrong")
    assert any("That one was wrong" in r for r in rows(k2))
    press(k2, PASSWORD + "\r")
    ticks(k2, 0.2)
    expect("a wrong password first", k2.kernel.files[HOME + "report.txt"].decode(), "yyyyyyyyy")
    k2, m, report = run(module=False)
    expect("no module", report, "n--------")
    assert any("does not answer" in r for r in rows(k2))


if __name__ == "__main__":
    main()
