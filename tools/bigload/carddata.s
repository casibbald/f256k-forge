; Where NAME.dat is on the card: part of bigload.s. Reads the card itself (SDHC, by SPI),
; with nothing of the K2's own system: a FAT32 card, with or without a table of partitions.

.macpack longbranch

spi_ctrl = $dd00
spi_data = $dd01

packet   = $42          ; 6
speed    = $48          ; 2: slow, 0: fast
sect     = $49          ; 4: which sector
held     = $4d          ; 4: which one is in `sector`
fat      = $51          ; 4: where the table begins
files    = $55          ; 4: where cluster 2 is
cluster  = $59          ; 4
follow   = $5d          ; 4
each      = $61          ; sectors in a cluster
nth      = $62          ; of them
entry    = $63          ; 2
name     = $65          ; where in `path` the name begins that is looked for
good     = $66          ; its long name has been right so far
n        = $67          ; 2

.macro copy4 from, target
	.repeat 4, i
	lda from+i
	sta target+i
	.endrepeat
.endmacro
.macro add4 target, more
	clc
	.repeat 4, i
	lda target+i
	adc more+i
	sta target+i
	.endrepeat
.endmacro

; C = 0: done, and the number is in its place.
find_data:
	php
	sei
	jsr find
	bcs :+
	ldx #3
@put:	lda sect,x
	sta f:DATA_HOLE,x
	dex
	bpl @put
	stz spi_ctrl
	plp
	clc
	rts
:	stz spi_ctrl
	plp
	sec
	rts

no_card:
	sec
	rts

find:
	ldx path_length         ; big: dat
	lda #'d'
	sta path-3,x
	lda #'a'
	sta path-2,x
	lda #'t'
	sta path-1,x
	jsr start_card
	bcs no_card
	stz sect
	stz sect+1
	stz sect+2
	stz sect+3
	jsr read
	bcs no_card
	jsr is_fat32
	beq :+
	copy4 sector+454, sect
	jsr read
	bcs no_card
	jsr is_fat32
	bne no_card
:	clc                     ; the table begins after what is kept free
	lda sect
	adc sector+14
	sta fat
	lda sect+1
	adc sector+15
	sta fat+1
	lda sect+2
	adc #0
	sta fat+2
	lda sect+3
	adc #0
	sta fat+3
	copy4 fat, files
	ldx sector+16
:	add4 files, sector+36
	dex
	bne :-
	lda sector+13
	sta each
	copy4 sector+44, cluster

	ldx #0                  ; "0:" may be in front
	lda path+1
	cmp #':'
	bne :+
	ldx #2
:	lda path,x
	cmp #'/'
	bne :+
	inx
	bra :-
:	stx name
folder:
	jsr search
	jcs lost_it
	ldx name                ; another name after this one?
:	lda path,x
	beq the_file
	inx
	cmp #'/'
	bne :-
	stx name
	jsr its_cluster
	bra folder

the_file:
	ldy #28                 ; its size, to the byte
	lda (entry),y
	jne lost_it
	iny
	lda (entry),y
	cmp #<(DATA_SECTORS * 2)
	jne lost_it
	iny
	lda (entry),y
	cmp #<(DATA_SECTORS / 128)
	jne lost_it
	iny
	lda (entry),y
	cmp #<(DATA_SECTORS / 32768)
	jne lost_it
	jsr its_cluster
	jsr cluster_sector      ; the answer
	lda sect
	pha
	lda sect+1
	pha
	lda sect+2
	pha
	lda sect+3
	pha
	lda #<DATA_SECTORS
	sta n
	lda #>DATA_SECTORS
	sta n+1
one_piece:
	sec                     ; the last cluster?
	lda n
	sbc each
	sta n
	lda n+1
	sbc #0
	sta n+1
	bcc whole
	ora n
	beq whole
	jsr next_cluster
	bcs pieces
	inc cluster
	bne :+
	inc cluster+1
	bne :+
	inc cluster+2
	bne :+
	inc cluster+3
:	ldx #3
:	lda follow,x
	cmp cluster,x
	bne pieces
	dex
	bpl :-
	bra one_piece
whole:
	clc
	bra :+
