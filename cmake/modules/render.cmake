# render game module: explicit translation units.
target_sources(nfsmw_decomp PRIVATE src/game/render/geometry/upload_budget.cpp)
target_sources(nfsmw_decomp PRIVATE src/game/render/passes/xbox360_treatment.cpp)
target_sources(nfsmw_decomp PRIVATE src/game/render/postprocess/xbox360_renderer.cpp)
target_sources(nfsmw_decomp PRIVATE src/game/render/shaders/xbox360_exclusive.cpp)
target_sources(nfsmw_decomp PRIVATE src/game/render/shaders/xbox360_grass_parameters.cpp)
target_sources(nfsmw_decomp PRIVATE src/game/render/shaders/xbox360_grass_textures.cpp)
target_sources(nfsmw_decomp PRIVATE src/game/render/shaders/xbox360_water_parameters.cpp)
target_sources(nfsmw_decomp PRIVATE src/game/render/textures/xbox360_texture_metadata.cpp)
target_sources(nfsmw_decomp PRIVATE src/game/render/textures/profile_texture_catalog.cpp)
target_sources(nfsmw_decomp PRIVATE src/game/render/profiles/graphics_profile_runtime.cpp)
target_sources(nfsmw_decomp PRIVATE src/game/render/shaders/xbox360_weather_parameters.cpp)

# device
target_sources(nfsmw_decomp PRIVATE
    src/game/render/lifecycle.cpp
    src/game/render/resources/retirement.cpp
    src/game/render/resources/render_resource_lists.cpp
    src/game/render/resources/keyed_render_records.cpp
    src/game/render/resources/legacy_entries.cpp
    src/game/render/device/adapterlookup.cpp
    src/game/render/device/applywindowmode.cpp
    src/game/render/device/initialization.cpp
    src/game/render/device/graphicsbridge.cpp
    src/game/render/device/matrix_bridge.cpp
    src/game/render/device/projectionbridge.cpp
    src/game/render/device/initdevicerecord.cpp
    src/game/render/device/display_mode.cpp
    src/game/render/device/isknowndevice.cpp
    src/game/render/device/isvendordeviceexcluded.cpp
    src/game/render/device/overwritefirstadapter.cpp
    src/game/render/device/adapter_limit_policy.cpp
    src/game/render/device/platformglobals.cpp
    src/game/render/device/platformhelpers.cpp
    src/game/render/device/platformhelpers2.cpp
    src/game/render/device/resources.cpp
    src/game/render/device/acquisition.cpp
    src/game/render/device/render_state.cpp
    src/game/render/device/reset_transaction.cpp
    src/game/render/device/render_settings_policy.cpp
    src/game/render/device/adapter_quality_policy.cpp
    src/game/render/device/startplatform.cpp
    src/game/render/device/vertex_declarations.cpp
    src/game/render/device/occlusion_queries.cpp
)

# geometry
target_sources(nfsmw_decomp PRIVATE
    src/game/render/geometry/immediate_strip.cpp
    src/game/render/geometry/mesh_buffers.cpp
    src/game/render/geometry/epoly_reset.cpp
    src/game/render/geometry/quad_buffers.cpp
    src/game/render/geometry/mesh_buffer_list_lifetime.cpp
    src/game/render/geometry/mesh_buffer_writer.cpp
    src/game/render/geometry/screen_grid_buffers.cpp
)

