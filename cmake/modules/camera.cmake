# camera game module: explicit translation units.

# actions
target_sources(nfsmw_decomp PRIVATE
    src/game/camera/controllers/camera_overlay.cpp
    src/game/camera/controllers/ice_manager.cpp
    src/game/camera/controllers/ice_record_queries.cpp
    src/game/camera/controllers/ice_playback.cpp
    src/game/camera/controllers/ice_playback_names.cpp
    src/game/camera/controllers/ice_group_nodes.cpp
    src/game/camera/controllers/ice_record_storage.cpp
    src/game/camera/controllers/ice_record_deletion.cpp
    src/game/camera/controllers/camera_word_buffer.cpp
    src/game/camera/controllers/camera_track_selection.cpp
    src/game/camera/actions/cd_action_debug.cpp
    src/game/camera/actions/cd_action_debug_watch_car.cpp
    src/game/camera/actions/cd_action_drive.cpp
    src/game/camera/actions/cd_action_ice.cpp
    src/game/camera/actions/cd_action_showcase.cpp
    src/game/camera/actions/camera_action_deletion.cpp
    src/game/camera/actions/camera_action_motion.cpp
    src/game/camera/actions/roadside_camera_action.cpp
    src/game/camera/actions/roadside_camera_action_entries.cpp
    src/game/camera/actions/track_camera_action.cpp
    src/game/camera/actions/track_camera_action_entries.cpp
)

# controllers
target_sources(nfsmw_decomp PRIVATE
    src/game/camera/controllers/actionmovers.cpp
    src/game/camera/controllers/cameraaidirector.cpp
    src/game/camera/controllers/camera_director_lifecycle.cpp
    src/game/camera/controllers/camera_registry.cpp
    src/game/camera/controllers/camera_frame_update.cpp
    src/game/camera/controllers/camera_frame_bindings.cpp
    src/game/camera/controllers/camera_word_vector.cpp
    src/game/camera/controllers/camera_word_vector_construction.cpp
    src/game/camera/controllers/camera_registry_selection.cpp
    src/game/camera/controllers/camera_target_registry.cpp
    src/game/camera/controllers/camera_cut_track.cpp
    src/game/camera/controllers/camera_cut_events.cpp
    src/game/camera/controllers/camera_director_commands.cpp
    src/game/camera/controllers/camera_director_moments.cpp
    src/game/camera/controllers/cameraaidirectorselect.cpp
    src/game/camera/controllers/cameraaidirectorupdate.cpp
    src/game/camera/controllers/camera_mover_cubic.cpp
    src/game/camera/controllers/camera_parameter_curve.cpp
    src/game/camera/controllers/camera_motion_curves.cpp
    src/game/camera/controllers/camera_motion_publication.cpp
    src/game/camera/controllers/camera_motion_projection.cpp
    src/game/camera/controllers/camera_clearance_scene.cpp
    src/game/camera/controllers/camera_spring_bank.cpp
    src/game/camera/controllers/camera_sample_track.cpp
    src/game/camera/controllers/camera_pose_block.cpp
    src/game/camera/controllers/camera_transition_state.cpp
    src/game/camera/controllers/camera_aim_frame.cpp
    src/game/camera/controllers/camera_aim_turn.cpp
    src/game/camera/controllers/camera_ground_settler.cpp
    src/game/camera/controllers/camera_ground_reference.cpp
    src/game/camera/controllers/camera_binding_access.cpp
    src/game/camera/controllers/camera_track_car_moment.cpp
    src/game/camera/controllers/player_camera_frame.cpp
    src/game/camera/controllers/camera_track_node.cpp
    src/game/camera/controllers/camera_track_runtime.cpp
    src/game/camera/controllers/camera_track_rows.cpp
    src/game/camera/controllers/camera_track_connectivity.cpp
    src/game/camera/controllers/cubiccameramover.cpp
    src/game/camera/controllers/cubiccameramover2.cpp
    src/game/camera/controllers/cubic_camera_receivers.cpp
    src/game/camera/controllers/cubic_camera_curve_scale.cpp
    src/game/camera/controllers/cubic_camera_pov.cpp
    src/game/camera/controllers/cubic_camera_numeric_services.cpp
    src/game/camera/controllers/camera_influence.cpp
    src/game/camera/controllers/camera_influence_legacy.cpp
    src/game/camera/controllers/cubic_camera_lifecycle.cpp
    src/game/camera/controllers/cubiccameramovercameraaccelcurve.cpp
    src/game/camera/controllers/camera_state_record.cpp
    src/game/camera/controllers/camera_curve_transform.cpp
    src/game/camera/controllers/camera_vehicle_watch.cpp
    src/game/camera/controllers/camera_scene_directory.cpp
    src/game/camera/controllers/movers.cpp
    src/game/camera/controllers/camera_mover_lifecycle.cpp
)

