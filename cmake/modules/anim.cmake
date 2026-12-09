# anim game module: explicit translation units.

target_sources(nfsmw_decomp PRIVATE
    src/game/anim/character_entity/character_entity.cpp
    src/game/anim/character_entity/character_entity_state.cpp
    src/game/anim/character_entity/character_entity_update.cpp
    src/game/anim/character_entity/character_entity_render.cpp
    src/game/anim/character_entity/character_entity_configuration.cpp
    src/game/anim/character_entity/character_entity_pose.cpp
    src/game/anim/character_entity/character_entity_entries.cpp
    src/game/anim/controllers/animation_part.cpp
    src/game/anim/controllers/animation_part_entries.cpp
    src/game/anim/controllers/character_controller_entries.cpp
    src/game/anim/controllers/character_controller_state.cpp
    src/game/anim/controllers/character_controller_state_entries.cpp
    src/game/anim/controllers/character_controller_pose.cpp
    src/game/anim/controllers/character_controller_playback.cpp
    src/game/anim/controllers/world_controller.cpp
    src/game/anim/controllers/world_controller_playback.cpp
    src/game/anim/controllers/world_controller_pose.cpp
    src/game/anim/controllers/world_controller_entries.cpp
    src/game/anim/controllers/world_controller_state.cpp
    src/game/anim/controllers/world_controller_state_entries.cpp
    src/game/anim/controllers/controller_channels.cpp
    src/game/anim/controllers/character_controller.cpp
    src/game/anim/directory/directory_queries.cpp
    src/game/anim/directory/scene_name_directory.cpp
    src/game/anim/directory/directory_lifecycle.cpp
    src/game/anim/directory/directory_instances.cpp
    src/game/anim/directory/directory_values.cpp
    src/game/anim/directory/directory_value_entries.cpp
    src/game/anim/directory/world_animation_chunks.cpp
    src/game/anim/directory/animation_tree_construction.cpp
    src/game/anim/directory/animation_tree_lifecycle.cpp
    src/game/anim/directory/world_animation_tree_chunks.cpp
    src/game/anim/directory/world_animation_chunk_entries.cpp
    src/game/anim/directory/resource_directory.cpp
    src/game/anim/directory/resource_directory_entries.cpp
    src/game/anim/directory/directory_instance_entries.cpp
    src/game/anim/directory/control_scenarios.cpp
    src/game/anim/directory/control_scenario_events.cpp
    src/game/anim/directory/control_scenario_entries.cpp
    src/game/anim/directory/directory_lifecycle_entries.cpp
    src/game/anim/directory/directory_query_entries.cpp
    src/game/anim/banks/bank.cpp
    src/game/anim/banks/bank_lifecycle_entries.cpp
    src/game/anim/banks/bank_registry.cpp
    src/game/anim/banks/bank_lifecycle.cpp
    src/game/anim/banks/bank_entries.cpp
    src/game/anim/banks/bank_queries.cpp
    src/game/anim/banks/bank_query_entries.cpp
    src/game/anim/world_scene/world_scene.cpp
    src/game/anim/world_scene/animated_prop_reset.cpp
    src/game/anim/world_scene/world_animation_event.cpp
    src/game/anim/world_scene/animation_space.cpp
    src/game/anim/world_scene/animation_origin.cpp
    src/game/anim/world_scene/animation_initial_matrices.cpp
    src/game/anim/world_scene/animation_origin_entries.cpp
    src/game/anim/world_scene/animation_space_entries.cpp
    src/game/anim/world_scene/entity_factory.cpp
    src/game/anim/world_scene/entity_factory_entries.cpp
    src/game/anim/world_scene/basic_world_entity.cpp
    src/game/anim/world_scene/basic_world_entity_state.cpp
    src/game/anim/world_scene/basic_world_entity_entries.cpp
    src/game/anim/world_scene/world_scene_instances.cpp
    src/game/anim/world_scene/world_scene_entries.cpp
    src/game/anim/initialization.cpp
    src/game/anim/player/player_retirement.cpp
    src/game/anim/player/player.cpp
    src/game/anim/player/player_loading.cpp
    src/game/anim/player/player_world.cpp
    src/game/anim/player/world_animation_startup.cpp
    src/game/anim/player/player_entries.cpp
    src/game/anim/scenes/scene_playback.cpp
    src/game/anim/scenes/scene_playback_entries.cpp
    src/game/anim/scenes/scene_lifecycle.cpp
    src/game/anim/scenes/scene_setup.cpp
    src/game/anim/scenes/scene_setup_entries.cpp
    src/game/anim/scenes/scene_cars.cpp
    src/game/anim/scenes/scene_cars_entries.cpp
    src/game/anim/scenes/scene_state.cpp
    src/game/anim/scenes/scene_state_entries.cpp
    src/game/anim/scenes/scene_queries.cpp
    src/game/anim/scenes/scene_query_entries.cpp
    src/game/anim/scenes/scene_lifecycle_entries.cpp
)

