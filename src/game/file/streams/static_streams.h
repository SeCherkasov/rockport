#pragma once

#include "game/file/streams/stream.h"

namespace nfs::file {

inline constexpr unsigned kStaticStreamCount = 20;
using StaticStreamArray = Stream[kStaticStreamCount];

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
extern StaticStreamArray staticStreams;
#endif

inline StaticStreamArray& StaticStreams() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return staticStreams;
#else
    return *reinterpret_cast<StaticStreamArray*>(0x00906330u);
#endif
}

inline Stream* StandardInputStream() { return &StaticStreams()[0]; }
inline Stream* StandardOutputStream() { return &StaticStreams()[1]; }
inline Stream* StandardErrorStream() { return &StaticStreams()[2]; }

}  // namespace nfs::file
