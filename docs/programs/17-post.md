# 17. Post: PRD

Letters for children: a report to a teacher, a letter to Granny, and answers only from people a parent has chosen.

Part of the [Forge PRD](../PRD.md); the whole list is in [PROGRAMS.md](../PROGRAMS.md).
The screens can be clicked through in [the design](https://claude.ai/artifact/WCRHejtGrzbUXxL7mBg5CH) (private to Charles).

**State, 25 December 2026:** milestone 0 is done. On the real K2 [Wi-Fi Test](#milestone-0-wi-fi-test) passed every check: Post can be
built with the K2's own Wi-Fi, without a helper. Next: the mail's language, and For parents.

![Post: the child's people](../images/design-post-people.png)

## Summary

Post is mail turned round. A child does not see addresses, folders or an inbox. A child sees **people**, and the letters
between them. Behind it is an ordinary mailbox, over SMTP and IMAP, so a teacher or a grandmother needs nothing special.

A parent keeps one list for each child: who the child may write to, and whose letters come. Everyone else does not exist
here. Their mail stays on the server, unread, for a parent to look at on a telephone or a computer.

## Goals and limits

| Goal | Measure |
| --- | --- |
| A child sends a report without help | From the finished page in the Editor to "It has gone" in 4 keys or fewer, and under a minute |
| Nobody else reaches the child | In the tests, no mail from outside the list, or with a forged sender, ever leaves the server |
| A child cannot write to a stranger | There is no place to type an address, except behind the PIN |
| Nothing is lost | Pulling the power at any moment loses no letter, and sends none twice without saying so |
| A parent sets it up once | Under 15 minutes, with the mailbox ready |

**Not in version 1:** pictures and other attachments coming in, letters to several people at once, folders, searching,
mail arriving by itself, and any address outside the list.

**Only for the F256K2,** because it uses its Wi-Fi module, and only with the Forge cartridge, where the settings are kept.

## Who uses it

- **The child,** from about 8: writes, sends, reads, answers.
- **The parent:** sets up Wi-Fi and mailbox, keeps the list, and can look at the mailbox itself at any time.
- **The other side:** a teacher or a relative with any mail program.

## What the child does

### People and letters

![One person, every letter](../images/design-post-person.png)

| | Requirement |
| --- | --- |
| C1 | The first screen shows the people on the child's list: a picture, a name, and how many letters are new |
| C2 | Opening a person shows all letters both ways, newest first, with "new", "waits to go" and "perhaps gone" where it applies |
| C3 | A name is always the one the parent gave. The name a sender gives himself is never shown |
| C4 | A letter is shown in large type, on paper like the Editor's. Web addresses in it are only words |
| C5 | What stayed behind is said: "1 picture stayed behind" |
| C6 | Answer is offered only if the child may write to that person |
| C7 | Throwing a letter away asks first, and takes it off the card only, never off the server |

![Reading](../images/design-post-letter.png)

### Writing and sending

| | Requirement |
| --- | --- |
| C8 | Letters are written in the [Editor](13-editor.md), with everything it has. There is no second editor |
| C9 | In the Editor, CTRL P or the Post menu asks who a page is for. Only people the child may write to are shown |
| C10 | Before it goes, one screen says what goes to whom, and, if the parents want it told, who gets a copy |
| C11 | A page goes as an `.rtf` attachment, with its plain words in the letter too, so that it can be read on a telephone. A letter goes as plain words alone |
| C12 | Without Wi-Fi the letter waits on the card and goes the next time |

![One look before it goes](../images/design-post-send.png)

### Fetching

| | Requirement |
| --- | --- |
| C13 | Letters are fetched when the child asks, and after each sending. Never by themselves |
| C14 | The screen says what is happening in plain words, and RUN STOP always stops it, with nothing lost |
| C15 | Trouble is explained in one sentence, with what happens to the letter |

![Sending and fetching](../images/design-post-going.png) ![When it does not work](../images/design-post-trouble.png)

## What the parent does

![The list](../images/design-post-list.png)

| | Requirement |
| --- | --- |
| P1 | One list for each child, of up to 8 people: picture, name, address, "Send to" and "Get from" |
| P2 | "Send to" and "Get from" are separate, so either can be No |
| P3 | An address counts only letter for letter, capitals aside. No "everyone at the school" in version 1 |
| P4 | Each child has a mailbox: address, and a password made only for this K2 |
| P5 | "Try it" checks sending, fetching, and that the server is who it says, before anything is kept |
| P6 | Every letter that any child sends goes to both parents too, as a hidden copy (Bcc). Two addresses, one setting for the whole K2 |
| P6a | It cannot be switched off for a child or a letter. Until at least one address is there, nothing can be sent |
| P6b | Whoever gets the letter does not see the copies or the parents' addresses |
| P6c | "Letters that come in too": what reaches a child is passed on to both parents. Yes at first |
| P6d | "Tell the child": a line before sending says that a copy goes to the parents. Yes at first; with No, no screen of the child's says anything of copies |
| P7 | The Wi-Fi is one for the whole K2 |
| P8 | All of this is behind the PIN. It locks itself after 2 minutes without a key, and when Post is left |

![Adding someone](../images/design-post-someone.png) ![Mailbox](../images/design-post-mailbox.png) ![Wi-Fi](../images/design-post-wifi.png) ![Copies](../images/design-post-copies.png)

## The PIN, and what it can and cannot do

**Yes, the lists are locked, for changing and also for looking.** The child sees the names all the time; addresses,
mailbox and Wi-Fi are behind the PIN. A PIN of 6 digits rather than a password: a parent can remember it, and types it
on a children's keyboard.

![The door](../images/design-post-pin.png)

| | Requirement |
| --- | --- |
| L1 | The first parent to open "For parents" makes the PIN, twice |
| L2 | After 5 wrong tries it waits 5 minutes, and longer after each 5 more. Switching off does not start the count again |
| L3 | Forgotten: start again, which takes off all people, mailboxes and the Wi-Fi. So it is of no use to a child who wants a longer list: it leaves an empty one |
| L4 | Letters already on the card stay |

![Forgotten the PIN](../images/design-post-forgotten.png)

### Where the settings are kept

A PIN on a file on the SD card would be worth little: any computer opens the card, and the list and the mailbox's
password with it. So **they are not on the card. They are in the Forge cartridge**, in two of its blocks of 8 KB, 26 and 27. No
other computer reads it, and Forge's installer changes only the blocks that Forge itself takes, so they outlive an update.

- Two copies, a block each, written in turn with a number and a checksum. Power lost while writing leaves the other one
- The PIN is kept as a salted checksum, not as itself
- Each wrong try clears one bit, which this kind of memory allows without erasing the block first
- Without the cartridge, Post says so and does not start

### What is left

| Who | What stops them |
| --- | --- |
| A child who is curious | The PIN, and the start-again that leaves nothing |
| Someone with the SD card | They can read letters already fetched, but no password and no address |
| Someone who can program the K2 | Not much: the whole memory can be read from BASIC, and the K2 must have the password to use it. So the mailbox is one for nothing else, and its password can be taken back at the provider |
| A stranger | Is not on the list; the server's own check catches a forged address |

Locking it harder needs something outside the K2. The mailbox can have filters of its own; or the helper on a computer at
home (below) can keep the list and the password, and then nothing done to the K2 can change them. That is for later, if
at all.

## How letters are fetched

For each person with "Get from", in one encrypted connection:

1. Ask the server for unread letters from that address (`UID SEARCH UNSEEN FROM "..."`). Nothing else is listed.
2. Read sender, date, subject, and the server's own verdict, with `BODY.PEEK`, which leaves a letter unread.
3. The sender's address must be the one on the list: the server's search also finds parts of addresses.
4. The verdict must be good: `Authentication-Results`, the topmost, written by our own provider, with `dmarc=pass`. A
   sender's address alone is easy to forge.
5. From the letter's plan (`BODYSTRUCTURE`) choose the plain words, or failing that the web page's words without its
   marks. Fetch those only, 30,000 letters at most.
6. Write it to the card, held back from the child. Then, and only then, mark it as read on the server.
7. If letters that come in are copied: pass it on to the parents (below).
8. Show it to the child.

A letter that fails 3 or 4 is left as it was. The child is not told; a parent finds it in the mailbox, unread.

The letter's number on the server (its UID) is kept, so that one is never fetched twice.

### Passing it on to the parents

- As a letter of its own from the child's mailbox: "Granny to Anna: The cat has kittens", with the words the child gets, and
  a line for what stayed behind. Answering it goes to Granny, not to Anna.
- Sent after the fetching, because the module has one encrypted connection at a time: so there is a second, short visit to
  the sending server, and only when something has come.
- Until the server has accepted it, the letter stays held back, and it is tried again the next time. So a parent never has a
  letter later than the child.
- A letter from one parent is passed on to the other only.
- It holds only for people on the list. Mail from anyone else stays where it is, and the provider's own forwarding is the
  way to see that too, without the K2.

### One visit

```mermaid
sequenceDiagram
    participant K as Post on the K2
    participant W as Wi-Fi module
    participant S as Mail provider
    K->>W: Join the Wi-Fi
    K->>W: Connect, encrypted, port 465
    W->>S: SMTP
    K->>S: Letters that wait, one after the other
    S-->>K: Accepted: each is marked as gone
    K->>W: Close. Connect, encrypted, port 993
    W->>S: IMAP
    K->>S: Unread from Granny? From Miss Petrova?
    S-->>K: Two numbers
    K->>S: Sender, subject, verdict, without marking it
    K->>S: The words
    K->>K: On the card, held back
    K->>S: Mark as read
    K->>W: Close. If something has come: connect again, port 465
    K->>S: The same words, to both parents
    S-->>K: Accepted
    K->>K: Now the child sees them
    K->>W: Close, and leave the Wi-Fi
```

## How letters are sent

- SMTP, encrypted from the start (port 465). The recipient is checked against the list again just before it goes, not
  only when it was chosen.
- The parents' copies are further recipients of the same letter (`RCPT TO`), in one sending, and nothing in the letter itself
  names them. A parent who is the recipient gets it once, not twice.
- Nobody is served first. The server is asked about all three addresses, and answers for each, **before** it is given the
  letter. Then it takes the letter once, for all of them. So it is all or none, without waiting for anything.
- That answer means "accepted", not "delivered": mail has no sure word of delivery, and Post does not wait for one.
- If the server refuses a parent's address, the letter waits, and the screen says that a parent must look at Copies. No letter
  goes without its copies. An address that is accepted now and fails later sends a notice to the child's mailbox, which
  only a parent opens.
- The letter is written to the card first, and is "waiting" until the server has accepted it.
- If the connection breaks after the last byte and before the answer, nobody can know. It becomes **"perhaps gone"**, and
  the child or a parent chooses whether to send it again. It is never sent twice in silence.
- Each letter has its own `Message-ID`, kept from the first try, so that many mail programs show a repeat only once.
- Date and time come from the K2's clock, or from the internet through the module, and the parent sets the time zone.
- Nothing a child types can become part of the mail's own language: ends of lines are taken out of the subject, and a line
  that begins with a dot is doubled.

## Letters of the alphabet

- Going out: UTF-8, English and Bulgarian.
- Coming in: UTF-8, Windows-1251, KOI8-R and ISO-8859, in quoted-printable or base64, also in subjects. What the K2's
  letters do not have becomes the nearest one, or `?`. Smileys become `:)` where there is one for it.

## The K2's network

| What | Used |
| --- | --- |
| WizFi360 Wi-Fi module, at `$DD80`-`$DD85` | Yes. It is told what to do in text, and does the Wi-Fi, TCP and the encryption |
| Ethernet chip (W6100) | No: it has no encryption, and ours would be too slow |
| The kernel's own network | No: only over a serial line |

From [its manual](https://docs.wiznet.io/img/products/wizfi360/wizfi360ds/wizfi360_atset_v1117e.pdf): one encrypted connection
at a time, a buffer of 2 to 4 KB for it, and the server's certificate checked if we ask. The manual does not say which
version of TLS it has. It is enough for Gmail: see [milestone 0](#milestone-0-wi-fi-test).

### If the module's encryption is too old

First, newer firmware for the module. Otherwise **a helper on a computer at home**: a small program that the K2 talks to
over the home Wi-Fi, and which talks to the provider. It would then keep the password and the list as well. It must be on
when letters go, which is why it is the second choice.

## Which mailboxes

| Mailbox | |
| --- | --- |
| Gmail, a private account | With an [app password](https://support.google.com/accounts/answer/185833), which needs 2-Step Verification. Whether an account under a parent's supervision can have one is still to be seen |
| A school on Google Workspace | The school [can switch app passwords off](https://support.google.com/a/answer/9176599) |
| A school on Microsoft 365 | No: [passwords are no longer taken](https://learn.microsoft.com/exchange/clients-and-mobile-in-exchange-online/deprecation-of-basic-authentication-exchange-online) for IMAP |
| Another provider | If it gives IMAP and SMTP a password, and writes `Authentication-Results` |

Best is a mailbox made only for this, one for each child. The teacher writes from the school's address as always: that
address is on the list.

## How it is built

```mermaid
flowchart LR
    subgraph Forge
        E["Editor<br>writes letters and reports"]
    end
    subgraph Post
        P["post.pgz<br>people, letters, For parents"]
        M["postman.pgz<br>Wi-Fi, SMTP, IMAP"]
    end
    E -- "this page, please" --> P
    P -- "write to Granny" --> E
    P -- "go" --> M
    M -- "done" --> P
    P <--> C["SD card<br>letters"]
    M <--> C
    P <--> F["Cartridge<br>list, mailboxes, PIN"]
    M --> F
    M <--> W["Wi-Fi module"]
```

- **Two programs, not one.** A K2 program sees about 40 KB, and the Editor alone fills that. The postman has no pictures and
  hardly a screen, so it has room for the mail's language. They hand over through the card, and each can be tested alone.
- **The network is in the kit** (`programs/kit/net.c`: join, connect, send, read, close), so that Piano Coach can fetch songs
  with it later.
- **The settings too** (`programs/kit/safe.c`).

### From the Editor

| Its part | In Post |
| --- | --- |
| `sheet`, large letters on paper | Reading a letter |
| `view.c`, wrapping and moving | The same |
| `doc.c`, the text in far memory | The letter that is open |
| `files.c`, UTF-8 and RTF | Letters on the card; the attachment is the Editor's file as it is |
| The Editor itself | All writing. It gets a Post menu, a strip with the person above the paper, and starts Post with the file's name |

The Editor has only a few hundred bytes left, so making room is part of milestone 3.

### On the card

- `Documents/Letters/<child>/<number>.txt`: each letter's words, plain UTF-8
- `System/<child>-post.txt`: a line for each letter: which way, whose, its state, date, server's number, subject. If it is
  damaged, the letters are still there, and it is made again without what only it knew
- Taking a child off in Forge takes these, and that child's part of the cartridge

### In the cartridge

Room for 8 children, each with 8 people (picture, name of 12 letters, address of up to 64, two marks) and a mailbox; one
Wi-Fi, the PIN, the parents' two addresses, the time zone. About 7 KB, in a block of 8.

## Milestones

| | | Finished when |
| --- | --- | --- |
| 0 | **The test.** A small program on the real K2 that shows each answer | We know: does the module answer, and with which firmware; does it join; does it connect encrypted to ports 465 and 993; does it refuse a wrong certificate; how fast is it |
| 1 | **The mail's language,** on the Mac: SMTP, IMAP, MIME, against servers of our own | Every kind of letter in the test set is read right, also cut into pieces at every byte |
| 2 | **For parents:** PIN, list, mailbox, Wi-Fi, in the cartridge | Power pulled at every step of writing leaves the old settings or the new |
| 3 | **Send,** from the Editor | The teacher opens a report written on the K2 |
| 4 | **Fetch and read** | The points under "How letters are fetched" hold against a server full of traps |
| 5 | **Both children, a week** | They use it without being helped, and nothing had to be mended by hand |

### Milestone 0: Wi-Fi Test

`programs/wifi`, for a parent. Choose the network, type its password, wait a minute or two. It signs in nowhere and sends no
letter.

![Wi-Fi Test at its end](../images/wifi-end.png)

| Check | What it shows |
| --- | --- |
| The module answers | Its firmware. The certificate commands came with 1.0.5.1 |
| It joins the Wi-Fi | |
| It fetches the time | Forge's clock can be set from it later |
| Encrypted to `smtp.gmail.com:465` and `imap.gmail.com:993` | Whether its TLS is new enough. Both servers must also say that they take a password |
| It accepts Google's certificate | With only Google's root given to it, R1 and failing that R4 |
| It refuses a false certificate | The same server is first tried without looking at certificates, so that "refused" means something |
| It refuses a certificate with another name | Gmail asked for by its number. If it is let through, the module checks who signed, but not **for whom**: anyone with a certificate from the same signer, which costs nothing, could stand between |
| It fetches a page, nothing lost | 12 KB as fast as it comes, counted |

The result stays on the screen, and is on the card as `Applications/Utilities/Wi-Fi Test/report.txt`. The network's name, its password and
the home's public address are not in it. The password is kept in memory only, and wiped at the end. Afterwards the module trusts
nobody and checks nothing, as when it was new; a certificate that somebody else had put into it is gone.

**On the real K2, 25 December 2026, 9:40:** all nine checks passed.

| | |
| --- | --- |
| Firmware | 1.1.1.8 of 28 June 2022 |
| Joining the Wi-Fi | 7 s |
| Gmail's two servers, encrypted, greeting and all | 1 s each |
| Google's certificate, with root R1 | Accepted, 1 s |
| A false certificate, and one with another name | Both refused; the false one took 22 s with the try before it |
| 12,526 bytes | 2.4 s, none lost: about 5 KB a second |

What building it has settled for the later milestones:

- **Nothing can tell the module to wait.** What the K2 does not take in time is lost, silently. So letters are fetched in
  pieces of 2,000 bytes (`BODY.PEEK[1]<0.2000>`), the next one asked for when the last is on the card.
- The module can start again in the middle of anything. The kit says so (`net_fell`), and the program joins again and goes on.

`make test-wifi` runs the K2's own program on the simulated K2 with real connections, which the computer makes for it, with TLS
1.2 at most. So everything but the module itself has already spoken with Gmail.

## Tests

- The postman's own code against a pretend module and pretend servers in `tests/k2_sim.py`: slow, cut off at every byte, full,
  answering nonsense, wrong password.
- **The server of traps:** mail from strangers, from `granny@example.com.evil.example`, with Granny's name and another
  address, with a forged address, with two verdicts of which the sender wrote one, with a line break in the subject, with
  nothing but a picture, of 20 MB. For each: did the right thing reach the card, and is the rest still unread?
- Copies: every letter in the tests has reached all three; the recipient's own copy, read as it came, holds neither parent's
  address; with one parent refused, none of the three has it.
- Passing on: cut off before, during and after it. The child never sees a letter that the parents' server has not accepted,
  and no letter is lost or marked as read too early. With "Tell the child" at No, the word "copy" is on none of the
  child's screens.
- The settings: power cut after every byte written, both copies damaged, 5 wrong tries with a restart between.
- Random keys, as for every program.
- With real mailboxes only at the end, and never with a child's.

## Risks

| Risk | Response |
| --- | --- |
| The module's encryption is too old for the providers | It is not, for Gmail (milestone 0). If a provider asks for more one day: newer firmware, or the helper |
| The module restarts when it runs short of memory | Never more than one connection; the postman can always begin again |
| Providers stop giving passwords to programs | The helper could do the newer way of signing in |
| Post does not fit in 40 KB | Two programs from the start; "For parents" can become a third |
| Someone finds the PIN by watching | A new PIN takes a minute |
| A parent expects more from the PIN than it gives | The setting-up says what it does and does not do |

## Decided

- 24 December 2026: every letter a child sends goes to both parents as a hidden copy. Without a parent's address nothing goes
  out. Whether the child is told is a setting.

## Still to decide

| Question | Suggestion |
| --- | --- |
| May brothers and sisters open each other's letters? "Who is here?" has no lock | Version 1 as it is; later a secret picture for each child |
| Should parents see, behind the PIN, who else has written, to add them in one step? | Yes, after version 1 |
| Letters that come in: held back until the parents' copy is accepted, or shown at once? | Held back: it is a few seconds, and there is one rule for both ways |
| Does a teacher's corrected `.rtf` come back to the K2? | After version 1: only `.rtf` and `.txt`, only from the list |
| Which provider for the children's mailboxes? | Whichever passes milestone 0; Gmail is tried first |

## Later

- Reports with the teacher's corrections; pictures from Paint in a letter
- The number of new letters on Forge's desktop
- Letters between two K2s at home, without a mail provider
