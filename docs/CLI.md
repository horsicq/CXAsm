# Command-line reference

```text
cxasm [options] input.asm
cxasm [options] -
cxasm [options] -e TEXT [-e TEXT ...]
```

Use one input method per invocation. Repeat `-e` to add source lines in order.
Use `-` to read standard input.

## Options

| Option | Behavior |
| --- | --- |
| `-a NAME`, `--arch NAME` | Select a processor. Defaults to `x86`. Aliases are `-p` and `--processor`. |
| `--org ADDRESS` | Set the default origin. Use decimal or hexadecimal with a `0x` prefix. |
| `--encoding MODE` | Choose `shortest` (default) or `longest`. |
| `--undocumented` | Enable supported undocumented opcodes (default). |
| `--no-undocumented` | Disable catalog-gated undocumented opcodes. |
| `--ia64-dependency-error` | Treat modeled explicit IA-64 dependency conflicts as errors; the default prints warnings. |
| `-o FILE`, `--output FILE` | Write to a file. The default destination is standard output. |
| `-f NAME`, `--format NAME` | Select an output format from the table below. |
| `--var NAME` | Name the variable in C or Python output. Defaults to `shellcode`. |
| `-q`, `--quiet` | Suppress the file-write size summary on standard error. |
| `--list-architectures` | List processor names supported by the current build. |
| `--list-formats` | List output formats. |
| `--version` | Show the CXAsm, xxasm, and cdisasm versions and optional backend availability. |
| `-h`, `--help` | Show a usage summary. |

Source directives such as `processor`, `bits`, `endian`, `isa`, `org`, and
`encoding` can override the command-line defaults. See the
[architecture reference](ARCHITECTURES.md) for profile-specific rules.

Supported undocumented opcodes are enabled on the base processor profiles,
including `6502` and `z80`. Use `.undocumented off` or `.undocumented on` in
source to override the command-line setting. A new `processor` directive
restores that setting; CPU and mode restrictions still apply.

IA-64 automatic mode adds stops for modeled dependencies and mandatory group
boundaries. `.explicit` and braced bundles preserve their bytes and report
warnings; `--ia64-dependency-error` makes these warnings fatal. A missing or
misplaced `srlz.d`/`srlz.i` is warned about and never inserted. The analysis
does not certify safe execution. Use `.framecheck strict`, `gnu` or
`off` in source to select optional declared-frame bounds checks. See the
[IA-64 status](ARCHITECTURES.md#ia-64-status) for unsupported dependency and
execution-state checks.

## Output formats

| Format | Output | Default |
| --- | --- | --- |
| `bin` (alias `raw`) | Raw bytes | With `-o` |
| `hex` | Space-separated hex bytes | Standard output |
| `hexstr` | Contiguous hex digits | |
| `escaped` | Byte escapes such as `\x90` | |
| `c` | C `unsigned char` array | |
| `python` | Python bytes literal | |

```sh
printf 'nop\nnop\n' | cxasm -a x64 -f hexstr -
# 9090

cxasm -a x64 -f c --var code -e 'nop'
# unsigned char code[1] = {
#     0x90
# };
```

Assembly finishes before CXAsm opens the output file. A source error leaves
an existing output file untouched.

## Exit codes

| Code | Meaning |
| --- | --- |
| `0` | Success |
| `1` | Assembly or I/O error |
| `2` | Invalid arguments |
