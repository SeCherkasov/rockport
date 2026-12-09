#pragma once

namespace nfs::thread {

// The duplicated main-thread handle stays published until Release closes it.
class MainThreadHandle {
public:
    static void Capture();
    static void Release();
    static unsigned Id();
    static void* Handle();
};

}  // namespace nfs::thread
