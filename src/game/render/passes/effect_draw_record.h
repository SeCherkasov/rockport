#pragma once
#include <cstddef>

namespace nfs::render {

// Shared record layout consumed by the indexed and immediate effect paths.
struct __attribute__((may_alias)) EffectDrawRecord {
    void* volatile geometry;                  // 00
    unsigned volatile kind;                   // 04: zero selects an indexed mesh
    void* volatile material;                  // 08: pointer to the material pointer
    unsigned volatile flags;                  // 0C
    void* volatile shader;                    // 10
    unsigned volatile binding14;
    unsigned volatile binding18;
    unsigned volatile renderFlags;            // 1C
    void* volatile meshBinding;                // 20
    unsigned parameters[6];           // 24
    unsigned volatile techniqueIndex;         // 3C
    unsigned volatile unknown40;

    unsigned Configure(void* geometry, int kind, void* material, unsigned flags,
        void* shader, void* transform, void* binding14, void* binding18,
        void* attachment, void* const* textures, char sortFlag);
    void Submit();
};
static_assert(sizeof(EffectDrawRecord) == 0x44);
static_assert(offsetof(EffectDrawRecord, shader) == 0x10);
static_assert(offsetof(EffectDrawRecord, parameters) == 0x24);
static_assert(offsetof(EffectDrawRecord, techniqueIndex) == 0x3c);

}  // namespace nfs::render
