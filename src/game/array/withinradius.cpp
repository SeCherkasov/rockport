#include "game/array/model_range.h"
#include "game/car/physics/vehicle_registries.h"
#include "game/sim/model_removal_policy.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// 0x006F3560 -- 169 bytes, cdecl (plain `ret`), two stack words: a point of
// three floats and a distance. Every item of the array at 0x0092D938 that
// stands within that distance of the point is told twice.
//
//   0x0092D93C  the elements
//   0x0092D944  how many
//
// The distance is squared once, before the walk, and put back over the slot
// the argument came in on (0x006F357C writes [esp+0x4C], which is the second
// argument's own place); the comparison at 0x006F35CD reads it back from
// there. Squaring it rounds it, and the sum it is compared against is never
// stored at all -- so the comparison is a rounded number against an eighty-bit
// one, and that is why only one of the two is a `float` here.
//
// The end of the walk is worked out again at the bottom of every turn
// (0x006F35EC and 0x006F35F2) while the pointer walking it is not: the two
// calls made on an item may add to the array or take from it, and the original
// notices the new count but keeps its place. That is written out as it stands.
//
// The model-removal policy consumes the item and answers a byte. This typed
// call uses its cdecl API; the native 0x006F34E0 EAX entry remains available.
//
// Slot 15 of the item's table is handed the whole of this function's local
// block -- `sub esp,0x40` reserves it and 0x006F359F takes its base -- and the
// three floats read back out of it afterwards lie at +0x30, +0x34 and +0x38,
// which is where the place would be in a four-by-four. The block is kept at
// its full sixty-four bytes here for that reason: what the slot writes into it
// past those three is not ours to shorten.
//
// The comparison at 0x006F35D7 is `test ah,0x5` with `jp`, which takes
// greater, equal and unordered away together: `!(gap < reach)` skips, so what
// is written here is the plain `gap < reach`, which in C++ is false on a NaN
// in the same way.

namespace nfs::array {
namespace {

template <class T>
inline T& Global(unsigned address) {
    return *::nfs::OpaqueAt<T>(address);
}

using PlaceFn = void NFS_THISCALL(void* self, float* frame);
using TellFn = void NFS_THISCALL(void* self);

template <class Fn>
inline Fn* Slot(void* object, unsigned index) {
    return (*reinterpret_cast<Fn* const* const*>(object))[index];
}

struct WorldModels final : ModelRangeRegistry {
    void** Begin() override {
        return Global<void**>(NFS_AT(worldModelRegistry, __builtin_offsetof(::nfs::array::Array, data)));
    }
    void** End() override {
        return Begin() + Global<const int>(NFS_AT(worldModelRegistry, __builtin_offsetof(::nfs::array::Array, count)));
    }
    bool CanRemove(void* object) override { return sim::ModelRemovalPolicy::CanRemove(object); }
    void Frame(void* object, float (&frame)[16]) override { Slot<PlaceFn>(object, 15)(object, frame); }
    void Deactivate(void* object) override { Slot<TellFn>(object, 10)(object); }
    void Remove(void* object) override { Slot<TellFn>(object, 24)(object); }
};
} // namespace

void NIS_NukeSmackablesWithinRange(const float* point, float reach) {
    WorldModels registry;
    RemoveModelsWithinRange(point, reach, registry);
}
}  // namespace nfs::array

NFS_BIND_CODE(0x006f3560, nfs::array::NIS_NukeSmackablesWithinRange);
NFS_DIAGNOSTIC_CODE(0x006f3560, nfs::array::NIS_NukeSmackablesWithinRange);
