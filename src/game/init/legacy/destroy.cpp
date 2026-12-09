#include "game/runtime/flow/manager.h"
#include "core/original_data/shared/gameplay_numeric_constants.h"
#include "game/message/sequencer/event_client_decompression_storage.h"
#include "game/file/filesystem/data_location.h"
#include "game/file/cache/prefetch_worker.h"
#include "game/containers/packed_group_relocation.h"
#include "game/stl/algorithms/unsigned_word_bounds.h"
#include "game/world/effects/car_effect_resources.h"
#include "game/frontend/garage/garage_car_preview.h"
#include "game/frontend/manager/manager.h"
#include "game/attrib/collections/ugroup.h"
#include "game/render/textures/frontend_textures.h"
#include "game/sim/clock.h"
#include "game/sim/scheduler.h"
#include "game/sim/system_publication.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/message/sequencer/event_sequencer.h"
#include "game/init/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include "game/message/original_data/objects.h"

#include "game/memory/legacy/memory.h"

namespace nfs::message {
void* NFS_THISCALL Construct_62d450(void* self);;
using Construct_62d450Fn = void* NFS_THISCALL(void* self);;
}  // namespace nfs::message
// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs {
unsigned HashString(const char* text);
}  // namespace nfs
namespace nfs::attrib {
unsigned NFS_THISCALL CountSecond_5cef70(void* self, unsigned key);
}  // namespace nfs::attrib
namespace nfs::audio {
void NFS_THISCALL EAXSound_StartSND11(void*);
}  // namespace nfs::audio
namespace nfs::memory {
void* BumpAllocate(unsigned size);
}  // namespace nfs::memory
namespace nfs::render {
void FixUpTables_4facb0();
}  // namespace nfs::render



namespace nfs::init {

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

}  // namespace

// 0x00642F60, 110 bytes. Schedule::RemoveTask: looks for the node whose
// +0x18 is `task` in the eight lists at +0x08 (each with its sentinel at
// +0x04). Found: the node is unlinked, its 0x1C bytes go back to gFastMem
// (0x005D0370 on 0x00925B30) and the list's count at +0x08 drops; al = 1.
// Not found: al = 0. Thiscall, `ret 0x4`.
using Free642f60Fn = void NFS_THISCALL(void* self, void* block,
                                       unsigned size, const char* name);
using Time643e60Fn = float();

// Legacy providers still used by Restart_647230 below.
using Key644c80Fn = unsigned NFS_THISCALL(void*, void*, unsigned, unsigned);


// Retained no-stack callback type used by later legacy teardown.
using Start645940Fn = void NFS_THISCALL(void* self, unsigned when,
                                        unsigned a, unsigned zero,
                                        unsigned two);

// 0x00647020, 263 bytes. Destructor: vtable 0x008A7390. With a key at
// +0x0C found among the keyed nodes at 0x00920EAC (count at 0x00920EB4,
// eight bytes each; 0x005D51F0) and an object on that node, the stimulus
// +0x08 -- or +0x10 when +0x08 is the hash of the name at 0x008A7F28 --
// is sent unless it equals the word at 0x0091DDBC: slot 0x28 of the
// object answers a system, which is reset (0x00644480) with the sim time
// (rounded, `fstp` at 0x006470BB) and its own +0x10, and handed the
// stimulus (0x00645A40) with (0x00920460, the time, 0, 2). Base vtable
// 0x008A66F8 on every way out. Thiscall, bare `ret`.
using Search647020Fn = void*(void* first, void* last, unsigned key);
using Hash647020Fn = unsigned(const char* text);
using System647020Fn = void* NFS_THISCALL(void* self, unsigned stimulus);
using Reset647020Fn = void NFS_THISCALL(void* self, float time,
                                        unsigned value);
using Stimulus647020Fn = void NFS_THISCALL(void* self, unsigned when,
                                           float time, unsigned zero,
                                           unsigned two);

