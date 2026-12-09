# egami game module: explicit translation units.

# module
target_sources(nfsmw_decomp PRIVATE
    src/game/egami/applyflags.cpp
    src/game/egami/clearwithcount64.cpp
    src/game/egami/clone.cpp
    src/game/egami/elementcopy.cpp
    src/game/egami/lib13helpers.cpp
    src/game/egami/loaddescription.cpp
    src/game/egami/shape_layout.cpp
    src/game/egami/shape_memory.cpp
    src/game/egami/shape.cpp
    src/game/egami/shape2.cpp
    src/game/egami/shape3.cpp
    src/game/egami/shapecreate.cpp
    src/game/egami/sizeof.cpp
    src/game/egami/submitsurfacedescriptor.cpp
)

list(APPEND nfs_data_sources
    src/game/egami/original_data/rdata.cpp
)
