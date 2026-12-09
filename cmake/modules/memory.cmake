# memory game module: explicit translation units.

# allocation
target_sources(nfsmw_decomp PRIVATE
    src/game/memory/allocation/car_allocation_relocation.cpp
    src/game/memory/allocation/failure_policy.cpp
    src/game/memory/allocation/network_heap.cpp
    src/game/memory/byte_memory.cpp
    src/game/memory/byte_comparison.cpp
    src/game/memory/byte_memory_entries.cpp
    src/game/memory/runtime_memory.cpp
    src/game/memory/runtime_memory_entries.cpp
    src/game/memory/stomper.cpp
)

target_sources(nfsmw_decomp PRIVATE
    src/game/memory/allocation/attribute_allocator.cpp
    src/game/memory/allocation/attribute_allocator_lifetime.cpp
    src/game/memory/allocation/ref_counted_block.cpp
    src/game/memory/allocation/attribute_allocator_entries.cpp
    src/game/memory/allocation/allochook.cpp
    src/game/memory/allocation/bgetmallocsize.cpp
    src/game/memory/allocation/freehook.cpp
    src/game/memory/allocation/freehook2.cpp
    src/game/memory/allocation/freehook3.cpp
    src/game/memory/allocation/freehook4.cpp
    src/game/memory/allocation/freehookcopies.cpp
    src/game/memory/allocation/freeleaves.cpp
    src/game/memory/allocation/freelistrelays.cpp
    src/game/memory/allocation/freelistrelays2.cpp
    src/game/memory/allocation/freelistrelays3.cpp
    src/game/memory/allocation/freemeshbuffers.cpp
    src/game/memory/allocation/heapdebug.cpp
    src/game/memory/allocation/heapdebug2.cpp
    src/game/memory/allocation/heaprelay.cpp
)

# legacy
target_sources(nfsmw_decomp PRIVATE
    src/game/memory/legacy/alignedread.cpp
    src/game/memory/legacy/fastmemleaves.cpp
    src/game/memory/legacy/fastmemleaves2.cpp
    src/game/memory/legacy/flaggedbufferdelete.cpp
    src/game/memory/legacy/ledger.cpp
    src/game/memory/allocation/category_table.cpp
    src/game/memory/legacy/pnoderelay.cpp
    src/game/memory/legacy/popfront.cpp
    src/game/memory/formatting/game_text_formatter.cpp
    src/game/memory/formatting/game_format.cpp
    src/game/memory/formatting/game_format_arguments.cpp
    src/game/memory/formatting/game_format_storage.cpp
    src/game/memory/formatting/game_format_timing.cpp
    src/game/memory/legacy/releasefieldat.cpp
    src/game/memory/formatting/release_printf.cpp
    src/game/memory/legacy/reporthooks.cpp
    src/game/memory/legacy/zmiscwrap.cpp
)

# pools
target_sources(nfsmw_decomp PRIVATE
    src/game/memory/pools/fastblockrelease.cpp
    src/game/memory/pools/listpoolclose.cpp
    src/game/memory/pools/pooled_list_nodes.cpp
    src/game/memory/pools/nodepool.cpp
    src/game/memory/pools/platform_block_transfers.cpp
    src/game/memory/pools/platform_block_transfers_entries.cpp
    src/game/memory/pools/platformblocks2.cpp
    src/game/memory/pools/slotpool.cpp
    src/game/memory/pools/published_objpool_releases.cpp
    src/game/memory/pools/slotpool_chains.cpp
    src/game/memory/pools/slotpool_storage.cpp
    src/game/memory/pools/slotpool_manager.cpp
    src/game/memory/pools/slotpool_reclamation.cpp
)

# General heap and fixed pool storage.
target_sources(nfsmw_decomp PRIVATE
    src/game/memory/heap/pool.cpp
    src/game/memory/heap/pool_lifecycle.cpp
    src/game/memory/heap/pool_diagnostics.cpp
    src/game/memory/heap/general_heap.cpp
    src/game/memory/heap/heap_sampling.cpp
    src/game/memory/heap/deferred_small_block_release.cpp
    src/game/memory/heap/ref_counted_node_heap.cpp
    src/game/memory/heap/ref_counted_node_heap_entries.cpp
    src/game/memory/heap/persistent_pool.cpp
    src/game/memory/heap/legacy_entries.cpp
)

# Small-block pool and its remaining physical ABI entries.
target_sources(nfsmw_decomp PRIVATE
    src/game/memory/pools/fast_memory.cpp
    src/game/memory/pools/fast_memory_record_storage.cpp
    src/game/memory/pools/fast_memory_entries.cpp
    src/game/memory/pools/fast_memory_release.cpp
    src/game/memory/pools/fast_memory_storage_return.cpp
    src/game/memory/pools/fast_memory_dword_array_release.cpp
    src/game/memory/pools/fast_memory_array_releases.cpp
    src/game/memory/pools/fast_memory_allocation.cpp
    src/game/memory/pools/fast_memory_register_entries.cpp
)

# Reference-counted allocator used by library memory callbacks.
target_sources(nfsmw_decomp PRIVATE
    src/game/memory/allocation/memory_allocator.cpp
    src/game/memory/allocation/memory_allocator_entries.cpp
)

# Registered memory-item owner lookup and routing.
target_sources(nfsmw_decomp PRIVATE
    src/game/memory/routing/item_registry.cpp
    src/game/memory/routing/item_registry_entries.cpp
    src/game/memory/routing/item_owner_lifetime.cpp
    src/game/memory/routing/item_owner_lifetime_entries.cpp
)

list(APPEND nfs_data_sources
    src/game/memory/original_data/bss.cpp
    src/game/memory/original_data/data.cpp
    src/game/memory/original_data/rdata.cpp
)
