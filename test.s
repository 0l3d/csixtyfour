.segment "CODE"

.proc main
    ldx #3
    inx
    sec
    cpx #5

    beq is_zero

    jsr rett

is_zero:
    lda #%01111111
	sta 6000
	lda #%00100111
	sta 6001
	lda 6000
	eor 6001
    inc 6001 
    lda 6001
    inc 6001 
    lda 6001 
    ror
    rol
    lsr
    asl
    ; last accumulator must be : 40
    jmp done

rett:
    lda #10 
    rts

done:
    nop

.endproc