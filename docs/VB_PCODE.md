# VB P-code

Visual Basic 5/6 raw P-code is available as `-a vb5pcode` and `-a vb6pcode`
when compatible xxbyte is present. `CXASM_USE_VBPCODE=OFF` disables it; an absent
xxbyte automatically disables it even when requested ON. Registry, help and
version output report effective availability. Input works through files, stdin
or repeated `-e`; output is one raw procedure at origin zero, without PE/pool
metadata. Numeric indices and xxbyte exact `.opHH`/`.opHHHH`, `bits16/32/64`
syntax preserve aliases and literal bits. Intrinsic event tables are independently validated for each mode. Operand review covers all 2,296 mode/slot mappings and 1,519 handler entries
for the pinned VB5/VB6 DLLs after V0–V33, with zero pending or undecidable
mappings. VB5 contributes 1,138 mappings / 750 handlers; VB6 contributes
1,158 mappings / 769 handlers. The 3,062 dispatch cells contain 2,296 valid
and 766 invalid entries, with zero mismatches. V33
completion explicitly assumes that runtime-computed buffers do not overwrite
callee-saved register slots or return addresses unless derived from those slots;
this is a frame-safety assumption, not a proved memory-safety property.
Exact assembler catalog coverage is 2,296 mode/slot round trips and 1,607
canonical name/mode cases, including all 345 extra VB6 aliases. The 40 variable
mode/slot mappings retain separate list-layout proofs. These shared-decoder
checks are distinct from the runtime-derived operand review. The catalog
makes 15,453 assembly attempts: 14,593 accepted and 860 expected rejections,
including 766 invalid selectors and 20 VB6-only selector rejections in VB5.
All 20 variable slots per mode (17 names, seven recipes) are represented by
148 exact cases, 84 malformed/overflow rejection checks and 148 truncations.
These dimensions overlap; they are not additional opcode coverage. No runtime
execution or real-program round-trip claim is made.

Q2–Q3 also harden VB import/pointer bounds and complete UTF16 member-name
presentation. ParmAry1St's second operand is now a signed element index in both
modes; `ParmAry1St.opFC8F arg_0, -1` preserves bytes `FC 8F 00 00 FF FF`.
The pinned-runtime operand review is complete under the stated frame-safety
assumption; other runtime versions remain unverified. Ordinary STOP trimming, ASCII code-page presentation, external typelib/
private names and independent compiler-produced samples remain limitations.
