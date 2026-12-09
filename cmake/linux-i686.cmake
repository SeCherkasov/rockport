# Native i386 ELF; this is independent of the MinGW build directory.
set(CMAKE_SYSTEM_NAME Linux)
set(CMAKE_SYSTEM_PROCESSOR i686)
set(CMAKE_C_COMPILER gcc)
set(CMAKE_CXX_COMPILER g++)

# Keep 32-bit pointers, Windows-compatible wchar/bitfield records, and x87
# floating returns. Aggregate returns must retain the host SysV ABI: libc and
# libstdc++ return even small records through a hidden destination pointer.
# Naked register thunks may enter with only four-byte stack alignment;
# ordinary C++ functions realign before calling host libraries.
set(CMAKE_CXX_FLAGS_INIT "-m32 -fno-pie -fno-pic -mstackrealign -mincoming-stack-boundary=2 -mfpmath=387 -mms-bitfields -fshort-wchar -fpcc-struct-return")
set(CMAKE_C_FLAGS_INIT "-m32 -fno-pie -fno-pic -mstackrealign -mincoming-stack-boundary=2")
set(CMAKE_EXE_LINKER_FLAGS_INIT "-m32 -no-pie")

# Optional extracted i686 development RPMs; runtime libraries still come from
# the native host. Do not treat this prefix as a complete compiler sysroot.
set(NFSMW_LINUX_SYSROOT_PREFIX "" CACHE PATH "Optional native i686 development prefix")
if(NFSMW_LINUX_SYSROOT_PREFIX)
    set(nfs_linux_include "${NFSMW_LINUX_SYSROOT_PREFIX}/usr/include")
    file(GLOB nfs_linux_cxx_configs "${nfs_linux_include}/c++/*/i686-*")
    foreach(nfs_linux_cxx_config IN LISTS nfs_linux_cxx_configs)
        string(APPEND CMAKE_CXX_FLAGS_INIT " -isystem ${nfs_linux_cxx_config}")
    endforeach()
    string(APPEND CMAKE_CXX_FLAGS_INIT " -isystem ${nfs_linux_include}")
    string(APPEND CMAKE_C_FLAGS_INIT " -isystem ${nfs_linux_include}")
    string(APPEND CMAKE_EXE_LINKER_FLAGS_INIT
        " -B${NFSMW_LINUX_SYSROOT_PREFIX}/usr/lib/ -L${NFSMW_LINUX_SYSROOT_PREFIX}/usr/lib")
endif()
