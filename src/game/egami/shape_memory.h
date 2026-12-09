#pragma once

namespace nfs::egami {
// Tagged geometry storage supplied by the installed shape allocator.
class ShapeMemory {
public:
    static void* InstallAllocator(void* allocator);
    static void* Allocate(const char* name, unsigned bytes, unsigned alignment,
                          unsigned alignment2, unsigned tag, const char* file,
                          unsigned line);
    static void* AllocateOwned(const char* name, unsigned bytes, unsigned alignment,
                               unsigned alignment2, void* owner, const char* file,
                               unsigned line);
    static void Release(void* block);
};
}  // namespace nfs::egami
