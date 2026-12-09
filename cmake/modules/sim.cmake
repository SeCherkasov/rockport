# sim game module: explicit translation units.

# legacy
target_sources(nfsmw_decomp PRIVATE
    src/game/sim/model_gameplay.cpp
    src/game/sim/rigid_body_budget_policy.cpp
    src/game/sim/creation_registry.cpp
    src/game/sim/cinematic_interfaces.cpp
    src/game/sim/cinematic_interface_entries.cpp
    src/game/sim/clock.cpp
    src/game/sim/world.cpp
    src/game/sim/world_streaming.cpp
    src/game/sim/world_entries.cpp
    src/game/sim/model_attachment_binding.cpp
    src/game/sim/model_object.cpp
    src/game/sim/model_object_connections.cpp
    src/game/sim/model_resource_notification.cpp
    src/game/sim/model_object_entries.cpp
    src/game/sim/model_attachment_entry.cpp
    src/game/sim/attachments.cpp
    src/game/sim/attachment_entries.cpp
    src/game/sim/connection.cpp
    src/game/sim/connection_entries.cpp
    src/game/sim/dispatcher.cpp
    src/game/sim/listener_storage.cpp
    src/game/sim/listener_record_entries.cpp
    src/game/sim/listener_storage_allocation.cpp
    src/game/sim/listener_storage_insert.cpp
    src/game/sim/listener_storage_entries.cpp
    src/game/sim/dispatcher_entries.cpp
    src/game/sim/random.cpp
    src/game/sim/random_disc_point.cpp
    src/game/sim/random_entries.cpp
    src/game/sim/clock_entries.cpp
    src/game/sim/tasks/task_construction.cpp
    src/game/sim/object_lists.cpp
    src/game/sim/object_list_lifecycle.cpp
    src/game/sim/object_entry_erase.cpp
    src/game/sim/interface_index.cpp
    src/game/sim/interface_index_visit.cpp
    src/game/sim/interface_index_providers.cpp
    src/game/sim/interface_index_lifetime.cpp
    src/game/sim/paired_container_storage.cpp
    src/game/sim/race_activity_shutdown.cpp
    src/game/sim/object_index_lifetime.cpp
    src/game/sim/object_index_operations.cpp
    src/game/sim/object_retirement.cpp
    src/game/sim/system.cpp
    src/game/sim/system_input_pause.cpp
    src/game/sim/system_frame.cpp
    src/game/sim/system_frame_entries.cpp
    src/game/sim/system_cameras.cpp
    src/game/sim/system_tasks.cpp
    src/game/sim/system_task_entries.cpp
    src/game/sim/system_execution.cpp
    src/game/sim/system_task_registration.cpp
    src/game/sim/system_task_registration_entries.cpp
    src/game/sim/system_lifecycle.cpp
    src/game/sim/system_subsystems.cpp
    src/game/sim/schedule.cpp
    src/game/sim/scheduler.cpp
    src/game/sim/schedule_construction.cpp
    src/game/sim/schedule_list.cpp
    src/game/sim/scheduler_worker_list.cpp
    src/game/sim/schedule_list_growth.cpp
    src/game/sim/legacy/askfieldorfalse.cpp
    src/game/sim/model_service_binding.cpp
    src/game/sim/player/scheduled_local_player.cpp
    src/game/sim/player/scheduled_local_player_entries.cpp
    src/game/sim/player/scheduled_local_player_lifecycle.cpp
    src/game/sim/player/scheduled_local_player_lifecycle_entries.cpp
    src/game/sim/player/scheduled_player_attachment.cpp
    src/game/sim/player/scheduled_player_attachment_entries.cpp
    src/game/sim/player/extrapolated_player.cpp
    src/game/sim/player/extrapolated_player_entries.cpp
    src/game/sim/legacy/constructpooled3.cpp
    src/game/sim/entity.cpp
    src/game/sim/entity_entries.cpp
    src/game/sim/entity_binding.cpp
    src/game/sim/entity_binding_entries.cpp
    src/game/sim/legacy/dropkeybothways.cpp
    src/game/sim/legacy/factorylist.cpp
    src/game/sim/legacy/fieldat2acgreaterthan2.cpp
    src/game/sim/legacy/fieldiszero.cpp
    src/game/sim/legacy/fieldplus.cpp
    src/game/sim/effect_collection.cpp
    src/game/sim/effect_collection_entries.cpp
    src/game/sim/class_008b08ac_record.cpp
    src/game/sim/legacy/findvalueornull.cpp
    src/game/sim/legacy/forwardtotarget.cpp
    src/game/sim/legacy/freefivescaled.cpp
    src/game/sim/legacy/incrementglobalreturnself.cpp
    src/game/sim/legacy/isblocked.cpp
    src/game/sim/legacy/localplayergetsettings.cpp
    src/game/sim/legacy/minusone.cpp
    src/game/sim/legacy/nearerdistance.cpp
    src/game/sim/legacy/nothingpending.cpp
    src/game/sim/legacy/onlinegameonworldloaded.cpp
    src/game/sim/legacy/pass.cpp
    src/game/sim/legacy/position.cpp
    src/game/sim/legacy/positionof.cpp
    src/game/sim/legacy/raiselevel.cpp
    src/game/sim/legacy/readglobalfloat.cpp
    src/game/sim/legacy/releaseifsame.cpp
    src/game/sim/legacy/removecarof.cpp
    src/game/sim/legacy/removekeyed.cpp
    src/game/sim/legacy/repeatindexed.cpp
    src/game/sim/service_attachment.cpp
    src/game/sim/service_answer.cpp
    src/game/sim/service_factory_registry.cpp
    src/game/sim/rigid_body_budget.cpp
    src/game/sim/effect.cpp
    src/game/sim/effect_entries.cpp
    src/game/sim/legacy/simhelpers4.cpp
    src/game/sim/legacy/soughtispresent.cpp
    src/game/sim/tasks/task_lookup.cpp
    src/game/sim/legacy/vectorordefault.cpp
    src/game/sim/legacy/visitentries.cpp
)

