FMT34   START   1000
. --- Simple Addressing (PC-relative) ---
        LDA     VALUE       . Should use PC-relative (p=1)
. --- Immediate Addressing (#) ---
        LDA     #5          . Immediate number
        LDA     #VALUE      . Immediate symbol
. --- Indirect Addressing (@) ---
        LDA     @VALUE      . Indirect
. --- Indexed Addressing (,X) ---
        LDA     VALUE,X     . Indexed (x=1)
. --- Format 4 (Extended) ---
        +LDA    VALUE       . Format 4, e=1, 20-bit address
. --- Data Section ---
VALUE   WORD    1234
        END     FMT34