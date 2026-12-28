; bigload - starts a K2 program with nothing of the K2's own system left in its way.
;
; For programs made to have the K2 to themselves.  The K2's own loader ("-") leaves colours,
; sprites and more as they were, and shows a page of its own; this one shows how to play.
; It reaches the 512 KB that a K2 has with the core it comes with (its processor's long
; addresses do NOT get to that memory there: they all end in bank zero), 8 KB at a time.
;
; tools/big_program.py makes a pair of files from such a program: NAME.pgz, which is this
; loader, put where the program itself has nothing (LOAD_AT), and NAME.big, the program.
; The loader is started with the path of the .pgz and opens the .big beside it.
;
; NAME.big:  "BIG1", where it starts (2 bytes), where to keep the top 8 KB until the K2's
;            system is no longer needed (3), pieces of 256 bytes in the whole file (2);
;            how to play it (text, 10 = a new line, 0 = the end);
;            then blocks: address (3), and pieces: n = 1-127, n bytes; 128 + n, a distance
;            (2): n + 4 bytes from so far back; 0, the end of the block. An address of
;            $80.... is the end of all. No block crosses a 64 KB bank.
;
; The program then finds the machine as after a cold start: all other memory zero, the first
; 64 KB straight through, no interrupts, the processor in its 6502 way.

;
; Some programs read the card themselves, by the number of the sector, and want a card of their
; own. With DATA_SECTORS that card is a file, NAME.dat, beside the program: the loader finds
; where it begins, looks that it has the right size and is in one piece, and leaves the number
; of its first sector at DATA_HOLE, for the program to add to its own (see big_program.py).

.setcpu "65816"
.import __LOAD_AT__

kernel_next  = $ff00
kernel_data  = $ff04
kernel_open  = $ff5c
kernel_read  = $ff60
kernel_close = $ff68
args         = $f0
args_drive   = $f3
args_stream  = $f3
args_length  = $f4
args_mode    = $f5
args_ext     = $f8
args_buf     = $fb
args_buflen  = $fd

NOT_FOUND = $28             ; events
OPENED    = $2a
DATA      = $2c
FILE_EOF  = $30
FILE_BAD  = $38
DELIVERED = 6
KEY       = $08
JOYSTICK  = $04
EV_JOY    = 3

MMU_CTRL = $00
IO_CTRL  = $01
CHUNK    = 128

; the direct page
event    = $20          ; 8 bytes
stream   = $28
where    = $29          ; in the buffer
have     = $2a          ; bytes in the buffer
to       = $2b          ; 3
left     = $2e
count    = $30
now      = $31
back     = $32          ; 2
start    = $34          ; 2
stage    = $36          ; 3
total    = $39          ; 2
bar      = $3c
sum      = $3d          ; 2
odd      = $4c
old      = $3f          ; 1: a copy of what was there before
text     = $40          ; 2
from     = $42          ; 3
ptr      = $45          ; 2
into     = $47          ; 2
slots    = $49          ; 3
last     = $01c0        ; the last steps, out of the program's way

COLUMNS  = 80
MESSAGE  = $c000 + COLUMNS * 8 + 20
BAR      = $c000 + COLUMNS * 10 + 20
BAR_LONG = 40
HELP     = $c000 + COLUMNS * 13 + 20

.segment "CODE"
begin:
	cld
	lda args_ext            ; the list of what it was started with: "-" may still be in it
	sta text
	lda args_ext+1
	sta text+1
	ldy #0
	jsr take_path
	bcs :+
	ldy #2
	jsr take_path
	bcs :+
	lda #<says_path
	ldx #>says_path
	jmp fail
:
	jsr clear_screen
	lda #<says_wait
	ldx #>says_wait
	jsr say
	jsr clear_memory

	lda #<event
	sta args
	lda #>event
	sta args+1
	stz args_drive
	stz args_mode
	lda #<path
	sta args_buf
	lda #>path
	sta args_buf+1
	lda path_length
	sta args_buflen
	jsr kernel_open
	bcs lost
	sta stream
:	jsr kernel_next
	bcs :-
	lda event
	cmp #OPENED
	beq opened
	cmp #NOT_FOUND
	beq lost
	cmp #FILE_BAD
	bne :-
lost:
	lda #<says_lost
	ldx #>says_lost
	jmp fail

spoiled:
	lda #<says_spoiled
	ldx #>says_spoiled
	jmp fail

opened:
	stz where
	stz have
	stz odd
	stz bar
	stz sum
	stz sum+1
	ldx #0
