# file game module: explicit translation units.

target_sources(nfsmw_decomp PRIVATE
    src/game/file/archives/model_resource_collection.cpp
    src/game/file/archives/resource_address_collection.cpp
    src/game/file/archives/stream_pack_loader_state.cpp
    src/game/file/archives/stream_pack_header_loading.cpp
    src/game/file/archives/stream_pack_lifetime.cpp
    src/game/file/archives/archive_image.cpp
    src/game/file/archives/archive_directory.cpp
    src/game/file/archives/archive_entries.cpp
    src/game/file/cache/bfile_cache.cpp
    src/game/file/cache/resident_catalog.cpp
    src/game/file/descriptors/initialization.cpp
    src/game/file/descriptors/registry.cpp
    src/game/file/descriptors/shutdown.cpp
    src/game/file/descriptors/operations.cpp
    src/game/file/descriptors/io.cpp
    src/game/file/descriptors/open.cpp
    src/game/file/filesystem/disk_capacity.cpp
    src/game/file/filesystem/directory.cpp
    src/game/file/filesystem/path_service.cpp
    src/game/file/filesystem/current_drive.cpp
    src/game/file/file_allocator.cpp
    src/game/file/language_block.cpp
    src/game/file/whole_file.cpp
    src/game/file/whole_file_entries.cpp
    src/game/file/whole_file_jobs.cpp
    src/game/file/whole_file_job_entries.cpp
    ${nfs_native_file_sources}
    src/game/file/checksum_entries.cpp
    src/game/file/cache/disk_cache_transfer.cpp
    src/game/file/bfile.cpp
    src/game/file/bfile_text_output.cpp
    src/game/file/bfile_text_output_entries.cpp
    src/game/file/async/deferred_callback_queue.cpp
    src/game/file/async/deferred_callback_entries.cpp
    src/game/file/async/operation.cpp
    src/game/file/async/async_file.cpp
    src/game/file/async/async_file_service.cpp
    src/game/file/async/async_file_queue.cpp
    src/game/file/async/async_file_entries.cpp
    src/game/file/async/file_sync.cpp
    src/game/file/filesystem/header_word.cpp
    src/game/file/filesystem/file_driver.cpp
    src/game/file/filesystem/file_driver_statics.cpp
    src/game/file/filesystem/host_file_driver.cpp
    src/game/file/filesystem/driver_entries.cpp
    src/game/file/async/file_requests.cpp
    src/game/file/filesystem/platform_services.cpp
    src/game/file/cache/disk_cache.cpp
    src/game/file/cache/disk_cache_copy.cpp
    src/game/file/cache/disk_cache_store.cpp
    src/game/file/cache/disk_cache_entries.cpp
    src/game/file/filesystem/device_files.cpp
    src/game/file/filesystem/device_entries.cpp
    src/game/file/async/named_operation.cpp
    src/game/file/async/transfer_operation.cpp
    src/game/file/async/handle_operation.cpp
    src/game/file/async/operation_sync.cpp
    src/game/file/async/operation_queue.cpp
    src/game/file/async/device_worker.cpp
    src/game/file/bfile_system.cpp
    src/game/file/bfile_system_initialization.cpp
    src/game/file/bfile_system_lifetime.cpp
    src/game/file/bfile_completion.cpp
    src/game/file/archives/block_decompression.cpp
    src/game/file/archives/comp_decoder.cpp
    src/game/file/archives/huffman_decoder.cpp
    src/game/file/archives/decompression_entries.cpp
    src/game/file/archives/resource_decompression.cpp
    src/game/file/archives/decompression_queue.cpp
    src/game/file/bfile_api.cpp
    src/game/file/streams/byte_input.cpp
    src/game/file/streams/byte_input_entries.cpp
    src/game/file/streams/wide_output.cpp
    src/game/file/streams/wide_output_entries.cpp
    src/game/file/streams/lifecycle.cpp
    src/game/file/streams/registry.cpp
    src/game/file/streams/synchronization.cpp
    src/game/file/streams/synchronization_entries.cpp
    src/game/file/streams/buffers.cpp
    src/game/file/streams/buffer_entries.cpp
    src/game/file/streams/closing.cpp
    src/game/file/streams/closing_entries.cpp
    src/game/file/streams/record_transfer.cpp
    src/game/file/streams/record_transfer_entries.cpp
    src/game/file/streams/transfer.cpp
    src/game/file/streams/transfer_entries.cpp
    src/game/file/streams/opening.cpp
    src/game/file/streams/opening_entries.cpp
    src/game/file/cache/prefetch_worker.cpp
    src/game/file/cache/prefetch_lifetime.cpp
    src/game/file/cache/prefetch_start.cpp
    src/game/file/filesystem/search_paths.cpp
    src/game/file/filesystem/data_location.cpp
    src/game/file/filesystem/data_location_startup.cpp
    src/game/file/filesystem/data_paths.cpp
    src/game/file/filesystem/data_mounts.cpp
    src/game/file/filesystem/location_entries.cpp
    src/game/file/filesystem/system.cpp
    src/game/file/filesystem/system_lifecycle.cpp
    src/game/file/filesystem/record_queues.cpp
    src/game/file/filesystem/system_entries.cpp
)

