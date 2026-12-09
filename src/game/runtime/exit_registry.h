#pragma once

namespace nfs::runtime {
class ExitRegistry {
public:
    using Callback = void();
    static int Initialize();
    static void* Register(void* callback);
    static Callback* RegisterCallback(Callback* callback);
    // Returns zero on success and -1 when registration returns no callback.
    static int RegisterAtExit(Callback* callback);
    static void* Append(void* callback);
    static void Drain();
    static void Lock();
    static void Unlock();
};
}
