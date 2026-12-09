#pragma once

namespace nfs::audio {

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
extern float audioUpdateRate __asm__("audioUpdateRate");
extern unsigned audioGroupTimestamp __asm__("audioGroupTimestamp");
#endif

[[gnu::always_inline]] inline float& AudioUpdateRate() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return audioUpdateRate;
#else
    return *reinterpret_cast<float*>(0x009c1b54u);
#endif
}

[[gnu::always_inline]] inline unsigned& AudioGroupTimestamp() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return audioGroupTimestamp;
#else
    return *reinterpret_cast<unsigned*>(0x009c2980u);
#endif
}

}  // namespace nfs::audio