void NFS_THISCALL Destroy_647020(void* self) {
    At<unsigned>(self, 0x0) = NFS_AT(rdata_008A7380, __builtin_offsetof(::nfs::copy::Rdata_008A7380, field_10));
    const unsigned key = At<unsigned>(self, 0xc);
    if (key != 0u) {
        auto& clients = ::nfs::message::EventClientRegistry();
        auto* const first = reinterpret_cast<unsigned char*>(clients.data);
        void* const node = ::nfs::CodeAt<Search647020Fn>(0x005d51f0u)(
            first, first + static_cast<unsigned>(clients.count) * 8u, key);
        if (node != nullptr) {
            void* const object = At<void*>(node, 0x4);
            if (object != nullptr) {
                unsigned stimulus = At<unsigned>(self, 0x8);
                if (stimulus == ::nfs::Named<Hash647020Fn>(&::nfs::HashString)(
                                    reinterpret_cast<const char*>(
                                        NFS_AT(rdata_008A7F28)))) {
                    stimulus = At<unsigned>(self, 0x10);
                }
                if (stimulus != NFS_OBJ(sharedNullGameKey)) {
                    void* const system =
                        Slot<System647020Fn>(object, 0x28)(object, stimulus);
                    if (system != nullptr) {
                        const unsigned value = At<unsigned>(system, 0x10);
                        volatile float slot =
                            ::nfs::sim::SimulationClock::ElapsedSeconds();
                        const float now = slot;
                        ::nfs::CodeAt<Reset647020Fn>(0x00644480u)(system, now,
                                                                  value);
                        ::nfs::CodeAt<Stimulus647020Fn>(0x00645a40u)(
                            system, NFS_OBJ(bss_00920460), now, 0u,
                            2u);
                    }
                }
            }
        }
    }
    At<unsigned>(self, 0x0) = NFS_AT(rdata_008A66F8);
}

// 0x00647230, 491 bytes. Resets every 0x40-byte system at +0x24 (the
// count at +0x28 and the block re-read every turn) with `when` and its own
// +0x10 (0x00644480). A system with a table at +0x04 then either starts
// (0x00644C80 with 0x00920460, `when`, 0) when +0x0C is clear, or, with
// nothing at +0x3C, re-enters its current state: n counts the non-zero
// words of the stack at +0x30; the id is +0x24 when the stack is empty,
// +0x28 otherwise. The id, and failing it the table's default at +0x04,
// is searched among the table's sorted ids (+0x0C, count +0x08) for a
// state (the parallel array after the ids); a miss on the default leaves
// the state null, and the original reads through it (0x0064736C). The
// state's key (0x006341F0 with 0x00920460, 0) is searched in the state
// (count +0x00, ids +0x08); a hit pushes the key at +0x30 + 4n, sets +0x28
// from the pair's first word, and the pair's object's +0x0C either adds to
// +0x2C (rounded, `fstp` at 0x006473C9) or, when below the float at
// 0x00890968 or unordered (`test ah,0x1; jne` at 0x006473BE), +0x2C takes
// the word at 0x008F5964. Last, slot 0x34 of self runs with (0x00920460,
// `when`, 0, 2). Thiscall, `ret 0x4`.
using Reset647230Fn = void NFS_THISCALL(void* self, unsigned when,
                                        unsigned value);
namespace {

// The state of `table` filed under `key`: ids at +0x0C (count +0x08) and
// the states right after them. Null on a miss.
void* FindState_647230(void* table, unsigned key) {
    unsigned* const first = &At<unsigned>(table, 0xc);
    unsigned* const last = stl::UnsignedWordEnd(first, At<unsigned>(table, 0x8));
    unsigned* const found = stl::UnsignedWordLowerBound(first, last, key);
    if (found < last && *found == key) {
        const unsigned index = static_cast<unsigned>(found - first) +
                               At<unsigned>(table, 0x8);
        return At<void*>(table, 0xc + index * 4u);
    }
    return ::nfs::Opaque<void*>(nullptr);
}

}  // namespace

