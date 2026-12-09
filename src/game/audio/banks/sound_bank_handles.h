#pragma once

namespace nfs::audio {

// Bind the fixed main, frontend, engine and environment AEMS handle sets.
// Every binding runs; the full replies are combined with bitwise OR.
class SoundBankHandles {
public:
    static int CacheMain();
    static int CacheFrontend();
    static int CacheEngines();
    static int CacheEnvironment();
};

} // namespace nfs::audio
