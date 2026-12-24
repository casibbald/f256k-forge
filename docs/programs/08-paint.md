# 8. Paint

A page to draw on.

Part of the [Forge PRD](../PRD.md); the whole list is in [PROGRAMS.md](../PROGRAMS.md).

![A house, a tree and a rainbow](../images/paint-page.png)

## How it goes

1. A page, with the colours below it.
2. Arrows move the brush and SPACE draws: held down, it draws while the brush moves. A mouse does both.
3. TAB opens the box of tools. A tool, a colour and a size stay chosen until the next time.
4. RUN STOP puts the picture on the card.

![The box of tools](../images/paint-box.png)

## Version 1

- Brush, spray, rubber, fill, line, box, circle, letters, and picking up a colour from the page
- 13 stamps: small pictures to press on the page
- 320 x 196 dots, 32 colours, each of which can be mixed again
- Undo, up to 40 steps
- Never asks before saving; the picture as it was before is kept beside the new one
- 99 pictures for each child

## Later

- Mirror drawing
- Moving and copying a part
- Playing a drawing back, stroke by stroke
- A joystick

## On the card

- `Pictures/<number>-<name>-<picture>.pic`, and the one before it in `.old`
- `System/<number>-paint.txt`: the tool, the colour, the size and the picture

A picture is `PIC1`; its width and height, two bytes each, low byte first; how many colours, and red, green and blue
for each; then the rows from the top as pairs of how many dots and which colour. Colour 1 is the first.

## Finished when

- Drawing keeps up with the mouse on the real K2
- A picture saved and opened is the same, dot for dot (`make test`)

## Still to do

- Try it with a real mouse
