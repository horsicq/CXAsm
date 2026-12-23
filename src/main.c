/* Copyright (c) 2026 hors<horsicq@gmail.com>
 * SPDX-License-Identifier: MIT
 */

#include <xxasm/xxasm.h>

#include <errno.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#include <fcntl.h>
#include <io.h>
#include <windows.h>
#include <shellapi.h>
#endif

#ifndef CXASM_APPLICATION_NAME
#define CXASM_APPLICATION_NAME "cxasm"
#endif
#ifndef CXASM_APPLICATION_VERSION
#define CXASM_APPLICATION_VERSION "0.0.0"
#endif

/* Matches the xxasm source-size limit. */
#define CXASM_MAX_SOURCE_SIZE ((size_t)16u * 1024u * 1024u)

typedef enum cxa_format {
    CXA_FORMAT_DEFAULT = 0,
    CXA_FORMAT_BIN,
    CXA_FORMAT_HEX,
    CXA_FORMAT_HEXSTR,
    CXA_FORMAT_ESCAPED,
    CXA_FORMAT_C,
    CXA_FORMAT_PYTHON
} cxa_format;

static const struct {
    const char *name;
    const char *alias;
    cxa_format format;
    const char *description;
} cxa_formats[] = {{"bin", "raw", CXA_FORMAT_BIN, "raw bytes (default with -o)"},
                   {"hex", NULL, CXA_FORMAT_HEX, "space-separated hexadecimal bytes (default otherwise)"},
                   {"hexstr", NULL, CXA_FORMAT_HEXSTR, "contiguous hexadecimal string"},
                   {"escaped", NULL, CXA_FORMAT_ESCAPED, "\\xHH escaped string"},
                   {"c", NULL, CXA_FORMAT_C, "C unsigned char array"},
                   {"python", NULL, CXA_FORMAT_PYTHON, "Python bytes literal"}};

#define CXA_COUNT(array) (sizeof(array) / sizeof((array)[0]))

