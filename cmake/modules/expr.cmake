# expr game module: explicit translation units.

# module
target_sources(nfsmw_decomp PRIVATE
    src/game/expr/builtincall.cpp
    src/game/expr/builtincall3.cpp
    src/game/expr/evaluate.cpp
    src/game/expr/evaluate2.cpp
    src/game/expr/fillslots.cpp
    src/game/expr/mathbuiltins.cpp
    src/game/expr/support.cpp
    src/game/expr/support2.cpp
)

list(APPEND nfs_data_sources
    src/game/expr/original_data/bss.cpp
    src/game/expr/original_data/rdata.cpp
)
