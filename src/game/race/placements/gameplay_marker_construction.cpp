#include "game/race/original_data/objects.h"
#include "game/race/placements/gameplay_marker.h"

#include "core/opaque.h"
#include "core/original.h"
#include "platform/runtime_cleanup.h"
#include "core/original_data/shared/objects.h"

namespace nfs::attrib {
void* DefaultValuePtr(unsigned);
void* NFS_THISCALL GetValuePtr(void*, unsigned, int);
}
namespace nfs::math {
void TransformVector_401670(const void*, const void*, void*);
void TurnRowsAboutSecondAxis(const void*, float, void*);
}

namespace nfs::race {
namespace {
template<class T> T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

const void* Attribute(attrib::CollectionHandle* handle, unsigned key, unsigned size) {
    const void* value = attrib::GetValuePtr(handle, key, 0);
    return value != nullptr ? value : attrib::DefaultValuePtr(size);
}
}

void GameplayMarker::UnwindConstruction(void* payload) {
    auto& construction = *static_cast<Construction*>(payload);
    if (construction.stage >= 0) {
        construction.stage = -1;
        construction.marker->object.Destroy();
    }
}

void GameplayMarker::ConstructPlacement(void* payload) {
    auto& construction = *static_cast<Construction*>(payload);
    auto* const marker = construction.marker;
    marker->object.Initialize(construction.description, static_cast<unsigned>(kKind));
    construction.stage = 0;
    static_cast<volatile GameplayObject*>(&marker->object)->vtable = NFS_AT(gameplayObjectInterfaceTables,
        __builtin_offsetof(::nfs::copy::GameplayObjectInterfaceTables, marker));
    const void* const source = Attribute(&marker->object.attributes, 0x9f743a0e, 12);
    unsigned direction[3] = {0, 0, 0x3f800000};
    unsigned matrix[16] = {0x3f800000, 0, 0, 0, 0, 0x3f800000, 0, 0,
                           0, 0, 0x3f800000, 0, 0, 0, 0, 0x3f800000};
    const auto* const angle = static_cast<const float*>(
        Attribute(&marker->object.attributes, 0x5a6a57c6, 4));
    volatile float roundedTurns = *angle * NFS_OBJ(rdata_008A3874);
    math::TurnRowsAboutSecondAxis(matrix, roundedTurns, matrix);
    math::TransformVector_401670(direction, matrix, direction);

    // Stage all three source words before publishing any position word. The
    // attribute's storage may overlap the output; only its second word is x87.
    const auto* const words = static_cast<const volatile unsigned*>(source);
    long double second;
    __asm__ volatile("flds %1" : "=t"(second)
                     : "m"(static_cast<const float*>(source)[1]) : "memory");
    const unsigned third = words[2];
    const unsigned first = words[0];
    unsigned negated;
    __asm__ volatile("fchs\n\tfstps %0"
                     : "=m"(negated) : "t"(second) : "st", "memory");
    auto& target = *static_cast<volatile GameplayMarker*>(marker);
    target.position.x = negated;
    target.position.y = third;
    target.position.z = first;
    target.direction.x = direction[0];
    target.direction.y = direction[1];
    target.direction.z = direction[2];
    // Keep the registered base alive after the constructor cleanup returns.
    construction.stage = -1;
}

GameplayMarker* GameplayMarker::Initialize(const unsigned* description) {
    Construction construction{this, description, -1};
    platform::RunWithRuntimeCleanup(ConstructPlacement, UnwindConstruction, &construction);
    return this;
}

}  // namespace nfs::race
