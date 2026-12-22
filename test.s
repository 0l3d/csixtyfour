.segment "CODE"

.proc main
    ldx #5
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
    ; LAST ACCUMULATOR MUST BE : 88
    ora 6001 
	; LAST ACCUMULATOR MUST BE : 127
    lda #%10000000
    bit 6000
    ; LAST ACCUMULATOR MUST BE : -128

done:
    nop
.endproc