# archives
target_sources(nfsmw_decomp PRIVATE
    src/game/file/archives/archive_decode_cohort.cpp
    src/game/file/archives/chunkbindings.cpp
    src/game/file/archives/chunkheadroom.cpp
    src/game/file/archives/stream_pack_registry.cpp
    src/game/file/archives/stream_read_order.cpp
    src/game/file/archives/stream_entry_requests.cpp
    src/game/file/archives/stream_entry_transfer.cpp
    src/game/file/archives/stream_pack_entry_residency.cpp
    src/game/file/archives/stream_pack_gather.cpp
    src/game/file/archives/solid_section_registry.cpp
    src/game/file/archives/solid_list_chunk_bindings.cpp
    src/game/file/archives/solid_header_retirement.cpp
    src/game/file/archives/stream_pack_wait.cpp
    src/game/file/archives/chunkimage.cpp
    src/game/file/archives/chunk_registration.cpp
    src/game/file/archives/texture_record_registry.cpp
    src/game/file/archives/streamed_texture_bindings.cpp
    src/game/file/archives/solid_resource_bindings.cpp
    src/game/file/archives/section_texture_bindings.cpp
    src/game/file/archives/chunk_model_reference.cpp
    src/game/file/archives/chunk_partition.cpp
    src/game/file/archives/streaming_metrics.cpp
    src/game/file/archives/resource_chunk_ownership.cpp
    src/game/file/archives/chunkvalidate.cpp
    src/game/file/archives/object_package.cpp
    src/game/file/archives/object_package_entries.cpp
    src/game/file/archives/texture_pack_chunk_loader.cpp
    src/game/file/archives/texture_pack_record_bindings.cpp
    src/game/file/archives/texture_pack_header_bindings.cpp
    src/game/file/archives/chunk_loader.cpp
    src/game/file/archives/chunk_loader_registration.cpp
    src/game/file/archives/chunk_entry_table.cpp
    src/game/file/archives/chunk_entry_table_entries.cpp
    src/game/file/archives/chunk_run.cpp
    src/game/file/archives/chunk_clear.cpp
    src/game/file/archives/packed_block_entries.cpp
    src/game/file/archives/resource_file.cpp
    src/game/file/archives/resource_factory.cpp
    src/game/file/archives/resource_entries.cpp
    src/game/file/archives/resource_loading.cpp
    src/game/file/archives/resource_unload.cpp
    src/game/file/archives/resource_accounting.cpp
    src/game/file/archives/splitpermtempchunks.cpp
)

# async
target_sources(nfsmw_decomp PRIVATE
    src/game/file/async/queuedfile.cpp
    src/game/file/async/queued_file_read.cpp
    src/game/file/async/queued_file_read_legacy.cpp
    src/game/file/async/queuedfilebundle.cpp
    src/game/file/async/queued_bundle_lifetime.cpp
    src/game/file/async/queuedservice.cpp
    src/game/file/async/queued_file_requeue.cpp
    src/game/file/async/queued_file_wait.cpp
    src/game/file/async/queued_file_entries.cpp
)

# cache
target_sources(nfsmw_decomp PRIVATE
    src/game/file/cache/cachestatics.cpp
)

# filesystem
target_sources(nfsmw_decomp PRIVATE
    src/game/file/filesystem/disculatordriver.cpp
    src/game/file/filesystem/disculator_entries.cpp
)

# legacy
target_sources(nfsmw_decomp PRIVATE
    src/game/file/archives/lz_match_index.cpp
    src/game/file/archives/lz_match_index_entries.cpp
    src/game/file/archives/jdlz_encoder.cpp
    src/game/file/archives/jdlz_encoder_entries.cpp
    src/game/file/legacy/eaxsound2helpers.cpp
    src/game/file/archives/sorted_record_table.cpp
    src/game/file/legacy/huffdecode.cpp
    src/game/file/archives/huffman_tree.cpp
    src/game/file/archives/huffman_tree_entries.cpp
    src/game/file/archives/huffman_code_cost.cpp
    src/game/file/archives/huffman_code_cost_entries.cpp
    src/game/file/archives/huffman_packing.cpp
    src/game/file/archives/huffman_packing_entries.cpp
    src/game/file/archives/huffman_encoder.cpp
    src/game/file/archives/huffman_analysis.cpp
    src/game/file/archives/huffman_emission.cpp
    src/game/file/archives/huffman_encoder_entries.cpp
    src/game/file/archives/huffman_block_writer.cpp
    src/game/file/archives/huffman_block_writer_entries.cpp
    src/game/file/legacy/kindisamongthree.cpp
    src/game/file/legacy/loadertexturepack.cpp
    src/game/file/legacy/loadlanguageblock.cpp
    src/game/file/legacy/makeheader.cpp
    src/game/file/legacy/matchandclear.cpp
    src/game/file/legacy/matchlength.cpp
    src/game/file/async/memory_file.cpp
    src/game/file/async/memory_file_entries.cpp
    src/game/file/legacy/onlinecfg.cpp
    src/game/file/legacy/overwritefirstadapter.cpp
    src/game/file/archives/block_compression.cpp
    src/game/file/archives/block_compression_entries.cpp
    src/game/file/legacy/queueleaves.cpp
    src/game/file/async/operation_state.cpp
)

# platform
target_sources(nfsmw_decomp PRIVATE
)

# compatibility
target_sources(nfsmw_decomp PRIVATE
    src/game/file/platform/compatibility.cpp
)

# Stream byte pushback
target_sources(nfsmw_decomp PRIVATE
    src/game/file/streams/pushback.cpp
    src/game/file/streams/pushback_entries.cpp
    src/game/file/streams/pushback_locked.cpp
    src/game/file/streams/pushback_locked_entries.cpp
    src/game/file/async/operation_lifetime.cpp
    src/game/file/filesystem/driver_defaults.cpp
    src/game/file/filesystem/record_queue.cpp
    src/game/file/storage_alignment.cpp
)

list(APPEND nfs_data_sources
    src/game/file/original_data/bss.cpp
    src/game/file/original_data/data.cpp
    src/game/file/original_data/rdata.cpp
)
