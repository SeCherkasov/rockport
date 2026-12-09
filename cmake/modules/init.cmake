# init game module: explicit translation units.

target_sources(nfsmw_decomp PRIVATE
    src/game/init/game_load_completion.cpp
    src/game/init/global_resource_load.cpp
    src/game/init/global_resource_chunks.cpp
    src/game/init/loading_screen_dismissal.cpp
    src/game/init/marketing_loading.cpp
    src/game/init/marketing_resource_load.cpp
    src/game/init/track_loader.cpp
    src/game/init/track_loader_unload.cpp
    src/game/init/region_load_start.cpp
    src/game/init/region_unload_transition.cpp
    src/game/init/world_load_startup.cpp
    src/game/init/world_system_startup.cpp
    src/game/init/game_frame_pump.cpp
    src/game/init/build_identity.cpp
    src/game/init/game_flow_control.cpp
    src/game/init/input_device_service.cpp
)

# bindings
target_sources(nfsmw_decomp PRIVATE
    src/game/init/bindings/describebinding.cpp
    src/game/init/bindings/eventbindings.cpp
    src/game/init/bindings/indexofkey.cpp
)

# legacy
target_sources(nfsmw_decomp PRIVATE
    src/game/init/legacy/activitypublish.cpp
    src/game/init/legacy/addonce.cpp
    src/game/init/legacy/askelement.cpp
    src/game/init/legacy/assertat2.cpp
    src/game/init/legacy/attribvalueorconst.cpp
    src/game/init/legacy/barrierreflect.cpp
    src/game/init/legacy/buildandattachrequest.cpp
    src/game/init/legacy/buildandsendrequest.cpp
    src/game/init/legacy/bump.cpp
    src/game/init/legacy/construct.cpp
    src/game/init/legacy/constructholder.cpp
    src/game/init/legacy/constructmake.cpp
    src/game/init/legacy/controlname.cpp
    src/game/init/legacy/copeventtable.cpp
    src/game/init/legacy/destroy.cpp
    src/game/init/legacy/destroymainhelpers2.cpp
    src/game/init/legacy/detachregistered.cpp
    src/game/init/legacy/eventconstructors.cpp
    src/game/init/legacy/eventdestructors.cpp
    src/game/init/legacy/eventdestructors2.cpp
    src/game/init/legacy/eventdestructors3.cpp
    src/game/init/legacy/eventdtor62ac30.cpp
    src/game/init/legacy/eventhash.cpp
    src/game/init/legacy/expandthreeshorts.cpp
    src/game/init/legacy/findresourcefile.cpp
    src/game/init/legacy/firstwordoffield.cpp
    src/game/init/legacy/gameflowstate.cpp
    src/game/init/legacy/listwalk.cpp
    src/game/init/legacy/loadgroup.cpp
    src/game/init/legacy/mainhelpers.cpp
    src/game/init/legacy/mainhelpers2.cpp
    src/game/init/legacy/mainhelpers3.cpp
    src/game/init/legacy/mainhelpers4.cpp
    src/game/init/legacy/mainhelpers5.cpp
    src/game/init/legacy/mainobjectrelay.cpp
    src/game/init/legacy/makeevent.cpp
    src/game/init/legacy/makeeventcallbacks.cpp
    src/game/init/legacy/makeeventcallbacks2.cpp
    src/game/init/legacy/mischelpers8.cpp
    src/game/init/legacy/nisevents.cpp
    src/game/init/legacy/parteffect.cpp
    src/game/init/events/race_nis_numeric.cpp
    src/game/init/events/race_nis_numeric_legacy.cpp
    src/game/init/events/event_scale.cpp
    src/game/init/events/event_timing.cpp
    src/game/init/events/event_timing_legacy.cpp
    src/game/init/events/race_nis_event.cpp
    src/game/init/legacy/queuecommand.cpp
    src/game/init/events/reload_game_event.cpp
    src/game/init/legacy/raiseheldbit.cpp
    src/game/init/legacy/rearmcounters.cpp
    src/game/init/legacy/renderconnstate.cpp
    src/game/init/legacy/simhelpers.cpp
    src/game/init/legacy/smackabledtor.cpp
    src/game/init/legacy/smackablespawn.cpp
    src/game/init/legacy/trapactivitypublish.cpp
)

# settings
target_sources(nfsmw_decomp PRIVATE
    src/game/init/settings/applyoption.cpp
)

# startup
target_sources(nfsmw_decomp PRIVATE
    src/game/init/startup/init006233d0.cpp
    src/game/init/startup/init0062cb00.cpp
    src/game/init/startup/init006459e0.cpp
    src/game/init/startup/process_instance_limit.cpp
)

list(APPEND nfs_data_sources
    src/game/init/original_data/bss.cpp
    src/game/init/original_data/data.cpp
    src/game/init/original_data/rdata.cpp
)
