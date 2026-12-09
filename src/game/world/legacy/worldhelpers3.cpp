#include "core/original_data/shared/early_shared_numeric_operands.h"
#include "game/world/legacy/debug_world_activity.h"
#include "game/car/original_data/car_resource_slots.h"
#include "game/ai/actions/registered_activity_tables.h"
#include "game/memory/pools/fast_memory.h"
#include "game/world/spatial/spacenode.h"
#include "game/memory/scalar_deleting_storage.h"
#include "game/stl/vectors/releasevectorstorage.h"
#include "game/net/legacy/bitstreamrecord.h"
#include "game/world/vehicles/car_state_record.h"
#include "game/memory/runtime_memory.h"
#include "game/thread/system_mutex.h"
#include "game/sim/vehicle_cache_interface.h"
#include "game/frontend/online/onlineracer.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"
#include "game/race/racers/racerslot.h"
#include "game/world/original_data/objects.h"

#include "game/memory/legacy/memory.h"
#include "game/memory/pools/objpool.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::math {
void NormalisePlanar(float* result, const float* source);
}  // namespace nfs::math
namespace nfs::net {
void NFS_THISCALL ReadMeterUpdate_758b30(void* self, void* stream);
}  // namespace nfs::net
namespace nfs::stl {
}  // namespace nfs::stl
namespace nfs::sweep19 {
}  // namespace nfs::sweep19
namespace nfs::world {
}  // namespace nfs::world


// Active, Construct, Delete, Destroy and others, zWorld.obj.

// zWorld.obj / zWorld2.obj: a track-path zone probe of a render connection,
// and the point and direction on a road segment.

namespace nfs::world {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(*static_cast<void**>(object), offset);
}

using Ready74a070Fn = int NFS_THISCALL(void* self);
using NextTo74a070Fn = long double NFS_THISCALL(void* zone,
                                                const float* point,
                                                float* first, float* second);
using Normalize74a070Fn = void(float* out, const float* in);
using Place74a070Fn = void NFS_THISCALL(void* zone, float* first,
                                        float* second, void* a, void* b);

}  // namespace

// 0x0074A070, 231 bytes. The first object on the list at [+0x288]+0x44
// (node at +0x04 of it) is asked through slot 4; nothing there, a null
// node or a zero answer and nothing happens. Otherwise the point
// (A - B * K, Y - C * K) is built from [[+0x288]+0x40] (A +0x40, Y +0x44,
// B +0x50, C +0x54, K at 0x00890E98, C * K rounded by the fstp at
// 0x0074A0ED, each coordinate by its own fstp) and handed to the zone
// [+0x244] (0x00723330, answer dropped) to fill +0x3808 and +0x3810. The
// perpendicular of their difference is normalised into a local
// (0x0045F3C0) and not used further, and the zone places the pair with
// +0x3818 and +0x3820 (0x00722E90). Thiscall, `ret`.
void NFS_THISCALL Probe_74a070(void* self) {
    unsigned char* const at = static_cast<unsigned char*>(self);
    unsigned char* const list =
        static_cast<unsigned char*>(At<void*>(at, 0x288)) + 0x44;
    unsigned char* const node = static_cast<unsigned char*>(
        At<void*>(list, 0x0));
    if (node == list || node == nullptr) {
        return;
    }
    // `lea ecx,[eax-0x4]; test ecx,ecx`: the container of the node, tested
    // as a number so the compiler cannot drop it.
    const unsigned container = reinterpret_cast<unsigned>(node) - 0x4u;
    if (container == 0) {
        return;
    }
    void* const object = reinterpret_cast<void*>(container);
    if (Slot<Ready74a070Fn>(object, 0x10)(object) == 0) {
        return;
    }
    void* const source = At<void*>(At<void*>(at, 0x288), 0x40);
    const float scale = Global<const float>(NFS_AT(earlySharedFloatFour));
    volatile float lifted = static_cast<long double>(At<float>(source, 0x54)) *
                            scale;
    float point[2];
    point[0] = static_cast<float>(
        static_cast<long double>(At<float>(source, 0x40)) -
        static_cast<long double>(At<float>(source, 0x50)) * scale);
    point[1] = static_cast<float>(
        static_cast<long double>(At<float>(source, 0x44)) - lifted);
    float* const first = reinterpret_cast<float*>(at + 0x3808);
    float* const second = reinterpret_cast<float*>(at + 0x3810);
    ::nfs::CodeAt<NextTo74a070Fn>(0x00723330u)(At<void*>(at, 0x244), point,
                                               first, second);
    float across[2];
    across[0] = static_cast<float>(static_cast<long double>(first[1]) -
                                   second[1]);
    across[1] = static_cast<float>(
        -(static_cast<long double>(first[0]) - second[0]));
    ::nfs::Named<Normalize74a070Fn>(&::nfs::math::NormalisePlanar)(across, across);
    ::nfs::CodeAt<Place74a070Fn>(0x00722e90u)(At<void*>(at, 0x244), first,
                                              second, at + 0x3818,
                                              at + 0x3820);
}

}  // namespace nfs::world

