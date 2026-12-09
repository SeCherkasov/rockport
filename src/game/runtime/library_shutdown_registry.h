#pragma once

namespace nfs::runtime {

// Fixed library callback table, separate from the CRT's growing ExitRegistry.
class LibraryShutdownRegistry {
public:
    using Callback = void();

    // An existing callback returns its slot address. A new callback returns
    // its index; a full table returns 64. Preserve the original full word.
    static unsigned Register(Callback* callback);
    static int Unregister(Callback* callback);
    // Last slot's null word, or the final callback's opaque physical EAX.
    static unsigned Invoke();
};

}  // namespace nfs::runtime
