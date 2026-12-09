#pragma once

#include <cstddef>

namespace nfs::render {

// Proven prefix of the streamed material; not its complete allocation size.
struct __attribute__((may_alias)) LightMaterialState {
    void* volatile platformData;
    unsigned char unk_04[8];
    unsigned volatile nameHash;
    unsigned char unk_10[0x40];
    unsigned volatile firstState;
    unsigned volatile secondState;
};
static_assert(offsetof(LightMaterialState, platformData) == 0);
static_assert(offsetof(LightMaterialState, nameHash) == 0x0c);
static_assert(offsetof(LightMaterialState, firstState) == 0x50);
static_assert(offsetof(LightMaterialState, secondState) == 0x54);

class LightMaterial final {
public:
    static LightMaterialState* Default();
    static void Initialize(LightMaterialState& material);
    static void Update(LightMaterialState& material);
};

}  // namespace nfs::render
