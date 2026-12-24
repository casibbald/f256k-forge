# 17. Post

Send a report to a teacher, and get letters only from people a parent has chosen.

Part of the [Forge PRD](../PRD.md); the whole list is in [PROGRAMS.md](../PROGRAMS.md).

**State:** an idea, with nothing built. The test below comes first.

## How it goes

1. In the Editor, **Send**. Choose a name: Teacher, Granny.
2. In Post, **Get my letters**. Only those from the people on the list come.
3. Read a letter, and answer it in the Editor.

## The list

- Each child has a list of names and addresses. Only a parent changes it
- It is for both ways: nothing can be sent to, or fetched from, anyone else
- Everything else stays on the mail server, unread and untouched. The child is not told of it

## How letters are fetched

IMAP, from the child's own mailbox. For each address on the list:

1. Ask the server for unread letters from it (`UID SEARCH UNSEEN FROM "..."`). Nothing else is looked at.
2. Read only the sender, the subject and the date, with `BODY.PEEK`, which leaves a letter unread.
3. Check that the sender's address is the one on the list, letter for letter: the server's search also finds parts of
   addresses.
4. Check what the mail server itself found about the sender (`Authentication-Results`), because a sender's address is
   easy to forge. If it did not pass, leave the letter where it is.
5. Fetch the plain text only, up to a limit. No pictures, no attachments, and links are only letters.
6. When it is safely on the card, mark that letter as read.

Sending is SMTP, encrypted from the start, with the report as an `.rtf` attachment.

## The K2's network

- The WizFi360 module does Wi-Fi, TCP and the encryption, and is told what to do in text at `$DD80`-`$DD85`
- One encrypted connection at a time: first send, then fetch
- The Ethernet chip has no encryption, so it is not used

## Which mailboxes

- Gmail: with an app password, which needs 2-Step Verification
- A school's own domain is often Google Workspace or Microsoft 365. Microsoft takes no passwords from mail programs any
  more; at Google the school decides
- Any mailbox that gives IMAP and SMTP a password of their own

## On the card

- `System/<number>-post.txt`: the list and the mailbox. **The password can be read by anyone with the card**, so it is one
  made only for the K2, for a mailbox used for nothing else
- `Documents/Letters/`

## The test that comes first

A small program on the real K2, which shows each answer:

1. Does the module answer, and with which firmware?
2. Does it join the Wi-Fi?
3. Does it make an encrypted connection to the mail provider, on port 465 and on 993?
4. Does it do so with the server's certificate checked?

If 3 fails, a small helper on a computer at home does the encryption, and also keeps the password.

## Finished when

- A report written on the K2 is opened by the teacher
- A letter from someone not on the list, or with a forged sender, never reaches the card, and is still unread on the server
