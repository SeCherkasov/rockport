#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/x87.h"
#include "game/audio/legacy/class_00899ac0.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::sweep13 {
}  // namespace nfs::sweep13



// Update, zEAXSound2.obj.

namespace nfs::audio {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// Copies a position: the word at `from` with a `mov`, the two floats after
// it through the coprocessor.
static void CopySpot_4e8420(void* to, const void* from) {
    unsigned word;
    __builtin_memcpy(&word, from, sizeof word);
    volatile float second = *reinterpret_cast<const float*>(
        static_cast<const char*>(from) + 0x4);
    volatile float third = *reinterpret_cast<const float*>(
        static_cast<const char*>(from) + 0x8);
    ::nfs::StoreWord<unsigned>(to, 0x0u, word);
    At<float>(to, 0x4u) = second;
    At<float>(to, 0x8u) = third;
}

using Reference4e8420Fn = void NFS_THISCALL(void* reference, void* target);
using Woosh4e8420Fn = void NFS_THISCALL(void* self, unsigned step);

// 0x004E8420, 108 bytes. Traffic woosh update: with the car [+0x14]+0x34
// in state 5 (+0x228) and a target +0x238, the world reference +0x60 is
// pointed at it (0x007869C0); when that resolves (+0x64), the target's
// position +0x30..+0x38 lands at +0x40 and the car's +0x50..+0x58 at
// +0x50. The woosh update 0x004E71C0 follows with the same step.
// Thiscall, `ret 0x4`.
void NFS_THISCALL Update_4e8420(void* self, unsigned step) {
    auto* const obj = static_cast<::nfs::audio::Class_00899AC0*>(self);
    void* const car = At<void*>(At<void*>(self, 0x14u), 0x34u);
    if (At<int>(car, 0x228u) == 5 && At<void*>(car, 0x238u) != nullptr) {
        ::nfs::CodeAt<Reference4e8420Fn>(0x007869c0u)(
            static_cast<char*>(self) + 0x60, At<void*>(car, 0x238u));
        void* const target = obj->connection.record;
        if (target != nullptr) {
            CopySpot_4e8420(static_cast<char*>(self) + 0x40,
                            static_cast<char*>(target) + 0x30);
            CopySpot_4e8420(
                static_cast<char*>(self) + 0x50,
                static_cast<char*>(At<void*>(At<void*>(self, 0x14u), 0x34u)) +
                    0x50);
        }
    }
    ::nfs::CodeAt<Woosh4e8420Fn>(0x004e71c0u)(self, step);
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x004e8420, nfs::audio::Update_4e8420);
NFS_DIAGNOSTIC_CODE(0x004e8420, nfs::audio::Update_4e8420);