# legacy
target_sources(nfsmw_decomp PRIVATE
    src/game/camera/legacy/actionnames.cpp
    src/game/camera/legacy/angledelta.cpp
    src/game/camera/legacy/anglestransform.cpp
    src/game/camera/legacy/aquirecar.cpp
    src/game/camera/legacy/aquirecarcamera.cpp
    src/game/camera/controllers/camera_arc_clearance.cpp
    src/game/camera/legacy/callhook.cpp
    src/game/camera/anchors/camera_anchor_lifecycle.cpp
    src/game/camera/legacy/camerahelpers.cpp
    src/game/camera/legacy/camerahelpers2.cpp
    src/game/camera/legacy/camerahelpers3.cpp
    src/game/camera/legacy/camerahelpers4.cpp
    src/game/camera/legacy/cameraleaves2.cpp
    src/game/camera/legacy/canproceed.cpp
    src/game/camera/legacy/cdactiondrive.cpp
    src/game/camera/legacy/cdactionice.cpp
    src/game/camera/legacy/destroy.cpp
    src/game/camera/legacy/destroycamera.cpp
    src/game/camera/legacy/dropbindings.cpp
    src/game/camera/legacy/flagorglobal.cpp
    src/game/camera/legacy/floatfields.cpp
    src/game/camera/legacy/gameplay.cpp
    src/game/camera/legacy/getdefaultorfield.cpp
    src/game/camera/legacy/greaterthanconstant.cpp
    src/game/camera/controllers/ice_node_operations.cpp
    src/game/camera/controllers/nis_camera_cut.cpp
    src/game/camera/legacy/initcubics.cpp
    src/game/camera/legacy/inversetensor.cpp
    src/game/camera/legacy/invertrigidtransform.cpp
    src/game/camera/legacy/loaddefaultblock.cpp
    src/game/camera/legacy/lookuppairvalue.cpp
    src/game/camera/controllers/camera_action_source_registry.cpp
    src/game/camera/legacy/nameofcode.cpp
    src/game/camera/legacy/notifyfirst.cpp
    src/game/camera/legacy/pickbykind.cpp
    src/game/camera/controllers/camera_eye_placement.cpp
    src/game/camera/legacy/pushzero.cpp
    src/game/camera/legacy/raisesettledflags.cpp
    src/game/camera/legacy/receiverstatics.cpp
    src/game/camera/legacy/recordofcode.cpp
    src/game/camera/legacy/resetbelow.cpp
    src/game/camera/legacy/rowoftable.cpp
    src/game/camera/legacy/setfloat.cpp
    src/game/camera/legacy/storethenflagifchanged.cpp
    src/game/camera/legacy/twoout.cpp
)

# motion
target_sources(nfsmw_decomp PRIVATE
    src/game/camera/motion/applyradialshake.cpp
    src/game/camera/motion/camera_impact_shake.cpp
    src/game/camera/motion/camera_shake_rig.cpp
    src/game/camera/motion/camera_shake_request.cpp
    src/game/camera/motion/camera_radial_shake.cpp
    src/game/camera/motion/camera_shake_noise.cpp
    src/game/camera/motion/camera_shaker_playback.cpp
)

# views
target_sources(nfsmw_decomp PRIVATE
    src/game/camera/views/copviewframe.cpp
    src/game/camera/movers/cop_view_camera_lifecycle.cpp
    src/game/camera/movers/cop_view_camera_update.cpp
    src/game/camera/views/rearview_mirror_camera.cpp
    src/game/camera/views/prepareview.cpp
    src/game/camera/views/camera_frame.cpp
    src/game/camera/views/camera_static_frames.cpp
    src/game/camera/views/viewframe.cpp
    src/game/camera/views/viewtest.cpp
)

# NIS camera mover
target_sources(nfsmw_decomp PRIVATE
    src/game/camera/movers/nis_camera_mover.cpp
    src/game/camera/movers/nis_camera_frame.cpp
    src/game/camera/movers/nis_camera_integer_curve.cpp
    src/game/camera/movers/look_at_camera_mover.cpp
    src/game/camera/movers/damped_pose_camera_mover.cpp
    src/game/camera/movers/orbit_camera_mover.cpp
    src/game/camera/movers/roadside_camera_lifecycle.cpp
    src/game/camera/movers/roadside_camera_placement.cpp
    src/game/camera/movers/roadside_camera_update.cpp
    src/game/camera/movers/track_camera_lifecycle.cpp
    src/game/camera/movers/track_camera_track.cpp
    src/game/camera/movers/track_camera_start_services.cpp
    src/game/camera/movers/track_camera_update.cpp
)

# Recorded-input camera mover
target_sources(nfsmw_decomp PRIVATE
    src/game/camera/movers/input_driven_camera_lifecycle.cpp
    src/game/camera/movers/input_driven_camera_inputs.cpp
    src/game/camera/movers/input_driven_camera_update.cpp
)

list(APPEND nfs_data_sources
    src/game/camera/original_data/bss.cpp
    src/game/camera/original_data/data.cpp
    src/game/camera/original_data/rdata.cpp
)