pieces:
	sec
:	pla
	sta sect+3
	pla
	sta sect+2
	pla
	sta sect+1
	pla
	sta sect
	rts
lost_it:
	sec
	rts

is_fat32:                       ; Z = 1: `sector` begins one
	lda sector+82
	cmp #'F'
	bne :+
	lda sector+83
	cmp #'A'
	bne :+
	lda sector+84
	cmp #'T'
	bne :+
	lda sector+13
	beq :++                 ; (no sectors in a cluster: it is not)
	lda #0
:	rts
:	inc
	rts

its_cluster:                    ; of the entry that was found
	ldy #26
	lda (entry),y
	sta cluster
	iny
	lda (entry),y
	sta cluster+1
	ldy #20
	lda (entry),y
	sta cluster+2
	iny
	lda (entry),y
	and #$0f
	sta cluster+3
	rts

; sect = the first sector of `cluster`.
cluster_sector:
	sec
	lda cluster
	sbc #2
	sta sect
	.repeat 3, i
	lda cluster+1+i
	sbc #0
	sta sect+1+i
	.endrepeat
	lda each
:	lsr
	beq :+
	asl sect
	rol sect+1
	rol sect+2
	rol sect+3
	bra :-
:	add4 sect, files
	rts

; follow = the cluster after `cluster`. C = 1: there is none.
next_cluster:
	lda cluster             ; 128 to a sector
	asl
	lda cluster+1
	rol
	sta sect
	lda cluster+2
	rol
	sta sect+1
	lda cluster+3
	rol
	sta sect+2
	stz sect+3
	add4 sect, fat
	jsr read
	bcs :+++
	lda cluster
	asl
	asl
	tay
	lda #<sector
	sta entry
	lda #>sector
	adc #0                  ; (bit 6 of the number, by the second asl)
	sta entry+1
	ldx #0
:	lda (entry),y
	sta follow,x
	iny
	inx
	cpx #4
	bne :-
	lda follow+3
	and #$0f
	sta follow+3
	cmp #$0f                ; $0ffffff8 and more: the end
	bne :+
	lda follow+2
	cmp #$ff
	beq :++
:	clc
	rts
:	sec
	rts

; The folder at `cluster`: `entry` = what is called as in `path` from `name` on. C = 1: nothing is.
search:
	stz good
in_cluster:
	jsr cluster_sector
	lda each
	sta nth
in_sector:
	jsr read
	bcs none
	lda #<sector
	sta entry
	lda #>sector
	sta entry+1
one:
	lda (entry)
	beq none
	cmp #$e5
	beq not_it
	ldy #11
	lda (entry),y
	cmp #$0f
	beq long
	and #8                  ; the name of the card
	bne not_it
	lda good
	bne found
	jsr short_name
	bcs found
not_it:
	stz good
on:
	clc
	lda entry
	adc #32
	sta entry
	bcc :+
	inc entry+1
:	lda entry
	cmp #<(sector+512)
	bne one
	lda entry+1
	cmp #>(sector+512)
	bne one
	inc sect
	bne :+
	inc sect+1
	bne :+
	inc sect+2
	bne :+
	inc sect+3
:	dec nth
	bne in_sector
	jsr next_cluster
	bcs none
	copy4 follow, cluster
	bra in_cluster
long:
	jsr long_name
	bra on
found:
	clc
	rts
none:
	sec
	rts

; A = the letter at x of `path`, small ones made capital; 0 at the end of the name.
wanted:
	lda path,x
	cmp #'/'
	beq :+
capital:
	cmp #'a'
	bcc :++
	cmp #'z'+1
	bcs :++
	and #$df
	rts
:	lda #0
:	rts

; Thirteen letters of a long name; the last part comes first.
long_name:
	lda (entry)
	and #$40
	beq :+
	lda #1
	sta good
:	lda good
	beq bad_name
	lda (entry)             ; which part: x = name + 13 * (part - 1)
	and #$1f
	tay
	lda name
:	dey
	beq :+
	clc
	adc #13
	bra :-
:	tax
	phy                     ; (y is 0: which letter)
