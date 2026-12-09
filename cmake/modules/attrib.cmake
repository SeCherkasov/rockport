# attrib game module: explicit translation units.

# collections
target_sources(nfsmw_decomp PRIVATE
    src/game/attrib/vehicle/tuning_readback_numeric.cpp
    src/game/attrib/formations/rolling_block_update.cpp
    src/game/attrib/legacy/cameraanchor_range.cpp
    src/game/attrib/vaults/gameplay_manager_owner_entries.cpp
    src/game/attrib/keys/nameindex.cpp
    src/game/attrib/collections/ugroup.cpp
    src/game/attrib/collections/ugroup_storage.cpp
    src/game/attrib/collections/ugroup_payload.cpp
    src/game/attrib/collections/ugroup_cloning.cpp
    src/game/attrib/collections/ugroup_cloning_entries.cpp
    src/game/attrib/collections/ugroup_indexed.cpp
    src/game/attrib/collections/ugroup_indexed_entries.cpp
    src/game/attrib/collections/ugroup_lookup.cpp
    src/game/attrib/collections/ugroup_lookup_entries.cpp
    src/game/attrib/collections/ugroup_entries.cpp
    src/game/attrib/types/type_registry.cpp
    src/game/attrib/types/type_registry_entries.cpp
    src/game/attrib/images/image_cache.cpp
    src/game/attrib/images/cache_lifecycle.cpp
    src/game/attrib/images/cache_tree_entries.cpp
    src/game/attrib/images/cache_entries.cpp
    src/game/attrib/images/attribute_pack.cpp
    src/game/attrib/images/pack_entries.cpp
    src/game/attrib/images/frontend_attributes.cpp
    src/game/attrib/database/type_vector.cpp
    src/game/attrib/database/type_vector_entries.cpp
    src/game/attrib/images/image_access.cpp
    src/game/attrib/images/image_construction.cpp
    src/game/attrib/images/image_lifecycle.cpp
    src/game/attrib/images/image_link.cpp
    src/game/attrib/images/image_loader.cpp
    src/game/attrib/images/image_entries.cpp
    src/game/attrib/images/image_loader_entries.cpp
    src/game/attrib/images/export_loader.cpp
    src/game/attrib/images/export_loader_entries.cpp
    src/game/attrib/database/value_registry.cpp
    src/game/attrib/database/value_registry_entries.cpp
    src/game/attrib/collections/collection_iteration.cpp
    src/game/attrib/database/iteration_entries.cpp
    src/game/attrib/collections/array_access.cpp
    src/game/attrib/collections/collection_access.cpp
    src/game/attrib/database/access_entries.cpp
    src/game/attrib/collections/collection_ref.cpp
    src/game/attrib/collections/entry_cursor.cpp
    src/game/attrib/database/cursor_entries.cpp
    src/game/attrib/collections/array.cpp
    src/game/attrib/collections/value_lifecycle.cpp
    src/game/attrib/database/value_entries.cpp
    src/game/attrib/collections/array_factory.cpp
    src/game/attrib/instances/class_instance_data.cpp
    src/game/attrib/collections/collection_attributes.cpp
    src/game/attrib/database/instance_entries.cpp
    src/game/attrib/collections/collection_handle.cpp
    src/game/attrib/collections/collection_handle_deletion.cpp
    src/game/attrib/collections/named_collection_binding.cpp
    src/game/attrib/render/effectlookup_resolution.cpp
    src/game/attrib/collections/entry_table.cpp
    src/game/attrib/collections/class_construction.cpp
    src/game/attrib/collections/collection_construction.cpp
    src/game/attrib/collections/entry_table_entries.cpp
    src/game/attrib/collections/collection_handle_entries.cpp
    src/game/attrib/collections/attribgetcollectionparent.cpp
    src/game/attrib/collections/boundcollections.cpp
    src/game/attrib/collections/classcollection.cpp
    src/game/attrib/collections/collectioncopy.cpp
    src/game/attrib/collections/collectionmerge.cpp
    src/game/attrib/collections/collectionpairtable.cpp
    src/game/attrib/collections/collectionparent.cpp
    src/game/attrib/collections/collectionrelays.cpp
    src/game/attrib/vehicle/debug_vehicle_selection.cpp
    src/game/attrib/collections/nodecollections.cpp
    src/game/attrib/collections/ownedcollection.cpp
    src/game/attrib/collections/resolvespeccollection.cpp
    src/game/attrib/collections/scopedcollection.cpp
    src/game/attrib/collections/frontend_screen_binding.cpp
    src/game/attrib/collections/sessioncollection.cpp
    src/game/attrib/collections/slotcollection.cpp
    src/game/attrib/collections/vaultrelays.cpp
)

