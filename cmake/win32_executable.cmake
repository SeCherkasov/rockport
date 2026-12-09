find_package(Python3 3.10 REQUIRED COMPONENTS Interpreter)

include("${CMAKE_SOURCE_DIR}/cmake/win32_resources.cmake")

set_source_files_properties(${nfs_data_objects}
    PROPERTIES EXTERNAL_OBJECT TRUE GENERATED TRUE)

add_executable(rockport WIN32
    src/app/main.cpp
    src/game/runtime/lifecycle.cpp
    src/platform/win32/process_startup.cpp
    src/platform/game_directory.cpp
    src/platform/win32/imports.cpp
    ${nfs_data_sources}
    ${nfs_data_objects})
set_target_properties(rockport PROPERTIES OUTPUT_NAME rockport)
target_include_directories(rockport PRIVATE src)
target_compile_options(rockport PRIVATE
    -Wall -Wextra -Werror=return-type -fno-exceptions -fno-rtti)
target_link_libraries(rockport PRIVATE
    "$<LINK_LIBRARY:WHOLE_ARCHIVE,nfsmw_decomp>")
# Форматы данных DirectInput (c_dfDIJoystick2, c_dfDIMouse2,
# c_dfDIKeyboard) и GUID их осей — статические объекты библиотек, как у
# оригинала из dinput8.lib (src/game/input/devices/native_device_formats.h). Импорт
# dinput8.dll отсюда не приходит: DirectInput8Create зовётся через слот.
target_link_libraries(rockport PRIVATE dinput8 dxguid gdi32)

# Имена адресов кода, nfs_code_<адрес>: псевдоним в NFS_BIND_CODE выпадает
# у тела-комдата и у тела из другой единицы трансляции, и тогда имя даёт
# PROVIDE из записей пар в самой библиотеке (tools/nfsre/codenames.py).
set(nfs_code_names "${CMAKE_BINARY_DIR}/code_names.ld")
add_custom_command(
    OUTPUT "${nfs_code_names}"
    COMMAND "${CMAKE_COMMAND}" -E env "PYTHONPATH=${CMAKE_SOURCE_DIR}/tools"
            "${Python3_EXECUTABLE}" -m nfsre.codenames
            "$<TARGET_FILE:nfsmw_decomp>" "${nfs_code_names}"
    DEPENDS nfsmw_decomp "${CMAKE_SOURCE_DIR}/tools/nfsre/codenames.py"
    VERBATIM)
add_custom_target(nfs_code_names DEPENDS "${nfs_code_names}")
add_dependencies(rockport nfs_code_names)
target_link_options(rockport PRIVATE "-Wl,${nfs_code_names}")
set_property(TARGET rockport APPEND PROPERTY LINK_DEPENDS
    "${nfs_code_names}")

# Assert offsets of legacy labels within their owning objects.
set(nfs_data_layout_checks "${CMAKE_BINARY_DIR}/data_layout_checks.ld")
add_custom_command(
    OUTPUT "${nfs_data_layout_checks}"
    COMMAND "${CMAKE_COMMAND}" -E env "PYTHONPATH=${CMAKE_SOURCE_DIR}/tools"
            "${Python3_EXECUTABLE}" -m nfsre.datanames
            "${CMAKE_SOURCE_DIR}/src" "${nfs_data_layout_checks}"
    DEPENDS "${CMAKE_SOURCE_DIR}/tools/nfsre/datanames.py"
            "${CMAKE_SOURCE_DIR}/tools/nfsre/dataruns.py"
            src/core/original_data/removed.txt
            ${nfs_data_sources}
    VERBATIM)
add_custom_target(nfs_data_layout_checks DEPENDS "${nfs_data_layout_checks}")

add_dependencies(rockport nfs_data_layout_checks)
target_link_options(rockport PRIVATE "-Wl,${nfs_data_layout_checks}")
set_property(TARGET rockport APPEND PROPERTY LINK_DEPENDS
    "${nfs_data_layout_checks}")
target_link_libraries(rockport PRIVATE
    kernel32 user32 gdi32 advapi32 shfolder shell32 winmm dsound
    tapi32 netapi32 ws2_32)


# Keep the native PE outside the original address range.
target_link_options(rockport PRIVATE
    -static-libgcc -static-libstdc++ -static
    -Wl,--image-base=0x00A80000
    -Wl,--disable-dynamicbase
    -Wl,--disable-reloc-section
    -Wl,--disable-nxcompat
    -Wl,--disable-tsaware
    -Wl,--stack=0x100000
    "-Wl,-T,${CMAKE_SOURCE_DIR}/cmake/win32_layout.ld"
    "-Wl,-Map,${CMAKE_BINARY_DIR}/nfsmw_decomp.map")
set_property(TARGET rockport APPEND PROPERTY LINK_DEPENDS
    "${CMAKE_SOURCE_DIR}/cmake/win32_layout.ld")
