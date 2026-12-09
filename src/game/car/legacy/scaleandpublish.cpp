#include "core/hook.h"
#include "core/original.h"
#include "game/car/suspension/suspensiontrailer.h"

// ScaleAndPublish, zPhysicsBehaviors.obj.

namespace nfs::car {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

// A real vtable: the object's first word is the table, and the object goes in
// ecx.
template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    void* const* const table = *reinterpret_cast<void* const* const*>(object);
    return reinterpret_cast<Fn*>(table[offset / 4]);
}
using TakeVectorSlotFn = void NFS_THISCALL(void* object, const float* vector);

}  // namespace

// 0x0069EE20 and 0x0069FFD0, 103 bytes each, thiscall, one stack argument,
// `ret 0x4`. The two bodies are byte-for-byte the same but for one operand --
// the holder they end up talking to, this+0xE0 against this+0xCC -- so they
// are one template here and two instantiations below.
//
// What the body does is turn three numbers of the argument into a vector
// scaled by the negated product of [this+0xC0]+0x70 and the argument's own
// +0xBC, and hand that vector to the holder's slot 0x8C.
//
// The scale is produced twice over, and that is not an accident of reading:
// the original stores it with `fst` (0x0069EE4D), not `fstp`, so the value
// stays on the register stack at full width for the FIRST product
// (`fmul st,st(1)`) and is read back out of memory, rounded to four bytes,
// for the other two (`fmul [esp+0x14]`). Written with one variable the three
// products would not be the three products the original computes; hence the
// `long double` for the first and the volatile slot for the rest.
template <unsigned Holder>
void NFS_THISCALL ScaleAndPublish(void* self, void* source) {
    const long double wide =
        -(static_cast<long double>(At<float>(At<void*>(self, 0xc0), 0x70)) *
          At<float>(source, 0xbc));

    void* const holder = At<void*>(self, Holder);

    // `fst DWORD PTR [esp+0x10]`: the narrowing the original does, and the
    // only form that survives -O3.
    volatile float slot = static_cast<float>(wide);
    const float narrow = slot;

    float scaled[3];
    scaled[0] = static_cast<float>(
        wide * static_cast<long double>(At<float>(source, 0x50)));
    scaled[1] = At<float>(source, 0x54) * narrow;
    scaled[2] = At<float>(source, 0x58) * narrow;

    Slot<TakeVectorSlotFn>(holder, 0x8c)(holder, scaled);
}

void NFS_THISCALL SuspensionTrailer::PublishRideCorrectionEntry(SuspensionTrailer* self, void* source) {
    ScaleAndPublish<0xccu>(self, source);
}

}  // namespace nfs::car

NFS_BIND_CODE(0x0069ee20, nfs::car::ScaleAndPublish<0xe0u>);
NFS_DIAGNOSTIC_CODE(0x0069ee20, nfs::car::ScaleAndPublish<0xe0u>);
NFS_BIND_CODE(0x0069ffd0, nfs::car::SuspensionTrailer::PublishRideCorrectionEntry);
NFS_DIAGNOSTIC_CODE(0x0069ffd0, nfs::car::SuspensionTrailer::PublishRideCorrectionEntry);
