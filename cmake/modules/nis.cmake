# nis game module: explicit translation units.

# module
target_sources(nfsmw_decomp PRIVATE
    src/game/nis/activity_construction.cpp
    src/game/nis/activity_playback.cpp
    src/game/nis/activity_loading.cpp
    src/game/nis/activity_input.cpp
    src/game/nis/activity_cars.cpp
    src/game/nis/car_tree.cpp
    src/game/nis/car_tree_lookup.cpp
    src/game/nis/car_tree_insertion.cpp
    src/game/nis/car_tree_insertion_entries.cpp
    src/game/nis/car_tree_removal.cpp
    src/game/nis/car_tree_removal_entries.cpp
    src/game/nis/activity_car_queries.cpp
    src/game/nis/activity_car_query_entries.cpp
    src/game/nis/activity_playback_entries.cpp
    src/game/nis/activity_lifecycle.cpp
    src/game/nis/activity_lifecycle_entries.cpp
    src/game/nis/activity_scene.cpp
    src/game/nis/activity_effect_control.cpp
    src/game/nis/activity_scene_entries.cpp
    src/game/nis/activity_start_location.cpp
    src/game/nis/activity_start.cpp
    src/game/nis/activity_start_entries.cpp
    src/game/nis/activity_cop_spawn.cpp
    src/game/nis/activity_cop_spawn_entries.cpp
    src/game/nis/cinematiccount.cpp
    src/game/nis/activity_dispatch.cpp
    src/game/nis/activity_dispatch_entries.cpp
    src/game/nis/emitrecord.cpp
    src/game/nis/forward.cpp
    src/game/nis/modeblend.cpp
    src/game/nis/modetimers.cpp
    src/game/nis/modeweigh.cpp
    src/game/nis/registerpair.cpp
    src/game/nis/registerpairconst.cpp
    src/game/nis/registry.cpp
    src/game/nis/reportpair.cpp
    src/game/nis/resetnodefieldsalt.cpp
    src/game/nis/resetnodefieldsshort.cpp
    src/game/nis/scenerydoor.cpp
    src/game/nis/sinkfeeders.cpp
    src/game/nis/speechhelpers.cpp
)

list(APPEND nfs_data_sources
    src/game/nis/original_data/bss.cpp
    src/game/nis/original_data/data.cpp
    src/game/nis/original_data/rdata.cpp
)
