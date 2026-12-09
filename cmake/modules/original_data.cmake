# Shared data layouts and Win32 record formats used on both hosts.
list(APPEND nfs_data_sources
    src/core/original_data/dead/bss.cpp
    src/core/original_data/dead/data.cpp
    src/core/original_data/dead/rdata.cpp
    src/core/original_data/imports/rdata.cpp
    src/core/original_data/shared/bss.cpp
    src/core/original_data/shared/data.cpp
    src/core/original_data/shared/rdata.cpp
    src/core/original_data/unreferenced/rdata.cpp
)
