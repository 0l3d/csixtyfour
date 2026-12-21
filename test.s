.segment "CODE"

.proc main
    lda #5
    sec
    sbc #5 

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
    ; LAST ACCUMULATOR MUST BE : 88
    ora 6001 
	; LAST ACCUMULATOR MUST BE : 127

done:
    nop
.endproc