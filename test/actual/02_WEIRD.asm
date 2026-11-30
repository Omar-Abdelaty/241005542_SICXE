// Lowercase and mixed-case SIC/XE test with // comments
lower	start	2000

// Blank lines and comment styles
. Traditional dot comment
	clear	x
	tixr	t
	shiftl	a,1
	shiftl	a,16
	svc	0
	svc	15
	addr	s,t
	+lda	#0
	ldx	#0
	lda	buf,x
	sta	out
	rsup_check	. keep valid instruction below
	rsub
buf	resb	10
out	resw	1
	end	lower