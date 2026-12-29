; The start and the end that every arcade game here shares.
;
; `cold` takes the K2 over completely, whoever started the program: Forge, the K2's own system from a
; card, or the USB cable (there the K2's system starts first and stays: its interrupts eat the keys and
; its memory table hides the top 8 KB).  Then the game finds what it would after a cold start: no
; interrupts, memory straight through, its variables zero, an empty picture.
;
; When the game's main function returns, the K2 starts afresh, and with it Forge.
;
; ENTRY: the main function.  NEXT: what comes after `cold`; 0 = the main function.
; VARIABLES, VARIABLES_SIZE: to be zero (whole pages).

.setcpu "65816"
.segment "CODE"

run:                            ; processor in its own way, 8-bit registers
	clc
	xce
	jsr ENTRY

	sei                     ; ---- back to Forge
	sep #$30
	.a8
	.i8
	lda #0
	pha
	plb
	sec
	xce
	ldx #$ff
	txs
	stz $01
	jsr quiet
	stz $d001               ; 60 pictures a second again: the K2's system leaves that as it is
	lda #$80                ; the K2's own system at the top again
	sta $00
	lda #$7f
	sta $0f
	stz $00
	jmp ($fffc)

cold:
	sei
	cld
	sec
	xce
	ldx #$ff
	txs
	stz $01
	jsr quiet
	lda #$83                ; to change table 0 while the one in use (3, from the K2's system) goes on:
	sta $00                 ; both have this code at the same place
	ldx #7
:	txa
	sta $08,x
	dex
	bpl :-
	stz $00                 ; and now table 0
	ldx #$10
:	stz $00,x
	inx
	bne :-
	lda #>VARIABLES
	sta $11
	ldy #0
	ldx #>VARIABLES_SIZE
	lda #0
:	sta ($10),y
	iny
	bne :-
	inc $11
	dex
	bne :-
	stz $11
	ldx #$0f                ; the picture
:	stz $d000,x
	dex
	bpl :-
	ldx #$3f
:	stz $d100,x
	stz $d200,x
	stz $d280,x
	dex
	bpl :-
	inx
:	stz $d900,x
	stz $da00,x
	inx
	bne :-
.if NEXT
	jmp NEXT
.else
	jmp run
.endif


quiet:                          ; no interrupts, no timers, no sound
	lda #$ff
	sta $d66c
	sta $d66d
	sta $d66e
	sta $d660
	sta $d661
	sta $d662
	stz $d650
	stz $d658
	ldx #3
:	lda silence,x
	sta $d608
	dex
	bpl :-
	rts
silence: .byte $9f,$bf,$df,$ff