:	jsr next_byte
	cmp magic,x
	bne spoiled
	inx
	cpx #4
	bne :-
	ldx #0
:	jsr next_byte
	sta start,x             ; start, stage, total
	inx
	cpx #7
	bne :-
	lda #<HELP              ; how to play it: 10 is a new line, 0 the end
	sta text
	lda #>HELP
	sta text+1
	ldx #0
help:
	jsr next_byte
	cmp #0
	beq block
	cmp #10
	beq :+
	ldy #2
	sty IO_CTRL
	sta (text)
	stz IO_CTRL
	inc text                ; (a line is within COLUMNS of its start)
	bne help
	inc text+1
	bra help
:	lda line
	clc
	adc #COLUMNS
	sta line
	sta text
	lda line+1
	adc #0
	sta line+1
	sta text+1
	bra help

block:
	jsr next_byte
	sta to
	jsr next_byte
	sta to+1
	jsr next_byte
	sta to+2
	cmp #$80
	bcs all_there
piece:
	jsr next_byte
	cmp #0
	beq block
	bmi again
	sta left                ; so many bytes as they are
more:
	lda have                ; what there is, but no more than are wanted
	sec
	sbc where
	bne :+
	jsr fill
	bra more
:	cmp left
	bcc :+
	lda left
:	sta count
	lda left
	sec
	sbc count
	sta left
	jsr copy_out
	lda left
	bne more
	bra piece
again:
	and #$7f                ; or something that was there before, once more
	clc
	adc #4
	sta count
	jsr next_byte
	sta back
	jsr next_byte
	sta back+1
	jsr copy_again
	bra piece

all_there:
	lda stream
	sta args_stream
	jsr kernel_close
.if DATA_SECTORS
	jsr find_data
	bcc :+
	lda #<says_data
	ldx #>says_data
	jmp fail
:
.endif
	lda #<says_play
	ldx #>says_play
	jsr say
:	jsr kernel_next
	bcs :-
	lda event
	cmp #KEY
	beq :+
	cmp #JOYSTICK
	bne :-
	lda event+EV_JOY
	ora event+EV_JOY+1
	beq :-
:	jmp finish

; ---- the pieces ------------------------------------------------------------

; Argument Y/2 of the list at (text), when it has a dot: into `path`, as NAME.big. C = 1: done.
.proc take_path
	lda (text),y
	sta to
	iny
	lda (text),y
	sta to+1
	ora to
	beq no
	ldy #0
	ldx #0                  ; just after the last dot
:	lda (to),y
	beq end
	sta path,y
	iny
	cmp #'.'
	bne :+
	tya
	tax
:	cpy #120
	bne :--
no:	clc
	rts
end:
	cpx #0
	beq no
	ldy #0
:	lda ending,y
	sta path,x
	inx
	iny
	cpy #4
	bne :-
	dex
	stx path_length
	sec
	rts
.endproc

; A = the next byte of the file. Keeps X.
.proc next_byte
	ldy where
	cpy have
	bne :+
	phx
	jsr fill
	plx
	ldy where
:	lda buffer,y
	inc where
	rts
.endproc

; The next piece of the file into the buffer.
.proc fill
	lda stream
	sta args_stream
	lda #CHUNK
	sta args_length
	jsr kernel_read
	bcs broken
wait:
	jsr kernel_next
	bcs wait
	lda event
	cmp #DATA
	beq got
	cmp #FILE_EOF
	beq broken
	cmp #FILE_BAD
	bne wait
broken:
	lda #<says_spoiled
	ldx #>says_spoiled
	jmp fail
got:
	lda event+DELIVERED
	sta have
	sta args_buflen
	stz where
	lda #<buffer
	sta args_buf
	lda #>buffer
	sta args_buf+1
	jsr kernel_data
	lda odd                 ; the bar
	clc
	adc have
	sta odd
	bcc done
	; BAR_LONG more 256ths of the way: sum counts up to `total`
	clc
	lda sum
	adc #BAR_LONG
	sta sum
	bcc :+
	inc sum+1
:	lda sum
	cmp total
	lda sum+1
	sbc total+1
	bcc done
	lda sum
	sbc total
	sta sum
	lda sum+1
	sbc total+1
	sta sum+1
	ldx bar
	cpx #BAR_LONG
	bcs done
	inc bar
	lda #3                  ; the bar is spaces, white behind them
	sta IO_CTRL
	lda #$ff
	sta BAR,x
	stz IO_CTRL
done:
	rts
.endproc

; `count` bytes to `to`, which moves on: from the buffer, or from `back` bytes before.
; Seen for it: at $8000 where they come from, at $a000 where they go.
copy_again:
	lda #1
	bra copy