namespace nfs::world {
// 0x0074B890, 32 bytes. While the float at +0x4 equals the one at
// 0x00890968 (`fucompp`, `test ah,0x44` + `jnp` at 0x0074B8A0: only
// "equal" takes the jump, so "unordered" goes on) that float is answered;
// otherwise the tail jump to 0x0073DBE0 (thiscall, `ret 0x4`, wide answer)
// answers with the same word (a float time, kept as its bits because the
// original never loads it into x87).
// thiscall, `ret 0x4`.
using Active74b890UpdateFn = long double NFS_THISCALL(void* self,
                                                      unsigned time);

long double NFS_THISCALL Active_74b890(void* self, unsigned time) {
    if (At<float>(self, 0x4) == NFS_OBJ(sharedFloatZero)) {
        return NFS_OBJ(sharedFloatZero);
    }
    return ::nfs::CodeAt<Active74b890UpdateFn>(0x0073dbe0u)(self, time);
}

}  // namespace nfs::world

namespace nfs::world {
// 0x0074C1D0, 39 bytes. Scalar deleting destructor: clears +0x8 and +0xC
// and, with bit 0x1 of the flags, returns the object to the pool at
// 0x009B0A78 (bFree 0x00463CA0, cdecl, pool then block). thiscall, `ret
// 0x4`, this in eax.
using Destroy74c1d0FreeFn = void(void* pool, void* block);

void* NFS_THISCALL Destroy_74c1d0(void* self, unsigned flags) {
    At<unsigned>(self, 0x8) = 0;
    At<unsigned>(self, 0xc) = 0;
    if ((flags & 1) != 0) {
        ::nfs::CodeAt<Destroy74c1d0FreeFn>(0x00463ca0u)(NFS_OBJ(vehicleDamagePartPool),
                                                 self);
    }
    return self;
}

}  // namespace nfs::world


