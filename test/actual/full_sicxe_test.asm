FULLXE  START   1000
. ==========================================
. FORMAT 1
. ==========================================
        FIX
        FLOAT
        HIO
        NORM
        SIO
        TIO

. ==========================================
. FORMAT 2
. ==========================================
        CLEAR   A
        CLEAR   X
        CLEAR   L
        CLEAR   B
        CLEAR   S
        CLEAR   T
        CLEAR   F
        CLEAR   SW
        TIXR    A
        TIXR    X
        ADDR    A,B
        ADDR    X,L
        SUBR    S,T
        MULR    F,A
        DIVR    B,X
        COMPR   A,S
        RMO     A,X
        SHIFTL  A,1
        SHIFTL  X,16
        SHIFTR  L,8
        SVC     0
        SVC     15

. ==========================================
. FORMAT 3 - SIMPLE, IMMEDIATE, INDIRECT, INDEXED
. ==========================================
        LDA     VALUE
        LDA     #5
        +LDA     #VALUE
        LDA     @VALUE
        LDA     VALUE,X
        STA     VALUE
        STX     VALUE
        LDX     #10
        COMP    VALUE
        COMP    #0
        J       SUBR
        JEQ     SUBR
        JGT     SUBR
        JLT     SUBR
        JSUB    SUBR
        RSUB

. ==========================================
. FORMAT 4 (EXTENDED)
. ==========================================
        +LDA    VALUE
        +STA    VALUE
        +JSUB   SUBR
        +RSUB
        +LDX    #VALUE

. ==========================================
. DATA DIRECTIVES
. ==========================================
VALUE   WORD    1234
NEG     WORD    -5
ZERO    WORD    0
CH1     BYTE    C'EOF'
CH2     BYTE    C'HELLO WORLD'
CH3     BYTE    X'F1'
CH4     BYTE    X'0123456789ABCDEF'

. ==========================================
. STORAGE DIRECTIVES
// ==========================================
BUF1    RESW    1
BUF2    RESW    10
BUF3    RESB    1
BUF4    RESB    256

. ==========================================
. LITERALS
. ==========================================
        LDA     =C'EOF'
        LDA     =X'F1'
        LDA     =C'EOF'
        LTORG
        LDA     =C'ABC'
        LDA     =X'ABCD'

//==========================================
. BASE / NOBASE
. ==========================================
        BASE    BUF4
        LDA     VALUE
        LDA     BUF4
        NOBASE
        LDA     VALUE

SUBR    RSUB
        END     FULLXE