# blending
target_sources(nfsmw_decomp PRIVATE
    src/game/anim/blending/blendedpair.cpp
    src/game/anim/blending/blendedspans.cpp
    src/game/anim/blending/blendtracks.cpp
    src/game/anim/blending/filteredkeyblend.cpp
    src/game/anim/blending/filteredtripleblend.cpp
    src/game/anim/blending/keyblend4a3190.cpp
    src/game/anim/blending/scalar_delta_track_tables.cpp
    src/game/anim/blending/readandblend.cpp
    src/game/anim/blending/tripleblend.cpp
    src/game/anim/blending/turnbetweenrows.cpp
    src/game/anim/blending/wrapbetween.cpp
)

# channels
target_sources(nfsmw_decomp PRIVATE
    src/game/anim/channels/eagl4animcsiseventchannel.cpp
    src/game/anim/channels/door_fade_channels.cpp
    src/game/anim/channels/quantised_track_initialization.cpp
    src/game/anim/channels/track_blend_call.cpp
    src/game/anim/channels/quantised_track_sampling.cpp
    src/game/anim/channels/quantised_four_word_sampling.cpp
    src/game/anim/channels/quantised_track_evaluation.cpp
    src/game/anim/channels/quantised_channel_accumulator.cpp
    src/game/anim/channels/quantised_channel_accumulator_entries.cpp
)

