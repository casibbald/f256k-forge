; RUN STOP, held for a second, leaves a program that has the K2 to itself: the K2 starts
; afresh, and with it Forge, or BASIC.  With a keyboard on the PS/2 plug, Esc does the same.
;
; For programs that read the keyboards as cc8b's do: tools/big_program.py puts a call to one
; of these in the place of each such reading (3 bytes for 3).  Called with an A of 8 bits;
; X and Y are left alone.

.setcpu "65816"
HELD_FOR = 50                   ; readings, one in each picture

optical   = $ddc0               ; the built-in keyboard, the optical kind: rows, two bytes each
optical_0 = $ddc1               ; bit 0: nothing more to read
keys_row  = $db01               ; and the mechanical kind
keys_col  = $db00
ps2       = $d642

.segment "CODE"
	jmp read_state          ; the order big_program.py knows
	jmp read_first
	jmp read_second
	jmp read_column
	jmp read_ps2

read_state:
	lda optical_0
	lsr
	bcc :+                  ; more to come in this reading
	lda down
	beq :+
	jsr longer
:	lda optical_0
	rts
read_first:
	lda optical
	sta row
	rts
read_second:
	lda optical
	pha
	lda row
	and #$70
	cmp #$70                ; the row of RUN STOP
	bne other
	pla
	pha
	and #$80
	sta down
	bne :+
	stz times
:	pla                     ; the program does not see it: some stop for good at that key
	and #$7f
	rts
other:
	pla
	rts
read_column:
	lda keys_col
	pha
	lda keys_row
	cmp #$7f
	bne other
	pla
	pha
	bmi :+
	jsr longer
	pla
	ora #$80
	rts
:	stz times
	pla
	rts
read_ps2:
	lda ps2
	cmp #$76
	beq leave
	rts
longer:
	inc times
	lda times
	cmp #HELD_FOR
	bcs leave
	rts

leave:
	sei
	sep #$30
	.a8
	.i8
	lda #0
	xba
	lda #0
	tcd
	pha
	plb
	sec
	xce
	ldx #$ff
	txs
	stz $01
	stx $d66c               ; no interrupts
	stx $d66d
	stx $d66e
	stx $d66f
	stz $d650
	stz $d658
	ldy #3
:	lda silence,y
	sta $d600
	sta $d608
	sta $d610
	dey
	bpl :-
	lda #1                  ; only letters
	sta $d000
	stz $d001
	lda #$7f                ; till the key is up, or what starts next gets it too
	sta keys_row
	lda #12
	sta times
	ldx #0
	ldy #0
wait:
	lda optical_0
	bmi mechanical
	lsr
	bcs :+
	lda optical
	and #$70
	cmp #$70
	php
	lda optical
	plp
	bne :+
	and #$80
	beq up
	bra :+
mechanical:
	lda keys_col
	bmi up
:	dex
	bne wait
	dey
	bne wait
	dec times
	bne wait
up:
	lda #$80                ; the K2's own system at the top again
	sta $00
	lda #$7f
	sta $0f
	stz $00
	jmp ($fffc)

silence: .byte $9f,$bf,$df,$ff
row:     .byte 0
down:    .byte 0
times:   .byte 0
