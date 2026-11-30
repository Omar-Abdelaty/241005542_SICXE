// Lowercase and mixed-case SIC/XE test with // comments
lower	start	2000

// Blank lines and comment styles
. Traditional dot comment
	+ldb	#len
	base	len
	clear	x
	tixr	t
	shiftl	a,1
	shiftl	a,16
	svc	0
	svc	15
	addr	s,t
	+lda	#0
	ldx	#0
	lda	buf,X
	sta	out
	nobase
	rsub
buf	resb	16
len	resw	1
out	resw	1
	end	lower