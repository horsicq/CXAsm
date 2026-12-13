cmake_minimum_required(VERSION 3.21)

project(CXAsm
    VERSION 0.1.0
    DESCRIPTION "Pure C flat-binary x86, Arm, MIPS, M68K, PowerPC, SPU, MOS65XX, Z80 and M680X assembler console"
    LANGUAGES C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

include(CTest)
include(GNUInstallDirs)

set(CXASM_APPLICATION_NAME "cxasm" CACHE STRING
    "Program name shown by the CXAsm console")
set(CXASM_APPLICATION_VERSION "${PROJECT_VERSION}" CACHE STRING
    "Version shown by the CXAsm console")

set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin")
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/lib")
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/lib")
foreach(_cxa_config Debug Release RelWithDebInfo MinSizeRel)
    string(TOUPPER "${_cxa_config}" _cxa_config_upper)
    set(CMAKE_RUNTIME_OUTPUT_DIRECTORY_${_cxa_config_upper}
        "${CMAKE_BINARY_DIR}/bin/${_cxa_config}")
    set(CMAKE_LIBRARY_OUTPUT_DIRECTORY_${_cxa_config_upper}
        "${CMAKE_BINARY_DIR}/lib/${_cxa_config}")
    set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY_${_cxa_config_upper}
        "${CMAKE_BINARY_DIR}/lib/${_cxa_config}")
endforeach()
unset(_cxa_config)
unset(_cxa_config_upper)

# Dependency checkouts: the local _mylibs tree, else the published dep/ layout.
function(_cxa_default_dir out_var name)
    get_filename_component(_dir
        "${CMAKE_CURRENT_SOURCE_DIR}/../_mylibs/${name}" ABSOLUTE)
    if(NOT EXISTS "${_dir}/CMakeLists.txt")
        set(_dir "${CMAKE_CURRENT_SOURCE_DIR}/dep/${name}")
    endif()
    set(${out_var} "${_dir}" PARENT_SCOPE)
endfunction()
_cxa_default_dir(_cxa_default_xxasm xxasm)
_cxa_default_dir(_cxa_default_cdisasm cdisasm)
_cxa_default_dir(_cxa_default_xxfclib xxfclib)
set(XXASM_SOURCE_DIR "${_cxa_default_xxasm}"
    CACHE PATH "Path to the xxasm source checkout")
set(XXASM_CDISASM_SOURCE_DIR "${_cxa_default_cdisasm}"
    CACHE PATH "Path to the cdisasm source checkout")
set(XXASM_XXFCLIB_SOURCE_DIR "${_cxa_default_xxfclib}"
    CACHE PATH "Path to the xxfclib source checkout")
unset(_cxa_default_xxasm)
unset(_cxa_default_cdisasm)
unset(_cxa_default_xxfclib)

if(NOT TARGET xxasm::xxasm)
    if(NOT EXISTS "${XXASM_SOURCE_DIR}/CMakeLists.txt")
        message(FATAL_ERROR
            "xxasm was not found. Set -DXXASM_SOURCE_DIR=<checkout>, "
            "or place it in dep/xxasm.")
    endif()
    # Function scope keeps these embedded defaults away from the application.
    function(_cxa_add_xxasm source_dir)
        set(BUILD_SHARED_LIBS OFF)
        set(XXASM_BUILD_CLI OFF)
        set(XXASM_BUILD_SAMPLES OFF)
        set(XXASM_BUILD_TESTS OFF)
        set(XXASM_INSTALL OFF)
        option(CXASM_USE_VBPCODE "Use an available xxasm VB P-code backend" ON)
        set(XXASM_USE_VBPCODE ${CXASM_USE_VBPCODE})
        set(XXASM_USE_EXTRA_OPCODES ON)
        set(XXASM_ENABLE_MIPS ON)
        set(XXASM_ENABLE_M68K ON)
        set(XXASM_ENABLE_PPC ON)
        set(XXASM_ENABLE_SPU ON)
        set(XXASM_ENABLE_MOS65XX ON)
        set(XXASM_ENABLE_Z80 ON)
        set(XXASM_ENABLE_M680X ON)
        option(CXASM_ENABLE_IA64 "Enable IA-64 bundle assembly" ON)
        set(XXASM_ENABLE_IA64 ${CXASM_ENABLE_IA64})
        add_subdirectory("${source_dir}"
            "${CMAKE_CURRENT_BINARY_DIR}/deps/xxasm" EXCLUDE_FROM_ALL)
    endfunction()
    _cxa_add_xxasm("${XXASM_SOURCE_DIR}")
endif()
if(NOT TARGET xxasm::xxasm)
    message(FATAL_ERROR "CXAsm requires the xxasm::xxasm target")
endif()

add_executable(CXAsm src/main.c)
set_target_properties(CXAsm PROPERTIES OUTPUT_NAME cxasm)
target_compile_features(CXAsm PRIVATE c_std_11)
target_compile_definitions(CXAsm PRIVATE
    CXASM_APPLICATION_NAME="${CXASM_APPLICATION_NAME}"
    CXASM_APPLICATION_VERSION="${CXASM_APPLICATION_VERSION}")
target_link_libraries(CXAsm PRIVATE xxasm::xxasm)
if(WIN32)
    target_link_libraries(CXAsm PRIVATE shell32)
    target_compile_definitions(CXAsm PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)
