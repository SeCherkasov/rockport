#pragma once

#include "core/original.h"

namespace nfs::camera {

// Five package descriptors and a shared byte: low seven bits select the
// package, bit seven records a hide requested before the package appeared.
class CameraOverlay {
public:
    static int NFS_FASTCALL Index(unsigned char kind);
    static const char* Name(unsigned char kind) __attribute__((noipa));
    static unsigned char Step(unsigned char kind, int delta);
    static void Hide();

    // The native entry reuses its original argument cell for an allocation.
    static void Show(unsigned kind)
        __attribute__((noipa, optimize("no-optimize-sibling-calls")));
};

}  // namespace nfs::camera