# database
target_sources(nfsmw_decomp PRIVATE
    src/game/attrib/database/attribute_lookup.cpp
    src/game/attrib/database/construction_entries.cpp
    src/game/attrib/database/class_lifecycle_entries.cpp
    src/game/attrib/collections/class_lifecycle.cpp
    src/game/attrib/database/destruction_entries.cpp
    src/game/attrib/database/deferred_destruction.cpp
    src/game/attrib/collections/collection_lifecycle.cpp
    src/game/attrib/database/index_table.cpp
    src/game/attrib/database/index_table_entries.cpp
    src/game/attrib/database/attribute_lookup_entries.cpp
    src/game/attrib/database/bytethroughcursor.cpp
    src/game/attrib/database/race_database.cpp
    src/game/attrib/database/cursorstores.cpp
    src/game/attrib/database/indexed.cpp
    src/game/attrib/database/indexqueries.cpp
    src/game/attrib/database/luaarrayindex.cpp
    src/game/attrib/database/luaarrayindex2.cpp
    src/game/attrib/database/resolvechunks.cpp
    src/game/attrib/images/geometry_chunk_loader.cpp
)

# formations
target_sources(nfsmw_decomp PRIVATE
    src/game/attrib/formations/followformationfollow.cpp
    src/game/attrib/formations/herdformationherd.cpp
    src/game/attrib/formations/pitformation.cpp
    src/game/attrib/formations/pursuitformation_lifecycle.cpp
    src/game/attrib/formations/staggerfollowformation.cpp
)

# handlers
target_sources(nfsmw_decomp PRIVATE
    src/game/attrib/handlers/handlereset.cpp
    src/game/attrib/handlers/handlers.cpp
    src/game/attrib/handlers/typehandlers.cpp
)

# instances
target_sources(nfsmw_decomp PRIVATE
    src/game/attrib/instances/native_default_value.cpp
    src/game/attrib/instances/copy_parent_attributes.cpp
    src/game/attrib/vaults/gameplay_record_attributes.cpp
    src/game/attrib/vaults/gameplay_record_progress.cpp
    src/game/attrib/vaults/gameplay_record_progress_entries.cpp
    src/game/attrib/vaults/gameplay_record_attribute_entries.cpp
)

# keys
target_sources(nfsmw_decomp PRIVATE
    src/game/attrib/vaults/gameplay_descendants.cpp
    src/game/attrib/vaults/gameplay_key_entries.cpp
    src/game/attrib/keys/attribhashmapcountsearchcachelines.cpp
    src/game/attrib/keys/bindhandlebykey.cpp
    src/game/attrib/keys/bindhandlebykeyattrib.cpp
    src/game/attrib/keys/bucketkey.cpp
    src/game/attrib/keys/string_key.cpp
    src/game/attrib/keys/predefined_keys.cpp
    src/game/attrib/keys/forwardkeyifwritable.cpp
    src/game/attrib/keys/holdrecordforkey.cpp
    src/game/attrib/keys/keyedbehaviour.cpp
    src/game/attrib/keys/keyedrecord.cpp
    src/game/attrib/keys/keyedrecordbyte.cpp
    src/game/attrib/keys/keyedrecordgate.cpp
    src/game/attrib/keys/nextfieldkey.cpp
    src/game/attrib/keys/parentchainkey.cpp
    src/game/attrib/keys/refkeys.cpp
    src/game/attrib/keys/reference_key_resolver.cpp
    src/game/attrib/keys/trimmedkeylookup.cpp
    src/game/attrib/keys/typekeys.cpp
)