void NFS_THISCALL Restart_647230(void* self, unsigned when) {
    auto* const table_ = static_cast<::nfs::message::EventSequencer*>(self);
    for (unsigned i = 0; i < table_->systemCount; ++i) {
        unsigned char* const system = At<unsigned char*>(self, 0x24) +
                                      i * 0x40u;
        ::nfs::CodeAt<Reset647230Fn>(0x00644480u)(
            system, when, At<unsigned>(system, 0x10));
        void* const table = At<void*>(system, 0x4);
        if (table == nullptr) {
            continue;
        }
        if (At<unsigned>(system, 0xc) == 0u) {
            reinterpret_cast<message::EventSequencerSystem*>(system)->Start(
                NFS_OBJ(bss_00920460), when, 0u);
            continue;
        }
        if (At<unsigned>(system, 0x3c) != 0u) {
            continue;
        }
        unsigned depth = 0;
        unsigned id = At<unsigned>(system, 0x24);
        if (At<unsigned>(system, 0x30) != 0u) {
            while (At<unsigned>(system, 0x30 + depth * 4u + 4u) != 0u) {
                ++depth;
            }
            ++depth;
            id = At<unsigned>(system, 0x28);
        }
        void* state = FindState_647230(table, id);
        if (state == nullptr) {
            state = FindState_647230(table, At<unsigned>(table, 0x4));
        }
        unsigned key = ::nfs::CodeAt<Key644c80Fn>(0x006341f0u)(
            system, state, NFS_OBJ(bss_00920460), 0u);
        unsigned* const first = &At<unsigned>(state, 0x8);
        unsigned* const last = stl::UnsignedWordEnd(first, At<unsigned>(state, 0x0));
        unsigned* const found = stl::UnsignedWordLowerBound(first, last, key);
        if (!(found < last) || *found != key) {
            continue;
        }
        unsigned* const pair =
            static_cast<unsigned*>(state) +
            (At<unsigned>(state, 0x0) +
             static_cast<unsigned>(found - first) * 2u + 2u);
        if (pair == nullptr) {
            continue;
        }
        At<unsigned>(system, 0x30 + depth * 4u) = key;
        At<unsigned>(system, 0x28) = pair[0];
        void* const object = reinterpret_cast<void*>(pair[1]);
        if (!(At<float>(object, 0xc) >= NFS_OBJ(sharedFloatZero))) {
            ::nfs::StoreWord(system, 0x2c, Global<unsigned>(NFS_AT(sequencerNoStepDuration)));
        } else {
            volatile float sum =
                At<float>(object, 0xc) + At<float>(system, 0x2c);
            ::nfs::StoreWord(system, 0x2c, static_cast<float>(sum));
        }
    }
    Slot<Start645940Fn>(self, 0x34)(self, NFS_OBJ(bss_00920460),
                                    when, 0u, 2u);
}

// 0x00647C20, 233 bytes. For every entry of type 0x65452020 in the group
// (0x005CEF70, re-asked each turn; the tag is index | 0x65450000, or the
// bare type for index -1), the entry located by 0x005CF0D0 names a string
// (+0x0C, relative to the entry when bit 1 of +0x04 is set) whose hash
// (stringhash32) is erased from the multimap at 0x00920418: equal_range
// (0x00643730) then erase (0x00646B20). The original also walks the range
// to count it and never reads the count; that walk has no effect and is
// not written. Cdecl, bare `ret`.
using Count647c20Fn = unsigned NFS_THISCALL(void* group, unsigned type);
using Locate647c20Fn = void* NFS_THISCALL(void* group, unsigned tag);
using Range647c20Fn = void NFS_THISCALL(void* map, void** range,
                                        const unsigned* key);
