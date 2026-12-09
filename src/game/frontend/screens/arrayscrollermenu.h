#pragma once

#include "core/original.h"

#include <cstddef>

namespace nfs::frontend {

// The observed ArrayScrollerMenu prefix. Its constructor at 0x005938A0
// also initializes an embedded ArrayScroller at +0x2C; no complete size or
// inheritance relationship is implied by this view.
struct ArrayScrollerMenu {
    unsigned field_0;

    static ArrayScrollerMenu* NFS_THISCALL Initialize(
        void* storage, void* setup, unsigned stride, unsigned count,
        unsigned style) __attribute__((force_align_arg_pointer));

    static unsigned NFS_THISCALL Destroy(void* storage)
        __attribute__((force_align_arg_pointer));

private:
    void InitializeContents(void* setup, unsigned stride, unsigned count,
                            unsigned style);
    void PublishTables();
};
static_assert(offsetof(ArrayScrollerMenu, field_0) == 0x0);

}  // namespace nfs::frontend
