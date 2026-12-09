#pragma once

namespace nfs::egami {
struct ImageDescriptor;

// Writes the self-relative element chain into a block owned by the caller.
class ShapeLayout {
public:
    static void Write(void* block, const ImageDescriptor* descriptor);
};

}  // namespace nfs::egami
