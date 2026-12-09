#include "game/world/legacy/debug_world_activity.h"
#include "game/world/legacy/palette_quantizer_state.h"
#include "game/car/render/car_skin_composite_cache.h"
#include "game/net/link/reporting_runtime.h"
#include "game/memory/runtime_memory.h"
#include "game/string/shared_string_pool.h"
#include "game/render/particles/emittergroup.h"
#include "game/net/legacy/onlinemanager.h"
#include "game/frontend/online/onlineracer.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/attrib/instances/attrib.h"
#include "game/memory/allocation/heap.h"
#include "game/string/string.h"
#include "core/original_data/shared/objects.h"
#include "game/world/original_data/objects.h"

#include "game/attrib/instances/attrib.h"

namespace nfs::render {
using ClearPair_4ff180Fn = unsigned NFS_THISCALL(void* self);;
}  // namespace nfs::render

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.


// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::math {
void CopyMatrix4x4_444fe0(void* destination, const void* source);
void CrossIntoFirst(float* result, const float* left, const float* right);
}  // namespace nfs::math
namespace nfs::stl {
void* NFS_THISCALL SortedFindValue8(void* self, unsigned key);
}  // namespace nfs::stl
namespace nfs::sweep13 {
}  // namespace nfs::sweep13
namespace nfs::sweep19 {
}  // namespace nfs::sweep19
namespace nfs::world {
}  // namespace nfs::world



// Construct, Cross, Delete, Destroy and others, zWorld.obj.

namespace nfs::sweep41 {

// 0x0073BF20, cdecl, four arguments. The same four-way distance as the body
// above, but over the whole table and with two answers rather than one.
//
// The first answer is the plainly nearest record, and it is not returned: it
// is the record whose two counters are adjusted at the end. The second, which
// is what comes back, is the nearest record after each one's distance has
// been reduced by its own standing credit at 0x009AEE70 shifted down twelve.
// That is what keeps the same record from winning every call.
//
// Every record ages on every pass: a thousand-and-twenty-fourth of its debt
// at 0x009AEA70 moves across into the credit, shifted back up ten. The winner
// then pays 0x40 into the debt and loses 0x10000 of credit.
int contest(int first, int second, int third, int fourth) {
    using ::nfs::world::PaletteQuantizerState;
    volatile unsigned* const debts = PaletteQuantizerState::DebtWords();
    volatile unsigned* const credits = PaletteQuantizerState::CreditWords();
    const auto* const countCell = ::nfs::OpaqueAt<const volatile int>(
        PaletteQuantizerState::CountAddress());
    int bestDistance = 0x7fffffff;
    int bestIndex = -1;
    int secondIndex = -1;
    int bound = 0x7fffffff;

    int count = *countCell;
    if (count > 0) {
        int index = 0;
        do {
            const int* const record = ::nfs::OpaqueAt<int>(
                PaletteQuantizerState::Address(PaletteQuantizerState::Third) +
                static_cast<unsigned>(index) * PaletteQuantizerState::kWordsPerRow * sizeof(int));
            int distance = record[-2] - first;
            if (distance < 0) {
                distance = -distance;
            }
            int term = record[-1] - second;
            if (term < 0) {
                term = -term;
            }
            distance += term;
            term = record[0] - third;
            if (term < 0) {
                term = -term;
            }
            distance += term;
            term = record[1] - fourth;
            if (term < 0) {
                term = -term;
            }
            distance += term;
            if (distance < bestDistance) {
                bestDistance = distance;
                bestIndex = index;
            }

            const int credit = static_cast<int>(credits[index]);
            distance -= credit >> 12;
            if (distance < bound) {
                bound = distance;
                secondIndex = index;
            }

            const int debt = static_cast<int>(debts[index]);
            const int moved = debt >> 10;
            credits[index] = static_cast<unsigned>(credit) + (static_cast<unsigned>(moved) << 10);
            count = *countCell;
            debts[index] = static_cast<unsigned>(debt) - static_cast<unsigned>(moved);
            ++index;
        } while (index < count);
    }

    volatile unsigned* winnerDebt;
    volatile unsigned* winnerCredit;
    if (bestIndex >= 0) {
        winnerDebt = &debts[bestIndex];
        winnerCredit = &credits[bestIndex];
    } else {
        // Stock index -1 updates the last car cache field and the last debt word.
        winnerDebt = &::nfs::car::CarSkinCompositeCache::LastLayerCountCell();
        winnerCredit = &debts[PaletteQuantizerState::kRows - 1];
    }
    const unsigned debt = *winnerDebt;
    const unsigned credit = *winnerCredit;
    *winnerDebt = debt + 0x40u;
    *winnerCredit = credit - 0x10000u;
    return secondIndex;
}

}  // namespace nfs::sweep41

namespace nfs::world {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}



}  // namespace

