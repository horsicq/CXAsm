# CXAsm

`cxasm` is a pure C11 command-line assembler that turns x86 (16/32/64-bit),
Arm (A32, T32, A64), MIPS (MIPS32/MIPS64 R1-R6, microMIPS, MIPS16e,
nanoMIPS and vendor extensions such as Octeon, Loongson and R5900), Motorola
68000-family (68000-68060, CPU32, 68881/68882 FPU, 68030/68040/68851 MMU), PowerPC
(classic 32/64-bit, original POWER/POWER2, VMX, paired-single, POWER4-10/VSX/MMA,
PPC4xx including 403GCX/460EX/476, e500/SPE, e500mc/e5500/e6500, e200/VLE and
A2/QPX profile subsets), Cell SPU, MOS 6502/65C02/65C816/65CE02/HuC6280,
Intel 8080/8085, Z80/Z180/HD64180/SM83/eZ80 and Motorola/Hitachi 6800-family
cores including HD6309 into flat instruction bytes, such as shellcode.
The assembling itself is done by `xxasm`. It uses `cdisasm` for CPU IDs and
instruction validation, and a small `xxfclib` runtime for file I/O. CXAsm
produces no PE/ELF/Mach-O headers, object files or relocations.

CXAsm remains 0.1.0 and uses unpublished xxasm 0.9.0 and cdisasm 12.21.0.
`--version` reports both
linked dependency versions and the PPC/SPU/MOS65XX/Z80/M680X backend availability.

## Usage

```
cxasm [options] input.asm            assemble a file
cxasm [options] -                    assemble standard input
cxasm [options] -e "mov eax, 1" -e "ret"
```

| Option | Purpose |
| --- | --- |
| `-a, --arch NAME` | `x86-16`, `x86` (default), `x64`, `arm`, `thumb`, `arm64`, `mips32r2`, `mips64r6el`, `micromips`, `mips16`, `nanomips`, `octeon3`, `m68000`, `m68020+fpu`, `m68040`, `cpu32`, `ppc32`, `ppc64le`, `power`, `power2`, `power7le`, `power10`, `403gcx`, `460ex`, `e500v2`, `e500mc`, `e5500`, `e6500`, `476`, `vle`, `e200z0`, `e200z0h`, `e200z3`, `e200z4`, `e200z6`, `e200z7`, `e200z425bn3`, `e200z710n3`, `a2`, `a2qpx`, `spu`, `cell-spu`, `spu12-dp`, `6502`, `6502-undoc`, `6510`, `65c02`, `r65c02`, `w65c02s`, `65816`, `65802`, `65ce02`, `huc6280`, `z80`, `z80-undoc`, `8080`, `8085`, `z180`, `hd64180`, `sm83`, `ez80`, `ez80-adl`, `6800`, `6801`, `6803`, `hd6301`, `hd6303`, `6805`, `68hc05`, `68hc08`, `68hcs08`, `6809`, `hd6309`, `68hc11`, `68hc12`, ... (`--list-architectures`) |
| `--org ADDRESS` | Default origin (decimal or `0x` hex) |
| `--encoding shortest\|longest` | Default encoding policy |
| `-o, --output FILE` | Write output to a file (default format `bin`) |
| `-f, --format NAME` | `bin`, `hex`, `hexstr`, `escaped`, `c`, `python` |
| `--var NAME` | Variable name for `c`/`python` output |
| `-q, --quiet` | Suppress the size summary |
| `--list-architectures`, `--list-formats`, `--version`, `--help` | Information |

Without `-o`, output goes to standard output as spaced hex. Source directives
(`processor`, `bits`, `org`, `encoding`) override the command-line options. See
the xxasm README for the source language. Assembly finishes before the output
file is opened, so a source error leaves an existing output file untouched.
Exit codes: `0` success, `1` assembly or I/O error, `2` usage error.

