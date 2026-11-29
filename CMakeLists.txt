cmake_minimum_required(VERSION 3.21)

project(CXAsm
    VERSION 0.1.0
    DESCRIPTION "Pure C flat-binary x86, Arm, MIPS, M68K, PowerPC and SPU assembler console"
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
        set(XXASM_USE_EXTRA_OPCODES ON)
        set(XXASM_ENABLE_MIPS ON)
        set(XXASM_ENABLE_M68K ON)
        set(XXASM_ENABLE_PPC ON)
        set(XXASM_ENABLE_SPU ON)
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
foreach(_cxa_notice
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
endforeach()
unset(_cxa_dep)
unset(_cxa_dep_dir)

if(BUILD_TESTING)
    add_test(NAME cxasm.help COMMAND CXAsm --help)
    set_tests_properties(cxasm.help PROPERTIES
        PASS_REGULAR_EXPRESSION "CXAsm.*${CXASM_APPLICATION_NAME}")
    add_test(NAME cxasm.version COMMAND CXAsm --version)
    set_tests_properties(cxasm.version PROPERTIES
        PASS_REGULAR_EXPRESSION
            "${CXASM_APPLICATION_NAME} ${CXASM_APPLICATION_VERSION}.*xxasm 0[.]8[.]0.*PPC on, SPU on.*cdisasm 12[.]20[.]0")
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