using Erase647c20Fn = void NFS_THISCALL(void* map, void** out,
                                        void* first, void* last);

void Forget_647c20(void* group) {
    void* const map = reinterpret_cast<void*>(NFS_AT(bss_00920418));
    for (unsigned index = 0;
         index < ::nfs::Named<Count647c20Fn>(&::nfs::attrib::CountSecond_5cef70)(group,
                                                           0x65452020u);
         ++index) {
        const unsigned tag =
            index == 0xffffffffu ? 0x65452020u : (index | 0x65450000u);
        unsigned char* const entry = reinterpret_cast<unsigned char*>(
            reinterpret_cast<::nfs::attrib::UGroup*>(group)->LocateSecond(tag));
        unsigned char* name = At<unsigned char*>(entry, 0xc);
        if ((At<unsigned char>(entry, 0x4) & 2u) != 0u) {
            name += reinterpret_cast<unsigned>(entry);
        }
        const unsigned key = ::nfs::Named<Hash647020Fn>(&::nfs::HashString)(
            *reinterpret_cast<const char**>(name));
        void* range[2];
        ::nfs::CodeAt<Range647c20Fn>(0x00643730u)(map, range, &key);
        void* out;
        ::nfs::CodeAt<Erase647c20Fn>(0x00646b20u)(map, &out, range[0],
                                                  range[1]);
    }
}

// 0x00647D10, 127 bytes. Chunk handler: a chunk 0x0003B811 is resolved
// (0x005D3C50 on its payload, 16-aligned past the header, with 0, 0) and
// handed to 0x00647C20; a chunk 0x8003B810 does the same for each child
// in turn (child size at +0x04, header 8). Answers 1 for those two, 0 for
// anything else. Cdecl, bare `ret`.
using Forget647d10Fn = void(void* group);
namespace {

void* Payload_647d10(unsigned char* chunk) {
    return reinterpret_cast<void*>(
        ((reinterpret_cast<unsigned>(chunk) + 0x17u) & 0xfffffff0u) + 0x10u);
}

}  // namespace

int Load_647d10(unsigned char* chunk) {
    const unsigned id = At<unsigned>(chunk, 0x0);
    if (id == 0x0003b811u) {
        void* const group = ::nfs::containers::PackedGroupRelocation::Resolve(
            Payload_647d10(chunk), 0u, 0u);
        ::nfs::Named<Forget647d10Fn>(&::nfs::init::Forget_647c20)(group);
        return 1;
    }
    if (id != 0x8003b810u) {
        return 0;
    }
    unsigned char* const end = chunk + At<unsigned>(chunk, 0x4) + 8u;
    for (unsigned char* child = chunk + 8u; child < end;
         child += At<unsigned>(child, 0x4) + 8u) {
        void* const group = ::nfs::containers::PackedGroupRelocation::Resolve(
            Payload_647d10(child), 0u, 0u);
        ::nfs::Named<Forget647d10Fn>(&::nfs::init::Forget_647c20)(group);
    }
    return 1;
}

// 0x00647FA0, 147 bytes. Destructor: vtable 0x008A73C8. A 0x18-byte task
// (0x005D29D0, not checked for null) gets the key 0xC945BC1F, itself at
// +0x04, +0x08 of self, the due time sim time + +0x0C (rounded, `fstp` at
// 0x00647FF9) at +0x10 and a zero +0x14; Schedule::AddTask (0x00647DD0 on
// [0x009203B0]+4) with (key, task, 0, 1, 0, 0) answers its +0x0C. Base
// vtable 0x008A66F8 last. Thiscall, bare `ret`.
using Add647fa0Fn = unsigned NFS_THISCALL(void* self, unsigned key,
                                          void* task, unsigned a,
                                          unsigned b, unsigned c,
                                          unsigned d);