endif()
if(MSVC)
    target_compile_options(CXAsm PRIVATE /W4 /utf-8)
    target_compile_definitions(CXAsm PRIVATE
        _CRT_SECURE_NO_WARNINGS _CRT_NONSTDC_NO_DEPRECATE)
else()
    target_compile_options(CXAsm PRIVATE -Wall -Wextra -Wpedantic)
endif()

install(TARGETS CXAsm RUNTIME DESTINATION "${CMAKE_INSTALL_BINDIR}")
install(FILES README.md LICENSE
    DESTINATION "${CMAKE_INSTALL_DATADIR}/doc/CXAsm")
install(DIRECTORY docs/
    DESTINATION "${CMAKE_INSTALL_DATADIR}/doc/CXAsm/docs")
foreach(_cxa_notice
        "${XXASM_SOURCE_DIR}/LICENSE"
        "${XXASM_SOURCE_DIR}/THIRD_PARTY_NOTICES.md")
    if(EXISTS "${_cxa_notice}")
        install(FILES "${_cxa_notice}"
            DESTINATION "${CMAKE_INSTALL_DATADIR}/CXAsm/licenses/xxasm")
    endif()
endforeach()
unset(_cxa_notice)
if(IS_DIRECTORY "${XXASM_SOURCE_DIR}/LICENSES")
    install(DIRECTORY "${XXASM_SOURCE_DIR}/LICENSES/"
        DESTINATION "${CMAKE_INSTALL_DATADIR}/CXAsm/licenses/xxasm/LICENSES")
endif()
foreach(_cxa_dep cdisasm xxfclib)
    if(_cxa_dep STREQUAL "cdisasm")
        set(_cxa_dep_dir "${XXASM_CDISASM_SOURCE_DIR}")
    else()
        set(_cxa_dep_dir "${XXASM_XXFCLIB_SOURCE_DIR}")
    endif()
    if(EXISTS "${_cxa_dep_dir}/LICENSE")
        install(FILES "${_cxa_dep_dir}/LICENSE"
            DESTINATION "${CMAKE_INSTALL_DATADIR}/CXAsm/licenses"
            RENAME ${_cxa_dep}-LICENSE)
    endif()
    if(IS_DIRECTORY "${_cxa_dep_dir}/LICENSES")
        install(DIRECTORY "${_cxa_dep_dir}/LICENSES/"
            DESTINATION "${CMAKE_INSTALL_DATADIR}/CXAsm/licenses/${_cxa_dep}/LICENSES")
    endif()
endforeach()
unset(_cxa_dep)
unset(_cxa_dep_dir)