// 0x0073DDA0, 174 bytes. Destructor body: the blocks at +0x1C0, +0x1C4,
// +0x1C8, +0x1D4, +0x1CC and +0x1D0, in that order, are freed (0x00652B00),
// then the attribute instances at +0x1AC, +0x198 and +0x184 destroyed
// (0x0045A430). The EH frame only unwinds. Thiscall, `ret`.
void NFS_THISCALL Destroy_73dda0(void* self) {
    unsigned char* const at = static_cast<unsigned char*>(self);
    ::nfs::memory::runtime::Release(At<void*>(at, 0x1c0));
    ::nfs::memory::runtime::Release(At<void*>(at, 0x1c4));
    ::nfs::memory::runtime::Release(At<void*>(at, 0x1c8));
    ::nfs::memory::runtime::Release(At<void*>(at, 0x1d4));
    ::nfs::memory::runtime::Release(At<void*>(at, 0x1cc));
    ::nfs::memory::runtime::Release(At<void*>(at, 0x1d0));
    ::nfs::attrib::HandleRelease(reinterpret_cast<::nfs::attrib::CollectionHandle*>(at + 0x1ac));
    ::nfs::attrib::HandleRelease(reinterpret_cast<::nfs::attrib::CollectionHandle*>(at + 0x198));
    ::nfs::attrib::HandleRelease(reinterpret_cast<::nfs::attrib::CollectionHandle*>(at + 0x184));
}

}  // namespace nfs::world

namespace nfs::world {
// 0x00740240, 57 bytes. Cross product into a local (bCross 0x0045F7C0,
// cdecl, three words: out, left, right) copied into the result: the first
// word through the coprocessor (`fld`/`fstp` at 0x0074025B), the other
// two by `mov`. Cdecl, bare `ret`.
using Cross740240Fn = void(float* out, const float* left,
                           const float* right);

void Cross_740240(float* out, const float* left, const float* right) {
    float local[3];
    ::nfs::Named<Cross740240Fn>(&::nfs::math::CrossIntoFirst)(local, left, right);
    out[0] = local[0];
    At<unsigned>(out, 0x4) = At<unsigned>(local, 0x4);
    At<unsigned>(out, 0x8) = At<unsigned>(local, 0x8);
}

}  // namespace nfs::world

namespace nfs::world {
namespace {
template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(*static_cast<void**>(object), offset);
}

}  // namespace

// 0x00740790, 45 bytes. When the COM list of the object (+0x4) holds the
// interface 0x00620FE0 (_IList::Find 0x005D59F0, thiscall, `ret 0x4`) and
// its slot 0x14 (thiscall, one word) answers true for 4, tail-jumps to
// the object's slot 0x60 (thiscall, no words); 0 otherwise. Cdecl, bare
// `ret`.
using Forward740790FindFn = void* NFS_THISCALL(void* list, unsigned key);
using Forward740790TestFn = bool NFS_THISCALL(void* self, unsigned what);
using Forward740790CallFn = unsigned NFS_THISCALL(void* self);

unsigned Forward_740790(void* object) {
    void* const iface = ::nfs::Named<Forward740790FindFn>(&::nfs::stl::SortedFindValue8)(
        At<void*>(object, 0x4), CodeAddress(0x00620fe0u));
    if (iface == nullptr) {
        return 0;
    }
    if (!Slot<Forward740790TestFn>(iface, 0x14)(iface, 4)) {
        return 0;
    }
    return Slot<Forward740790CallFn>(object, 0x60)(object);
}

}  // namespace nfs::world

// zWorld.obj: a snapshot record of a simulable for extrapolation.

namespace nfs::world {
namespace {
template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}


}  // namespace


}  // namespace nfs::world

namespace nfs::world {
// 0x00740F50, 69 bytes. Clears +0xF94 and the byte +0xF9C; in between,
// the interface 0x004040E0 of the argument's list (+0x4; _IList::Find
// 0x005D59F0, thiscall, `ret 0x4`) whose slot +0x38 answers 1 is sent 2
// through its slot +0x34. thiscall, `ret 0x4`.
using Reset740f50FindFn = void* NFS_THISCALL(void* list, unsigned id);
using Reset740f50StateFn = int NFS_THISCALL(void* self);
using Reset740f50SetFn = void NFS_THISCALL(void* self, unsigned value);

void NFS_THISCALL Reset_740f50(void* self, void* owner) {
    At<unsigned>(self, 0xf94) = 0;
    void* const found = ::nfs::Named<Reset740f50FindFn>(&::nfs::stl::SortedFindValue8)(
        At<void*>(owner, 0x4), CodeAddress(0x004040e0u));
    if (found != nullptr &&
        Slot<Reset740f50StateFn>(found, 0x38)(found) == 1) {
        Slot<Reset740f50SetFn>(found, 0x34)(found, 2);
    }
    static_cast<::nfs::frontend::OnlineRacer*>(self)->field_f9c = 0;
}

}  // namespace nfs::world