namespace nfs::world {
namespace {
unsigned char* Bytes(void* base, unsigned offset) {
    return static_cast<unsigned char*>(base) + offset;
}

// 0x005D29D0 -- FastMem_Alloc, thiscall, two stack arguments, `ret 0x8`.
// Ours since memory/fastmem.cpp.
// 0x007EC196 -- fill by size 0x1C and answer this, thiscall, bare `ret`.
// Ours since msvc/tiny8.cpp.
using FillFn = void* NFS_THISCALL(void* self);
// 0x007EC1A7 -- RealSystem::Mutex::Create, thiscall, bare `ret`. Ours since
// msvc/locks.cpp.
using CreateFn = void NFS_THISCALL(void* self);

constexpr auto kFastMem = NFS_DATA_LOCATION(fastMemoryPool);
constexpr unsigned kEntries = 0x20u;
constexpr unsigned kStride = 0x74u;

// The inline body of 0x00733EC0, written where the original writes it.
void ResetEntry(void* entry) {
    At<int>(entry, 0x00) = 0;
    At<int>(entry, 0x04) = 0;
    At<int>(entry, 0x08) = 0;
    At<int>(entry, 0x10) = 0;
    At<int>(entry, 0x14) = 0;
    At<int>(entry, 0x18) = 0;
    At<int>(entry, 0x20) = 0;
    At<int>(entry, 0x24) = 0;
    At<int>(entry, 0x28) = 0;
    At<int>(entry, 0x30) = 0;
    At<int>(entry, 0x34) = 0;
    At<int>(entry, 0x38) = 0;
    At<float>(entry, 0x3c) = 1.0f;
    At<int>(entry, 0x40) = 0;
    At<int>(entry, 0x44) = 0;
    At<int>(entry, 0x48) = 0;
    At<float>(entry, 0x4c) = 1.0f;
    At<int>(entry, 0x50) = 0;
    At<int>(entry, 0x54) = 0;
    At<int>(entry, 0x58) = 0;
    At<float>(entry, 0x5c) = 1.0f;
    At<int>(entry, 0x0c) = 0;
    At<int>(entry, 0x1c) = 0;
    At<int>(entry, 0x2c) = 0;
    At<int>(entry, 0x60) = 0;
    At<unsigned char>(entry, 0x72) = 1;
    At<float>(entry, 0x64) = -1.0f;
    At<float>(entry, 0x68) = 1.0f;
    At<int>(entry, 0x6c) = 0;
    At<unsigned char>(entry, 0x70) = 0;
    At<unsigned char>(entry, 0x71) = 0;
}

}  // namespace

void* NFS_THISCALL Construct_74d510(void* self, void* description) {
    for (unsigned index = 0; index < kEntries; ++index) {
        ResetEntry(Bytes(self, index * kStride));
    }
    ::nfs::world::CarStateRecord::Initialize(reinterpret_cast<::nfs::world::CarStateRecord*>(Bytes(self, 0xe80u)));
    ::nfs::world::CarStateRecord::Initialize(reinterpret_cast<::nfs::world::CarStateRecord*>(Bytes(self, 0xef4u)));

    static_cast<::nfs::frontend::OnlineRacer*>(self)->field_f68 = description;
    static_cast<::nfs::frontend::OnlineRacer*>(self)->field_f6c = nullptr;

    void* const lock = ::nfs::memory::FastMemAlloc(
        reinterpret_cast<::nfs::memory::FastMem*>(NFS_LOCATION_ADDRESS(kFastMem)), 0x1cu, nullptr);
    void* const made =
        lock != nullptr ? ::nfs::Named<FillFn>(&::nfs::thread::SystemMutex::ClearStorage)(lock) : nullptr;
    static_cast<::nfs::frontend::OnlineRacer*>(self)->field_f90 = made;
    ::nfs::thread::SystemMutex::Initialize(made);

    static_cast<::nfs::frontend::OnlineRacer*>(self)->field_f98 = 0u;
    At<int>(self, 0xf80u) = 0;
    At<int>(self, 0xf8cu) = 0;
    At<int>(self, 0xf88u) = 0;
    At<int>(self, 0xf94u) = 0;
    static_cast<::nfs::frontend::OnlineRacer*>(self)->field_f9d = 0;
    static_cast<::nfs::frontend::OnlineRacer*>(self)->field_f9e = 0;
    At<unsigned char>(self, 0xf9fu) = 0;
    At<unsigned char>(self, 0xfa0u) = 0;
    At<void*>(self, 0xf7cu) = self;
    At<int>(self, 0xf84u) = 1;
    static_cast<::nfs::frontend::OnlineRacer*>(self)->field_f9c = 1;
    return self;
}

}  // namespace nfs::world

namespace nfs::world {
// 0x0074D670, 36 bytes. The block kept at 0x009B0900 is released through
// 0x00652B00 (cdecl, one word) with the flag byte at 0x009B0904 cleared
// before the call, and the slot is emptied after it. cdecl, `ret`.
using Release74d670FreeFn = void*(void* block);

void Release_74d670() {
    void* const block = NFS_OBJ(bss_009B0900);
    if (block == nullptr) {
        return;
    }
    NFS_OBJ(debugWorldActivity, .active) = 0;
    ::nfs::memory::runtime::Release(block);
    NFS_OBJ(bss_009B0900) = nullptr;
}

}  // namespace nfs::world