```
$ cxasm -a x64 -e "mov rax, 1" -e "ret"
48 C7 C0 01 00 00 00 C3
$ cxasm -a mipsel -e "addiu \$sp, \$sp, -32" -e "jr \$ra" -e "nop"
E0 FF BD 27 08 00 E0 03 00 00 00 00
$ cxasm -a ppc32 -e "addi r3,r4,8"
38 64 00 08
$ cxasm -a power7le -e "xxlor vs1,vs2,vs3"
90 1C 22 F0
$ cxasm -a power10 -e "lxvp vs62,16(r3)"
1B E3 00 10
$ cxasm -a e6500 -e "lvexbx v3,r4,r5"
7C 64 2A 0A
$ cxasm -a vle -e "se_nop" -e "e_li r3,8"
44 00 70 60 00 08
$ cxasm -a e200z0 -e "e_addi r3,r4,0x80000000"
18 64 83 80
$ cxasm -a e200z425bn3 -e "zvaddih 4,3,2" -e "mpure"
10 83 12 00 7E 00 07 64
$ cxasm -a e200z710n3le -e "efsadd 3,4,5" -e ".long 0x12345678"
10 64 2A C0 78 56 34 12
$ cxasm -a power -e "doz 3,4,5"
7C 64 2A 10
$ cxasm -a power2 -e "lfq 31,16(3)"
E3 E3 00 10
$ cxasm -a 403gcx -e "tlbrehi 3,4"
7C 64 07 64
$ cxasm -a 460ex -e "fadd f1,f2,f3"
FC 22 18 2A
$ cxasm -a a2 -e "wchkall 3"
7D 80 07 0C
$ cxasm -a a2 -e "attn" -e "mftb 3,268"
00 00 02 00 7C 6C 42 E6
$ cxasm -a a2 -e "lbepx 3,4,5"
7C 64 28 BE
$ cxasm -a a2qpx -e "mfaxucr0 3" -e "mtaxucr0 4"
7C 70 F2 A6 7C 90 F3 A6
$ cxasm -a spu -e 'a $3,$4,$5'
18 01 42 03
$ cxasm -a cell-spu -e 'wrch $MFC_LSA,$3'
21 A0 08 03
$ cxasm -a spu12-dp -e 'dfceq $1,$2,$3'
78 60 C1 01
$ cxasm -a arm64 -f c --var code -e "ret"
unsigned char code[4] = {
    0xC0, 0x03, 0x5F, 0xD6
};
```

## Build

CXAsm requires CMake 3.21 or newer, a C11 compiler, and the neighboring
`../_mylibs/xxasm`, `../_mylibs/cdisasm` and `../_mylibs/xxfclib` checkouts (or
`dep/<name>`). Use `XXASM_SOURCE_DIR`, `XXASM_CDISASM_SOURCE_DIR` or
`XXASM_XXFCLIB_SOURCE_DIR` for other locations. All dependencies are linked
statically into a single executable.

MIPS names default to big-endian (append `el` for little-endian, as in
`mipsel` or `mips32r6el`); nanoMIPS defaults to little-endian. Branch and jump
operands are absolute addresses, and delay slots are never filled
automatically. See the xxasm README for the full MIPS rules.

