# hash game module: explicit translation units.

# module
target_sources(nfsmw_decomp PRIVATE
    src/game/hash/bucketmix.cpp
    src/game/hash/constructrecordtable.cpp
    src/game/hash/crc32.cpp
    src/game/hash/hash64.cpp
    src/game/hash/hash64buffer.cpp
    src/game/hash/md5.cpp
    src/game/hash/pointer_table.cpp
    src/game/hash/times13.cpp
    src/game/hash/ucrc32ucrc32.cpp
)

list(APPEND nfs_data_sources
    src/game/hash/original_data/bss.cpp
    src/game/hash/original_data/rdata.cpp
)
