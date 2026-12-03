.segment "CODE"

.proc main
    lda #5
    sec
    sbc #5 

    beq is_zero

    lda #10 
    jmp done

is_zero:
    lda #%11111111
	sta 6000
	lda #%00100111
	sta 6001
	lda 6000
	and 6001
	; LAST ACCUMULATOR MUST BE : 39

done:
    nop
.endproc