void NFS_THISCALL Destroy_647fa0(void* self) {
    At<unsigned>(self, 0x0) = NFS_AT(rdata_008A73B8, __builtin_offsetof(::nfs::copy::Rdata_008A73B8, field_10));
    void* const task = ::nfs::memory::FastMemAlloc(
        ::nfs::memory::kFastMem, 0x18u, nullptr);
    At<unsigned>(task, 0x0) = 0xc945bc1fu;
    At<void*>(task, 0x4) = task;
    At<unsigned>(task, 0x8) = At<unsigned>(self, 0x8);
    volatile float due =
        ::nfs::sim::SimulationClock::ElapsedSeconds() + At<float>(self, 0xc);
    At<float>(task, 0x10) = due;
    At<unsigned>(task, 0x14) = 0u;
    At<unsigned>(task, 0xc) = ::nfs::CodeAt<Add647fa0Fn>(0x00647dd0u)(
        ::nfs::sim::SchedulerPublication()->workers[1], 0xc945bc1fu, task, 0u,
        1u, 0u, 0u);
    At<unsigned>(self, 0x0) = NFS_AT(rdata_008A66F8);
}

// 0x00648190, 126 bytes. The inverse of 0x00647C20: every entry of type
// 0x65452020 in the group is filed in the map at 0x00920418 under the
// stringhash32 of its name, through the map's operator[] (0x00647EB0),
// which answers the slot the entry is stored in. Cdecl, bare `ret`.
using Index648190Fn = void** NFS_THISCALL(void* map, const unsigned* key);

void File_648190(void* group) {
    void* const map = reinterpret_cast<void*>(NFS_AT(bss_00920418));
    for (unsigned index = 0;
         index < ::nfs::Named<Count647c20Fn>(&::nfs::attrib::CountSecond_5cef70)(group,
                                                           0x65452020u);
         ++index) {
        const unsigned tag =
            index == 0xffffffffu ? 0x65452020u : (index | 0x65450000u);
        unsigned char* const entry = reinterpret_cast<unsigned char*>(
            reinterpret_cast<::nfs::attrib::UGroup*>(group)->LocateSecond(tag));
        unsigned char* name = At<unsigned char*>(entry, 0xc);
        if ((At<unsigned char>(entry, 0x4) & 2u) != 0u) {
            name += reinterpret_cast<unsigned>(entry);
        }
        const unsigned key = ::nfs::Named<Hash647020Fn>(&::nfs::HashString)(
            *reinterpret_cast<const char**>(name));
        *::nfs::CodeAt<Index648190Fn>(0x00647eb0u)(map, &key) = entry;
    }
}

// 0x00648210, 188 bytes. Chunk handler, the loading twin of 0x00647D10:
// for a chunk 0x0003B811, or each child of a chunk 0x8003B810, the header
// 16-aligned past +0x17 has its state byte sampled and its payload at
// +0x10 resolved (0x005D3C50 with 1, 0),
// fixed up (0x005D7AD0 with 0) and filed (0x00648190), and the bit set.
// Answers 1 for those two ids, 0 otherwise. Cdecl, bare `ret`.
using Fix648210Fn = unsigned (void* group, unsigned zero);
using File648210Fn = void(void* group);
namespace {

void LoadOne_648210(unsigned char* chunk) {
    unsigned char* const header = reinterpret_cast<unsigned char*>(
        (reinterpret_cast<unsigned>(chunk) + 0x17u) & 0xfffffff0u);
    (void)At<volatile unsigned char>(header, 0x8);
    void* const group = ::nfs::containers::PackedGroupRelocation::Resolve(
        header + 0x10, 1u, 0u);
    ::nfs::CodeAt<Fix648210Fn>(0x005d7ad0u)(group, 0u);
    ::nfs::Named<File648210Fn>(&::nfs::init::File_648190)(group);
    At<unsigned>(header, 0x8) = At<unsigned>(header, 0x8) | 1u;
}

}  // namespace

