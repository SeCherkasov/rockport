# protect game module: explicit translation units.

# module
target_sources(nfsmw_decomp PRIVATE
    src/game/protect/applypendingdelta.cpp
    src/game/protect/assign.cpp
    src/game/protect/grownodetable.cpp
    src/game/protect/isabove.cpp
    src/game/protect/keys.cpp
    src/game/protect/mixblock.cpp
    src/game/protect/multwo.cpp
    src/game/protect/opcheck.cpp
    src/game/protect/opkernels.cpp
    src/game/protect/ops.cpp
    src/game/protect/pickarg.cpp
    src/game/protect/protectstatics.cpp
    src/game/protect/returnjumps.cpp
    src/game/protect/seeds.cpp
    src/game/protect/treeregister.cpp
    src/game/protect/value.cpp
    src/game/protect/valueinit.cpp
)

list(APPEND nfs_data_sources
    src/game/protect/original_data/data.cpp
)
