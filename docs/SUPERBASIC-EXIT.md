# A way out of SuperBASIC

A child who starts SuperBASIC from Forge must be able to come back. This is what works now, and a change to propose to
[SuperBASIC](https://github.com/wildbitscomputing/superbasic) itself. Nothing has been sent to them yet.

## Now

`/forge` and RETURN. SuperBASIC starts whatever follows a `/` by its name, with the kernel's RunNamed, and the kernel finds
Forge's cartridge because its header says "forge". Tried on 24 December 2026 in FoeniJS, with the kernel and SuperBASIC
of this K2. It asks first if there is an unsaved program. Forge says this before it starts SuperBASIC.

What is wrong with it: nobody would guess it, and it cannot be used in a program.

## Proposed: `EXIT`

| | |
| --- | --- |
| `exit` | Leave SuperBASIC, and go back to the program that started it |
| Typed with an unsaved program | Asks first, as `new` and `load` do |
| In a program | Allowed; does not ask |
| Started by nobody | An error: nothing to go back to. Nothing else changes for people without Forge |

**How it knows who started it.** The kernel hands a started program its arguments. A program that wants to be returned to
passes its own name: `basic --return forge`. SuperBASIC keeps the name, and `exit` gives it to `EXTBootXA`, the
routine that `/name` uses already. So it works for any program, not only Forge.

## What the change needs

- The word in `source/scripts/tokens.py`, and the generated tables. Tokens after it move by one, as they did for `DELETE`:
  programs are kept as text, so they do not change.
- The command in a banked module: the main bank had 45 bytes left after `DELETE` (#159).
- Reading the arguments at the start, before anything is written over them.
- A page in `sphinx-docs/reference/keywords/`, and tests, as #158 and #159 have.
- A commit in their style (`feat: add EXIT to return to the calling program`), with a sign-off.

## Before it is sent

- [ ] Build it, and try it in the emulator: from Forge, on its own, with an unsaved program, inside a program
- [ ] Their own tests pass
- [ ] Charles has read the text of the pull request
- [ ] It goes out from his fork, under his name
