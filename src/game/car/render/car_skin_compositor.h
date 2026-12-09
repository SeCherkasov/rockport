#pragma once

#include "core/original.h"

namespace nfs::car {

struct SkinCompositeRecord;

// A stateless workflow over a borrowed car record; no car layout is implied.
class CarSkinCompositor {
public:
    static int __attribute__((force_align_arg_pointer)) Compose(void* car);
    static int __attribute__((force_align_arg_pointer)) ComposeIndexed(SkinCompositeRecord* packet);
    static int __attribute__((force_align_arg_pointer)) ComposeTrueColour(SkinCompositeRecord* packet);
};

}  // namespace nfs::car