# legacy
target_sources(nfsmw_decomp PRIVATE
    src/game/anim/legacy/acquirebyname.cpp
    src/game/anim/legacy/anim004914c0.cpp
    src/game/anim/activities/class_008933cc_construction.cpp
    src/game/anim/activities/class_008933cc_destruction.cpp
    src/game/anim/activities/nis_listener_busted.cpp
    src/game/anim/resources/resource_arena.cpp
    src/game/anim/resources/scene_loader.cpp
    src/game/anim/legacy/animloaders.cpp
    src/game/anim/legacy/animmatrix.cpp
    src/game/anim/legacy/animmatrix2.cpp
    src/game/anim/legacy/animmatrix3.cpp
    src/game/anim/legacy/animqueries.cpp
    src/game/anim/legacy/animtrigger.cpp
    src/game/anim/legacy/animvtables.cpp
    src/game/anim/legacy/announcetwice.cpp
    src/game/anim/legacy/announcetwicesetvtable.cpp
    src/game/anim/legacy/askifkindone.cpp
    src/game/anim/legacy/clearring.cpp
    src/game/anim/legacy/construct.cpp
    src/game/anim/legacy/constructkindwide.cpp
    src/game/anim/legacy/constructregistered.cpp
    src/game/anim/legacy/controller.cpp
    src/game/anim/legacy/controllers.cpp
    src/game/anim/legacy/copyarrestline.cpp
    src/game/anim/legacy/countandcall.cpp
    src/game/anim/legacy/createonce.cpp
    src/game/anim/world_scene/entity_tree.cpp
    src/game/anim/world_scene/entity_tree_entries.cpp
    src/game/anim/world_scene/entity_collection.cpp
    src/game/anim/world_scene/entity_collection_entries.cpp
    src/game/anim/sequences/cyclic_pose_pair.cpp
    src/game/anim/sequences/cyclic_pose_facing.cpp
    src/game/anim/sequences/cyclic_pose_pair_entry.cpp
    src/game/anim/legacy/cyclicsamples.cpp
    src/game/anim/channels/quantised_four_word_evaluation.cpp
    src/game/anim/channels/quantised_track_selection.cpp
    src/game/anim/legacy/deltaquatsample.cpp
    src/game/anim/legacy/deltaquatsample2.cpp
    src/game/anim/legacy/deltarotations.cpp
    src/game/anim/legacy/deltarotations2.cpp
    src/game/anim/legacy/eagl4alloc.cpp
    src/game/anim/channels/channel_interfaces.cpp
    src/game/anim/channels/channel_interface_entries.cpp
    src/game/anim/channels/channel_lifetime_entries.cpp
    src/game/anim/legacy/entities.cpp
    src/game/anim/legacy/fetchkey.cpp
    src/game/anim/legacy/fillstrided.cpp
    src/game/anim/legacy/findnode.cpp
    src/game/anim/legacy/findscene.cpp
    src/game/anim/legacy/foreachchildtwo.cpp
    src/game/anim/legacy/getworldheight.cpp
    src/game/anim/legacy/init.cpp
    src/game/anim/legacy/initeight.cpp
    src/game/anim/world_scene/world_entity.cpp
    src/game/anim/world_scene/world_entity_state.cpp
    src/game/anim/world_scene/world_entity_state_entries.cpp
    src/game/anim/world_scene/world_entity_configuration.cpp
    src/game/anim/world_scene/world_entity_update.cpp
    src/game/anim/world_scene/world_entity_entries.cpp
    src/game/anim/legacy/initwithsize.cpp
    src/game/anim/legacy/keysample.cpp
    src/game/anim/legacy/leaves.cpp
    src/game/anim/legacy/lookupthenvirtual.cpp
    src/game/anim/legacy/nametables.cpp
    src/game/anim/legacy/poolfreefrom.cpp
    src/game/anim/legacy/readfourwords.cpp
    src/game/anim/legacy/readwordoffield.cpp
    src/game/anim/legacy/recordat.cpp
    src/game/anim/legacy/registry.cpp
    src/game/anim/legacy/releaseglobalpair.cpp
    src/game/anim/legacy/runtableentrybyhash.cpp
    src/game/anim/legacy/scenelists.cpp
    src/game/anim/legacy/setglobalbyte.cpp
    src/game/anim/legacy/signaturedecode.cpp
    src/game/anim/legacy/splitandforward.cpp
    src/game/anim/legacy/turnplanarpointinplace.cpp
    src/game/anim/channels/described_field_decoder.cpp
    src/game/anim/legacy/typedfetch.cpp
    src/game/anim/legacy/typedfetch2.cpp
    src/game/anim/legacy/typedfetch3.cpp
    src/game/anim/legacy/uncountandfree.cpp
    src/game/anim/resources/scene_sources.cpp
    src/game/anim/resources/scene_source_entries.cpp
    src/game/anim/resources/scene_source_state.cpp
    src/game/anim/resources/scene_source_state_entries.cpp
    src/game/anim/legacy/unpackframe.cpp
    src/game/anim/legacy/unpackframe49b740.cpp
    src/game/anim/legacy/virtualforwardthree.cpp
    src/game/anim/legacy/worldanimevent.cpp
    src/game/anim/legacy/worldscene.cpp
)

# sequences
target_sources(nfsmw_decomp PRIVATE
    src/game/anim/sequences/packedclip.cpp
    src/game/anim/sequences/keyed_pose_clip_sampler.cpp
    src/game/anim/sequences/keyed_pose_clip_sampler_entries.cpp
)