copy_out:
	lda #0
copy:
	sta old
	php
	sei
	jsr open_slots
part:
	lda count
	sta now
	ldx #to                 ; where they go
	jsr place
	sta $0d
	lda to+1
	and #$1f
	ora #$a0
	sta into+1
	lda to
	sta into
	ldx #into
	jsr no_further
	lda old
	beq new
	sec
	lda to
	sbc back
	sta from
	lda to+1
	sbc back+1
	sta from+1
	lda to+2                ; (never from another 64 KB)
	sta from+2
	ldx #from
	jsr place
	sta $0c
	lda from+1
	and #$1f
	ora #$80
	sta ptr+1
	lda from
	sta ptr
	ldx #ptr
	jsr no_further
	bra go_on
new:
	clc
	lda where
	adc #<buffer
	sta ptr
	lda #>buffer
	adc #0
	sta ptr+1
	clc
	lda where
	adc now
	sta where
go_on:
	ldy #0
:	lda (ptr),y
	sta (into),y
	iny
	cpy now
	bne :-
	clc
	lda to
	adc now
	sta to
	bcc :+
	inc to+1
	bne :+
	inc to+2
:	sec
	lda count
	sbc now
	sta count
	beq :+
	jmp part
:	jsr close_slots
	plp
	rts

; A = the block of 8 KB that the address at x (3 bytes) is in.
place:
	lda 2,x
	sta total+2
	lda 1,x
	asl
	rol total+2
	asl
	rol total+2
	asl
	rol total+2
	lda total+2
	rts

; now = no more than there is from the pointer at x to the end of its 8 KB.
no_further:
	lda 1,x
	and #$1f
	cmp #$1f
	bne :+
	lda 0,x
	beq :+
	eor #$ff
	inc
	cmp now
	bcs :+
	sta now
:	rts

open_slots:
	lda $00
	sta slots
	lda #$b3                ; the table in use, for writing
	sta $00
	lda $0c
	sta slots+1
	lda $0d
	sta slots+2
	rts
close_slots:
	lda slots+1
	sta $0c
	lda slots+2
	sta $0d
	lda slots
	sta $00
	rts

; Zero everywhere the program may keep something: all blocks from 8 on, and the two pieces
; of the first 48 KB beside this loader, from the table `clears`: from (2), length (2).
.proc clear_memory
	php
	sei
	jsr open_slots
	lda #63
	sta count
block:
	lda count
	sta $0d
	lda #$a0
	sta ptr+1
	stz ptr
	ldx #$20
	lda #0
	tay
:	sta (ptr),y
	iny
	bne :-
	inc ptr+1
	dex
	bne :-
	dec count
	lda count
	cmp #7
	bne block
	jsr close_slots
	ldx #0
next:
	lda clears,x
	sta ptr
	lda clears+1,x
	sta ptr+1
	ldy clears+2,x          ; pages and bytes: the bytes first
	lda clears+3,x
	sta now
	ora clears+2,x
	beq done
	phx
	lda #0
	tax
	cpy #0
	beq pages
:	dey
	sta (ptr),y
	cpy #0
	bne :-
	plx
	phx
	clc
	lda ptr
	adc clears+2,x
	sta ptr
	bcc pages
	inc ptr+1
pages:
	ldy #0
	lda #0
	ldx now
	beq :++
:	sta (ptr),y
	iny
	bne :-
	inc ptr+1
	dex
	bne :-
:	plx
	txa
	clc
	adc #4
	tax
	bra next
done:
	plp
	rts
.endproc

; White on black, and the bar's place.
.proc clear_screen
	stz IO_CTRL
	lda #1
	sta $d000
	lda #4                  ; letters twice as high: 80 by 30
	sta $d001
	stz $d004
	stz $d010
	stz $d00d
	stz $d00e
	stz $d00f
	ldx #3                  ; colour 15 white, colour 0 black, for letters and for behind them
:	lda white,x
	sta $d800+60,x
	sta $d840+60,x
	stz $d800,x
	stz $d840,x
	lda grey,x
	sta $d800+4,x
	sta $d840+4,x
	dex
	bpl :-
	lda #2
	ldx #' '
	jsr sheet
	lda #3
	ldx #$f0
	jsr sheet
	lda #3
	sta IO_CTRL
	ldx #BAR_LONG-1
	lda #$11
:	sta BAR,x
	dex
	bpl :-
	stz IO_CTRL
	rts
sheet:                          ; 4800 of X in I/O page A
	sta IO_CTRL
	txa
	ldx #0