# legacy
target_sources(nfsmw_decomp PRIVATE
    src/game/render/legacy/addorextendspan.cpp
    src/game/render/scene/scene_view.cpp
    src/game/render/scene/scene_view_entries.cpp
    src/game/render/scene/world_scene_renderer.cpp
    src/game/render/scene/xbox360_geometry_shader.cpp
    src/game/render/scene/xbox360_geometry_overlay.cpp
    src/game/render/scene/model_renderer.cpp
    src/game/render/scene/shared_volume_sweep.cpp
    src/game/render/scene/model_renderer_entries.cpp
    src/game/render/scene/view_lighting.cpp
    src/game/render/legacy/apply.cpp
    src/game/render/legacy/averagekeyeddirections.cpp
    src/game/render/lighting/light_material.cpp
    src/game/render/lighting/xbox360_environment.cpp
    src/game/render/lighting/xbox360_light_materials.cpp
    src/game/render/legacy/banktables.cpp
    src/game/render/scene/scene_view_culling.cpp
    src/game/render/legacy/callbacksloadtask.cpp
    src/game/render/legacy/callonfixedobject.cpp
    src/game/render/passes/effect_draw_admission.cpp
    src/game/render/passes/effect_draw_depth.cpp
    src/game/render/passes/effect_draw_numeric.cpp
    src/game/render/legacy/checkmagicclear.cpp
    src/game/render/scene/frustum_classification.cpp
    src/game/render/legacy/clearbytethenbind.cpp
    src/game/render/passes/frame_compositor.cpp
    src/game/render/legacy/compositewheel.cpp
    src/game/render/legacy/createcubetargets.cpp
    src/game/render/textures/cube_map_targets.cpp
    src/game/render/textures/frontend_textures.cpp
    src/game/render/legacy/createglobal.cpp
    src/game/render/legacy/createglobalrender.cpp
    src/game/render/legacy/createglobalthenclearbit.cpp
    src/game/render/textures/road_reflection_targets.cpp
    src/game/render/textures/scene_targets.cpp
    src/game/render/legacy/drainarray.cpp
    src/game/render/legacy/ecstasyentries.cpp
    src/game/render/legacy/ecstasyhelpers.cpp
    src/game/render/legacy/eitherheld.cpp
    src/game/render/legacy/emitquad.cpp
    src/game/render/legacy/emptyfixups.cpp
    src/game/render/legacy/entryfieldat.cpp
    src/game/render/legacy/entryleaves.cpp
    src/game/render/legacy/esmoothnormals.cpp
    src/game/render/legacy/estreampackloader.cpp
    src/game/render/legacy/estreampackloader2.cpp
    src/game/render/legacy/exaddcolour.cpp
    src/game/render/legacy/fieldplus.cpp
    src/game/render/legacy/fillresolutiondims.cpp
    src/game/render/legacy/filterandforward.cpp
    src/game/render/legacy/fixuptables.cpp
    src/game/render/legacy/floattable.cpp
    src/game/render/legacy/forwardthreecdecl.cpp
    src/game/render/legacy/forwardwithsecond.cpp
    src/game/render/scene/frame_matrices.cpp
    src/game/render/scene/frame_counters.cpp
    src/game/render/scene/frustum_builder.cpp
    src/game/render/scene/projection_scale.cpp
    src/game/render/scene/view_projection.cpp
    src/game/render/legacy/gather.cpp
    src/game/render/particles/particle_uv_animation.cpp
    src/game/render/legacy/globalisset.cpp
    src/game/render/legacy/gpulevel.cpp
    src/game/render/legacy/halfwidthovertangent.cpp
    src/game/render/legacy/handle.cpp
    src/game/render/scene/render_engine.cpp
    src/game/render/legacy/initthree.cpp
    src/game/render/legacy/jittereddirection.cpp
    src/game/render/legacy/load.cpp
    src/game/render/device/adapter_tuning_table.cpp
    src/game/render/legacy/matrixproduct.cpp
    src/game/render/legacy/modelleaves.cpp
    src/game/render/legacy/packbytes.cpp
    src/game/render/passes/panel_pass_renderer.cpp
    src/game/render/resources/scene_resource_chunks.cpp
    src/game/render/resources/scene_resource_chunk_entries.cpp
    src/game/render/legacy/pickrowbymask.cpp
    src/game/render/legacy/platgetviewvectors.cpp
    src/game/render/legacy/predisplay.cpp
    src/game/render/legacy/probequad.cpp
    src/game/render/postprocess/colour_treatment_renderer.cpp
    src/game/render/legacy/pushbounds.cpp
    src/game/render/legacy/quaddesc.cpp
    src/game/render/particles/emission_timer.cpp
    src/game/render/legacy/readregistrysettings.cpp
    src/game/render/legacy/refreshgloballistcache.cpp
    src/game/render/legacy/releasetargets.cpp
    src/game/render/legacy/render004fbea0.cpp
    src/game/render/legacy/render004fc6c0.cpp
    src/game/render/legacy/render005078e0.cpp
    src/game/render/scene/aimed_scene_camera.cpp
    src/game/render/scene/frame_renderer.cpp
    src/game/render/scene/frontend_scene_renderer.cpp
    src/game/render/geometry/render_pools.cpp
    src/game/render/legacy/renderrelays.cpp
    src/game/render/legacy/reset.cpp
    src/game/render/legacy/resetsixsubobjects.cpp
    src/game/render/legacy/restoreshaperrig.cpp
    src/game/render/passes/screen_quad_renderer.cpp
    src/game/render/legacy/segmentfalloff.cpp
    src/game/render/scene/scene_view_layout.cpp
    src/game/render/scene/environment_map_renderer.cpp
    src/game/render/scene/environment_map_camera.cpp
    src/game/render/legacy/setup.cpp
    src/game/render/textures/render_targets.cpp
    src/game/render/particles/particle_renderer.cpp
    src/game/render/particles/particle_geometry.cpp
    src/game/render/particles/emitter_range.cpp
    src/game/render/legacy/smackablewoosh.cpp
    src/game/render/legacy/solidloading.cpp
    src/game/render/legacy/sphericaltocartesian.cpp
    src/game/render/legacy/spreaddirection.cpp
    src/game/render/legacy/stepownerrecord.cpp
    src/game/render/legacy/sub.cpp
    src/game/render/legacy/submitone.cpp
    src/game/render/legacy/tableword.cpp
    src/game/render/legacy/takeattached.cpp
    src/game/render/legacy/takeslot.cpp
    src/game/render/scene/render_target_selector.cpp
    src/game/render/legacy/userimports.cpp
    src/game/render/lighting/headlight_textures.cpp
    src/game/render/lighting/material_constants.cpp
    src/game/render/lighting/light_context_numeric.cpp
    src/game/render/lighting/scene_lighting_numeric.cpp
    src/game/render/lighting/directional_light_numeric.cpp
    src/game/render/lighting/material_lighting_numeric.cpp
    src/game/render/lighting/shadow_view_setup.cpp
)

