# array game module: explicit translation units.

# module
target_sources(nfsmw_decomp PRIVATE
    src/game/array/aihelpers.cpp
    src/game/array/constructandclearthree.cpp
    src/game/array/constructbound.cpp
    src/game/array/destroy.cpp
    src/game/array/destroybound.cpp
    src/game/array/destroyreg.cpp
    src/game/array/element_lifetime.cpp
    src/game/array/erase.cpp
    src/game/array/erasefound.cpp
    src/game/array/forwholearray.cpp
    src/game/array/grow.cpp
    src/game/array/growpair.cpp
    src/game/array/registerid.cpp
    src/game/array/release.cpp
    src/game/array/releasecollectionkey.cpp
    src/game/array/releasetables.cpp
    src/game/array/removeindexed.cpp
    src/game/array/shedunderlimit.cpp
    src/game/array/sweepall.cpp
    src/game/array/unregister.cpp
    src/game/array/unregisterowner.cpp
    src/game/array/updateparams.cpp
    src/game/array/withinradius.cpp
    src/game/array/model_range.cpp
    src/game/array/wordvector.cpp
)

list(APPEND nfs_data_sources
    src/game/array/original_data/bss.cpp
    src/game/array/original_data/rdata.cpp
)