:	sta $c000,x
	sta $c100,x
	sta $c200,x
	sta $c300,x
	sta $c400,x
	sta $c500,x
	sta $c600,x
	sta $c700,x
	sta $c800,x
	sta $c900,x
	sta $ca00,x
	sta $cb00,x
	sta $cc00,x
	sta $cd00,x
	sta $ce00,x
	sta $cf00,x
	sta $d000,x
	sta $d100,x
	sta $d1c0,x
	inx
	bne :-
	rts
.endproc

.proc say
	sta text
	stx text+1
	lda #2
	sta IO_CTRL
	ldy #0
:	lda (text),y
	beq done
	sta MESSAGE,y
	iny
	bra :-
done:
	stz IO_CTRL
	rts
.endproc

.proc fail
	jsr say
:	bra :-
.endproc

; The machine as after a cold start; the very last steps run in the stack page, for the
; loader's own place has to be zero too.
finish:
	sei
	lda #$ff
	sta $d66c
	sta $d66d
	sta $d66e
	sta $d66f
	sta $d660
	sta $d661
	sta $d662
	sta $d663
	stz $d650               ; the timers
	stz $d658
	ldx #0                  ; no picture till the program makes one
:	stz $d000,x             ; screen and layers
	inx
	cpx #$10
	bne :-
	ldx #0
:	stz $d100,x             ; bitmaps
	stz $d200,x             ; tiles
	stz $d280,x             ; and where their pictures are
	inx
	cpx #$40
	bne :-
	ldx #0
:	stz $d900,x             ; sprites
	stz $da00,x
	inx
	bne :-
	lda #1                  ; the colours, $d000-$dfff of the second I/O page
	sta IO_CTRL
	lda #$d0
	sta to+1
	stz to
	lda #0
	tay
:	sta (to),y
	iny
	bne :-
	inc to+1
	ldx to+1
	cpx #$e0
	bne :-
	stz IO_CTRL
	lda #$b3                ; the memory table in use, for writing
	sta MMU_CTRL
	ldx #stage              ; the top 8 KB: from where it waited
	jsr place
	sta $0c
	lda #7
	sta $0f
	lda #$80
	sta ptr+1
	lda #$e0
	sta into+1
	stz ptr
	stz into
	ldy #0
:	lda (ptr),y
	sta (into),y
	iny
	bne :-
	inc ptr+1
	inc into+1
	bne :-
	lda #$80                ; and there it is zero again
	sta ptr+1
	ldx #$20
	lda #0
:	sta (ptr),y
	iny
	bne :-
	inc ptr+1
	dex
	bne :-
	ldx #7
:	txa
	sta $08,x
	dex
	bpl :-
	lda #$83                ; and table 0, which a cold start uses
	sta MMU_CTRL
	ldx #7
:	txa
	sta $08,x
	dex
	bpl :-
	stz MMU_CTRL
	stz IO_CTRL
	lda start
	sta go+1
	lda start+1
	sta go+2
	ldx #last_end-last_steps-1
:	lda last_steps,x
	sta last,x
	dex
	bpl :-
	clc
	xce
	rep #$30
	.a16
	.i16
	jmp last

last_steps:
	ldx #__LOAD_AT__
	stz a:__LOAD_AT__
	txy
	iny
	lda #loader_end-begin-2
	mvn #0, #0
	ldx #2                  ; the direct page
	stz $02
	ldy #3
	lda #$fc
	mvn #0, #0
	sep #$30
	.a8
	.i8
	sec
	xce
	ldx #$ff
	txs
	lda #0
	tax
	tay
go:	jmp $0000
last_end:

; ---- what it says ----------------------------------------------------------
magic:        .byte "BIG1"
ending:       .byte "big", 0
line:         .word HELP
.if DATA_SECTORS
says_data:    .byte "Its .dat file is not right: copy it again.", 0
.endif
says_play:    .byte "Press a key to play.               ", 0
says_wait:    .byte "One moment...", 0
says_path:    .byte "This one has to be started by its name.", 0
says_lost:    .byte "Its .big file is not beside it.        ", 0
says_spoiled: .byte "Its .big file could not be read.       ", 0
white:        .byte $ff,$ff,$ff,0
grey:         .byte $40,$40,$40,0
clears:       .include "clears.inc"
	.byte 0,0,0,0

.if DATA_SECTORS
.include "carddata.s"
.endif

.segment "ROOM"
path_length:  .res 1
path:         .res 126
buffer:       .res CHUNK
.if DATA_SECTORS
sector:       .res 512
.endif
loader_end:
