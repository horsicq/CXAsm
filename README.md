# CXAsm

CXAsm is a C11 command-line assembler that turns assembly into flat bytes.
It can write a binary file or format its output as hex, a C array, or a Python
bytes literal. Output contains no executable headers, object files, or relocations.

## Quick start

```sh
cxasm -a x64 -q -e 'nop'
# 90

cxasm -a arm64 -o program.bin program.asm
cxasm --list-architectures
```

| To | Use |
| --- | --- |
| Assemble a file | `cxasm -a x86 input.asm` |
| Read from standard input | `cxasm -a x86 -` |
| Assemble lines from the command line | `cxasm -e 'nop' -e 'nop'` |
| Write raw bytes to a file | `cxasm -o output.bin input.asm` |
| Print a C array | `cxasm -f c --var code input.asm` |

CXAsm prints spaced hex by default. With `-o`, it writes raw bytes by default.
Use `-f` to select an explicit format.

## Targets

| Family | Example processor names |
| --- | --- |
| x86 and Arm | `x86-16`, `x86`, `x64`, `arm`, `thumb`, `arm64` |
| MIPS | `mips32r2`, `mips64r6el`, `micromips`, `mips16`, `nanomips` |
| Motorola 68000 | `m68000`, `m68020+fpu`, `m68040`, `cpu32` |
| PowerPC and Cell SPU | `ppc32`, `ppc64le`, `power10`, `vle`, `a2qpx`, `spu` |
| MOS 6502 | `6502`, `65c02`, `65816`, `65ce02`, `huc6280` |
| Intel and Z80 | `8080`, `8085`, `z80`, `sm83`, `ez80-adl` |
| Motorola 6800 | `6800`, `6809`, `hd6309`, `68hc11`, `68hc12` |

## Documentation

| Guide | What's covered |
| --- | --- |
| [Build](docs/BUILD.md) | Requirements, CMake presets, dependencies, and tests |
| [CLI](docs/CLI.md) | Input, output formats, options, and exit codes |
| [Architectures](docs/ARCHITECTURES.md) | Processor profiles, syntax, and encoding coverage |

MIT license. See [LICENSE](LICENSE).

Visual Basic 5/6 raw P-code is available as `-a vb5pcode` and `-a vb6pcode`
when compatible xxbyte is present. `CXASM_USE_VBPCODE=OFF` disables it; an absent
xxbyte automatically disables it even when requested ON. Registry, help and
version output report effective availability. Input works through files, stdin
or repeated `-e`; output is one raw procedure at origin zero, without PE/pool
metadata. Numeric indices and xxbyte exact `.opHH`/`.opHHHH`, `bits16/32/64`
syntax preserve aliases and literal bits. Intrinsic event tables are independently validated for each mode. The pinned-runtime
operand review is complete under the frame-safety assumption stated below; no runtime
execution or real-program round-trip claim is made.

IA-64 assembly is available with `-a ia64` (also `itanium`, `itanium2`,
`itanium9300`, `itanium9500` and `ia64-sdm23`). Explicit bundles such as
`-e "{ .mii add r8=r9,r10; nop.i 0; nop.i 0 }"` and automatic packing are supported.
Write `;;` for explicit stops. Automatic mode inserts boundaries for modeled
dependencies and required placement; explicit/braced code preserves bytes and
prints warnings, or fails with `--ia64-dependency-error`. Missing or misplaced
`srlz.d`/`srlz.i` serialization is warned about, never inserted. A label is a
possible branch target: predicate and index-register knowledge is not carried
across it. Not checked: implementation-specific RSE state, register values
the source does not establish and the special cases the manuals leave open.
Two design decisions are open and not made in this release: whether `srlz`
may ever be inserted, and whether directives that restate predicate relations
or register values after a label are added (GNU has `.pred.rel` and
`.reg.val`). Source-frame declarations and `.framecheck strict` are
supported. See [architectures](docs/ARCHITECTURES.md) and
[VB P-code](docs/VB_PCODE.md) for coverage and limits.

Operand review covers all 2,296 mode/slot mappings and 1,519 handler entries
for the pinned VB5/VB6 DLLs after V0–V33, with zero pending or undecidable
mappings. V33
completion explicitly assumes that runtime-computed buffers do not overwrite
callee-saved register slots or return addresses unless derived from those slots;
this is a frame-safety assumption, not a proved memory-safety property. See [VB review limits](docs/VB_PCODE.md).

Q2–Q3 also harden VB import/pointer bounds and complete UTF16 member-name
presentation. ParmAry1St's second operand is now a signed element index in both
modes; `ParmAry1St.opFC8F arg_0, -1` preserves bytes `FC 8F 00 00 FF FF`.
The pinned-runtime operand review is complete under the stated frame-safety
assumption; other runtime versions remain unverified. Ordinary STOP trimming, ASCII code-page presentation, external typelib/
private names and independent compiler-produced samples remain limitations.
IA-64 enforces the shared AR/CR/unit/write-back restrictions and operand-sensitive
IIB0/1 availability. Round A full-scope static/manual acceptance passes:
123 formats, 2,812 recipes, 485 aliases and all six topics; zero pending ledger
items. Reserved/ignored fields, PSR masks, alias source boundaries and optional
facilities are reviewed. Native catalog checks accept 12,515 profile/unit
tuples and reject 2,180 unavailable combinations. GNU source-to-byte assembly
is exact for 2,314 / 2,939 catalog cases and 639 / 641 alias cases. W1's five
decoder configurations from four lineages support 2,314 catalog byte specimens
and all 641 alias byte specimens. Final catalog classes are 1,789 GNU exact,
zero independent-only exact, 525 witness-disagreement/manual-resolved and 625
manual-only; aliases are 629 GNU exact and 12 witness-disagreement/manual-resolved.
There are zero unexplained disagreements. Two GNU MLX source spellings remain
unsupported despite their exact byte witnesses. The 625 manual-only catalog
entries, 2^64 unsigned compare-alias source endpoint, unadvertised
9000/9100/9700 profiles and unrecovered manual revision 327132-002 remain limits.
NaT, privilege, PSR/RSC faults and RSE spill/fill remain execution-only;
no IA-64 hardware execution is claimed.