# lighting
target_sources(nfsmw_decomp PRIVATE
    src/game/render/lighting/colour_curve_strip.cpp
    src/game/render/lighting/car_projected_shadow.cpp
    src/game/render/lighting/car_shadow_hull.cpp
    src/game/render/lighting/shadow_targets.cpp
    src/game/render/lighting/scene_shader_publication.cpp
    src/game/render/geometry/buffer_allocation.cpp
    src/game/render/geometry/frame_arena.cpp
    src/game/render/lighting/light_context.cpp
    src/game/render/lighting/pooled_flare_renderer.cpp
    src/game/render/lighting/world_flare_renderer.cpp
    src/game/render/lighting/vehicle_flare_renderer.cpp
    src/game/render/lighting/light_flare_renderer.cpp
    src/game/render/lighting/lightkind.cpp
    src/game/render/lighting/sun_resources.cpp
    src/game/render/lighting/current_sun.cpp
    src/game/render/lighting/directional_lights.cpp
    src/game/render/lighting/scene_light.cpp
    src/game/render/lighting/sky_lighting_state.cpp
    src/game/render/lighting/xbox360_shadow.cpp
    src/game/render/lighting/shadow_depth_renderer.cpp
    src/game/render/lighting/sun_flare_renderer.cpp
)

# capture
target_sources(nfsmw_decomp PRIVATE
    src/game/render/capture/screenshot_capture.cpp
    src/game/render/capture/screenshot_service.cpp
    src/game/render/capture/targa_writer.cpp
)

# particles
target_sources(nfsmw_decomp PRIVATE
    src/game/render/particles/emitter_lifetime.cpp
    src/game/render/particles/emitter_initialize.cpp
    src/game/render/particles/emitter_admission.cpp
    src/game/render/particles/emitter_resource_lookup.cpp
    src/game/render/particles/emitter_group_initialize.cpp
    src/game/render/particles/emitter_group_configuration.cpp
    src/game/render/particles/emitter_group_controls.cpp
    src/game/render/particles/emitter_curve_data.cpp
    src/game/render/particles/particle_appearance.cpp
    src/game/render/particles/emitter_group_creation.cpp
    src/game/render/particles/emitter_group_lifetime.cpp
    src/game/render/particles/emitter_group_update.cpp
    src/game/render/particles/emitter_library_resources.cpp
    src/game/render/particles/emitter_registration.cpp
    src/game/render/particles/emitter_particles.cpp
    src/game/render/particles/emitter_world_resources.cpp
    src/game/render/particles/emitter_libraries.cpp
    src/game/render/particles/emitter_storage.cpp
    src/game/render/particles/emitter_update.cpp
    src/game/render/particles/world_effect_update.cpp
    src/game/render/particles/world_trigger_registry.cpp
    src/game/render/particles/emitter_triggers.cpp
    src/game/render/particles/emitter_anchors.cpp
    src/game/render/particles/particle_allocation.cpp
    src/game/render/particles/emitter_lifecycle.cpp
    src/game/render/particles/emitter_spawn.cpp
    src/game/render/particles/xbox360_particles.cpp
    src/game/render/particles/particle_update.cpp
)