namespace nfs::world {
// 0x007514E0, 76 bytes. DeleteSpaceNode: SpaceNode::Unlock with the node
// on the stack. When the lock count +0xE8 drops to zero, a node locked
// under a parent (+0xF0) leaves the parent's list (link +0x10) and the
// parent is unlocked (0x007513D0, thiscall); the link then goes to the
// tail of the free list at 0x009B0BC8 (tail pointer 0x009B0BCC).
// Cdecl, `ret`.

void Delete_7514e0(void* node) {
    if (--At<int>(node, 0xe8) != 0) {
        return;
    }
    void* const parent = At<void*>(node, 0xf0);
    if (parent != nullptr) {
        void* const next = At<void*>(node, 0x10);
        void* const prev = At<void*>(node, 0x14);
        At<void*>(prev, 0x0) = next;
        At<void*>(next, 0x4) = prev;
        At<void*>(node, 0xf0) = nullptr;
        ::nfs::world::SpaceNode::ReleaseReference(reinterpret_cast<::nfs::world::SpaceNode*>(parent));
    }
    void* const tail = NFS_OBJ(bss_009B0BC8, .field_04);
    void* const link = static_cast<unsigned char*>(node) + 0x10;
    At<void*>(tail, 0x0) = link;
    NFS_OBJ(bss_009B0BC8, .field_04) = link;
    At<void*>(link, 0x4) = tail;
    At<unsigned>(link, 0x0) = NFS_AT(bss_009B0BC8);
}

}  // namespace nfs::world

namespace nfs::world {
// 0x007548B0, 44 bytes. std::for_each over a singly linked list: the
// iterators arrive by value, two words each, of which only the node (first
// word) is read; the function (cdecl, one word) is called on every node up
// to the end and handed back in eax. Cdecl, bare `ret`.
using ForEach7548b0Fn = void(void* node);

ForEach7548b0Fn* ForEach_7548b0(void* first, unsigned first_list,
                                void* last, unsigned last_list,
                                ForEach7548b0Fn* function) {
    static_cast<void>(first_list);
    static_cast<void>(last_list);
    for (void* node = first; node != last; node = At<void*>(node, 0x0)) {
        function(node);
    }
    return function;
}

}  // namespace nfs::world

namespace nfs::world {
// 0x00758E90, 58 bytes. Reads an eight-bit index from the stream
// (0x0078A3A0, thiscall, `ret 0x8`, into a zeroed word) and hands the
// stream to the handler at +0x8 + index * 4 (0x00758B30, thiscall,
// `ret 0x4`) when one is there. thiscall, `ret 0x4`.
using Dispatch758e90Fn = void NFS_THISCALL(void* handler, void* stream);

void NFS_THISCALL Dispatch_758e90(void* self, void* stream) {
    unsigned index = 0;
    ::nfs::net::BitStreamRecord::Read(stream, &index, 8);
    void* const handler =
        ::nfs::race::RacerSlotAtIndex(
            self, index & 0xffu);
    if (handler != nullptr) {
        ::nfs::Named<Dispatch758e90Fn>(&::nfs::net::ReadMeterUpdate_758b30)(handler, stream);
    }
}

}  // namespace nfs::world

