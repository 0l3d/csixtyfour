.segment "CODE"

.proc main
    ldx #4
    inx
    sec
    cpx #5

    beq is_zero

    lda #10 
    jmp done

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

done:
    nop
.endproc