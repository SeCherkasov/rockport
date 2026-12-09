# time game module: explicit translation units.

# module
target_sources(nfsmw_decomp PRIVATE
    src/game/time/timer.cpp
    src/game/time/blendbyflag.cpp
    src/game/time/calibrate.cpp
    src/game/time/deadline.cpp
    src/game/time/resetfpslimiter.cpp
    src/game/time/tickerdifference.cpp
)

# clock
target_sources(nfsmw_decomp PRIVATE
    src/game/time/clock.cpp
    src/game/time/native_counter.cpp
)

list(APPEND nfs_data_sources
    src/game/time/original_data/data.cpp
    src/game/time/original_data/rdata.cpp
)
