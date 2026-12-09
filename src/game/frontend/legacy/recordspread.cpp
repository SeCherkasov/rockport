#include "game/race/status/race_publication.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/preserve.h"
#include "game/frontend/screens/postraceresultsscreen.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
void NFS_THISCALL AddLine_5961d0(void* self, unsigned first, unsigned second);
}  // namespace nfs::frontend
namespace nfs::sweep09 {
long double NFS_THISCALL BlendByFlag_5ddec0(void* self);
}  // namespace nfs::sweep09



// RecordSpread, zFe2.obj.

namespace nfs::frontend {
namespace {

template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// 0x005DBED0 -- three instructions: `mov eax,[esp+4]; imul eax,0x194;
// lea eax,[eax+ecx+0x18]; ret 4`. thiscall, one stack argument; the stride of
// the table is 0x194 and the array starts at +0x18.
using EntryAtFn = void* NFS_THISCALL(void* table, int index);
// 0x005DDEC0 -- thiscall, no stack arguments, bare `ret`, answer on the
// register stack at full width. The first of the two calls is narrowed by
// `fstp DWORD PTR [esp+0xc]` at 0x00596B65; the second is not, and goes
// straight into `fsub DWORD PTR [esp+0xc]` at 0x00596B7A.
using HeightFn = long double NFS_THISCALL(void* node);
// 0x005963A0 and 0x005961D0 -- thiscall, two stack arguments, `ret 8`; both
// read ecx as `this` with `mov esi,ecx` behind their own SEH frames.
using SetValueFn = void NFS_THISCALL(void* slot, float value, unsigned key);
using ClearValueFn = void NFS_THISCALL(void* slot, unsigned key, unsigned value);

}  // namespace

// 0x00596B20 -- record how far apart two table entries stand. thiscall, no
// stack arguments, bare `ret`. The `push ecx` at the top is a four-byte stack
// slot, not an argument: the original stores a float into it later.
//
// +0x1D4 and +0x1D0 are indices into the table at 0x0091E000, whose entries are
// 0x194 bytes apart. When the second index is negative, or the same as the
// first, there is nothing to measure and the slot is cleared instead.
//
// Otherwise the value is the absolute difference of the two heights at +0x14C,
// and the slot it goes into is 24 bytes per index from +0x2C -- `lea` by three
// and then by eight. The index is re-read from +0x1D4 after both calls, which
// is what the original does.
void NFS_THISCALL RecordSpread_596b20(void* self) {
    auto* const obj = static_cast<PostRaceResultsScreen*>(self);
    void* const table = Global<void*>(::nfs::race::PublishedRaceStatus::Address());
    void* const first =
        ::nfs::CodeAt<EntryAtFn>(0x005dbed0u)(table, At<int>(self, 0x1d4));

    const int other = obj->field_1d0;
    if (other >= 0 && other != At<int>(self, 0x1d4)) {
        void* const second = ::nfs::CodeAt<EntryAtFn>(0x005dbed0u)(
            Global<void*>(::nfs::race::PublishedRaceStatus::Address()), other);

        const float a = static_cast<float>(::nfs::Named<HeightFn>(&::nfs::sweep09::BlendByFlag_5ddec0)(static_cast<unsigned char*>(first) + 0x14c));
        const long double b = ::nfs::Named<HeightFn>(&::nfs::sweep09::BlendByFlag_5ddec0)(
            static_cast<unsigned char*>(second) + 0x14c);

        const int index = At<int>(self, 0x1d4);
        ::nfs::CodeAt<SetValueFn>(0x005963a0u)(
            static_cast<unsigned char*>(self) + index * 24 + 0x2c,
            static_cast<float>(__builtin_fabsl(b - a)), 0xab44ed8bu);
        return;
    }

    const int index = At<int>(self, 0x1d4);
    ::nfs::Named<ClearValueFn>(&::nfs::frontend::AddLine_5961d0)(
        static_cast<unsigned char*>(self) + index * 24 + 0x2c, 0xab44ed8bu,
        0x0fc1bf40u);
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x00596b20, nfs::frontend::RecordSpread_596b20);
NFS_DIAGNOSTIC_CODE(0x00596b20, nfs::frontend::RecordSpread_596b20);