# legacy
target_sources(nfsmw_decomp PRIVATE
    src/game/attrib/legacy/accessors.cpp
    src/game/attrib/legacy/anglepose.cpp
    src/game/attrib/legacy/attribfloatordefault.cpp
    src/game/attrib/legacy/attribhelpers.cpp
    src/game/attrib/legacy/attribleaves.cpp
    src/game/attrib/legacy/attribleaves2.cpp
    src/game/attrib/legacy/attribscale.cpp
    src/game/attrib/legacy/audiofxchoice.cpp
    src/game/attrib/legacy/bind.cpp
    src/game/attrib/legacy/bind2.cpp
    src/game/attrib/legacy/blendedshaderparams.cpp
    src/game/attrib/collections/upgrade_collection_policy.cpp
    src/game/attrib/collections/entry_cursor_arithmetic.cpp
    src/game/attrib/collections/collection_array_values.cpp
    src/game/attrib/legacy/boundhandles.cpp
    src/game/attrib/legacy/buildmatrix.cpp
    src/game/attrib/legacy/byteatchecked.cpp
    src/game/attrib/legacy/cameraanchorsetmodel.cpp
    src/game/attrib/legacy/chancegate.cpp
    src/game/attrib/legacy/classrelease.cpp
    src/game/attrib/legacy/constructregistertype.cpp
    src/game/attrib/legacy/container.cpp
    src/game/attrib/legacy/countmatching.cpp
    src/game/attrib/legacy/curveat.cpp
    src/game/attrib/legacy/curvepeak.cpp
    src/game/attrib/legacy/damageamounts.cpp
    src/game/attrib/legacy/defaults.cpp
    src/game/attrib/legacy/differsfromsource.cpp
    src/game/attrib/legacy/dispatchkind.cpp
    src/game/attrib/legacy/eaxsound2helpers.cpp
    src/game/attrib/legacy/elementatchecked.cpp
    src/game/attrib/legacy/enginefloats.cpp
    src/game/attrib/legacy/enginefloats2.cpp
    src/game/attrib/legacy/entrytable.cpp
    src/game/attrib/legacy/findentry.cpp
    src/game/attrib/legacy/firstofheld.cpp
    src/game/attrib/legacy/flagbits.cpp
    src/game/attrib/legacy/flagbits2.cpp
    src/game/attrib/legacy/fogconstants.cpp
    src/game/attrib/legacy/formatcode.cpp
    src/game/attrib/legacy/foundationhelpers2.cpp
    src/game/attrib/legacy/frontendrow.cpp
    src/game/attrib/legacy/gameplayancestry.cpp
    src/game/attrib/legacy/gameplaycount.cpp
    src/game/attrib/legacy/goalfactory.cpp
    src/game/attrib/legacy/handlefields.cpp
    src/game/attrib/legacy/handlekin.cpp
    src/game/attrib/legacy/headornull.cpp
    src/game/attrib/legacy/hexbytes.cpp
    src/game/attrib/legacy/holderscan.cpp
    src/game/attrib/legacy/interruptgate.cpp
    src/game/attrib/legacy/itemordefault.cpp
    src/game/attrib/legacy/lapextremes.cpp
    src/game/attrib/legacy/leaves.cpp
    src/game/attrib/vehicle/normalised_span_registry.cpp
    src/game/attrib/legacy/levelhandles.cpp
    src/game/attrib/legacy/lib03helpers.cpp
    src/game/attrib/legacy/lib04helpers.cpp
    src/game/attrib/legacy/liftedshapes.cpp
    src/game/attrib/collections/local_attribute_values.cpp
    src/game/attrib/legacy/locateinpages.cpp
    src/game/attrib/legacy/lookupnonzero.cpp
    src/game/attrib/legacy/lowerboundfields.cpp
    src/game/attrib/legacy/luaarrayinfo.cpp
    src/game/attrib/legacy/luavalues.cpp
    src/game/attrib/legacy/makethenbind.cpp
    src/game/attrib/profiles/user_profile_defaults.cpp
    src/game/attrib/profiles/licensed_music_catalogue.cpp
    src/game/attrib/profiles/user_profile_lifecycle.cpp
    src/game/attrib/legacy/nodes.cpp
    src/game/attrib/legacy/normalisedspanlists.cpp
    src/game/attrib/legacy/numericleaves.cpp
    src/game/attrib/legacy/objectreset.cpp
    src/game/attrib/legacy/ownedbuffer.cpp
    src/game/attrib/legacy/pairedsamplecurve.cpp
    src/game/attrib/legacy/paramblocks.cpp
    src/game/attrib/legacy/peaksample.cpp
    src/game/attrib/legacy/physicshelpers.cpp
    src/game/attrib/legacy/placement.cpp
    src/game/attrib/legacy/precedes.cpp
    src/game/attrib/legacy/printhexdump.cpp
    src/game/attrib/legacy/printprefix.cpp
    src/game/attrib/legacy/printtext.cpp
    src/game/attrib/legacy/probesweep.cpp
    src/game/attrib/legacy/publishdifference.cpp
    src/game/attrib/legacy/pursuitlevels.cpp
    src/game/attrib/legacy/quantizedbits.cpp
    src/game/attrib/legacy/queueadvance.cpp
    src/game/attrib/legacy/racerecordrow.cpp
    src/game/attrib/legacy/racerecordrow2.cpp
    src/game/attrib/legacy/racerpoll.cpp
    src/game/attrib/legacy/racertimers.cpp
    src/game/attrib/legacy/ramgoal.cpp
    src/game/attrib/legacy/recordconstruct.cpp
    src/game/attrib/legacy/recordreload.cpp
    src/game/attrib/legacy/recordshares.cpp
    src/game/attrib/legacy/referencestep.cpp
    src/game/attrib/legacy/releasearray.cpp
    src/game/attrib/legacy/requeueparked.cpp
    src/game/attrib/legacy/resolve.cpp
    src/game/attrib/legacy/rigidbodydopenetration.cpp
    src/game/attrib/legacy/scaledsamples.cpp
    src/game/attrib/legacy/scopedreads.cpp
    src/game/attrib/legacy/sectiongrid.cpp
    src/game/attrib/legacy/selectedrefbyte.cpp
    src/game/attrib/vehicle/camera_mode_availability.cpp
    src/game/attrib/vaults/gameplay_manager_construction.cpp
    src/game/attrib/vaults/gameplay_manager_lifecycle.cpp
    src/game/attrib/vaults/gameplay_session.cpp
    src/game/attrib/vaults/gameplay_saved_block.cpp
    src/game/attrib/vaults/gameplay_stock_cars.cpp
    src/game/attrib/vaults/gameplay_stock_car_claim.cpp
    src/game/attrib/vaults/gameplay_random_stock_car.cpp
    src/game/attrib/vaults/gameplay_session_entries.cpp
    src/game/attrib/vaults/gameplay_timers.cpp
    src/game/attrib/vaults/gameplay_milestone_state.cpp
    src/game/attrib/vaults/gameplay_milestone_state_entries.cpp
    src/game/attrib/vaults/gameplay_event_icon_filter.cpp
    src/game/attrib/vaults/gameplay_icon_visibility.cpp
    src/game/attrib/vaults/gameplay_icon_visibility_entries.cpp
    src/game/attrib/vaults/gameplay_icon_creation.cpp
    src/game/attrib/vaults/gameplay_icons.cpp
    src/game/attrib/vaults/gameplay_icon_entries.cpp
    src/game/attrib/vaults/gameplay_messages.cpp
    src/game/attrib/vaults/gameplay_key_references.cpp
    src/game/attrib/vaults/gameplay_key_width.cpp
    src/game/attrib/vaults/gameplay_key_reference_entries.cpp
    src/game/attrib/vaults/gameplay_tracking.cpp
    src/game/attrib/vaults/gameplay_tracking_entries.cpp
    src/game/attrib/vaults/gameplay_manager_lifecycle_entries.cpp
    src/game/attrib/legacy/sessionjoin.cpp
    src/game/attrib/legacy/simhelpers.cpp
    src/game/attrib/legacy/simsurface.cpp
    src/game/attrib/legacy/skyblendpick.cpp
    src/game/attrib/legacy/skystates.cpp
    src/game/attrib/legacy/slotrelease.cpp
    src/game/attrib/legacy/smallreads.cpp
    src/game/attrib/legacy/snapshotscramble.cpp
    src/game/attrib/legacy/speechflag.cpp
    src/game/attrib/legacy/speechhelpers.cpp
    src/game/attrib/legacy/speedingear.cpp
    src/game/attrib/legacy/sum.cpp
    src/game/attrib/legacy/sumcolumn.cpp
    src/game/attrib/legacy/sweeprecord.cpp
    src/game/attrib/legacy/textchange.cpp
    src/game/attrib/legacy/tireradius.cpp
    src/game/attrib/legacy/tree.cpp
    src/game/attrib/legacy/twolevelselect.cpp
    src/game/attrib/legacy/uniquename.cpp
    src/game/attrib/legacy/upgradeshims.cpp
    src/game/attrib/vehicle/pursuit_car_selection.cpp
    src/game/attrib/legacy/weightedsamples.cpp
    src/game/attrib/legacy/wrappers.cpp
)