namespace nfs::world {
// 0x007412B0, 30 bytes. The byte at +0x111 is set when the field of
// 0x0078C2A0 on the singleton of 0x0079F090 is above zero (signed `setg`).
// eax still holds that field on return. thiscall with no stack words,
// `ret`.
using Update7412b0SingletonFn = void*();
using Update7412b0FieldFn = unsigned NFS_THISCALL(void* self);

unsigned NFS_THISCALL Update_7412b0(void* self) {
    void* const singleton = ::nfs::net::ReportingRuntime::Global();
    const unsigned value =
        ::nfs::net::ReportingRuntime::PeerCount(singleton);
    static_cast<::nfs::net::OnlineManager*>(self)->field_111 =
        static_cast<int>(value) > 0 ? 1 : 0;
    return value;
}

}  // namespace nfs::world

namespace nfs::world {
// 0x00741F00, 32 bytes. Deleting destructor with an empty body: the flag
// byte at 0x009B0904 is cleared, the object is freed through 0x00652B00
// (cdecl, one word) when bit 0 of the argument is set, and `this` is the
// answer. thiscall, `ret 0x4`.

void* NFS_THISCALL Delete_741f00(void* self, unsigned flags) {
    NFS_OBJ(debugWorldActivity, .active) = 0;
    if ((flags & 0x1u) != 0) {
        ::nfs::memory::runtime::Release(self);
    }
    return self;
}

}  // namespace nfs::world

namespace nfs::world {
// 0x00744910, 34 bytes. The matrix argument is copied into +0x10 by
// 0x00444FE0 (cdecl: destination, then source), +0x50 and +0x54 are
// cleared and `this` is the answer. thiscall, `ret 0x4`.
using Construct744910CopyFn = void(void* destination, const void* source);

void* NFS_THISCALL Construct_744910(void* self, const void* matrix) {
    ::nfs::Named<Construct744910CopyFn>(&::nfs::math::CopyMatrix4x4_444fe0)(
        static_cast<unsigned char*>(self) + 0x10, matrix);
    At<unsigned>(self, 0x50) = 0u;
    At<unsigned>(self, 0x54) = 0u;
    return self;
}

}  // namespace nfs::world






namespace nfs::world {
// 0x00748320, 40 bytes. Constructor: the name at +0x8 from the shared
// string pool (bAllocateSharedString 0x00461970, cdecl), then +0xC and
// +0x10 zeroed, the word +0x14 and the byte +0x16 too. thiscall, `ret
// 0x4`, this in eax.
void* NFS_THISCALL Construct_748320(void* self, const char* name) {
    At<void*>(self, 0x8) = ::nfs::str::SharedStringPool::Current().Allocate(name);
    At<unsigned>(self, 0xc) = 0;
    At<unsigned>(self, 0x10) = 0;
    At<unsigned short>(self, 0x14) = 0;
    At<unsigned char>(self, 0x16) = 0;
    return self;
}

}  // namespace nfs::world

NFS_BIND_CODE(0x0073bf20, nfs::sweep41::contest);
NFS_DIAGNOSTIC_CODE(0x0073bf20, nfs::sweep41::contest);
NFS_BIND_CODE(0x0073dda0, nfs::world::Destroy_73dda0);
NFS_DIAGNOSTIC_CODE(0x0073dda0, nfs::world::Destroy_73dda0);
NFS_BIND_CODE(0x00740240, nfs::world::Cross_740240);
NFS_DIAGNOSTIC_CODE(0x00740240, nfs::world::Cross_740240);
NFS_BIND_CODE(0x00740790, nfs::world::Forward_740790);
NFS_DIAGNOSTIC_CODE(0x00740790, nfs::world::Forward_740790);
NFS_BIND_CODE(0x00740f50, nfs::world::Reset_740f50);
NFS_DIAGNOSTIC_CODE(0x00740f50, nfs::world::Reset_740f50);
NFS_BIND_CODE(0x007412b0, nfs::world::Update_7412b0);
NFS_DIAGNOSTIC_CODE(0x007412b0, nfs::world::Update_7412b0);
NFS_BIND_CODE(0x00741f00, nfs::world::Delete_741f00);
NFS_DIAGNOSTIC_CODE(0x00741f00, nfs::world::Delete_741f00);
NFS_BIND_CODE(0x00744910, nfs::world::Construct_744910);
NFS_DIAGNOSTIC_CODE(0x00744910, nfs::world::Construct_744910);
NFS_BIND_CODE(0x00748320, nfs::world::Construct_748320);
NFS_DIAGNOSTIC_CODE(0x00748320, nfs::world::Construct_748320);
