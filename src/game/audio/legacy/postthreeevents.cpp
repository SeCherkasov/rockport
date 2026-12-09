#include "core/field.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/audio/vehicle/carsfx_dualginsueng.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::audio {
}  // namespace nfs::audio



// PostThreeEvents, zEAXSound2.obj.

namespace nfs::audio {
namespace {

template <class T>
inline T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
inline const T& At(const void* base, unsigned offset) {
    return *reinterpret_cast<const T*>(
        static_cast<const unsigned char*>(base) + offset);
}

}  // namespace

// 0x004E8A40, slot 6 of vtable_00899610. Posts three groups of four words to
// 0x004E52C0, which packs them together with a couple of fields of the object
// and hands the result to the queue at 0x00912270.
//
// The four words are not a structure passed by value in any sense the module
// has to reproduce: the original opens sixteen bytes with `sub esp,0x10` and
// stores the four by hand, which is what four ordinary arguments look like once
// they are in place. Four arguments are written here for that reason -- the
// stack the callee reads is byte for byte the same, and 0x004E52C0 reads its
// eight slots one at a time.
//
// Where the four come from is chosen by a flag: `[[self+0x18]+0x34]` picks the
// block at +0xD0 over the one at +0x48, and +8 of the chosen block holds the
// record. The three groups are the ones at +0x10, +0x20 and +0x00 of it, and
// the record is looked up again before each call because the original looks it
// up again -- 0x004E52C0 is free to have moved it.
void NFS_THISCALL PostThreeEvents_4e8a40(void* self) {
    auto* const engine = static_cast<::nfs::audio::CARSFX_DualGinsuEng*>(self);
    using PostFn =
        void NFS_THISCALL(void*, int, int, int, int, int, int, int, int);

    engine->field_2c = 1;

    {
        void* const holder = engine->field_18;
        void* const block = static_cast<unsigned char*>(holder) +
                            (At<int>(holder, 0x34) != 0 ? 0xd0 : 0x48);
        void* const record = At<void*>(block, 0x8);
        ::nfs::CodeAt<PostFn>(0x004e52c0u)(
            self, At<int>(record, 0x10), At<int>(record, 0x14),
            At<int>(record, 0x18), At<int>(record, 0x1c), 1, 0, -1, 1);
    }

    {
        void* const holder = engine->field_18;
        void* const block = static_cast<unsigned char*>(holder) +
                            (At<int>(holder, 0x34) != 0 ? 0xd0 : 0x48);
        void* const record = At<void*>(block, 0x8);
        ::nfs::CodeAt<PostFn>(0x004e52c0u)(
            self, At<int>(record, 0x20), At<int>(record, 0x24),
            At<int>(record, 0x28), At<int>(record, 0x2c), 1, 5, -1, 1);
    }

    {
        void* const holder = engine->field_18;
        void* const block = static_cast<unsigned char*>(holder) +
                            (At<int>(holder, 0x34) != 0 ? 0xd0 : 0x48);
        void* const record = At<void*>(block, 0x8);
        ::nfs::CodeAt<PostFn>(0x004e52c0u)(
            self, At<int>(record, 0x00), At<int>(record, 0x04),
            At<int>(record, 0x08), At<int>(record, 0x0c), 1, 5, -1, 1);
    }
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x004e8a40, nfs::audio::PostThreeEvents_4e8a40);
NFS_DIAGNOSTIC_CODE(0x004e8a40, nfs::audio::PostThreeEvents_4e8a40);