static void cxa_usage(FILE *stream)
{
    fprintf(stream,
            "CXAsm - pure C flat-binary assembler\n"
            "Usage: %s [options] [input.asm | -]\n"
            "       %s [options] -e \"instruction\" [-e \"instruction\" ...]\n"
            "\n"
            "Source:\n"
            "  input.asm                Assemble a source file\n"
            "  -                        Read source from standard input\n"
            "  -e, --eval TEXT          Add one source line (repeatable)\n"
            "\n"
            "Options:\n"
            "  -a, --arch NAME          Architecture (default x86): x64, arm64, mips32r2el,\n"
            "                           micromips, nanomips, octeon3, m68000, m68040, cpu32,\n"
            "                           ppc32, ppc64le, power7le (VSX), power10 (MMA),\n"
            "                           power, power2, 403gcx, 460ex (scalar FPU),\n"
            "                           e500v2, e500mc, e5500, e6500, 476, vle,\n"
            "                           e200z0/z0h/z3/z4/z6/z7, a2, a2qpx,\n"
            "                           e200z425bn3 (LSP), e200z710n3 (EFPU2/MPU),\n"
            "                           spu, cell-spu, spu12-dp, 6502, 65c02, r65c02,\n"
            "                           w65c02s, 65816, 65802, 65ce02, huc6280, z80,\n"
            "                           8080, 8085, z180, hd64180, sm83, ez80, ez80-adl,\n"
            "                           6800, 6801, 6803, hd6301, hd6303, 6805, 68hc05,\n"
            "                           68hc08, 68hcs08, 6809, hd6309, 68hc11, 68hc12;\n"
            "                           see --list-architectures\n"
            "      --org ADDRESS        Default origin (decimal or 0x hex)\n"
            "      --encoding MODE      shortest (default) or longest\n"
            "      --undocumented       Enable supported undocumented opcodes (default)\n"
            "      --no-undocumented    Disable catalog-gated undocumented opcodes\n"
            "      --ia64-dependency-error Treat explicit IA-64 dependencies as errors\n"
            "  -o, --output FILE        Write output to FILE instead of standard output\n"
            "  -f, --format NAME        Output format; see --list-formats\n"
            "      --var NAME           Variable name for c/python formats (default shellcode)\n"
            "  -q, --quiet              Print no size summary to standard error\n"
            "      --list-architectures Print supported architectures\n"
            "      --list-formats       Print supported output formats\n"
            "  -h, --help               Print this help\n"
            "      --version            Print version information\n"
            "\n"
            "Source directives (processor, bits, endian, isa, org, encoding) override options.\n"
            "Use .undocumented on/off to override the opcode policy in source.\n"
            "MIPS branch and jump operands are absolute addresses; delay slots are not filled.\n"
            "PowerPC names default to big endian; append le for little endian. VLE code is BE.\n"
            "e200z0/z0h and exact MPC5777M cores select VLE; other e200 cores use 'isa vle'.\n"
            "SPU is separate from PowerPC: $0..$127 registers and always BE instructions.\n"
            "cell-spu adds MFC channel names; spu12-dp adds optional ISA 1.2 DP operations.\n"
            "Z80-family defaults to Zilog syntax; .syntax intel selects 8080/8085 Intel mnemonics.\n"
            "M680X uses fixed big endian; 6809/hd6309 .dp declares direct-page context.\n"
            "MOS uses fixed little endian; 65816/65802 .native/.emulation/.a8/.a16/.i8/.i16 declare widths.\n"
            "65CE02 adds Z/base-page forms; HuC6280 adds seven-byte transfers and one-byte BRK.\n"
            "eZ80 .adl 0/1 declares 16/24-bit mode; suffixes select instruction widths.\n"
            "Undocumented 6502/Z80 opcodes and HD6309 extensions are community-documented,\n"
            "not manufacturer-documented; the same qualification applies to non-one-hot TAM/TMA masks.\n"
            "Validation keeps mnemonic witnesses separate from raw directives plus two decoders.\n"
            "No executable headers, relocations or object files are produced.\n",
            CXASM_APPLICATION_NAME, CXASM_APPLICATION_NAME);
    if (xxasm_has_ia64()) fprintf(stream, "IA-64: .explicit warns about dependencies; .auto inserts supported stops.\n");
    if (xxasm_has_vbpcode()) fprintf(stream, "VB: vb5pcode/vb6pcode emit one raw procedure at origin zero; numeric pool indices.\n");
}

static bool cxa_find_format(const char *name, cxa_format *format)
{
    size_t index;
    for (index = 0; index < CXA_COUNT(cxa_formats); ++index) {
        if (!strcmp(name, cxa_formats[index].name) || (cxa_formats[index].alias && !strcmp(name, cxa_formats[index].alias))) {
            *format = cxa_formats[index].format;
            return true;
        }
    }
    return false;
}