letter:
	ply
	phy
	lda letters,y
	tay
	iny
	lda (entry),y
	bne wrong               ; not a letter we know
	dey
	lda (entry),y
	beq its_end
	jsr capital
	sta follow
	jsr wanted
	cmp follow
	bne wrong
	inx
	ply
	iny
	phy
	cpy #13
	bne letter
	lda (entry)             ; full: then a last part has to be the end
	and #$40
	beq right
its_end:
	jsr wanted
	cmp #0
	bne wrong
right:
	ply
	rts
wrong:
	ply
bad_name:
	stz good
	rts
letters: .byte 1,3,5,7,9,14,16,18,20,22,24,28,30

; C = 1: the short name is right.
short_name:
	ldx name
	ldy #0
@name:	lda (entry),y
	cmp #' '
	beq @dot
	sta follow
	jsr wanted
	cmp follow
	bne @no
	inx
	iny
	cpy #8
	bne @name
@dot:	ldy #8
	lda (entry),y
	cmp #' '
	beq @end
	jsr wanted
	cmp #'.'
	bne @no
	inx
@more:	lda (entry),y
	cmp #' '
	beq @end
	sta follow
	jsr wanted
	cmp follow
	bne @no
	inx
	iny
	cpy #11
	bne @more
@end:	jsr wanted
	cmp #0
	bne @no
	sec
	rts
@no:	clc
	rts

; ---- the card itself -------------------------------------------------------

; C = 1: no card, or one that does not count in sectors.
start_card:
	lda #2
	sta speed
	lda #$ff
	sta held+3              ; nothing is in `sector`
	lda #20
	sta nth
@again:	dec nth
	beq @no
	lda #2
	sta spi_ctrl
	ldx #20
:	jsr receive
	dex
	bne :-
	ldx #0
	jsr order
	cmp #1
	bne @again
	ldx #6
	jsr order
	cmp #1
	bne @no
	jsr receive4
	cmp #$aa
	bne @no
	stz n
	stz n+1
:	ldx #12
	jsr order
	ldx #18
	jsr order
	beq :+
	inc n
	bne :-
	inc n+1
	lda n+1
	cmp #16
	bne :-
@no:	sec
	rts
:	ldx #24
	jsr order
	bne @no
	jsr receive
	and #$40
	beq @no
	jsr receive
	jsr receive
	jsr receive
	stz speed
	clc
	rts

; The sector `sect`, if it is not there already.
read:
	ldx #3
:	lda sect,x
	cmp held,x
	bne :+
	dex
	bpl :-
	clc
	rts
:	copy4 sect, held
	lda #$51
	sta packet
	lda sect+3
	sta packet+1
	lda sect+2
	sta packet+2
	lda sect+1
	sta packet+3
	lda sect
	sta packet+4
	lda #1
	sta packet+5
	jsr send
	bne @no
	ldx #0
	ldy #0
:	jsr receive
	cmp #$fe
	beq :+
	dex
	bne :-
	dey
	bne :-
@no:	lda #$ff
	sta held+3
	sec
	rts
:	ldy #0
:	jsr receive
	sta sector,y
	iny
	bne :-
:	jsr receive
	sta sector+256,y
	iny
	bne :-
	jsr receive
	jsr receive
	clc
	rts

receive4:
	jsr receive
	jsr receive
	jsr receive
receive:
	lda #$ff
exchange:
	sta spi_data
:	bit spi_ctrl
	bmi :-
	lda spi_data
	rts

; The order at x of the list; A, and Z = 1 when it is 0: the answer.
order:
	ldy #0
:	lda orders,x
	sta packet,y
	inx
	iny
	cpy #6
	bne :-
send:
	lda speed
	sta spi_ctrl
	jsr receive
	lda speed
	inc
	sta spi_ctrl
	jsr receive
	ldx #0
:	lda packet,x
	jsr exchange
	inx
	cpx #6
	bne :-
	ldx #16
:	jsr receive
	bpl :+
	dex
	bne :-
:	cmp #0
	rts
orders:
	.byte $40,0,0,0,0,$95
	.byte $48,0,0,1,$aa,$87
	.byte $77,0,0,0,0,1
	.byte $69,$40,0,0,0,1
	.byte $7a,0,0,0,0,1