# skeleton
target_sources(nfsmw_decomp PRIVATE
    src/game/anim/resources/dynamic_loader.cpp
    src/game/anim/resources/dynamic_loader_image.cpp
    src/game/anim/resources/loaded_image.cpp
    src/game/anim/resources/loaded_image_entries.cpp
    src/game/anim/resources/dynamic_loader_image_entries.cpp
    src/game/anim/resources/dynamic_loader_symbols.cpp
    src/game/anim/resources/dynamic_loader_imports.cpp
    src/game/anim/resources/dynamic_loader_import_entries.cpp
    src/game/anim/resources/symbol_table.cpp
    src/game/anim/resources/symbol_registries.cpp
    src/game/anim/resources/fixed_animation_kinds.cpp
    src/game/anim/resources/animation_runtime.cpp
    src/game/anim/resources/animation_runtime_entries.cpp
    src/game/anim/resources/animation_memory.cpp
    src/game/anim/resources/animation_memory_entries.cpp
    src/game/anim/resources/symbol_registry_lifecycle.cpp
    src/game/anim/resources/symbol_registry_lifecycle_entries.cpp
    src/game/anim/resources/symbol_registry_entries.cpp
    src/game/anim/resources/symbol_table_insertion.cpp
    src/game/anim/resources/symbol_table_insertion_entries.cpp
    src/game/anim/resources/symbol_table_entries.cpp
    src/game/anim/resources/symbol_table_resolvers.cpp
    src/game/anim/resources/symbol_table_resolver_entries.cpp
    src/game/anim/resources/dynamic_loader_symbol_entries.cpp
    src/game/anim/resources/dynamic_loader_cleanup.cpp
    src/game/anim/resources/dynamic_loader_construction.cpp
    src/game/anim/resources/dynamic_loader_entries.cpp
    src/game/anim/skeleton/skeleton.cpp
    src/game/anim/skeleton/skeleton_registry.cpp
    src/game/anim/skeleton/skeleton_entries.cpp
    src/game/anim/skeleton/rotation_composition.cpp
    src/game/anim/skeleton/skeleton_pose.cpp
    src/game/anim/skeleton/still_pose.cpp
    src/game/anim/skeleton/keyed_bone_pose.cpp
    src/game/anim/skeleton/posecrossfade.cpp
    src/game/anim/skeleton/posecrossfade2.cpp
    src/game/anim/skeleton/posehelpers.cpp
    src/game/anim/skeleton/posetransposed.cpp
    src/game/anim/skeleton/updatepose.cpp
)

# Weighted morph accumulation owner and native entry boundary.
target_sources(nfsmw_decomp PRIVATE
    src/game/anim/channels/weighted_morph_accumulator.cpp
    src/game/anim/channels/weighted_morph_accumulator_entries.cpp
)

# Whole quantised-range and morph-target accumulation owners and ABI entries.
target_sources(nfsmw_decomp PRIVATE
    src/game/anim/channels/quantised_range_accumulator.cpp
    src/game/anim/channels/morph_target_accumulator.cpp
    src/game/anim/channels/delta_accumulator_entries.cpp
)

# Packed quaternion channel sampling owner and actual-frame entry.
target_sources(nfsmw_decomp PRIVATE
    src/game/anim/channels/packed_rotation_track.cpp
    src/game/anim/channels/packed_rotation_track_entries.cpp
    src/game/anim/channels/rotation_clip_sampler.cpp
    src/game/anim/channels/rotation_clip_sampler_entries.cpp
    src/game/anim/channels/keyframe_cursor.cpp
    src/game/anim/channels/keyframe_cursor_entries.cpp
    src/game/anim/channels/child_channel_group.cpp
    src/game/anim/channels/child_channel_group_entries.cpp
    src/game/anim/channels/child_channel_lifetime.cpp
    src/game/anim/channels/child_channel_lifetime_entries.cpp
)

# Whole scalar and four-word track sampling owners and physical entries.
target_sources(nfsmw_decomp PRIVATE
    src/game/anim/channels/track_samplers.cpp
    src/game/anim/channels/channel_numeric.cpp
    src/game/anim/channels/track_sampler_entries.cpp
    src/game/anim/channels/pinned_track_samplers.cpp
    src/game/anim/channels/pinned_track_entries.cpp
)

list(APPEND nfs_data_sources
    src/game/anim/original_data/bss.cpp
    src/game/anim/original_data/data.cpp
    src/game/anim/original_data/rdata.cpp
)