namespace nfs::world {
namespace {
using Remove758f10Fn = void NFS_THISCALL(void* list, void* object);

// The vector at +0x20..+0x28 back to the fast pool 0x00925B30
// (0x005D0370, capacity rounded to whole words) when it has storage, then
// cleared.
inline void ReleaseVector758f10(unsigned char* at) {
    void* const begin = At<void*>(at, 0x20);
    if (begin != nullptr) {
        const int words = (At<unsigned char*>(at, 0x28) -
                           static_cast<unsigned char*>(begin)) >> 2;
        ::nfs::memory::FastMemFree(
            ::nfs::memory::kFastMem, begin,
            static_cast<unsigned>(words) * 4u, nullptr);
    }
    At<void*>(at, 0x20) = nullptr;
    At<void*>(at, 0x24) = nullptr;
    At<void*>(at, 0x28) = nullptr;
}

}  // namespace

// 0x00758F10, 212 bytes. Destructor body: vtable 0x008B50D8, the vector at
// +0x20 released, the byte at 0x009B08FC cleared, the vector released once
// more (the inlined member destructor; storage is already gone), vtable
// 0x0089187C and the member at +0x08 (0x004258D0), vtable 0x00890970 and
// this taken off the list [+0x04] (0x005D5A50), and the list at +0x08
// destroyed (0x005D59E0). The EH frame only unwinds. Thiscall, `ret`.
void NFS_THISCALL Destroy_758f10(void* self) {
    unsigned char* const at = static_cast<unsigned char*>(self);
    At<unsigned>(at, 0x0) = NFS_AT(rdata_008B50C0, 0x18);
    ReleaseVector758f10(at);
    NFS_OBJ(bss_009B08FC) = 0;
    ReleaseVector758f10(at);
    At<unsigned>(at, 0x0) = NFS_AT(registeredAiInterfaceTables, offsetof(::nfs::copy::RegisteredAiInterfaceTables, vehicleCache));
    sim::VehicleCacheInterface::ReleaseMembership(at + 0x8);
    At<unsigned>(at, 0x0) = NFS_AT(sharedUnitAndBaseInterface, 0x4);
    ::nfs::CodeAt<Remove758f10Fn>(0x005d5a50u)(At<void*>(at, 0x4), self);
    ::nfs::stl::ReleaseFastEightByteVectorStorage(at + 0x8);
}

}  // namespace nfs::world




NFS_BIND_CODE(0x0074a070, nfs::world::Probe_74a070);
NFS_DIAGNOSTIC_CODE(0x0074a070, nfs::world::Probe_74a070);
NFS_BIND_CODE(0x0074b890, nfs::world::Active_74b890);
NFS_DIAGNOSTIC_CODE(0x0074b890, nfs::world::Active_74b890);
NFS_BIND_CODE(0x0074c1d0, nfs::world::Destroy_74c1d0);
NFS_DIAGNOSTIC_CODE(0x0074c1d0, nfs::world::Destroy_74c1d0);
NFS_BIND_CODE(0x0074d510, nfs::world::Construct_74d510);
NFS_DIAGNOSTIC_CODE(0x0074d510, nfs::world::Construct_74d510);
NFS_BIND_CODE(0x0074d670, nfs::world::Release_74d670);
NFS_DIAGNOSTIC_CODE(0x0074d670, nfs::world::Release_74d670);
NFS_BIND_CODE(0x007514e0, nfs::world::Delete_7514e0);
NFS_DIAGNOSTIC_CODE(0x007514e0, nfs::world::Delete_7514e0);
NFS_BIND_CODE(0x007548b0, nfs::world::ForEach_7548b0);
NFS_DIAGNOSTIC_CODE(0x007548b0, nfs::world::ForEach_7548b0);
NFS_BIND_CODE(0x00758e90, nfs::world::Dispatch_758e90);
NFS_DIAGNOSTIC_CODE(0x00758e90, nfs::world::Dispatch_758e90);
NFS_BIND_CODE(0x00758f10, nfs::world::Destroy_758f10);
NFS_DIAGNOSTIC_CODE(0x00758f10, nfs::world::Destroy_758f10);

NFS_BIND_CODE(0x0075ab80,
    nfs::memory::DeleteOwnedStorage<0x0075ab80, &nfs::world::Destroy_758f10>);
NFS_DIAGNOSTIC_CODE(0x0075ab80,
    nfs::memory::DeleteOwnedStorage<0x0075ab80, &nfs::world::Destroy_758f10>);
