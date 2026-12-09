# race game module: explicit translation units.

# events
target_sources(nfsmw_decomp PRIVATE
    src/game/race/events/route_math.cpp
    src/game/race/events/route_navigation_adapter.cpp
    src/game/race/events/route_runtime.cpp
    src/game/race/events/restart_race_event.cpp
    src/game/race/activities/gameplay_task_handler.cpp
    src/game/race/events/checkpoint_path.cpp
    src/game/race/events/event_timer.cpp
    src/game/race/events/event_timer_entries.cpp
    src/game/race/events/hashreplaytriggers.cpp
)

# legacy
target_sources(nfsmw_decomp PRIVATE
    src/game/race/legacy/addunique.cpp
    src/game/race/legacy/agelistentries.cpp
    src/game/race/legacy/alignup.cpp
    src/game/race/legacy/applytime.cpp
    src/game/race/legacy/attribwordordefault.cpp
    src/game/race/legacy/claimwithmask.cpp
    src/game/race/legacy/clear.cpp
    src/game/race/legacy/cleartree.cpp
    src/game/race/legacy/codedside.cpp
    src/game/race/legacy/construct.cpp
    src/game/race/characters/gameplay_character_construction.cpp
    src/game/race/characters/gameplay_character_lifecycle.cpp
    src/game/race/characters/gameplay_character_entries.cpp
    src/game/race/characters/gameplay_character_world.cpp
    src/game/race/characters/gameplay_character_vehicle_release.cpp
    src/game/race/characters/gameplay_character_retirement.cpp
    src/game/race/characters/gameplay_character_spawn.cpp
    src/game/race/placements/gameplay_marker_construction.cpp
    src/game/race/placements/gameplay_marker_lifecycle.cpp
    src/game/race/placements/gameplay_trigger_construction.cpp
    src/game/race/placements/gameplay_trigger_lifecycle.cpp
    src/game/race/placements/gameplay_trigger_activation.cpp
    src/game/race/placements/gameplay_trigger_effects.cpp
    src/game/race/placements/gameplay_trigger_emitter_spawn.cpp
    src/game/race/placements/gameplay_trigger_notifications.cpp
    src/game/race/placements/gameplay_placement_entries.cpp
    src/game/race/legacy/constructtree.cpp
    src/game/race/legacy/copyinto.cpp
    src/game/race/legacy/copytriple.cpp
    src/game/race/legacy/destroy.cpp
    src/game/race/legacy/findplacefloat.cpp
    src/game/race/legacy/findplaceshort.cpp
    src/game/race/activities/gameplay_activity.cpp
    src/game/race/activities/gameplay_activity_registry.cpp
    src/game/race/activities/gameplay_activity_start_filter.cpp
    src/game/race/activities/gameplay_activity_construction.cpp
    src/game/race/activities/gameplay_activity_lifecycle.cpp
    src/game/race/activities/gameplay_activity_activation.cpp
    src/game/race/activities/gameplay_activity_lifecycle_entries.cpp
    src/game/race/activities/gameplay_activity_entries.cpp
    src/game/race/activities/gameplay_activity_internals.cpp
    src/game/race/activities/activity_record_cursor.cpp
    src/game/race/activities/gameplay_activity_internal_entries.cpp
    src/game/race/legacy/gameplayfields.cpp
    src/game/race/legacy/gameplayhelpers.cpp
    src/game/race/legacy/gameplayhelpers2.cpp
    src/game/race/legacy/gameplayhelpers3.cpp
    src/game/race/legacy/gameplayhelpers4.cpp
    src/game/race/legacy/gameplayhelpers5.cpp
    src/game/race/legacy/gameplayhelpers6.cpp
    src/game/race/legacy/gameplayhelpers8.cpp
    src/game/race/legacy/getvector.cpp
    src/game/race/states/gameplay_state.cpp
    src/game/race/states/gameplay_state_entries.cpp
    src/game/race/handlers/gameplay_handler.cpp
    src/game/race/handlers/gameplay_handler_filters.cpp
    src/game/race/handlers/gameplay_handler_entries.cpp
    src/game/race/icons/world_icon.cpp
    src/game/race/icons/world_icon_model.cpp
    src/game/race/icons/world_icon_emitter.cpp
    src/game/race/icons/world_icon_entries.cpp
    src/game/race/infractions/infraction_tracker.cpp
    src/game/race/infractions/infraction_entries.cpp
    src/game/race/legacy/gracebin.cpp
    src/game/race/legacy/hasboth.cpp
    src/game/race/legacy/hashname.cpp
    src/game/race/legacy/hintinsertshort.cpp
    src/game/race/legacy/initarray.cpp
    src/game/race/legacy/isflagged.cpp
    src/game/race/legacy/isstarred.cpp
    src/game/race/legacy/keyoffilename.cpp
    src/game/race/legacy/loadmilestones.cpp
    src/game/race/legacy/loadresident.cpp
    src/game/race/legacy/lookupglobalregistry.cpp
    src/game/race/legacy/namehash.cpp
    src/game/race/legacy/orderbyword4.cpp
    src/game/race/legacy/pickname.cpp
    src/game/race/legacy/pickscalar.cpp
    src/game/race/legacy/release.cpp
    src/game/race/legacy/rowscalar.cpp
    src/game/race/legacy/rowword.cpp
    src/game/race/legacy/selffromfirst.cpp
    src/game/race/legacy/session.cpp
    src/game/race/session/online_session_participants.cpp
    src/game/race/session/online_session_transfer.cpp
    src/game/race/session/online_session_clock.cpp
    src/game/race/session/online_session_entries.cpp
    src/game/race/session/online_racer_state.cpp
    src/game/race/session/online_racer_state_entries.cpp
    src/game/race/session/free_roam_launch.cpp
    src/game/race/session/session_race_settings.cpp
    src/game/race/session/session_race_startup.cpp
    src/game/race/session/session_startup.cpp
    src/game/race/session/session_race_settings_entries.cpp
    src/game/race/legacy/setdifference.cpp
    src/game/race/legacy/setfraction.cpp
    src/game/race/legacy/setifenabled.cpp
    src/game/race/legacy/setscaled.cpp
    src/game/race/legacy/sortitems.cpp
    src/game/race/legacy/stateisexactly.cpp
    src/game/race/legacy/storegridcell.cpp
    src/game/race/legacy/storetwotriples.cpp
    src/game/race/legacy/tableword.cpp
    src/game/race/legacy/taildelegate.cpp
    src/game/race/legacy/unloadvault.cpp
    src/game/race/legacy/viewplacement.cpp
)