# passes
target_sources(nfsmw_decomp PRIVATE
    src/game/render/passes/fullscreen_pass_renderer.cpp
    src/game/render/passes/blended_pass_renderer.cpp
    src/game/render/passes/effect_draw_submission.cpp
    src/game/render/passes/letterbox_renderer.cpp
    src/game/render/passes/frontend_quad_renderer.cpp
    src/game/render/passes/frontend_quad_vertices.cpp
    src/game/render/lighting/flare_pass_renderer.cpp
    src/game/render/passes/drawrecordquad.cpp
    src/game/render/passes/tinted_surface_renderer.cpp
    src/game/render/scene/frontend_renderer.cpp
    src/game/render/passes/overlay_quad_renderer.cpp
    src/game/render/scene/sky_renderer.cpp
    src/game/render/scene/sky_environment.cpp
    src/game/render/scene/scene_renderer.cpp
    src/game/render/passes/effect_draw_queue.cpp
)

# postprocess
target_sources(nfsmw_decomp PRIVATE
    src/game/render/postprocess/motion_blur_renderer.cpp
    src/game/render/postprocess/xbox360_motion.cpp
    src/game/render/postprocess/rain_drop_renderer.cpp
    src/game/render/postprocess/surface_filter_kernels.cpp
    src/game/render/postprocess/surface_filter_passes.cpp
    src/game/render/postprocess/colour_grading_renderer.cpp
    src/game/render/postprocess/rectangle_blur_renderer.cpp
    src/game/render/postprocess/screen_effect_geometry.cpp
    src/game/render/postprocess/colour_grading_tables.cpp
    src/game/render/postprocess/visualtreatment.cpp
)

# shaders
target_sources(nfsmw_decomp PRIVATE
    src/game/render/shaders/shader_techniques.cpp
    src/game/render/shaders/alpha_state.cpp
    src/game/render/shaders/shader_resources.cpp
    src/game/render/shaders/shader_registry.cpp
    src/game/render/shaders/shader_parameters.cpp
    src/game/render/shaders/shader_matrix_palette.cpp
    src/game/render/shaders/shader_catalog.cpp
    src/game/render/shaders/shader_execution.cpp
    src/game/render/shaders/xbox360_parameters.cpp
    src/game/render/shaders/xbox360_material_parameters.cpp
    src/game/render/lighting/shadow_pass_renderer.cpp
)

# textures
target_sources(nfsmw_decomp PRIVATE
    src/game/render/textures/surface_bindings.cpp
    src/game/render/scene/scene_view_initialization.cpp
    src/game/render/postprocess/packed_colour_grading.cpp
    src/game/render/textures/surface_copy_renderer.cpp
    src/game/render/textures/surface_inset_renderer.cpp
    src/game/render/textures/texture_record_initialization.cpp
    src/game/render/textures/internalunloadtexturepack.cpp
    src/game/render/textures/lighttextures.cpp
    src/game/render/textures/postprocess_targets.cpp
    src/game/render/textures/profile_textures.cpp
    src/game/render/textures/xbox360_volume.cpp
    src/game/render/textures/texture_animations.cpp
    src/game/render/textures/textureelement.cpp
    src/game/render/textures/texture_images.cpp
    src/game/render/textures/textureinfo.cpp
    src/game/render/textures/textureinfoplatinterface.cpp
    src/game/render/textures/texturelist.cpp
    src/game/render/textures/texturepack.cpp
    src/game/render/textures/texture_pack_table_binding.cpp
    src/game/render/textures/unassigntexturedata.cpp
    src/game/render/textures/unloadtexturepack.cpp
)

# Scene model ownership and shared replacement texture registrations.
target_sources(nfsmw_decomp PRIVATE
    src/game/render/models/scene_model.cpp
    src/game/render/models/scene_model_entry_bindings.cpp
    src/game/render/models/scene_model_entries.cpp
    src/game/render/textures/replacement_texture_tables.cpp
    src/game/render/textures/replacement_texture_table_entries.cpp
)

list(APPEND nfs_data_sources
    src/game/render/original_data/bss.cpp
    src/game/render/original_data/data.cpp
    src/game/render/original_data/rdata.cpp
)
target_sources(nfsmw_decomp PRIVATE src/game/render/postprocess/xbox360_rain_record.cpp)