# render
target_sources(nfsmw_decomp PRIVATE
    src/game/attrib/render/ivisualtreatment.cpp
    src/game/attrib/render/updatelightflare.cpp
)

# vehicle
target_sources(nfsmw_decomp PRIVATE
    src/game/attrib/vehicle/constructtuning.cpp
    src/game/attrib/vehicle/engineaudiopick.cpp
    src/game/attrib/vehicle/junkmanapply.cpp
    src/game/attrib/vehicle/junkmaninstall.cpp
    src/game/attrib/vehicle/junkmanslotcap.cpp
    src/game/attrib/vehicle/junkmanslotlevel.cpp
    src/game/attrib/vehicle/junkman_slot_level.cpp
    src/game/attrib/vehicle/junkman_slot_ceiling.cpp
    src/game/attrib/vehicle/junkmanslots.cpp
    src/game/attrib/vehicle/junkmantuning.cpp
    src/game/attrib/vehicle/partbindings.cpp
    src/game/attrib/vehicle/racervehicle.cpp
    src/game/attrib/vehicle/tuningcomponent.cpp
    src/game/attrib/vehicle/tuningfields.cpp
    src/game/attrib/vehicle/vehiclepick.cpp
    src/game/attrib/vehicle/vehiclerenderconneffect.cpp
    src/game/attrib/vehicle/vehicleweights.cpp
)

