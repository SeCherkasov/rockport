#pragma once

#include "core/original.h"

namespace nfs::stl {
void NFS_THISCALL SortPass_462830(void* ringHead, int (*order)(void*, void*));
}

namespace nfs::file {

class StreamReadOrder {
public:
    static void Sort(void* ringHead) {
        stl::SortPass_462830(ringHead, &InOrder);
    }

    static int InOrder(void* earlier, void* later);
};

}  // namespace nfs::file