int Load_648210(unsigned char* chunk) {
    const unsigned id = At<unsigned>(chunk, 0x0);
    if (id == 0x0003b811u) {
        LoadOne_648210(chunk);
        return 1;
    }
    if (id != 0x8003b810u) {
        return 0;
    }
    unsigned char* const end = chunk + At<unsigned>(chunk, 0x4) + 8u;
    for (unsigned char* child = chunk + 8u; child < end;
         child += At<unsigned>(child, 0x4) + 8u) {
        LoadOne_648210(child);
    }
    return 1;
}

// 0x0064B6D0, 149 bytes. Startup sequence after a load: four cdecl
// initialisers, a loading-screen-off event (0x00627400 allocates 8 bytes,
// 0x0062D450 constructs it, both skipped on a failed allocation), the
// front-end manager step 0x00525B70, game state 3, EAXSound::StartSND11 on
// the sound object at 0x00911FA8, then 0x006C1410(1) when 0x006CBB60 says
// so. The EH frame only unwinds the event. Cdecl, bare ret.
void Start_64b6d0() {
    using VoidFn = void();
    using AllocFn = void*(unsigned size);
    using ThisFn = void NFS_THISCALL(void* self);
    // 0x0062D450 answers in eax; the named seat drops it.
    using This62d450Fn = void* NFS_THISCALL(void* self);
    ::nfs::Named<VoidFn>(&::nfs::render::FixUpTables_4facb0)();
    ::nfs::render::FrontendTextures::QueueCubeMap();
    ::nfs::world::CarEffectResources::Initialize();
    ::nfs::frontend::GarageCarPreviewSession::Global().ClearHandles();
    if (void* const event = ::nfs::Named<AllocFn>(&::nfs::memory::BumpAllocate)(8u)) {
        ::nfs::Named<::nfs::message::Construct_62d450Fn>(&::nfs::message::Construct_62d450)(event);
    }
    ::nfs::frontend::FEManager::Current()->CompleteLoad();
    void* const sound = NFS_OBJ(bss_00911FA8, .field_00);
    NFS_OBJ(publishedGameFlow, .state) = 3;
    ::nfs::Named<ThisFn>(&::nfs::audio::EAXSound_StartSND11)(sound);
    if (::nfs::file::GameDataLocation::StreamingInstallFlag() != 0) {
        ::nfs::file::PrefetchWorker::Current().SetThreadRunning(1u);
    }
}

}  // namespace nfs::init

NFS_BIND_CODE(0x00647020, nfs::init::Destroy_647020);
NFS_DIAGNOSTIC_CODE(0x00647020, nfs::init::Destroy_647020);
NFS_BIND_CODE(0x00647230, nfs::init::Restart_647230);
NFS_DIAGNOSTIC_CODE(0x00647230, nfs::init::Restart_647230);
NFS_BIND_CODE(0x00647c20, nfs::init::Forget_647c20);
NFS_DIAGNOSTIC_CODE(0x00647c20, nfs::init::Forget_647c20);
NFS_BIND_CODE(0x00647d10, nfs::init::Load_647d10);
NFS_DIAGNOSTIC_CODE(0x00647d10, nfs::init::Load_647d10);
NFS_BIND_CODE(0x00647fa0, nfs::init::Destroy_647fa0);
NFS_DIAGNOSTIC_CODE(0x00647fa0, nfs::init::Destroy_647fa0);
NFS_BIND_CODE(0x00648190, nfs::init::File_648190);
NFS_DIAGNOSTIC_CODE(0x00648190, nfs::init::File_648190);
NFS_BIND_CODE(0x00648210, nfs::init::Load_648210);
NFS_DIAGNOSTIC_CODE(0x00648210, nfs::init::Load_648210);
NFS_BIND_CODE(0x0064b6d0, nfs::init::Start_64b6d0);
NFS_DIAGNOSTIC_CODE(0x0064b6d0, nfs::init::Start_64b6d0);
