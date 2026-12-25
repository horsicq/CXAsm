# Architecture reference

Use `cxasm --list-architectures` to see the processor names supported by your
build. Select a processor with `--arch` or a `processor` directive in the source.

| Target | Example profiles | Byte order and mode |
| --- | --- | --- |
| x86 | `x86-16`, `x86`, `x64` | Little-endian. The profile selects the default instruction mode. |
| Arm | `arm`, `thumb`, `arm64` | Selects A32, T32, or A64. |
| [MIPS](#mips) | `mips32r2`, `mips64r6el`, `micromips`, `mips16`, `nanomips` | Most profiles default to big-endian. nanoMIPS defaults to little-endian. |
| [Motorola 68000](#motorola-68000-family) | `m68000`, `m68020+fpu`, `m68040`, `cpu32` | Big-endian, using Motorola syntax. |
| [PowerPC](#powerpc) | `ppc32`, `ppc64le`, `power10`, `403gcx`, `vle`, `a2qpx` | Classic profiles accept `le` variants. VLE instructions are always big-endian. |
| [Cell SPU](#cell-spu) | `spu`, `cell-spu`, `spu12-dp` | Big-endian instructions, separately configurable data byte order. |
| [MOS 6502](#mos-6502-family) | `6502`, `65c02`, `65816`, `65ce02`, `huc6280` | Little-endian, with explicit width declarations for 65816 and 65802. |
| [Intel / Z80](#intel--z80-family) | `8080`, `8085`, `z80`, `sm83`, `ez80-adl` | Little-endian. eZ80 supports 16-bit and 24-bit modes. |
| [Motorola 6800](#motorola-6800-family) | `6800`, `6809`, `hd6309`, `68hc11`, `68hc12` | Big-endian, with 16-bit logical addresses. |

See the [xxasm README](https://github.com/horsicq/xxasm) for source syntax and
processor-specific instruction coverage.

## MIPS

MIPS names default to big-endian (append `el` for little-endian, as in
`mipsel` or `mips32r6el`); nanoMIPS defaults to little-endian. Branch and jump
operands are absolute addresses, and delay slots are never filled
automatically. See the xxasm README for the full MIPS rules.

## Motorola 68000 family

M68K uses Motorola syntax (`move.l (8,a0),d1`, `d0-d7/a0-a6`, `$hex`, `#imm`;
GNU's `%d0` register spelling is accepted) and is always big-endian. Branch
and PC-relative operands are target addresses; branch and address sizes are
chosen automatically. `fpu on` / `pmmu on` add a 68881 or 68851 to a 68020 or
68030. See the xxasm README for the M68K rules.

## PowerPC

PowerPC accepts numeric or named registers (`addi 3,4,8`, `lwz r3,8(r1)`),
`@l`/`@h`/`@ha` expression fragments, and one-instruction `li`/`lis`/`la`
pseudo-ops. Names default to big-endian; append `le` for little-endian storage.
Use an explicit capable CPU such as `power7le` for VSX; the generic `ppc64le`
profile is a scalar baseline. Branch operands are target addresses and must fit
their aligned encoded range; no long branches are synthesized. VLE selects its
own 16/32-bit encoding and always stores instructions big-endian. The VLE-only
`e200z0` and `e200z0h` names select it automatically; `e200z3`, `e200z4`,
`e200z6` and `e200z7` default to classic Book-E and accept `isa vle`.
Exact MPC5777M `e200z425bn3` and `e200z710n3` profiles also select VLE
automatically and provide scalar EFPU2 and MPU instructions. Only `e200z425bn3`
provides the 678 declared LSP forms; `lsp on/off` and `efp on/off` select
independent facilities. Their `le` names change data byte order while
instructions remain big-endian. These exact cores do not widen the older
generic e200 profiles or claim full SPE2.1 and per-SoC coverage.
`e500mc` is 32-bit; `e5500` and `e6500` default to 64-bit, with VMX on `e6500`
and no SPE on these three profiles. POWER10 includes paired-VSR transfers and
masked prefixed MMA; 64-byte instruction-boundary restrictions still apply.
Profiles cover the instruction inventories documented in the xxasm README and
[ppc_coverage.md](https://github.com/horsicq/xxasm/blob/master/docs/ppc_coverage.md). `power`/`power2` select original 32-bit RS/6000 dialects;
`403gcx` adds the audited MMU subset without changing `403` (GA). `460ex`
selects the documented EX/EXr/GT core and scalar-FPU subset, excluding record
and square-root FP forms; the existing `460` remains a 440-compatible subset.
A2 uses original-A2 watch encodings, the zero-immediate `attn` subset, all eight
external-PID transfers, distinct XO371 `mftb`, and explicit core/QPX ownership.
The `mfaxucr0`/`mtaxucr0` aliases select SPR976 only on `a2qpx`; its implemented
width remains unspecified. Profiles do not imply complete processor support:
source-qualified SPR inventories, POWER6 raw transfers, full SPE2.1 and Xenon
VMX128 remain outside the declared coverage. Retained independent PPC assembly
has 43,891 exact pairs; completeness still fails for 62 sampled pairs: the
original 58 (six VLE debug hints, eight A2 watch cases, four e6500 elemental-sync
cases and 40 historical POWER cases) and four new exact-core DNH cases. Four
PNOP pairs have only ignored-field equivalence. The new exact cores have 1,150
exact pairs out of 1,154; Ghidra supplies the two signed LSP comparison witnesses
with register-spelling adapters, while the vendor assembler's wrong signedness
bit remains a classified disagreement. These counts are encoding evidence.
All 80 new A2 pairs have exact witnesses; QPX retains 472 canonical and 48 alias
witnesses from pinned LLVM10. Encoding tests and bounded QEMU probes do not
certify physical-hardware or complete floating-point numerical behavior.
The retained emulator failures remain 18 historical and 64 POWER10 numerical
cases plus seven privileged cases. Native Microsoft Windows and physical PPC
execution remain untested; AMD64 PE tests run under Wine separately.

## Cell SPU

SPU has separate `spu` (required ISA 1.0), `cell-spu` (adds Cell/MFC channel
names), and `spu12-dp` (adds five optional ISA 1.2 double-precision compare/test
operations) profiles. Registers use `$0`..`$127` or `$LR`/`$SP`; quote source
strings to prevent shell expansion. Instructions always occupy four big-endian
bytes, while `endian` selects data-directive byte order independently. SPU's
128-bit registers do not change its 32-bit addressing mode. Its 199 declared
forms and 587 form/profile pairs have exact independent GNU assembly witnesses;
SPU execution and numerical behavior remain untested. See xxasm [spu.md](https://github.com/horsicq/xxasm/blob/master/docs/spu.md)
for channels, local labels, address fragments and local-store wrapping rules.

## MOS 6502 family

Select `6502`, common `65c02`, `r65c02`, `w65c02s`, `65816`, `65802`,
`65ce02` or `huc6280` with `--arch` or a source `processor` directive. Encodings and data are little
endian. 65802 retains logical 24-bit bank calculations with a 16-bit physical
address bus. The `6502` profile enables all 105 undocumented NMOS opcode cells
by default, including JAM and unstable encodings. These are community-documented,
not manufacturer-documented. Use `--no-undocumented` or `.undocumented off`
to disable them.
Rockwell bit operations and WDC WAI/STP remain specific to their profiles.

```asm
processor 65816
.native
.a16
.i8
lda #$1234
ldx #$56
sta a:$2000
```

Width declarations emit no instructions and do not infer state from REP/SEP,
PLP, RTI or XCE. `.emulation` restores eight-bit widths. `z:`, `a:` and `f:`
select encoded direct-page, absolute16 and long24 operands; 65816 unknown
D/DBR registers never imply direct-page addressing. `$hex`, `%binary`, `*`
(current PC), `.db` and `.dw` are accepted. BRK includes a signature byte:
`brk #$12`, or zero for bare `brk`. HuC6280 instead uses one-byte bare BRK.
Exact duplicate-opcode syntax such as
`nop.op02 #$12` preserves WDC NOP bytes. Branches must fit their signed range
and remain in the 65816 program bank; flat instructions may not straddle it.

```sh
cxasm -a 6502 -f hexstr -e 'lda #$12' -e 'sta z:$34'
cxasm -a 65816 -e '.native' -e '.a16' -e 'lda #$1234'
```

Retained MOS audits cover 4,101 form/state tuples with exact internal
round trips. All 490 added 65CE02/HuC6280 opcode/profile tuples have exact
independent mnemonic witnesses. The six earlier documented profiles retain
3,315 mnemonic witnesses and 40 WDC reserved-NOP witnesses from independent raw-data assembly plus two decoders.
All 105 added NMOS cells have two independent oracle witnesses and a named
community reference. R6 adds `65ce02` with Z/base-page/word-relative forms
and `huc6280` with mapper, port, TST and seven-byte block transfers.
Non-one-hot TAM/TMA masks are community-documented, not manufacturer-documented;
multi-bit TMA execution is undefined. Nonzero ignored AUG payloads lack exact
external mnemonic witnesses. 4510/45GS02 remain unsupported. See xxasm
[mos65xx.md](https://github.com/horsicq/xxasm/blob/master/docs/mos65xx.md) for syntax, aliases and instability notes.

## Intel / Z80 family

The documented Z80 family is available through `--arch z80`, `8080`, `8085`,
`z180`, `hd64180` and `sm83` (`gbz80`/`lr35902`). Source defaults to Zilog syntax;
use `.syntax intel` for Intel 8080/8085 mnemonics. AF' works in source and `-e`
arguments. These profiles use fixed little-endian operands/data and 16-bit
addresses. SM83 STOP emits `10 00`. The `z80` profile enables its supported
undocumented opcodes by default. These have community documentation rather than
manufacturer documentation; `--no-undocumented` or `.undocumented off` disables
them. `ez80` and `ez80-adl`
select Z80 mode and 24-bit ADL mode. `.adl 0/1` declares mode without emitting
instructions; `.s/.l/.is/.il` and combined `.sis/.lis/.sil/.lil` suffixes
select per-instruction widths. Unknown MBASE values are not inferred. The
profiles include qualified F91 transfers, without promising them on earlier
derivatives; source-illegal suffixes and repeated mode/index prefixes reject.

Retained earlier audits cover 4,924 tuples; eZ80 adds 9,196 profile/mode
tuples with exact round trips. Its 4,598 distinct mode/forms have 4,578
mnemonic witnesses and 20 raw-data/two-decoder witnesses. All 3,150 earlier
documented tuples have independent witnesses, including six ED63/ED6B raw-data/two-decoder witnesses.
The undocumented Z80 set includes 1,076 qualified cells: index halves, SLL/SL1,
indexed-CB copies, IN/OUT variants, ED mirrors/NOPs and single ignored DD/FD
prefixes. Six ED cells and repeated/ED-prefix chains remain excluded. Exact
selectors such as `neg.oped4c` and `nop.opdd00` preserve alternate bytes.
See xxasm [z80.md](https://github.com/horsicq/xxasm/blob/master/docs/z80.md) for the complete candidate accounting.

## Motorola 6800 family

The Motorola 8/16-bit profiles are `6800`, `6801`, `6803`, `hd6301`, `hd6303`,
`6805`, `68hc05`, `68hc08`, `68hcs08`, `6809`, `hd6309`, `68hc11` and `68hc12`. Select
one with `--arch` or `processor`. These use 16-bit logical addresses and
big-endian instruction operands and data words. HD6309 adds E/F/W/Q/V/MD/zero
registers, TFM, bit operations, divide/multiply and enhanced indexing. These
extensions are community-documented, not manufacturer-documented; their
encodings apply in both emulation and native execution modes.

```asm
processor 6809
.dp $12
lda <$1234
lda.opa6.pb89 0,x
.dw $5678
bra *
```

`.dp` declares the runtime DP value without emitting an instruction; it resets
on processor selection. With the declaration, direct operands are full
addresses in that page. Without it, `<expr` is an explicit encoded byte offset.
`>expr` forces extended addressing. Exact `.opXX` and `.pbXX` selectors must
agree with all operands. CPU12 uses original 68HC12 MOVE PC-relative semantics;
HCS12X/XGATE and reserved factory transfer controls are outside its scope.

All 3,634 intended tuples across thirteen profiles have exact internal round
trips and independent mnemonic assembly witnesses. HD6309 adds 436 nominal
cells and a 5,888-candidate control audit, with six known Capstone computed-
target limitations kept separate from exact two-lineage results. CPU12 excludes
60 factory TMP2/TMP3 transfer controls. TEST requires
hardware production-test mode and WAVR is an internal resume entry. Encoding
checks do not establish execution behavior. See xxasm [m680x.md](https://github.com/horsicq/xxasm/blob/master/docs/m680x.md).

## Retro architecture validation

Across the three retro families, retained R6 audits cover 31 profiles, 6,900
forms and 21,855 mode/state tuples, with 393,194 exact internal byte round
trips and zero gaps/mismatches. Independent evidence labels mnemonic output
separately from raw-directive/two-decoder witnesses. The latter retain failed
mnemonic attempts, require exact bytes from an independent assembler, and
require two independent decoder lineages to agree with the source and
cdisasm on class, length and applicable operands. The 46 earlier documented
aliases and 20 distinct eZ80 mode/forms meet that rule; raw directives earn
no mnemonic-assembly credit and never substitute for implemented instructions.
See xxasm [retro_coverage.md](https://github.com/horsicq/xxasm/blob/master/docs/retro_coverage.md) for the evidence and remaining boundaries.

## Visual Basic P-code (optional)

`vb5pcode` and `vb6pcode` assemble one raw procedure when a compatible xxbyte
backend is enabled. Origin must be zero; labels are uint16 procedure offsets.
Exact opcode and literal selectors preserve aliases and float/UI1 bits. No PE
container, runtime, constant pool or relocation construction is provided.
See [VB P-code](VB_PCODE.md). VB5/VB6 intrinsic event tables have independent runtime-backed validation.
Operand review covers all 2,296 mode/slot mappings and 1,519 handler entries
for the pinned VB5/VB6 DLLs after V0–V33, with zero pending or undecidable
mappings. V33
completion explicitly assumes that runtime-computed buffers do not overwrite
callee-saved register slots or return addresses unless derived from those slots;
this is a frame-safety assumption, not a proved memory-safety property. Catalog round trips are shared-decoder checks.
Absent xxbyte automatically disables both processors, including in published builds.

## IA-64 status

Select `ia64` / `ia64-sdm23`, `itanium`, `itanium2`, `itanium9300` or
`itanium9500`. Instructions occupy little-endian 16-byte bundles. Explicit
`{ .mii ... }` and the other legal templates preserve placement; automatic
packing preserves instruction order and inserts unit nops. Single `;` separates
instructions, `;;` requests a stop, and `#` / `//` introduce comments.

Predicates, catalog completers/aliases, `movl`, `brl`, labels and exact
`.enc<ID>.w<HEX>.l<HEX>` selectors are supported. Branch targets must be bundle
aligned; prediction tags can name slots. Automatic mode (`.auto`, the default)
adds stops for modeled dependencies, 42 mandatory trailing-stop forms and
leading boundaries for alloc/loadrs/flushrs. It preserves source order.
`.explicit` and braced bundles retain written bytes and stops; dependency
warnings name source lines, resource, conflict kind and definite/possible
confidence. `--ia64-dependency-error` makes these conflicts fatal. Padding nops
participate in analysis; an unsafe immutable explicit prefix must supply its
own trailing `;;`.

Serialization is checked: automatic mode places the stops a written `srlz.d`
or `srlz.i` needs, and any other open requirement is a warning naming the
needed instruction. A serialization instruction is never inserted. A label is
a join: predicate and index-register knowledge from above it is not used below
it. Constants loaded with `movl`/`adds`/`addl` and the `alloc` frame prove or
exclude index, region, UNAT-bit and rotating-register overlaps.

Successful assembly does not certify dependency-free execution. Not checked:
register values the source does not establish, branch targets and loop
outcomes, implementation-specific RSE state, and the rows the manuals do not
settle (the CR[GPTA] register number, CPUID, CR[LID] write-after-write and the
CR[EOI]/CR[IVR] rows without a second instruction class).
The retained S2 finite/catalog differential has 4,872 sources / 9,743 completed
observations: 7,285 normalized matches, 2,458 cited differences and zero
unexplained outcomes. One PR63 GNU automatic-mode observation remains
unavailable (GNU does not terminate), so the complete gate fails. Normalized
matches do not promise identical padding.

Two design decisions are open and not made in this release: whether xxasm may
insert `srlz` instructions (now it never does), and whether it gets directives
that restate predicate relations or register values after a label (GNU has
`.pred.rel` and `.reg.val`).

`alloc` and `.regstk i,l,o,r` declare lexical source frames; `inN`, `locN` and
`outN` use those declared regions. `.rotr/.rotf/.rotp` declare indexed rotating
names. `.framecheck strict` additionally checks numeric stacked GRs against a
known frame; `.framecheck gnu` restores default GNU-style numeric behavior and
`.framecheck off` suppresses optional frame-bound diagnostics. Static encoding
rules always apply. No frame state is inferred through branches or calls, and
no ELF/unwind output is created by `.proc/.endp` markers.

Native availability and static constraints follow cdisasm’s public metadata,
whose Round A static/manual review is complete under D1–D8.
`CXASM_ENABLE_IA64=OFF` disables the embedded backend.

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
