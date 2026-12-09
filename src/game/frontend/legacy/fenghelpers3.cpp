#include "game/memory/runtime_memory.h"
#include "game/memory/scalar_deleting_storage.h"
#include "game/array/element_lifetime.h"
#include "game/frontend/storage/owning_list.h"
#include "game/frontend/storage/multi_pool.h"
#include "game/frontend/scripts/fekeytrack.h"

#include "game/frontend/text/fewidestring.h"
#include "game/frontend/widgets/feobject.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/frontend/original_data/objects.h"

namespace nfs::frontend {
void FEInterpNone(void* self, int key, void* out);
using FEInterpNoneFn = void (void* self, int key, void* out);
}  // namespace nfs::frontend
namespace nfs::math {
void SampleTrack_5b9d10(void* track, int time, void* result);
using SampleTrack_5b9d10Fn = void (void* track, int time, void* result);
}  // namespace nfs::math

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
void NFS_THISCALL SetCount_5bb370(void* self, unsigned count);
void* NFS_THISCALL Assign_5bb260(void* self, const void* other);
}  // namespace nfs::frontend
// Assign, AssignCell, Construct, ConstructKindFour and others, zFEng.obj.

namespace nfs::frontend {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

}  // namespace nfs::frontend

namespace nfs::frontend {
}  // namespace nfs::frontend

namespace nfs::frontend {

}  // namespace nfs::frontend

namespace nfs::frontend {


}  // namespace nfs::frontend

namespace nfs::frontend {
namespace {
using ThisFn_59b2a0 = void NFS_THISCALL(void* self);

}  // namespace

}  // namespace nfs::frontend

namespace nfs::frontend {
// 0x005BE390, 65 bytes. Empties an FEng list: the array at +0x24 (0x1C
// bytes an element, the count in the word before it) is destroyed by the
// vector destructor iterator (0x007C8F50, stdcall, destructor 0x005BA980)
// and its block, from the count word, freed (0x00652B10, cdecl); then
// +0x24, +0x0, +0x1C and +0x18 are cleared, byte +0x20 cleared and byte
// +0x14 set. Thiscall, bare `ret`.
using Empty5be390DtorFn = void NFS_STDCALL(void* block, unsigned size,
                                           int count, void* destructor);

void NFS_THISCALL Empty_5be390(void* self) {
    unsigned char* const items = At<unsigned char*>(self, 0x24);
    if (items != nullptr) {
        unsigned char* const head = items - 4;
        ::nfs::array::DestroyElements(
            items, 0x1cu, At<int>(head, 0x0),
            reinterpret_cast<::nfs::array::ElementLifetimeCallback*>(CodeAddress<void*>(0x005ba980u)));
        ::nfs::memory::runtime::Release(head);
    }
    At<void*>(self, 0x24) = nullptr;
    At<unsigned>(self, 0x0) = 0u;
    At<unsigned>(self, 0x1c) = 0u;
    At<unsigned>(self, 0x18) = 0u;
    At<unsigned char>(self, 0x20) = 0u;
    At<unsigned char>(self, 0x14) = 1u;
}

}  // namespace nfs::frontend

namespace nfs::frontend {
// 0x005BE3E0, 83 bytes. Assigns a string to one cell of a keyed column:
// the column whose key (+0x14 of the 0x1C-byte entries at +0x24, counted
// at +0x18, unsigned) matches has its cell of the given index (8 bytes
// each, from the base at +0x18 of the entry) assigned through 0x005BCCD0
// (thiscall, `ret 0x4`). The original also rejects a found index of -1,
// which the bounded walk cannot produce. thiscall, `ret 0xc`, answers in
// al whether the column was found.
bool NFS_THISCALL AssignCell_5be3e0(void* self, unsigned key, int index,
                                    const void* source) {
    const unsigned count = At<unsigned>(self, 0x18);
    unsigned char* const entries = At<unsigned char*>(self, 0x24);
    for (unsigned at = 0; at < count; ++at) {
        unsigned char* const entry = entries + at * 0x1cu;
        if (At<unsigned>(entry, 0x14) == key) {
            reinterpret_cast<::nfs::frontend::FEWideString*>(
                At<unsigned char*>(entry, 0x18) + index * 8)->AssignHolder(
                    static_cast<const unsigned short* const*>(source));
            return true;
        }
    }
    return false;
}

}  // namespace nfs::frontend

namespace nfs::frontend {
// 0x005BE4C0, 74 bytes. FEMessageResponse assignment: the word at +0xC is
// copied, the response count set from the other's +0x10 (SetCount,
// 0x005BB370, thiscall, `ret 0x4`), and each of the count (+0x10, re-read
// every turn, unsigned) twelve-byte responses at +0x14 assigned from the
// other's (FEResponse::operator=, 0x005BB260, thiscall, `ret 0x4`).
// Answers this. Thiscall, `ret 0x4`.
using Count5be4c0Fn = void NFS_THISCALL(void* self, unsigned count);
using Assign5be4c0Fn = void* NFS_THISCALL(void* self, const void* other);

void* NFS_THISCALL Assign_5be4c0(void* self, void* other) {
    At<unsigned>(self, 0xc) = At<unsigned>(other, 0xc);
    ::nfs::Named<Count5be4c0Fn>(&::nfs::frontend::SetCount_5bb370)(self, At<unsigned>(other, 0x10));
    for (unsigned i = 0, offset = 0; i < At<unsigned>(self, 0x10);
         ++i, offset += 0xc) {
        ::nfs::Named<Assign5be4c0Fn>(&::nfs::frontend::Assign_5bb260)(
            At<unsigned char*>(self, 0x14) + offset,
            At<unsigned char*>(other, 0x14) + offset);
    }
    return self;
}

}  // namespace nfs::frontend

