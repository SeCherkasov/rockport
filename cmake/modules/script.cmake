# script game module: explicit translation units.

# module
target_sources(nfsmw_decomp PRIVATE
    src/game/script/argument_readers.cpp
    src/game/script/numeric_argument_readers.cpp
    src/game/script/diagnostics.cpp
    src/game/script/bstrtofloat.cpp
    src/game/script/lifetime.cpp
    src/game/script/included_script_loading.cpp
    src/game/script/token_reader.cpp
    src/game/script/entry_storage.cpp
    src/game/script/cursor_queries.cpp
    src/game/script/entry_mutation.cpp
    src/game/script/record_cursor.cpp
    src/game/script/initialization.cpp
)

list(APPEND nfs_data_sources
    src/game/script/original_data/bss.cpp
    src/game/script/original_data/rdata.cpp
)
