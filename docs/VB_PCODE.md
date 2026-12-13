# VB P-code

Visual Basic 5/6 raw P-code is available as `-a vb5pcode` and `-a vb6pcode`
when compatible xxbyte is present. `CXASM_USE_VBPCODE=OFF` disables it; an absent
xxbyte automatically disables it even when requested ON. Registry, help and
version output report effective availability. Input works through files, stdin
or repeated `-e`; output is one raw procedure at origin zero, without PE/pool
metadata. Numeric indices and xxbyte exact `.opHH`/`.opHHHH`, `bits16/32/64`
syntax preserve aliases and literal bits. Intrinsic event tables are independently validated for each mode. Independent operand review covers 422 handlers / 802 mappings;
1,097 handlers / 1,494 mappings remain pending. The full
operand-handler audit remains incomplete; no runtime execution or real-program round-trip claim is made.

Q2–Q3 also harden VB import/pointer bounds and complete UTF16 member-name
presentation. ParmAry1St's second operand is now a signed element index in both
modes; `ParmAry1St.opFC8F arg_0, -1` preserves bytes `FC 8F 00 00 FF FF`.
The remaining 1,494 mappings require helper/cursor/exception and variable-list
review. Ordinary STOP trimming, ASCII code-page presentation, external typelib/
private names and independent compiler-produced samples remain limitations.
