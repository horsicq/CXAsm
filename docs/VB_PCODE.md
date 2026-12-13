# VB P-code

Visual Basic 5/6 raw P-code is available as `-a vb5pcode` and `-a vb6pcode`
when compatible xxbyte is present. `CXASM_USE_VBPCODE=OFF` disables it; an absent
xxbyte automatically disables it even when requested ON. Registry, help and
version output report effective availability. Input works through files, stdin
or repeated `-e`; output is one raw procedure at origin zero, without PE/pool
metadata. Numeric indices and xxbyte exact `.opHH`/`.opHHHH`, `bits16/32/64`
syntax preserve aliases and literal bits. Intrinsic event tables are independently validated for each mode. Independent operand review covers 368 handlers / 728 mappings;
1,151 handlers / 1,568 mappings remain pending. The full
operand-handler audit remains incomplete; no runtime execution or real-program round-trip claim is made.
