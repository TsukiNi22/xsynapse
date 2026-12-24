#**************************************************************#
#Edition:
#**  24/12/2026 by Tsukini
#
#File Name:
#**  mingw-w64.cmake
#
#File Description:
#**  Toolchain of the Windows build: the one libx installs in the sysroot (mingw64-libx), not a copy
#**  cmake -S . -B build-windows -DCMAKE_TOOLCHAIN_FILE=cmake/toolchain/mingw-w64.cmake
#**************************************************************#
if(NOT DEFINED MINGW_PREFIX)
    set(MINGW_PREFIX x86_64-w64-mingw32)
endif()

# Sysroot of Fedora (mingw64-*), else of Debian / Ubuntu (mingw-w64)
set(XSYNAPSE_TOOLCHAIN "")
foreach(root /usr/${MINGW_PREFIX}/sys-root/mingw /usr/${MINGW_PREFIX})
    if(NOT XSYNAPSE_TOOLCHAIN AND EXISTS ${root}/share/cmake/libx/modules/mingw-w64.cmake)
        set(XSYNAPSE_TOOLCHAIN ${root}/share/cmake/libx/modules/mingw-w64.cmake)
    endif()
endforeach()
if(NOT XSYNAPSE_TOOLCHAIN)
    message(FATAL_ERROR "libx for MinGW not found: install mingw64-libx")
endif()
include(${XSYNAPSE_TOOLCHAIN})
