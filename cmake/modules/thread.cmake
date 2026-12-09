# thread game module: explicit translation units.

# module
target_sources(nfsmw_decomp PRIVATE
    src/game/thread/current_thread.cpp
    src/game/thread/current_thread_exit.cpp
    src/game/thread/atomic_word.cpp
    src/game/thread/semaphore.cpp
    src/game/thread/endthread.cpp
    src/game/thread/event.cpp
    src/game/thread/main_thread_handle.cpp
    src/game/thread/processor_clock.cpp
    src/game/thread/processor_clock_calibration.cpp
    src/game/thread/thread_handle.cpp
    src/game/thread/thread_handle_registry.cpp
    src/game/thread/thread_launcher.cpp
    src/game/thread/thread_output.cpp
    src/game/thread/worker_record_pool.cpp
    src/game/thread/worker_task.cpp
    src/game/thread/worker_task_lifecycle.cpp
    src/game/thread/worker_task_affinity.cpp
    src/game/thread/cooperative_timers.cpp
    src/game/thread/periodic_timer.cpp
    src/game/thread/sweeptimersslot.cpp
    src/game/thread/threadstart.cpp
    src/game/thread/runtime_locks.cpp
    src/game/thread/system_mutex.cpp
    src/game/thread/system_mutex_entries.cpp
    src/game/thread/thread_services.cpp
)

# compatibility
target_sources(nfsmw_decomp PRIVATE
    src/game/thread/compatibility.cpp
)

list(APPEND nfs_data_sources
    src/game/thread/original_data/bss.cpp
    src/game/thread/original_data/data.cpp
    src/game/thread/original_data/rdata.cpp
)