if(BUILD_TESTING)
    add_test(NAME cxasm.help COMMAND CXAsm --help)
    set_tests_properties(cxasm.help PROPERTIES
        PASS_REGULAR_EXPRESSION "CXAsm.*${CXASM_APPLICATION_NAME}.*6502.*65816.*z80.*sm83.*6809")
    add_test(NAME cxasm.version COMMAND CXAsm --version)
    set_tests_properties(cxasm.version PROPERTIES
        PASS_REGULAR_EXPRESSION
            "${CXASM_APPLICATION_NAME} ${CXASM_APPLICATION_VERSION}.*xxasm 0[.]9[.]0.*PPC on, SPU on, MOS65XX on, Z80 on, M680X on.*cdisasm 12[.]21[.]0")
    add_test(NAME cxasm.architectures COMMAND CXAsm --list-architectures)
    set_tests_properties(cxasm.architectures PROPERTIES
        PASS_REGULAR_EXPRESSION "x86-16.*spu.*cell-spu.*spu12-dp.*ppc32.*ppc64.*power7.*power10.*vle.*a2.*a2qpx.*e500mc.*e5500.*e6500.*476.*460ex.*403gcx.*power .*power2.*e200z425bn3.*e200z710n3.*e200z0.*e200z0h.*e200z3.*e200z4.*e200z6.*e200z7.*m68000.*cpu32.*arm64.*mips32r6.*nanomips")
    add_test(NAME cxasm.x86
        COMMAND CXAsm -a x86 -e "mov eax, 1" -e "ret")
    set_tests_properties(cxasm.x86 PROPERTIES
        PASS_REGULAR_EXPRESSION "^B8 01 00 00 00 C3\n$")
    add_test(NAME cxasm.x64_longest
        COMMAND CXAsm -a x64 --encoding longest -f hexstr -e "mov rax, 1")
    set_tests_properties(cxasm.x64_longest PROPERTIES
        PASS_REGULAR_EXPRESSION "^48B80100000000000000\n$")
    add_test(NAME cxasm.arm64
        COMMAND CXAsm -a arm64 -e "ret")
    set_tests_properties(cxasm.arm64 PROPERTIES
        PASS_REGULAR_EXPRESSION "^C0 03 5F D6\n$")
    add_test(NAME cxasm.mips
        COMMAND CXAsm -a mipsel -e "addiu $sp, $sp, -32" -e "jr $ra" -e "nop")
    set_tests_properties(cxasm.mips PROPERTIES
        PASS_REGULAR_EXPRESSION "^E0 FF BD 27 08 00 E0 03 00 00 00 00\n$")
    add_test(NAME cxasm.mips_big_endian
        COMMAND CXAsm -a mips -f hexstr -e "lw $ra, 28($sp)")
    set_tests_properties(cxasm.mips_big_endian PROPERTIES
        PASS_REGULAR_EXPRESSION "^8FBF001C\n$")
    add_test(NAME cxasm.micromips
        COMMAND CXAsm -a micromipsel -e "addu $2, $3, $4")
    set_tests_properties(cxasm.micromips PROPERTIES
        PASS_REGULAR_EXPRESSION "^46 05\n$")
    add_test(NAME cxasm.nanomips
        COMMAND CXAsm -a nanomips -e "li $a1, 0x12345678")
    set_tests_properties(cxasm.nanomips PROPERTIES
        PASS_REGULAR_EXPRESSION "^A0 60 78 56 34 12\n$")
    add_test(NAME cxasm.m68k
        COMMAND CXAsm -a m68000 -e "move.l (8,a0),d1" -e "rts")
    set_tests_properties(cxasm.m68k PROPERTIES
        PASS_REGULAR_EXPRESSION "^22 28 00 08 4E 75\n$")
    add_test(NAME cxasm.m68k_fpu
        COMMAND CXAsm -a m68040 -f hexstr -e "fmove.s #1.5,fp0")
    set_tests_properties(cxasm.m68k_fpu PROPERTIES
        PASS_REGULAR_EXPRESSION "^F23C44003FC00000\n$")
    add_test(NAME cxasm.ppc32
        COMMAND CXAsm -a ppc32 -e "addi r3,r4,8")
    set_tests_properties(cxasm.ppc32 PROPERTIES
        PASS_REGULAR_EXPRESSION "^38 64 00 08\n$")
    # The generic ppc64 profile is scalar; POWER7 explicitly provides VSX.
    add_test(NAME cxasm.ppc64le_vsx
        COMMAND CXAsm -a power7le -f hexstr -e "ld r3,8(r4)" -e "xxlor vs1,vs2,vs3")
    set_tests_properties(cxasm.ppc64le_vsx PROPERTIES
        PASS_REGULAR_EXPRESSION "^080064E8901C22F0\n$")
    add_test(NAME cxasm.ppc_vle
        COMMAND CXAsm -a vle -e "se_nop" -e "e_li r3,8")
    set_tests_properties(cxasm.ppc_vle PROPERTIES
        PASS_REGULAR_EXPRESSION "^44 00 70 60 00 08\n$")
    add_test(NAME cxasm.ppc_power10_pair
        COMMAND CXAsm -a power10 -f hexstr -e "lxvp vs62,16(r3)")
    set_tests_properties(cxasm.ppc_power10_pair PROPERTIES
        PASS_REGULAR_EXPRESSION "^1BE30010\n$")
    add_test(NAME cxasm.ppc_e6500
        COMMAND CXAsm -a e6500 -f hexstr -e "lvexbx v3,r4,r5")
    set_tests_properties(cxasm.ppc_e6500 PROPERTIES
        PASS_REGULAR_EXPRESSION "^7C642A0A\n$")
    # VLE-only e200 cores select VLE automatically; code stays BE with LE data.
    add_test(NAME cxasm.ppc_vle_sci8
        COMMAND CXAsm -a e200z0 -f hexstr -e "endian little"
            -e "e_addi r3,r4,0x80000000" -e ".long 0x12345678")
    set_tests_properties(cxasm.ppc_vle_sci8 PROPERTIES
        PASS_REGULAR_EXPRESSION "^1864838078563412\n$")
    # MPC5777MRM Rev4 pp522-523/603 and Tables14-6/15-6:
    # both exact cores have VLE32 MPU and scalar EFPU2, independently of LSP.
    foreach(_cxa_core e200z425bn3 e200z710n3)
        add_test(NAME cxasm.ppc_${_cxa_core}
            COMMAND CXAsm -a ${_cxa_core} -f hexstr -e "se_sc"
                -e "mpure" -e "mpuwe" -e "mpusync" -e "efsadd 3,4,5"
                -e "efssqrt 3,4" -e "mfspr 3,mpu0cfg")
        set_tests_properties(cxasm.ppc_${_cxa_core} PROPERTIES
            PASS_REGULAR_EXPRESSION "^00027E0007647E0007A47E00046C10642AC0106402C77C74AAA6\n$")
        add_test(NAME cxasm.ppc_${_cxa_core}_data_le
            COMMAND CXAsm -a ${_cxa_core}le -f hexstr
                -e "mpure" -e ".long 0x12345678" -e "mpuwe")
        set_tests_properties(cxasm.ppc_${_cxa_core}_data_le PROPERTIES
            PASS_REGULAR_EXPRESSION "^7E000764785634127E0007A4\n$")
    endforeach()
    unset(_cxa_core)
    # LSPAPURM Rev3: manual fixed bits decide signed compares, scaled
    # even-register pair loads, and the documented mnemonic identities.
    add_test(NAME cxasm.ppc_lsp
        COMMAND CXAsm -a e200z425bn3 -f hexstr -e "zvaddih 4,3,2"
            -e "zvcmpgths 3,6,8" -e "zvcmpgthu 3,6,8"
            -e "zldd 4,8(3)" -e "zlddu 6,8(6)")
    set_tests_properties(cxasm.ppc_lsp PROPERTIES
        PASS_REGULAR_EXPRESSION "^1083120011A642301186423010830B0110C60B41\n$")
    add_test(NAME cxasm.ppc_lsp_aliases
        COMMAND CXAsm -a e200z425bn3 -f hexstr
            -e "zvmhsih 4,6,8" -e "zvmhsuih 4,6,8")
    set_tests_properties(cxasm.ppc_lsp_aliases PROPERTIES
        PASS_REGULAR_EXPRESSION "^1086466010864660\n$")
    add_test(NAME cxasm.ppc_lsp_efp_independent
        COMMAND CXAsm -a e200z425bn3 -f hexstr -e "lsp off"
            -e "efsadd 3,4,5" -e "lsp on" -e "efp off"
            -e "zvaddih 4,3,2" -e "mpure")
    set_tests_properties(cxasm.ppc_lsp_efp_independent PROPERTIES
        PASS_REGULAR_EXPRESSION "^10642AC0108312007E000764\n$")
    add_test(NAME cxasm.ppc_e200z710n3_spr
        COMMAND CXAsm -a e200z710n3 -f hexstr -e "mfl1finv0 3")
    set_tests_properties(cxasm.ppc_e200z710n3_spr PROPERTIES
        PASS_REGULAR_EXPRESSION "^7C78FAA6\n$")
    # AIX Assembler Reference instruction definitions; POWER2 quad loads allow odd FPRs.
    add_test(NAME cxasm.ppc_power
        COMMAND CXAsm -a power -f hexstr -e "doz 3,4,5")
    set_tests_properties(cxasm.ppc_power PROPERTIES
        PASS_REGULAR_EXPRESSION "^7C642A10\n$")
    add_test(NAME cxasm.ppc_power2
        COMMAND CXAsm -a power2 -f hexstr -e "lfq 31,16(3)")
    set_tests_properties(cxasm.ppc_power2 PROPERTIES
        PASS_REGULAR_EXPRESSION "^E3E30010\n$")
    # IBM 403GCX May1997 MMU and AppliedMicro 460EX/EXr/GT UM1.22 chapter41.
    add_test(NAME cxasm.ppc_403gcx
        COMMAND CXAsm -a 403gcx -f hexstr -e "tlbrehi 3,4")
    set_tests_properties(cxasm.ppc_403gcx PROPERTIES
        PASS_REGULAR_EXPRESSION "^7C640764\n$")
    add_test(NAME cxasm.ppc_460ex
        COMMAND CXAsm -a 460ex -f hexstr -e "fadd f1,f2,f3")
    set_tests_properties(cxasm.ppc_460ex PROPERTIES
        PASS_REGULAR_EXPRESSION "^FC22182A\n$")
    # Original A2 BG/Q UM1.3 sections12.4.2/12.4.3 decide XO902 and the alias.
    # GNU's wchkall XO182 remains an independent-assembly gap, not an expected word.
    add_test(NAME cxasm.ppc_a2
        COMMAND CXAsm -a a2 -f hexstr -e "wchkall 3" -e "wclrall 1")
    set_tests_properties(cxasm.ppc_a2 PROPERTIES
        PASS_REGULAR_EXPRESSION "^7D80070C7C20074C\n$")
    # Original A2 BG/Q UM1.3 and Appendix A: attn is the zero-immediate
    # XO256 subset; mftb uses distinct XO371 (GNU -mppc encoding witness).
    add_test(NAME cxasm.ppc_a2_attn_mftb
        COMMAND CXAsm -a a2 -f hexstr -e "attn" -e "mftb 3,268")
    set_tests_properties(cxasm.ppc_a2_attn_mftb PROPERTIES
        PASS_REGULAR_EXPRESSION "^000002007C6C42E6\n$")
    add_test(NAME cxasm.ppc_a2_attn_mftb_le
        COMMAND CXAsm -a a2le -f hexstr -e "attn" -e "mftb 3,268")
    set_tests_properties(cxasm.ppc_a2_attn_mftb_le PROPERTIES
        PASS_REGULAR_EXPRESSION "^00020000E6426C7C\n$")
    # Original A2 external-PID transfer definitions; all eight job22 additions
    # have exact GNU witnesses. A 64-bit transfer remains legal in mode32.
    add_test(NAME cxasm.ppc_a2_external32
        COMMAND CXAsm -a a2 -f hexstr -e "bits 32"
            -e "lbepx 3,14,30" -e "lhepx 3,14,30"
            -e "lwepx 3,14,30" -e "ldepx 3,14,30"
            -e "stbepx 3,14,30" -e "sthepx 3,14,30"
            -e "stwepx 3,14,30" -e "stdepx 3,14,30")
    set_tests_properties(cxasm.ppc_a2_external32 PROPERTIES
        PASS_REGULAR_EXPRESSION "^7C6EF0BE7C6EF23E7C6EF03E7C6EF03A7C6EF1BE7C6EF33E7C6EF13E7C6EF13A\n$")
    add_test(NAME cxasm.ppc_a2_external64le
        COMMAND CXAsm -a a2le -f hexstr -e "bits 64"
            -e "lbepx 3,14,30" -e "lhepx 3,14,30"
            -e "lwepx 3,14,30" -e "ldepx 3,14,30"
            -e "stbepx 3,14,30" -e "sthepx 3,14,30"
            -e "stwepx 3,14,30" -e "stdepx 3,14,30")
    set_tests_properties(cxasm.ppc_a2_external64le PROPERTIES
        PASS_REGULAR_EXPRESSION "^BEF06E7C3EF26E7C3EF06E7C3AF06E7CBEF16E7C3EF36E7C3EF16E7C3AF16E7C\n$")
    # IBM A2_core.h SPRN_AXUCR0=976 and firmware read/write paths;
    # QPX Architecture section2.3 owns the symbolic aliases, not generic A2.
    add_test(NAME cxasm.ppc_a2qpx_axucr0
        COMMAND CXAsm -a a2qpx -f hexstr -e "mfaxucr0 3" -e "mtaxucr0 4")
    set_tests_properties(cxasm.ppc_a2qpx_axucr0 PROPERTIES
        PASS_REGULAR_EXPRESSION "^7C70F2A67C90F3A6\n$")
    add_test(NAME cxasm.ppc_a2qpx_axucr0_le
        COMMAND CXAsm -a a2qpxle -f hexstr -e "mfaxucr0 3" -e "mtaxucr0 4")
    set_tests_properties(cxasm.ppc_a2qpx_axucr0_le PROPERTIES
        PASS_REGULAR_EXPRESSION "^A6F2707CA6F3907C\n$")
    # IBM SPU ISA1.2: fixed BE instructions, with independently selected data endian.
    add_test(NAME cxasm.spu
        COMMAND CXAsm -a spu -f hexstr -e "endian little"
            -e "a $3,$4,$5" -e ".long 0x12345678")
    set_tests_properties(cxasm.spu PROPERTIES
        PASS_REGULAR_EXPRESSION "^1801420378563412\n$")
    add_test(NAME cxasm.cell_spu
        COMMAND CXAsm -a cell-spu -f hexstr -e "wrch $MFC_LSA,$3")
    set_tests_properties(cxasm.cell_spu PROPERTIES
        PASS_REGULAR_EXPRESSION "^21A00803\n$")
    add_test(NAME cxasm.spu12_dp
        COMMAND CXAsm -a spu12-dp -f hexstr -e "dfceq $1,$2,$3")
    set_tests_properties(cxasm.spu12_dp PROPERTIES
        PASS_REGULAR_EXPRESSION "^7860C101\n$")
    # Manufacturer core maps; indexed exact selectors retain displacement width.
    foreach(_cpu IN ITEMS 6800 6801 6803 hd6301 hd6303 68hc11 68hc12)
        add_test(NAME cxasm.m680x_${_cpu} COMMAND CXAsm -a ${_cpu} -f hexstr -e "ldaa #$12" -e ".dw $3456")
        set_tests_properties(cxasm.m680x_${_cpu} PROPERTIES PASS_REGULAR_EXPRESSION "^86123456\n$")
    endforeach()
    foreach(_cpu IN ITEMS 6805 68hc05 68hc08 68hcs08)
        add_test(NAME cxasm.m680x_${_cpu} COMMAND CXAsm -a ${_cpu} -f hexstr -e "lda #$12" -e ".dw $3456")
        set_tests_properties(cxasm.m680x_${_cpu} PROPERTIES PASS_REGULAR_EXPRESSION "^A6123456\n$")
    endforeach()
    add_test(NAME cxasm.m680x_6809 COMMAND CXAsm -a 6809 -f hexstr
        -e "lda.opa6.pb84 ,x" -e "lda.opa6.pb00 0,x" -e "lda.opa6.pb88 0,x" -e "lda.opa6.pb89 0,x")
    set_tests_properties(cxasm.m680x_6809 PROPERTIES PASS_REGULAR_EXPRESSION "^A684A600A68800A6890000\n$")
    add_test(NAME cxasm.m680x_dp COMMAND CXAsm -a 6809 -f hexstr -e ".dp $12" -e "lda <$1234" -e "lda >$1234")
    set_tests_properties(cxasm.m680x_dp PROPERTIES PASS_REGULAR_EXPRESSION "^9634B61234\n$")
    add_test(NAME cxasm.m680x_architectures COMMAND CXAsm --list-architectures)
    set_tests_properties(cxasm.m680x_architectures PROPERTIES PASS_REGULAR_EXPRESSION "6800.*6801.*6803.*hd6301.*hd6303.*6805.*68hc05.*68hc08.*68hcs08.*6809.*68hc11.*68hc12")
    # Manufacturer-backed Z80-family encodings, including indexed-CB byte order.
    add_test(NAME cxasm.z80 COMMAND CXAsm -a z80 -f hexstr -e "ld a,0x12" -e "bit 0,(ix-2)" -e "ex af,af'")
    set_tests_properties(cxasm.z80 PROPERTIES PASS_REGULAR_EXPRESSION "^3E12DDCBFE4608\n$")
    add_test(NAME cxasm.intel8080 COMMAND CXAsm -a 8080 -f hexstr -e ".syntax intel" -e "mvi a,0x12" -e "lxi h,0x3456" -e "mov m,a")
    set_tests_properties(cxasm.intel8080 PROPERTIES PASS_REGULAR_EXPRESSION "^3E1221563477\n$")
    add_test(NAME cxasm.intel8085 COMMAND CXAsm -a 8085 -f hexstr -e "rim" -e "sim")
    set_tests_properties(cxasm.intel8085 PROPERTIES PASS_REGULAR_EXPRESSION "^2030\n$")
    add_test(NAME cxasm.z180 COMMAND CXAsm -a z180 -f hexstr -e "mlt bc" -e "tst 0x12" -e "slp")
    set_tests_properties(cxasm.z180 PROPERTIES PASS_REGULAR_EXPRESSION "^ED4CED6412ED76\n$")
    add_test(NAME cxasm.hd64180 COMMAND CXAsm -a hd64180 -f hexstr -e "mlt de" -e "in0 a,(0x12)")
    set_tests_properties(cxasm.hd64180 PROPERTIES PASS_REGULAR_EXPRESSION "^ED5CED3812\n$")
    add_test(NAME cxasm.sm83 COMMAND CXAsm -a sm83 -f hexstr -e "stop" -e "swap a" -e "ldh (0x12),a" -e "ld hl,sp-2")
    set_tests_properties(cxasm.sm83 PROPERTIES PASS_REGULAR_EXPRESSION "^1000CB37E012F8FE\n$")
    add_test(NAME cxasm.z80_architectures COMMAND CXAsm --list-architectures)
    set_tests_properties(cxasm.z80_architectures PROPERTIES PASS_REGULAR_EXPRESSION "z80.*8080.*8085.*z180.*hd64180.*sm83")
    # MOS/WDC manufacturer opcode maps; declarations do not emit REP/SEP.
    add_test(NAME cxasm.mos6502
        COMMAND CXAsm -a 6502 -f hexstr -e "lda #$12" -e "sta z:$34" -e "brk #$56")
    set_tests_properties(cxasm.mos6502 PROPERTIES PASS_REGULAR_EXPRESSION "^A91285340056\n$")
    # Supported undocumented NMOS/Z80 opcodes use the base processor profiles.
    add_test(NAME cxasm.mos6502_undoc
        COMMAND CXAsm -a 6502 -f hexstr -e "slo z:$12" -e "lax z:$34" -e "jam.op02")
    set_tests_properties(cxasm.mos6502_undoc PROPERTIES PASS_REGULAR_EXPRESSION "^0712A73402\n$")
    add_test(NAME cxasm.mos6502_undoc_encodings
        COMMAND CXAsm -a 6502 -f hexstr -e "sbc.opeb #$12" -e "nop.op1a")
    set_tests_properties(cxasm.mos6502_undoc_encodings PROPERTIES PASS_REGULAR_EXPRESSION "^EB121A\n$")
    add_test(NAME cxasm.z80_undoc
        COMMAND CXAsm -a z80 -f hexstr -e "ld ixh,0x12" -e "sll b" -e "rlc (iy-2),c")
    set_tests_properties(cxasm.z80_undoc PROPERTIES PASS_REGULAR_EXPRESSION "^DD2612CB30FDCBFE01\n$")
    add_test(NAME cxasm.z80_undoc_mirrors
        COMMAND CXAsm -a z80 -f hexstr -e "neg.oped4c" -e "retn.oped55" -e "im.oped76 1" -e "nop.opdd00")
    set_tests_properties(cxasm.z80_undoc_mirrors PROPERTIES PASS_REGULAR_EXPRESSION "^ED4CED55ED76DD00\n$")
    add_test(NAME cxasm.z80_undoc_io
        COMMAND CXAsm -a z80 -f hexstr -e "out (c),0" -e "in f,(c)" -e "in (c)")
    set_tests_properties(cxasm.z80_undoc_io PROPERTIES PASS_REGULAR_EXPRESSION "^ED71ED70ED70\n$")
    # The last opcode-policy option wins and survives processor selection.
    foreach(_cxa_cpu IN ITEMS x86 6502 z80)
        if(_cxa_cpu STREQUAL "x86")
            set(_cxa_instruction "salc")
            set(_cxa_bytes "D6")
        elseif(_cxa_cpu STREQUAL "6502")
            set(_cxa_instruction "slo z:$12")
            set(_cxa_bytes "0712")
        else()
            set(_cxa_instruction "sll b")
            set(_cxa_bytes "CB30")
        endif()
        add_test(NAME cxasm.${_cxa_cpu}_undocumented_enabled
            COMMAND CXAsm --no-undocumented -a ${_cxa_cpu} --undocumented
                -f hexstr -e "${_cxa_instruction}")
        set_tests_properties(cxasm.${_cxa_cpu}_undocumented_enabled PROPERTIES
            PASS_REGULAR_EXPRESSION "^${_cxa_bytes}\n$")
        add_test(NAME cxasm.${_cxa_cpu}_undocumented_disabled
            COMMAND CXAsm --undocumented --no-undocumented -a ${_cxa_cpu}
                -e "${_cxa_instruction}")
        set_tests_properties(cxasm.${_cxa_cpu}_undocumented_disabled PROPERTIES WILL_FAIL TRUE)
    endforeach()
    unset(_cxa_cpu)
    unset(_cxa_instruction)
    unset(_cxa_bytes)
    add_test(NAME cxasm.mos65c02
        COMMAND CXAsm -a 65c02 -f hexstr -e "stz z:$12" -e "bra *")
    set_tests_properties(cxasm.mos65c02 PROPERTIES PASS_REGULAR_EXPRESSION "^641280FE\n$")
    add_test(NAME cxasm.mos_r65c02
        COMMAND CXAsm -a r65c02 -f hexstr -e "rmb0 z:$12" -e "bbs7 z:$34,*")
    set_tests_properties(cxasm.mos_r65c02 PROPERTIES PASS_REGULAR_EXPRESSION "^0712FF34FD\n$")
    add_test(NAME cxasm.mos_w65c02
        COMMAND CXAsm -a w65c02s -f hexstr -e "wai" -e "stp" -e "nop.op02 #$12")
    set_tests_properties(cxasm.mos_w65c02 PROPERTIES PASS_REGULAR_EXPRESSION "^CBDB0212\n$")
    foreach(_m IN ITEMS 8 16)
        foreach(_x IN ITEMS 8 16)
            if(_m EQUAL 16)
                set(_a_value "$1234")
                set(_a_bytes "A93412")
            else()
                set(_a_value "$12")
                set(_a_bytes "A912")
            endif()
            if(_x EQUAL 16)
                set(_x_value "$5678")
                set(_x_bytes "A27856")
            else()
                set(_x_value "$56")
                set(_x_bytes "A256")
            endif()
            add_test(NAME cxasm.mos65816_m${_m}_x${_x}
                COMMAND CXAsm -a 65816 -f hexstr -e ".native" -e ".a${_m}" -e ".i${_x}"
                    -e "lda #${_a_value}" -e "ldx #${_x_value}" -e "rep #$30" -e "mvn $12,$34")
            set_tests_properties(cxasm.mos65816_m${_m}_x${_x} PROPERTIES
                PASS_REGULAR_EXPRESSION "^${_a_bytes}${_x_bytes}C230543412\n$")
        endforeach()
    endforeach()
    add_test(NAME cxasm.mos65802
        COMMAND CXAsm -a 65802 -f hexstr -e ".native" -e ".a16" -e "lda #$1234" -e "jml f:$123456")
    set_tests_properties(cxasm.mos65802 PROPERTIES PASS_REGULAR_EXPRESSION "^A934125C563412\n$")
    add_test(NAME cxasm.mos_architectures COMMAND CXAsm --list-architectures)
    set_tests_properties(cxasm.mos_architectures PROPERTIES PASS_REGULAR_EXPRESSION "6502.*65c02.*r65c02.*w65c02s.*65816.*65802.*65ce02.*huc6280")
    # CSG65CE02 datasheet and Hudson HuC6280 software manual.
    add_test(NAME cxasm.mos65ce02
        COMMAND CXAsm -a 65ce02 -f hexstr -e "ldz #$12" -e "lda (z:$34),z" -e "phw #$1234")
    set_tests_properties(cxasm.mos65ce02 PROPERTIES PASS_REGULAR_EXPRESSION "^A312B234F43412\n$")
    add_test(NAME cxasm.huc6280
        COMMAND CXAsm -a huc6280 -f hexstr -e "st0 #$12" -e "tst #$34,z:$56"
            -e "tii a:$1234,a:$5678,#$9abc")
    set_tests_properties(cxasm.huc6280 PROPERTIES PASS_REGULAR_EXPRESSION "^03128334567334127856BC9A\n$")
    # Burke/Simpson HD6309 references, independently checked by ASL and decoders.
    add_test(NAME cxasm.hd6309_registers
        COMMAND CXAsm -a hd6309 -f hexstr -e "lde #$12" -e "ldf #$34"
            -e "ldw #$5678" -e "ldq #$89abcdef")
    set_tests_properties(cxasm.hd6309_registers PROPERTIES PASS_REGULAR_EXPRESSION "^11861211C63410865678CD89ABCDEF\n$")
    add_test(NAME cxasm.hd6309_controls
        COMMAND CXAsm -a hd6309 -f hexstr -e "tfm x+,y+" -e "band a,2,7,<$12"
            -e "lda e,x" -e "lda ,w" -e "lda [,w]" -e "lda ,w++" -e "tfr w,v")
    set_tests_properties(cxasm.hd6309_controls PROPERTIES PASS_REGULAR_EXPRESSION "^11381211305712A687A68FA690A6CF1F67\n$")
    # Zilog UM0077: unprefixed ADL widths and suffix/index operations.
    add_test(NAME cxasm.ez80
        COMMAND CXAsm -a ez80 -f hexstr -e "ld hl,0x3456" -e "lea ix,iy-2" -e "pea ix+1")
    set_tests_properties(cxasm.ez80 PROPERTIES PASS_REGULAR_EXPRESSION "^215634ED54FEED6501\n$")
    add_test(NAME cxasm.ez80_adl
        COMMAND CXAsm -a ez80-adl -f hexstr -e "ld hl,0x123456" -e "ld.sis hl,0x3456")
    set_tests_properties(cxasm.ez80_adl PROPERTIES PASS_REGULAR_EXPRESSION "^2156341240215634\n$")
    add_test(NAME cxasm.ez80_state
        COMMAND CXAsm -a ez80 -f hexstr -e ".adl 1" -e "ld hl,0x123456"
            -e ".adl 0" -e "ld hl,0x3456")
    set_tests_properties(cxasm.ez80_state PROPERTIES PASS_REGULAR_EXPRESSION "^21563412215634\n$")
    add_test(NAME cxasm.c_array
        COMMAND CXAsm -f c --var code -e "nop")
    set_tests_properties(cxasm.c_array PROPERTIES
        PASS_REGULAR_EXPRESSION "unsigned char code\\[1\\] = {\n    0x90\n};")
    add_test(NAME cxasm.syntax_error
        COMMAND CXAsm -e "nop" -e "bogus eax")
    set_tests_properties(cxasm.syntax_error PROPERTIES
        WILL_FAIL TRUE)
    add_test(NAME cxasm.syntax_error_line
        COMMAND CXAsm -e "nop" -e "bogus eax")
    set_tests_properties(cxasm.syntax_error_line PROPERTIES
        PASS_REGULAR_EXPRESSION "<command-line>:2:")
    if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/tests/mos65xx_disabled.cmake")
        add_test(NAME cxasm.mos65xx_disabled
            COMMAND "${CMAKE_COMMAND}"
                "-DSOURCE_DIR:PATH=${CMAKE_CURRENT_SOURCE_DIR}"
                "-DXXASM_SOURCE_DIR:PATH=${XXASM_SOURCE_DIR}"
                "-DCDISASM_SOURCE_DIR:PATH=${XXASM_CDISASM_SOURCE_DIR}"
                "-DXXFCLIB_SOURCE_DIR:PATH=${XXASM_XXFCLIB_SOURCE_DIR}"
                "-DWORK_DIR:PATH=${CMAKE_CURRENT_BINARY_DIR}/mos65xx-disabled"
                "-DGENERATOR=${CMAKE_GENERATOR}"
                "-DPLATFORM=${CMAKE_GENERATOR_PLATFORM}"
                -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/mos65xx_disabled.cmake")
        set_tests_properties(cxasm.mos65xx_disabled PROPERTIES LABELS "mos65xx;package" RUN_SERIAL TRUE TIMEOUT 1200)
    endif()
    if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/tests/z80_disabled.cmake")
        add_test(NAME cxasm.z80_disabled
            COMMAND "${CMAKE_COMMAND}"
                "-DSOURCE_DIR:PATH=${CMAKE_CURRENT_SOURCE_DIR}"
                "-DXXASM_SOURCE_DIR:PATH=${XXASM_SOURCE_DIR}"
                "-DCDISASM_SOURCE_DIR:PATH=${XXASM_CDISASM_SOURCE_DIR}"
                "-DXXFCLIB_SOURCE_DIR:PATH=${XXASM_XXFCLIB_SOURCE_DIR}"
                "-DWORK_DIR:PATH=${CMAKE_CURRENT_BINARY_DIR}/z80-disabled"
                "-DGENERATOR=${CMAKE_GENERATOR}"
                "-DPLATFORM=${CMAKE_GENERATOR_PLATFORM}"
                -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/z80_disabled.cmake")
        set_tests_properties(cxasm.z80_disabled PROPERTIES LABELS "z80;package" RUN_SERIAL TRUE TIMEOUT 1200)
    endif()
    if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/tests/m680x_disabled.cmake")
        add_test(NAME cxasm.m680x_disabled
            COMMAND "${CMAKE_COMMAND}"
                "-DSOURCE_DIR:PATH=${CMAKE_CURRENT_SOURCE_DIR}"
                "-DXXASM_SOURCE_DIR:PATH=${XXASM_SOURCE_DIR}"
                "-DCDISASM_SOURCE_DIR:PATH=${XXASM_CDISASM_SOURCE_DIR}"
                "-DXXFCLIB_SOURCE_DIR:PATH=${XXASM_XXFCLIB_SOURCE_DIR}"
                "-DWORK_DIR:PATH=${CMAKE_CURRENT_BINARY_DIR}/m680x-disabled"
                "-DGENERATOR=${CMAKE_GENERATOR}"
                "-DPLATFORM=${CMAKE_GENERATOR_PLATFORM}"
                -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/m680x_disabled.cmake")
        set_tests_properties(cxasm.m680x_disabled PROPERTIES LABELS "m680x;package" RUN_SERIAL TRUE TIMEOUT 1200)
    endif()
    if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/tests/retro_extensions.cmake")
        add_test(NAME cxasm.retro_extensions
            COMMAND "${CMAKE_COMMAND}"
                "-DCXASM=$<TARGET_FILE:CXAsm>"
                "-DTEST_ROOT=${CMAKE_CURRENT_BINARY_DIR}/retro-extensions"
                -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/retro_extensions.cmake")
    endif()
    # The file-based workflow test lives in the development tree only.
    if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/tests/cli.cmake")
        add_test(NAME cxasm.workflow
            COMMAND "${CMAKE_COMMAND}"
                "-DCXASM=$<TARGET_FILE:CXAsm>"
                "-DTEST_ROOT=${CMAKE_CURRENT_BINARY_DIR}/tests"
                "-DSAMPLES=${CMAKE_CURRENT_SOURCE_DIR}/tests"
                -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/cli.cmake")
    endif()
endif()

if(BUILD_TESTING AND EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/tests/vbpcode.py")
    find_package(Python3 QUIET COMPONENTS Interpreter)
    if(Python3_Interpreter_FOUND)
        add_test(NAME cxasm.vbpcode COMMAND "${Python3_EXECUTABLE}" -I
            "${CMAKE_CURRENT_SOURCE_DIR}/tests/vbpcode.py" $<TARGET_FILE:CXAsm>)
    endif()
endif()

if(BUILD_TESTING)
    add_test(NAME cxasm.ia64_smoke COMMAND CXAsm -a ia64 -e "{ .mii add r8=r9,r10; nop.i 0; nop.i 0 }" -f hexstr)
    if(TARGET xxasm::xxasm_ia64)
        set_tests_properties(cxasm.ia64_smoke PROPERTIES PASS_REGULAR_EXPRESSION "00402414002000000002000000000400")
    else()
        set_tests_properties(cxasm.ia64_smoke PROPERTIES WILL_FAIL TRUE)
    endif()
    if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/tests/ia64.py")
        find_package(Python3 QUIET COMPONENTS Interpreter)
        if(Python3_Interpreter_FOUND)
            add_test(NAME cxasm.ia64 COMMAND "${Python3_EXECUTABLE}" -I
                "${CMAKE_CURRENT_SOURCE_DIR}/tests/ia64.py" $<TARGET_FILE:CXAsm>)
        endif()
    endif()
endif()