# Attribute removal and value copying
target_sources(nfsmw_decomp PRIVATE
    src/game/attrib/collections/entry_table_removal.cpp
    src/game/attrib/collections/collection_mutations.cpp
    src/game/attrib/database/attribute_mutation_entries.cpp
)

# Attribute database ownership and value callbacks
target_sources(nfsmw_decomp PRIVATE
    src/game/attrib/database/database_lifecycle.cpp
    src/game/attrib/database/database_queues.cpp
    src/game/attrib/database/database_lifecycle_entries.cpp
    src/game/attrib/collections/value_release.cpp
    src/game/attrib/collections/array_copy.cpp
    src/game/attrib/database/value_release_entries.cpp
)

# Gameplay vault ownership and loading
target_sources(nfsmw_decomp PRIVATE
    src/game/attrib/vaults/vault_loading.cpp
    src/game/attrib/vaults/gameplay_vault_layout.cpp
    src/game/attrib/vaults/gameplay_vault_layout_entries.cpp
    src/game/attrib/vaults/vault_lifecycle.cpp
    src/game/attrib/vaults/vault_lifecycle_entries.cpp
    src/game/attrib/vaults/vault_loading_entries.cpp
)

# Gameplay collection gathering
target_sources(nfsmw_decomp PRIVATE
    src/game/attrib/vaults/gameplay_collections.cpp
    src/game/attrib/vaults/gameplay_collection_entries.cpp
)