static bool cxa_valid_identifier(const char *name)
{
    const char *cursor;
    if (!*name || (*name >= '0' && *name <= '9')) return false;
    for (cursor = name; *cursor; ++cursor) {
        char c = *cursor;
        if (!((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_')) return false;
    }
    return true;
}

/* Growable text/byte buffer used for formatted output. */
typedef struct cxa_buffer {
    char *data;
    size_t size;
    size_t capacity;
    bool failed;
} cxa_buffer;

static void cxa_buffer_append(cxa_buffer *buffer, const void *data, size_t size)
{
    if (buffer->failed || size == 0) return;
    if (size > SIZE_MAX - buffer->size) {
        buffer->failed = true;
        return;
    }
    if (buffer->size + size > buffer->capacity) {
        size_t capacity = buffer->capacity ? buffer->capacity : 256u;
        char *grown;
        while (capacity < buffer->size + size) {
            if (capacity > SIZE_MAX / 2u) {
                capacity = buffer->size + size;
                break;
            }
            capacity *= 2u;
        }
        grown = (char *)realloc(buffer->data, capacity);
        if (!grown) {
            buffer->failed = true;
            return;
        }
        buffer->data = grown;
        buffer->capacity = capacity;
    }
    memcpy(buffer->data + buffer->size, data, size);
    buffer->size += size;
}

static void cxa_buffer_text(cxa_buffer *buffer, const char *text)
{
    cxa_buffer_append(buffer, text, strlen(text));
}

static void cxa_buffer_byte_hex(cxa_buffer *buffer, uint8_t value, const char *prefix)
{
    static const char digits[] = "0123456789ABCDEF";
    char text[2];
    cxa_buffer_text(buffer, prefix);
    text[0] = digits[value >> 4];
    text[1] = digits[value & 15u];
    cxa_buffer_append(buffer, text, 2);
}

static void cxa_format_result(cxa_buffer *out, const xxasm_result *result, cxa_format format, const char *var)
{
    size_t offset;
    char line[128];
    switch (format) {
        case CXA_FORMAT_BIN:
        case CXA_FORMAT_DEFAULT: cxa_buffer_append(out, result->data, result->size); break;
        case CXA_FORMAT_HEX:
            for (offset = 0; offset < result->size; ++offset) cxa_buffer_byte_hex(out, result->data[offset], offset ? " " : "");
            cxa_buffer_text(out, "\n");
            break;
        case CXA_FORMAT_HEXSTR:
            for (offset = 0; offset < result->size; ++offset) cxa_buffer_byte_hex(out, result->data[offset], "");
            cxa_buffer_text(out, "\n");
            break;
        case CXA_FORMAT_ESCAPED:
            for (offset = 0; offset < result->size; ++offset) cxa_buffer_byte_hex(out, result->data[offset], "\\x");
            cxa_buffer_text(out, "\n");
            break;
        case CXA_FORMAT_C:
            snprintf(line, sizeof(line), "unsigned char %s[%lu] = {", var, (unsigned long)result->size);
            cxa_buffer_text(out, line);
            for (offset = 0; offset < result->size; ++offset) {
                cxa_buffer_text(out, offset % 12u ? ", " : (offset ? ",\n    " : "\n    "));
                cxa_buffer_byte_hex(out, result->data[offset], "0x");
            }
            cxa_buffer_text(out, result->size ? "\n};\n" : "};\n");
            break;
        case CXA_FORMAT_PYTHON:
            cxa_buffer_text(out, var);
            cxa_buffer_text(out, " = (");
            for (offset = 0; offset < result->size; ++offset) {
                if (offset % 16u == 0) cxa_buffer_text(out, offset ? "\"\n    b\"" : "\n    b\"");
                cxa_buffer_byte_hex(out, result->data[offset], "\\x");
            }
            cxa_buffer_text(out, result->size ? "\"\n)\n" : "b\"\")\n");
            break;
    }
}

static bool cxa_read_stream(FILE *stream, cxa_buffer *source, const char **message)
{
    char chunk[65536];
    size_t count;
    while ((count = fread(chunk, 1, sizeof(chunk), stream)) != 0) {
        if (source->size + count > CXASM_MAX_SOURCE_SIZE) {
            *message = "source exceeds 16 MiB";
            return false;
        }
        cxa_buffer_append(source, chunk, count);
        if (source->failed) {
            *message = "out of memory";
            return false;
        }
    }
    if (ferror(stream)) {
        *message = "cannot read standard input";
        return false;
    }
    return true;
}

static bool cxa_write_stdout(const void *data, size_t size)
{
    if (size && fwrite(data, 1, size, stdout) != size) return false;
    return fflush(stdout) == 0;
}

static bool cxa_write_file(const char *path, const void *data, size_t size)
{
    xx_io_device *device = xx_io_file_open(path, "wb");
    bool ok;
    if (!device) return false;
    ok = size == 0 || xx_io_write(device, data, size) == (ssize_t)size;
    if (xx_io_close(device) != 0) ok = false;
    return ok;
}

static bool cxa_parse_u64(const char *text, uint64_t *value)
{
    char *end;
    unsigned long long parsed;
    if (!*text || *text == '-') return false;
    errno = 0;
    parsed = strtoull(text, &end, 0);
    if (errno || end == text || *end) return false;
    *value = (uint64_t)parsed;
    return true;
}

static void cxa_diagnostic(const xxasm_diagnostic *diagnostic, void *user)
{
    fprintf(stderr, "%s:%zu: %s: %s\n", (const char *)user, diagnostic->line,
            diagnostic->severity == XXASM_DIAGNOSTIC_ERROR ? "error" : "warning", diagnostic->message);
}

static int cxa_run(int argc, char **argv)
{
    xxasm_options options;
    xxasm_result result;
    xxasm_error error;
    cxa_buffer source = {0};
    cxa_buffer output = {0};
    const char *input_name = NULL, *output_name = NULL, *var = "shellcode";
    const char *source_label = "<command-line>";
    cxa_format format = CXA_FORMAT_DEFAULT;
    bool have_eval = false, quiet = false, ok;
    int index, status = 1;

    xxasm_options_init(&options);
    memset(&result, 0, sizeof(result));

    for (index = 1; index < argc; ++index) {
        const char *arg = argv[index];
        const char *value = NULL;
#define CXA_NEED_VALUE()                                                                      \
    do {                                                                                      \
        if (++index == argc) {                                                                \
            fprintf(stderr, "%s: option %s requires a value\n", CXASM_APPLICATION_NAME, arg); \
            goto usage_error;                                                                 \
        }                                                                                     \
        value = argv[index];                                                                  \
    } while (0)
        if (!strcmp(arg, "-h") || !strcmp(arg, "--help")) {
            cxa_usage(stdout);
            status = 0;
            goto done;
        } else if (!strcmp(arg, "--version")) {
            printf("%s %s\nxxasm %s (extra opcodes %s, MIPS %s, M68K %s, PPC %s, SPU %s, MOS65XX %s, Z80 %s, M680X %s, IA64 %s, VB P-code %s)\ncdisasm %s\n", CXASM_APPLICATION_NAME, CXASM_APPLICATION_VERSION,
                   xxasm_version_string(), xxasm_has_extra_opcodes() ? "on" : "off", xxasm_has_mips() ? "on" : "off", xxasm_has_m68k() ? "on" : "off",
                   xxasm_has_ppc() ? "on" : "off", xxasm_has_spu() ? "on" : "off", xxasm_has_mos65xx() ? "on" : "off", xxasm_has_z80() ? "on" : "off", xxasm_has_m680x() ? "on" : "off", xxasm_has_ia64() ? "on" : "off", xxasm_has_vbpcode() ? "on" : "off", cdisasm_version_string());
            status = 0;
            goto done;
        } else if (!strcmp(arg, "--list-architectures")) {
            size_t item;
            const char *name, *description;
            for (item = 0; (name = xxasm_processor_name(item, &description)) != NULL; ++item)
                if (description) printf("%-18s %s\n", name, description);
            printf("MIPS names also accept an \"el\" (little-endian) or \"eb\" (big-endian) suffix.\n");
            printf("PowerPC names accept a \"le\" suffix for little endian; VLE instruction storage is always big endian.\n");
            printf("SPU profiles are separate from PowerPC and always use big-endian instruction storage.\n");
            printf("MOS profiles use little-endian operands/data and explicit 65816 width declarations.\n");
            printf("Z80-family profiles use little-endian operands/data; Intel mnemonics require .syntax intel on 8080/8085.\n");
            if (xxasm_has_vbpcode()) printf("vb5pcode/vb6pcode emit one raw procedure; origin must be zero.\n");
            printf("M680X profiles use big-endian operands/data; 6809 .dp declares direct-page context.\n");
            printf("Supported undocumented opcodes are enabled by default; use --no-undocumented to disable them.\n");
            status = 0;
            goto done;
        } else if (!strcmp(arg, "--list-formats")) {
            size_t item;
            for (item = 0; item < CXA_COUNT(cxa_formats); ++item) printf("%-8s %s\n", cxa_formats[item].name, cxa_formats[item].description);
            status = 0;
            goto done;
        } else if (!strcmp(arg, "-q") || !strcmp(arg, "--quiet")) {
            quiet = true;
        } else if (!strcmp(arg, "--ia64-dependency-error")) {
            options.flags |= XXASM_FLAG_IA64_DEPENDENCY_ERROR;
        } else if (!strcmp(arg, "--undocumented")) {
            options.flags &= ~XXASM_FLAG_NO_UNDOCUMENTED;
        } else if (!strcmp(arg, "--no-undocumented")) {
            options.flags |= XXASM_FLAG_NO_UNDOCUMENTED;
        } else if (!strcmp(arg, "-a") || !strcmp(arg, "--arch") || !strcmp(arg, "-p") || !strcmp(arg, "--processor")) {
            CXA_NEED_VALUE();
            if (!xxasm_options_set_processor(&options, !strcmp(value, "i386") ? "x86" : value)) {
                fprintf(stderr, "%s: unknown architecture '%s' (see --list-architectures)\n", CXASM_APPLICATION_NAME, value);
                goto usage_error;
            }
        } else if (!strcmp(arg, "--org")) {
            CXA_NEED_VALUE();
            if (!cxa_parse_u64(value, &options.origin)) {
                fprintf(stderr, "%s: invalid origin '%s'\n", CXASM_APPLICATION_NAME, value);
                goto usage_error;
            }
        } else if (!strcmp(arg, "--encoding")) {
            CXA_NEED_VALUE();
            if (!strcmp(value, "shortest")) options.encoding = XXASM_ENCODING_SHORTEST;
            else if (!strcmp(value, "longest")) options.encoding = XXASM_ENCODING_LONGEST;
            else {
                fprintf(stderr, "%s: invalid encoding '%s'\n", CXASM_APPLICATION_NAME, value);
                goto usage_error;
            }
        } else if (!strcmp(arg, "-o") || !strcmp(arg, "--output")) {
            CXA_NEED_VALUE();
            if (output_name) {
                fprintf(stderr, "%s: only one output file is allowed\n", CXASM_APPLICATION_NAME);
                goto usage_error;
            }
            output_name = value;
        } else if (!strcmp(arg, "-f") || !strcmp(arg, "--format")) {
            CXA_NEED_VALUE();
            if (!cxa_find_format(value, &format)) {
                fprintf(stderr, "%s: unknown format '%s' (see --list-formats)\n", CXASM_APPLICATION_NAME, value);
                goto usage_error;
            }
        } else if (!strcmp(arg, "--var")) {
            CXA_NEED_VALUE();
            if (!cxa_valid_identifier(value)) {
                fprintf(stderr, "%s: invalid variable name '%s'\n", CXASM_APPLICATION_NAME, value);
                goto usage_error;
            }
            var = value;
        } else if (!strcmp(arg, "-e") || !strcmp(arg, "--eval")) {
            CXA_NEED_VALUE();
            cxa_buffer_text(&source, value);
            if (!*value || value[strlen(value) - 1] != '\n') cxa_buffer_text(&source, "\n");
            have_eval = true;
        } else if (!strcmp(arg, "-")) {
            if (input_name) goto too_many_inputs;
            input_name = arg;
        } else if (arg[0] == '-') {
            fprintf(stderr, "%s: unknown option '%s'\n", CXASM_APPLICATION_NAME, arg);
            goto usage_error;
        } else {
            if (input_name) goto too_many_inputs;
            input_name = arg;
        }
#undef CXA_NEED_VALUE
    }

    if (have_eval && input_name) {
        fprintf(stderr, "%s: use either an input file or -e, not both\n", CXASM_APPLICATION_NAME);
        goto usage_error;
    }
    if (!have_eval && !input_name) {
        fprintf(stderr, "%s: no source given\n", CXASM_APPLICATION_NAME);
        goto usage_error;
    }
    if (format == CXA_FORMAT_DEFAULT) format = output_name ? CXA_FORMAT_BIN : CXA_FORMAT_HEX;

    if (input_name && strcmp(input_name, "-") != 0) {
        xx_io_device *device = xx_io_file_open(input_name, "rb");
        if (!device) {
            fprintf(stderr, "%s: cannot open input '%s'\n", CXASM_APPLICATION_NAME, input_name);
            goto done;
        }
        source_label = input_name;
        ok = xxasm_assemble_io_with_diagnostics(device, &options, &result, &error, cxa_diagnostic, (void *)source_label) != 0;
        if (xx_io_close(device) != 0 && ok) {
            fprintf(stderr, "%s: cannot close input '%s'\n", CXASM_APPLICATION_NAME, input_name);
            goto done;
        }
    } else {
        if (input_name) {
            const char *message = NULL;
            source_label = "<stdin>";
#ifdef _WIN32
            (void)_setmode(_fileno(stdin), _O_BINARY);
#endif
            if (!cxa_read_stream(stdin, &source, &message)) {
                fprintf(stderr, "%s: %s\n", CXASM_APPLICATION_NAME, message);
                goto done;
            }
        }
        if (source.failed) {
            fprintf(stderr, "%s: out of memory\n", CXASM_APPLICATION_NAME);
            goto done;
        }
        if (source.size && memchr(source.data, 0, source.size)) {
            fprintf(stderr, "%s: source contains a NUL byte\n", CXASM_APPLICATION_NAME);
            goto done;
        }
        cxa_buffer_append(&source, "", 1);
        if (source.failed) {
            fprintf(stderr, "%s: out of memory\n", CXASM_APPLICATION_NAME);
            goto done;
        }
        ok = xxasm_assemble_with_diagnostics(source.data, &options, &result, &error, cxa_diagnostic, (void *)source_label) != 0;
    }
    if (!ok) {
        if (error.line) fprintf(stderr, "%s:%lu: %s\n", source_label, (unsigned long)error.line, error.message);
        else fprintf(stderr, "%s: %s\n", source_label, error.message);
        goto done;
    }

    cxa_format_result(&output, &result, format, var);
    if (output.failed) {
        fprintf(stderr, "%s: out of memory\n", CXASM_APPLICATION_NAME);
        goto done;
    }
    /* Assembly finishes before the destination is opened, so a source error
     * leaves an existing output file untouched. */
    if (output_name) {
        if (!cxa_write_file(output_name, output.data, output.size)) {
            fprintf(stderr, "%s: cannot write output '%s'\n", CXASM_APPLICATION_NAME, output_name);
            goto done;
        }
    } else {
#ifdef _WIN32
        if (format == CXA_FORMAT_BIN) (void)_setmode(_fileno(stdout), _O_BINARY);
#endif
        if (!cxa_write_stdout(output.data, output.size)) {
            fprintf(stderr, "%s: cannot write standard output\n", CXASM_APPLICATION_NAME);
            goto done;
        }
    }
    if (!quiet && output_name) fprintf(stderr, "%lu bytes written to %s\n", (unsigned long)result.size, output_name);
    status = 0;
    goto done;

too_many_inputs:
    fprintf(stderr, "%s: only one input is allowed\n", CXASM_APPLICATION_NAME);
usage_error:
    fprintf(stderr, "Use --help for usage.\n");
    status = 2;
done:
    xxasm_result_free(&result);
    free(source.data);
    free(output.data);
    return status;
}

#ifdef _WIN32
int main(void)
{
    int argc = 0, index, status;
    wchar_t **wide_argv = CommandLineToArgvW(GetCommandLineW(), &argc);
    char **utf8_argv;

    (void)SetConsoleOutputCP(CP_UTF8);
    if (!wide_argv) {
        fprintf(stderr, "%s: cannot read the command line\n", CXASM_APPLICATION_NAME);
        return 1;
    }
    utf8_argv = (char **)calloc((size_t)argc + 1u, sizeof(char *));
    if (!utf8_argv) {
        LocalFree(wide_argv);
        fprintf(stderr, "%s: out of memory\n", CXASM_APPLICATION_NAME);
        return 1;
    }
    for (index = 0; index < argc; ++index) {
        int length = WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, wide_argv[index], -1, NULL, 0, NULL, NULL);
        if (length <= 0 || !(utf8_argv[index] = (char *)malloc((size_t)length)) ||
            WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, wide_argv[index], -1, utf8_argv[index], length, NULL, NULL) == 0) {
            fprintf(stderr, "%s: cannot convert command-line argument\n", CXASM_APPLICATION_NAME);
            status = 1;
            goto cleanup;
        }
    }
    status = cxa_run(argc, utf8_argv);
cleanup:
    for (index = 0; index < argc; ++index) free(utf8_argv[index]);
    free(utf8_argv);
    LocalFree(wide_argv);
    return status;
}
#else
int main(int argc, char **argv)
{
    return cxa_run(argc, argv);
}
#endif
