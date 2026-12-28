; sp.py asset: data/back.bin
; symbol: back_bin
; Written by sp.py asset add --no-size. Remove it with: sp.py asset remove back_bin own
; back_bin is the first byte of data/back.bin. No length is stored after the data.

SECTION BANK_21_H

PUBLIC _back_bin

_back_bin:
    BINARY "../../data/back.bin"
