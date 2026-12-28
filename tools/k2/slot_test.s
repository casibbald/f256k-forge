; What the K2's card slot says, over and over, on the screen.  Only reads.  For the cable: make slot-test.
; Without a card felt in the slot, the K2 does not even try to read it, and Forge says "No card".
.setcpu "65816"
DATA_SECTORS = 1
DATA_HOLE    = $5f00
TOLD         = $5fe0            ; for tools/peek.py: 'S', $d6a0, card started, sector read, times round
text = $80
row  = $82                      ; 2
save = $84
.segment "CODE"
	sei
	cld
	stz $01
	lda #1
	sta $d000
	lda #6                  ; 40 by 30
	sta $d001
	stz $d004
	stz $d010
	stz $d00d
	stz $d00e
	stz $d00f
	ldx #3
:	lda white,x
	sta $d800+60,x
	stz $d840,x
	dex
	bpl :-
	lda #3
	sta $01
	ldx #0
	lda #$f0
	jsr sheet
	lda #2
	sta $01
	lda #' '
	jsr sheet
	stz $01
	lda #<title
	ldx #>title
	ldy #4
	jsr say
	stz times
	lda #'S'
	sta TOLD
again:
	lda $d6a0
	sta TOLD+1
	and #$40
	beq :+
	lda #<slot_no
	ldx #>slot_no
	bra :++
:	lda #<slot_yes
	ldx #>slot_yes
:	ldy #8
	jsr say
	jsr start_card
	lda #0
	rol
	eor #1
	sta TOLD+2
	beq :+
	lda #<answer_yes
	ldx #>answer_yes
	bra :++
:	lda #<answer_no
	ldx #>answer_no
:	ldy #11
	jsr say
	stz TOLD+3
	lda TOLD+2
	beq no_table
	stz sect
	stz sect+1
	stz sect+2
	stz sect+3
	jsr read
	bcs no_table
	lda #1
	sta TOLD+3
	lda sector+510
	cmp #$55
	bne no_table
	lda sector+511
	cmp #$aa
	bne no_table
	lda sector+450
	beq no_table
	inc TOLD+3
	lda #<table_yes
	ldx #>table_yes
	bra :+
no_table:
	lda #<table_no
	ldx #>table_no
:	ldy #14
	jsr say
	stz $dd00
	inc times
	lda times
	sta TOLD+4
	lsr
	lda #<tick
	ldx #>tick
	bcc :+
	lda #<tock
	ldx #>tock
:	ldy #18
	jsr say
	ldy #0
	ldx #0
:	dex
	bne :-
	dey
	bne :-
	jmp again

sheet:
	ldx #0
:	sta $c000,x
	sta $c100,x
	sta $c200,x
	sta $c300,x
	sta $c3b0,x
	inx
	bne :-
	rts
say:                                    ; a, x: the words; y: the row
	sta text
	stx text+1
	lda #<($c000+3)
	sta row
	lda #>($c000+3)
	sta row+1
:	clc
	lda row
	adc #40
	sta row
	bcc :+
	inc row+1
:	dey
	bne :--
	lda #2
	sta $01
:	lda (text),y
	beq :+
	sta (row),y
	iny
	bra :-
:	stz $01
	rts
white:      .byte $ff,$ff,$ff,0
title:      .byte "CARD SLOT TEST - it only reads", 0
slot_yes:   .byte "The slot says: a card is in    ", 0
slot_no:    .byte "The slot says: NO CARD         ", 0
answer_yes: .byte "The card answers               ", 0
answer_no:  .byte "The card does NOT answer       ", 0
table_yes:  .byte "Its table is there             ", 0
table_no:   .byte "Its table: NOT found           ", 0
tick:       .byte "*", 0
tock:       .byte " ", 0
.include "carddata.s"
.segment "ROOM"
times:       .res 1
path_length: .res 1
path:        .res 128
sector = $5000
