# 7. Calculator

Basic and Scientific, with one key between them.

Part of the [Forge PRD](../PRD.md); the whole list is in [PROGRAMS.md](../PROGRAMS.md).

## How it goes

1. Type, or pick keys with the arrows.
2. The sum is shown as it is typed, and the last ten stay above it.
3. TAB changes to Scientific and back.

## Version 1

- Decimal arithmetic with 12 digits: 0.1 + 0.2 is 0.3
- Basic: + - x / %, memory, brackets, and x before +
- Scientific: powers, roots, sin cos tan and back, log, ln, e, pi, factorial, degrees or radians
- "You cannot divide by zero", in words

## Later

- Drawing the graph of a function
- Fractions
- Binary and hexadecimal, for young programmers

## On the card

- Nothing

## Finished when

- Thousands of results agree with the Mac's to the last digit shown (`make test`)
- The arithmetic is a library of its own, ready for Pascal's `real`