M68K uses Motorola syntax (`move.l (8,a0),d1`, `d0-d7/a0-a6`, `$hex`, `#imm`;
GNU's `%d0` register spelling is accepted) and is always big-endian. Branch
and PC-relative operands are target addresses; branch and address sizes are
chosen automatically. `fpu on` / `pmmu on` add a 68881 or 68851 to a 68020 or
68030. See the xxasm README for the M68K rules.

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
`docs/ppc_coverage.md`. `power`/`power2` select original 32-bit RS/6000 dialects;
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

SPU has separate `spu` (required ISA 1.0), `cell-spu` (adds Cell/MFC channel
names), and `spu12-dp` (adds five optional ISA 1.2 double-precision compare/test
operations) profiles. Registers use `$0`..`$127` or `$LR`/`$SP`; quote source
strings to prevent shell expansion. Instructions always occupy four big-endian
bytes, while `endian` selects data-directive byte order independently. SPU's
128-bit registers do not change its 32-bit addressing mode. Its 199 declared
forms and 587 form/profile pairs have exact independent GNU assembly witnesses;
SPU execution and numerical behavior remain untested. See xxasm `docs/spu.md`
for channels, local labels, address fragments and local-store wrapping rules.

```powershell
cmake --preset windows-msvc-x64
cmake --build --preset windows-msvc-x64
ctest --preset windows-msvc-x64
```

```sh
cmake --preset ninja-release
cmake --build --preset ninja-release
ctest --preset ninja-release
```

## MOS 6502 family

Select `6502`, common `65c02`, `r65c02`, `w65c02s`, `65816`, `65802`,
`65ce02` or `huc6280` with `--arch` or a source `processor` directive. Encodings and data are little
endian. 65802 retains logical24-bit bank calculations with a16-bit physical
address bus. Opt-in `6502-undoc` (`6510` alias) is community-documented, not
manufacturer-documented, and adds all 105 undocumented NMOS opcode cells, including
JAM and unstable encodings. Documented profile decoding is unchanged.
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

The nine MOS profiles cover 4,101 form/state tuples with exact internal
round trips. All 490 added 65CE02/HuC6280 opcode/profile tuples have exact
independent mnemonic witnesses. The six earlier documented profiles retain
3,315 mnemonic witnesses and 40 WDC reserved-NOP witnesses from independent raw-data assembly plus two decoders.
All 105 added NMOS cells have two independent oracle witnesses and a named
community reference. R6 adds `65ce02` with Z/base-page/word-relative forms
and `huc6280` with mapper, port, TST and seven-byte block transfers.
Non-one-hot TAM/TMA masks are community-documented, not manufacturer-documented;
multi-bit TMA execution is undefined. Nonzero ignored AUG payloads lack exact
external mnemonic witnesses. 4510/45GS02 remain unsupported. See xxasm
`docs/mos65xx.md` for syntax, aliases and instability notes.

## Intel / Z80 family

The documented Z80 family is available through `--arch z80`, `8080`, `8085`,
`z180`, `hd64180` and `sm83` (`gbz80`/`lr35902`). Source defaults to Zilog syntax;
use `.syntax intel` for Intel 8080/8085 mnemonics. AF' works in source and `-e`
arguments. These profiles use fixed little-endian operands/data and 16-bit
addresses. SM83 STOP emits `10 00`. Opt-in `z80-undoc` is
community-documented, not manufacturer-documented. `ez80` and `ez80-adl`
select Z80 mode and 24-bit ADL mode. `.adl 0/1` declares mode without emitting
instructions; `.s/.l/.is/.il` and combined `.sis/.lis/.sil/.lil` suffixes
select per-instruction widths. Unknown MBASE values are not inferred. The
profiles include qualified F91 transfers, without promising them on earlier
derivatives; source-illegal suffixes and repeated mode/index prefixes reject.

The seven earlier profiles cover 4,924 tuples; eZ80 adds 9,196 profile/mode
tuples with exact round trips. Its 4,598 distinct mode/forms have 4,578
mnemonic witnesses and 20 raw-data/two-decoder witnesses. All 3,150 earlier
documented tuples have independent witnesses, including six ED63/ED6B raw-data/two-decoder witnesses.
The opt-in profile adds 1,076 qualified cells: index halves, SLL/SL1,
indexed-CB copies, IN/OUT variants, ED mirrors/NOPs and single ignored DD/FD
prefixes. Six ED cells and repeated/ED-prefix chains remain excluded. Exact
selectors such as `neg.oped4c` and `nop.opdd00` preserve alternate bytes.
See xxasm `docs/z80.md` for the complete candidate accounting.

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
checks do not establish execution behavior. See xxasm `docs/m680x.md`.

Across the three retro families, retained R6 audits cover 31 profiles, 6,900
forms and 21,855 mode/state tuples, with 393,194 exact internal byte round
trips and zero gaps/mismatches. Independent evidence labels mnemonic output
separately from raw-directive/two-decoder witnesses. The latter retain failed
mnemonic attempts, require exact bytes from an independent assembler, and
require two independent decoder lineages to agree with the source and
cdisasm on class, length and applicable operands. The 46 earlier documented
aliases and 20 distinct eZ80 mode/forms meet that rule; raw directives earn
no mnemonic-assembly credit and never substitute for implemented instructions.
See xxasm `docs/retro_coverage.md` for the evidence and remaining boundaries.