# racers
target_sources(nfsmw_decomp PRIVATE
    src/game/race/racers/racer_gameplay.cpp
)

# results
target_sources(nfsmw_decomp PRIVATE
    src/game/race/results/internrecord.cpp
    src/game/race/results/recordat.cpp
    src/game/race/results/recordsearch.cpp
)

# routes
target_sources(nfsmw_decomp PRIVATE
    src/game/race/routes/gmanagertrack.cpp
)

set_source_files_properties(src/game/race/results/internrecord.cpp
    PROPERTIES COMPILE_OPTIONS -fno-builtin)

# Racer record ownership, progress and timing.
target_sources(nfsmw_decomp PRIVATE
    src/game/race/racers/racer_info.cpp
    src/game/race/racers/racer_random_name.cpp
    src/game/race/racers/racer_finish_statistics.cpp
    src/game/race/racers/racer_finish_statistics_publication.cpp
    src/game/race/racers/racer_finish_statistics_entries.cpp
    src/game/race/racers/racer_initialization.cpp
    src/game/race/racers/racer_initialization_entries.cpp
    src/game/race/racers/racer_finish_lifecycle.cpp
    src/game/race/racers/racer_placement_publication.cpp
    src/game/race/racers/racer_timing.cpp
    src/game/race/racers/racer_standings.cpp
    src/game/race/racers/racer_progress.cpp
    src/game/race/racers/racer_progress_stamps.cpp
    src/game/race/racers/racer_entries.cpp
)