# objects
target_sources(nfsmw_decomp PRIVATE
    src/game/sim/objects/simablerelay.cpp
    src/game/sim/activity.cpp
    src/game/sim/online_game_activity.cpp
    src/game/sim/online_world_loading.cpp
    src/game/sim/model_removal_policy.cpp
    src/game/sim/activity_interface.cpp
    src/game/sim/activity_interface_entries.cpp
    src/game/sim/activity_entries.cpp
    src/game/sim/registered_interface.cpp
    src/game/sim/registered_member_entries.cpp
    src/game/sim/interface_registry.cpp
    src/game/sim/interface_registry_records.cpp
    src/game/sim/interface_registry_release.cpp
    src/game/sim/interface_registry_entries.cpp
    src/game/sim/registered_interface_entries.cpp
    src/game/sim/manager_interfaces.cpp
    src/game/sim/manager_interface_entries.cpp
    src/game/sim/vehicle_cache_interface.cpp
    src/game/sim/vehicle_cache_interface_entries.cpp
    src/game/sim/object.cpp
    src/game/sim/object_entries.cpp
    src/game/sim/object_service.cpp
    src/game/sim/object_service_entries.cpp
)

# physics
target_sources(nfsmw_decomp PRIVATE
    src/game/sim/physics/collision_events.cpp
    src/game/sim/physics/collision_map.cpp
)

# state
target_sources(nfsmw_decomp PRIVATE
)

# tasks
target_sources(nfsmw_decomp PRIVATE
    src/game/sim/tasks/simtask.cpp
    src/game/sim/tasks/task_queue.cpp
    src/game/sim/tasks/task_queue_entries.cpp
    src/game/sim/tasks/simtasklink.cpp
    src/game/sim/tasks/taskcallbacks.cpp
)

# Local player controls and QuickGame owners.
target_sources(nfsmw_decomp PRIVATE
    src/game/sim/player/local_player_controls.cpp
    src/game/sim/player/player_controls.cpp
    src/game/sim/player/local_player_bindings.cpp
    src/game/sim/player/local_player_hud.cpp
    src/game/sim/player/local_player_entries.cpp
    src/game/sim/player/local_player_hud_update.cpp
    src/game/sim/player/local_player_feedback.cpp
    src/game/sim/player/local_player_notifications.cpp
    src/game/sim/player/local_player_properties.cpp
    src/game/sim/player/local_player_property_entries.cpp
    src/game/sim/player/local_player_lifecycle.cpp
    src/game/sim/player/local_player_lifecycle_entries.cpp
    src/game/sim/quick_game.cpp
    src/game/sim/quick_game_time.cpp
    src/game/sim/quick_game_time_interpolation.cpp
    src/game/sim/quick_game_entries.cpp
    src/game/sim/quick_game_vehicles.cpp
    src/game/sim/quick_game_lifecycle.cpp
    src/game/sim/quick_game_lifecycle_entries.cpp
)

list(APPEND nfs_data_sources
    src/game/sim/original_data/bss.cpp
    src/game/sim/original_data/data.cpp
    src/game/sim/original_data/rdata.cpp
)