# Gameplay manager loading and record ownership
target_sources(nfsmw_decomp PRIVATE
    src/game/attrib/vaults/gameplay_manager_loading.cpp
    src/game/attrib/vaults/gameplay_manager_table.cpp
    src/game/attrib/vaults/gameplay_manager_entries.cpp
    src/game/attrib/vaults/gameplay_world_service.cpp
    src/game/attrib/vaults/gameplay_record_loading.cpp
    src/game/attrib/vaults/gameplay_record_loading_entries.cpp
    src/game/attrib/vaults/gameplay_objectives.cpp
    src/game/attrib/vaults/gameplay_objective_entries.cpp
    src/game/attrib/vaults/gameplay_runtime_storage.cpp
    src/game/attrib/vaults/gameplay_runtime_storage_entries.cpp
    src/game/attrib/vaults/gameplay_records.cpp
    src/game/attrib/vaults/gameplay_record_entries.cpp
)

# Gameplay session, character and pursuit policy ownership
target_sources(nfsmw_decomp PRIVATE
    src/game/attrib/vaults/gameplay_lookup.cpp
    src/game/attrib/vaults/gameplay_heap.cpp
    src/game/attrib/vaults/gameplay_heap_entries.cpp
    src/game/attrib/vaults/gameplay_state_arena.cpp
    src/game/attrib/vaults/gameplay_state_arena_entries.cpp
    src/game/attrib/vaults/gameplay_activity_session.cpp
    src/game/attrib/vaults/gameplay_character_session.cpp
    src/game/attrib/vaults/gameplay_activity_session_entries.cpp
    src/game/attrib/vaults/gameplay_pursuit.cpp
    src/game/attrib/vaults/gameplay_player_state.cpp
    src/game/attrib/vaults/gameplay_value_tracking.cpp
    src/game/attrib/vaults/gameplay_runtime_entries.cpp
    src/game/attrib/vaults/gameplay_sms_policy.cpp
    src/game/attrib/vaults/gameplay_icon_state.cpp
    src/game/attrib/vaults/gameplay_marker_refresh.cpp
    src/game/attrib/vaults/gameplay_session_teardown.cpp
    src/game/attrib/vaults/gameplay_policy_entries.cpp
)

target_sources(nfsmw_decomp PRIVATE
    src/game/attrib/vaults/gameplay_object_table.cpp
    src/game/attrib/vaults/gameplay_object_table_entries.cpp
)

target_sources(nfsmw_decomp PRIVATE
    src/game/attrib/behavior_component.cpp
    src/game/attrib/behavior_deletion.cpp
)

target_sources(nfsmw_decomp PRIVATE
    src/game/attrib/behavior.cpp
)

# User profile image preparation and signature publication
target_sources(nfsmw_decomp PRIVATE
    src/game/attrib/profiles/user_profile_save.cpp
    src/game/attrib/profiles/user_profile_load.cpp
)

# Shared traversal of packed UGroup records.
target_sources(nfsmw_decomp PRIVATE
    src/game/attrib/collections/ugroup_traversal.cpp
)

list(APPEND nfs_data_sources
    src/game/attrib/original_data/bss.cpp
    src/game/attrib/original_data/data.cpp
    src/game/attrib/original_data/rdata.cpp
)