namespace nfs::frontend {
// 0x005BEC30, 51 bytes. Replaces the block at +0x2C with a fresh one of
// the argument's size from the front-end multipool (0x0091DD1C):
// FEMultiPool::Free (0x005B2B60) and Alloc (0x005BCB70), both thiscall
// with `ret 0x4`; the size goes to +0x30. thiscall, `ret 0x4`.

void NFS_THISCALL Reallocate_5bec30(void* self, unsigned size) {
    auto* const pool = reinterpret_cast<FEMultiPool*>(NFS_AT(bss_0091DD1C));
    FEMultiPool::Release(pool, At<void*>(self, 0x2c));
    At<void*>(self, 0x2c) = nullptr;
    void* const block = FEMultiPool::Allocate(
        reinterpret_cast<FEMultiPool*>(NFS_AT(bss_0091DD1C)), size);
    At<unsigned>(self, 0x30) = size;
    At<void*>(self, 0x2c) = block;
}

}  // namespace nfs::frontend

namespace nfs::frontend {
// 0x005BF2D0, 99 bytes. Walks the this+0x1C tracks (count re-read every
// turn, unsigned) of 0x38 bytes each from +0x20 of the first argument,
// against the results of 0x38 bytes from this+0x20 at +0x18: kind byte +0x02
// of the track 0 goes to FEInterpNone (0x005B5840), kinds 1 and 3 to
// 0x005B9D10, other kinds are passed over. Both are cdecl, (track, time,
// result). thiscall, `ret 0x8`.
using Interp5bf2d0Fn = void(void* track, int time, void* result);

void NFS_THISCALL Sample_5bf2d0(void* self, void* source, int time) {
    unsigned char* track = At<unsigned char*>(source, 0x20);
    unsigned char* result = At<unsigned char*>(self, 0x20) + 0x18;
    for (unsigned index = 0; index < At<unsigned>(self, 0x1c); ++index) {
        switch (track[2]) {
        case 0:
            ::nfs::Named<::nfs::frontend::FEInterpNoneFn>(&::nfs::frontend::FEInterpNone)(track, time, result);
            break;
        case 1:
        case 3:
            ::nfs::Named<::nfs::math::SampleTrack_5b9d10Fn>(&::nfs::math::SampleTrack_5b9d10)(track, time, result);
            break;
        default:
            break;
        }
        track += 0x38;
        result += 0x38;
    }
}

}  // namespace nfs::frontend

namespace nfs::frontend {

}  // namespace nfs::frontend

namespace nfs::frontend {
namespace {

}  // namespace

// 0x005BF5C0, 95 bytes. Destructor body: the member at +0x14 takes the
// vtable 0x008A2C18 and is cleared by 0x005B3B20, the object takes
// 0x008A2C2C, the block at +0x0C is freed through 0x00652B10 (cdecl) when
// there is one, and the base vtable 0x008A2C14 goes last. The EH frame only
// unwinds. thiscall, no stack words, `ret`.

void NFS_THISCALL Destroy_5bf5c0(void* self) {
    unsigned char* const member = static_cast<unsigned char*>(self) + 0x14;
    At<unsigned>(member, 0x0) = NFS_AT(rdata_008A2C14, 0x4);
    ::nfs::frontend::FEOwningList::Clear(
        reinterpret_cast<::nfs::frontend::FEOwningList*>(member));
    void* const block = At<void*>(self, 0xc);
    At<unsigned>(self, 0x0) = NFS_AT(rdata_008A2C14, 0x18);
    if (block != nullptr) {
        ::nfs::memory::runtime::Release(block);
    }
    At<unsigned>(self, 0x0) = NFS_AT(rdata_008A2C14);
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x005be390, nfs::frontend::Empty_5be390);
NFS_DIAGNOSTIC_CODE(0x005be390, nfs::frontend::Empty_5be390);
NFS_BIND_CODE(0x005be3e0, nfs::frontend::AssignCell_5be3e0);
NFS_DIAGNOSTIC_CODE(0x005be3e0, nfs::frontend::AssignCell_5be3e0);
NFS_BIND_CODE(0x005be4c0, nfs::frontend::Assign_5be4c0);
NFS_DIAGNOSTIC_CODE(0x005be4c0, nfs::frontend::Assign_5be4c0);
NFS_BIND_CODE(0x005bec30, nfs::frontend::Reallocate_5bec30);
NFS_DIAGNOSTIC_CODE(0x005bec30, nfs::frontend::Reallocate_5bec30);
NFS_BIND_CODE(0x005bf2d0, nfs::frontend::Sample_5bf2d0);
NFS_DIAGNOSTIC_CODE(0x005bf2d0, nfs::frontend::Sample_5bf2d0);
NFS_BIND_CODE(0x005bf5c0, nfs::frontend::Destroy_5bf5c0);
NFS_DIAGNOSTIC_CODE(0x005bf5c0, nfs::frontend::Destroy_5bf5c0);
NFS_BIND_CODE(0x005bf5a0,
            nfs::memory::DeleteOwnedStorage<0x005bf5a0,
                &nfs::frontend::Destroy_5bf5c0>);
NFS_DIAGNOSTIC_CODE(0x005bf5a0,
            nfs::memory::DeleteOwnedStorage<0x005bf5a0,
                &nfs::frontend::Destroy_5bf5c0>);