target_sources(nfsmw_decomp PRIVATE
    src/game/race/status/catch_up_runtime.cpp
    src/game/race/status/race_gameplay.cpp
    src/game/race/status/checkpoint_rankings.cpp
    src/game/race/status/checkpoint_times.cpp
    src/game/race/status/race_countdown.cpp
    src/game/race/status/race_status.cpp
    src/game/race/status/race_player_records.cpp
    src/game/race/status/race_vehicle_membership.cpp
    src/game/race/status/race_loading.cpp
    src/game/race/status/race_barrier_activation.cpp
    src/game/race/status/race_post_race_rating.cpp
    src/game/race/status/race_post_race_rating_terms.cpp
    src/game/race/status/race_post_race_rating_entries.cpp
    src/game/race/status/race_transitions.cpp
    src/game/race/status/race_status_lifecycle.cpp
    src/game/race/status/race_status_lifecycle_entries.cpp
    src/game/race/status/race_frame_update.cpp
    src/game/race/status/race_frame_notifications.cpp
    src/game/race/status/race_frame_update_entries.cpp
    src/game/race/status/race_preparation.cpp
    src/game/race/status/race_bin_score_reset.cpp
    src/game/race/status/race_preparation_entries.cpp
    src/game/race/status/race_status_entries.cpp
    src/game/race/status/race_timing_start.cpp
    src/game/race/status/standings.cpp
)

target_sources(nfsmw_decomp PRIVATE
    src/game/race/parameters/route_geometry.cpp
    src/game/race/status/catch_up.cpp
    src/game/race/status/catch_up_settings.cpp
    src/game/race/status/catch_up_input.cpp
    src/game/race/status/race_length.cpp
    src/game/race/status/race_progress_entries.cpp
    src/game/race/parameters/race_parameters.cpp
    src/game/race/parameters/race_parameter_counts.cpp
    src/game/race/parameters/custom_race_settings.cpp
    src/game/race/parameters/custom_race_attributes.cpp
    src/game/race/parameters/custom_race_activity.cpp
    src/game/race/parameters/custom_race_route.cpp
    src/game/race/parameters/race_parameters_lifecycle.cpp
    src/game/race/parameters/race_lifetime_entries.cpp
    src/game/race/parameters/race_geometry.cpp
    src/game/race/parameters/collection_geometry.cpp
    src/game/race/parameters/race_geometry_entries.cpp
    src/game/race/parameters/race_parameter_records.cpp
    src/game/race/parameters/race_packing.cpp
    src/game/race/parameters/packed_race_number.cpp
    src/game/race/parameters/packed_race_number_entries.cpp
    src/game/race/parameters/race_packing_entries.cpp
    src/game/race/parameters/race_type.cpp
    src/game/race/parameters/race_parameters_entries.cpp
    src/game/race/racers/racer_average_speed.cpp
)

target_sources(nfsmw_decomp PRIVATE
    src/game/race/status/catch_up_curves.cpp
)

# Race catalog and profile score storage
target_sources(nfsmw_decomp PRIVATE
    src/game/race/database/race_database.cpp
    src/game/race/database/race_vault_bindings.cpp
    src/game/race/database/race_database_teardown.cpp
    src/game/race/database/race_database_teardown_entries.cpp
    src/game/race/database/race_bin.cpp
    src/game/race/database/race_bins.cpp
    src/game/race/database/race_bin_entries.cpp
    src/game/race/database/race_scores.cpp
    src/game/race/database/race_selection.cpp
    src/game/race/database/race_database_entries.cpp
    src/game/race/database/race_activity_suspension.cpp
    src/game/race/database/race_catalog.cpp
    src/game/race/database/race_catalog_entries.cpp
)

# Common gameplay objects and their registry
target_sources(nfsmw_decomp PRIVATE
    src/game/race/objects/gameplay_object.cpp
    src/game/race/objects/gameplay_object_placement.cpp
    src/game/race/objects/gameplay_object_stream_use.cpp
    src/game/race/objects/gameplay_object_registry.cpp
    src/game/race/objects/gameplay_object_cursor.cpp
    src/game/race/objects/gameplay_object_entries.cpp
)

# Online race-session construction.
target_sources(nfsmw_decomp PRIVATE
    src/game/race/session/online_game_lifecycle.cpp
    src/game/race/session/online_game_start.cpp
    src/game/race/session/online_game_entries.cpp
)

# In-game transition from the current activity into a selected race.
target_sources(nfsmw_decomp PRIVATE
    src/game/race/session/in_game_race_start.cpp
)

list(APPEND nfs_data_sources
    src/game/race/original_data/bss.cpp
    src/game/race/original_data/data.cpp
    src/game/race/original_data/rdata.cpp
)
