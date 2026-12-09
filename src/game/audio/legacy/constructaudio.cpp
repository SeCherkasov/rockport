#include "core/original_data/shared/early_shared_numeric_operands.h"
#include "game/ai/pursuit/racer_busted_pursuit_record.h"
#include "game/time/published_clock_ticks.h"
#include "game/audio/original_data/low_rdata.h"
#include "game/audio/speech/current_sound_ai.h"
#include "game/audio/speech/speech_flow_controller.h"
#include "game/math/vectors/vector_constants.h"
#include "game/memory/runtime_memory.h"
#include "game/audio/speech/pursuit_speech_flow.h"
#include "game/containers/word_range.h"
#include "game/sim/tasks/task_queue.h"
#include "game/sim/object.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/audio/legacy/class_008b24e4.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

#include "game/attrib/instances/attrib.h"
#include "game/memory/legacy/memory.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::audio {
void* NFS_THISCALL BuildSevenParts_716c50(void* self);;
using BuildSevenParts_716c50Fn = void* NFS_THISCALL(void* self);;
}  // namespace nfs::audio

namespace nfs::attrib {
Collection* FindCollectionOrDefault(unsigned class_key, unsigned collection_key);;
using FindCollectionOrDefaultFn = Collection*(unsigned class_key, unsigned collection_key);;
}  // namespace nfs::attrib

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs {
unsigned HashString(const char* text);
}  // namespace nfs
namespace nfs::audio {
void* NFS_THISCALL Construct_708180(void* self);
}  // namespace nfs::audio
namespace nfs::math {
int NFS_THISCALL LatchStickDirection(void* self, unsigned char immediate);
unsigned RandomBelow(unsigned bound);
}  // namespace nfs::math
namespace nfs::memory {
void* NFS_THISCALL TakeChunks_465fd0(void* self, int count, void** last_out);
void* OpenNamedPool_4662e0(unsigned size, unsigned count, const char* name, unsigned flags);
}  // namespace nfs::memory
namespace nfs::message {
void* NFS_THISCALL Construct_707eb0(void* self);
void* NFS_THISCALL Construct_71fec0(void* self);
}  // namespace nfs::message
namespace nfs::sweep03 {
}  // namespace nfs::sweep03



// Construct, zSpeech.obj.

namespace nfs::audio {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

using PlainFn = void* NFS_THISCALL (void* self);

}  // namespace

// ---------------------------------------------------------------------------
// 0x007200C0, 1791 bytes (the SoundAI constructor in the reference map).
// thiscall, bare `ret`, answers `self`. The exception frame is not kept:
// nothing here throws in the running game.
//
// The activity base (0x006F94D0) comes first, then the five vtables and the
// two tasks, 0.1 and 0.25 seconds, each on a freshly hashed key. 0x00993CC8
// takes `self` unless the sub-object at +0x4C would sit at zero. Six message
// listeners follow (0x00706570 twice, then 0x00706600..0x007067B0), a slot
// pool of ten 0xA0-byte records at +0x238, and the node at +0xD8 taken from
// the pool of the object at 0x00993CC8 while it has a free record, from
// 0x00911FBC otherwise. Five owned parts land at +0x1FC..+0x20C. The vector
// at +0x68 is filled with 3..9 and shuffled in place by bRandom
// (0x0045DA30), and both tasks are rescheduled last.
void* NFS_THISCALL Construct_7200c0(void* self) {
    auto* const object_obj = static_cast<::nfs::audio::Class_008B24E4*>(self);
    using StepFn = void NFS_THISCALL(void* self, int flag);
    using HashFn = unsigned(const char* text);
    using SizeFn = void NFS_THISCALL(void* self, unsigned count);
    using BindFn = void* NFS_THISCALL(void* self, void*, unsigned, void*);
    using ListenFn = void*(void* owner, unsigned handler, unsigned adjust,
                           unsigned key, unsigned);
    using FindFn = void*(unsigned class_key, unsigned collection_key);
    using SetFn = void NFS_THISCALL(void* handle, void* collection);
    using NewPoolFn = void*(unsigned size, unsigned count, const char* name,
                            unsigned flags);
    using MallocFn = void* NFS_THISCALL(void* pool, int count, void** last);
    using NodeFn = void* NFS_THISCALL(void* self, unsigned value);
    using PlainNewFn = void* NFS_THISCALL(void* self);
    using LatchFn = int NFS_THISCALL(void* self, unsigned char immediate);
    using InsertFn = void NFS_THISCALL(void* vector, unsigned* where,
                                       unsigned count, const unsigned* value);
    using RandomFn = unsigned(unsigned range);

    const char* const kName = reinterpret_cast<const char*>(NFS_AT(rdata_00899BFC));
    unsigned char* const base = static_cast<unsigned char*>(self);

    ::nfs::CodeAt<StepFn>(0x006f94d0u)(self, 1);
    object_obj->field_48 = NFS_AT(sharedBaseCollisionListenerTable);
    // 0x007200EE: the sub-object at +0x4C tested against zero, not `self`.
    Global<Class_008B24E4*>(NFS_ADDR(CurrentSoundAI())) =
        reinterpret_cast<unsigned>(base) + 0x4cu != 0u ? object_obj : nullptr;
    object_obj->field_0 = NFS_AT(rdata_008B24A8, 0x3c);
    object_obj->field_8 = NFS_AT(rdata_008B24A8, 0x34);
    object_obj->field_2c = NFS_AT(rdata_008B24A8, 0x20);
    object_obj->field_38 = NFS_AT(rdata_008B24A8, 0x4);
    object_obj->field_48 = NFS_AT(rdata_008B24A8);
    {
        unsigned key = ::nfs::Named<HashFn>(&::nfs::HashString)(kName);
        object_obj->field_4c = reinterpret_cast<::nfs::sim::SimObject*>(self)->AddTask(&key, 0x3dcccccdu, 0, 0);  // 0.1f
    }
    {
        unsigned key = ::nfs::Named<HashFn>(&::nfs::HashString)(
            reinterpret_cast<const char*>(NFS_AT(rdata_008B2748)));
        object_obj->field_50 = reinterpret_cast<::nfs::sim::SimObject*>(self)->AddTask(&key, 0x3e800000u, 0, 0);  // 0.25f
    }
    At<unsigned>(self, 0x54) = 0u;
    At<unsigned>(self, 0x5c) = 0u;
    At<unsigned>(self, 0x60) = 0u;
    At<unsigned>(self, 0x64) = 0u;
    CodeAt<SizeFn>(0x00711f30u)(base + 0x58, 10u);
    ::nfs::Named<::nfs::audio::BuildSevenParts_716c50Fn>(&::nfs::audio::BuildSevenParts_716c50)(base + 0x68);

    ::nfs::StoreWord<unsigned>(self, 0xd8, 0u);
    At<unsigned>(self, 0xdc) = 0u;
    At<unsigned>(self, 0xe0) = 0u;
    ::nfs::StoreWord<unsigned>(self, 0xec, 0u);
    object_obj->field_f0 = 0u;
    At<unsigned>(self, 0xf4) = 0u;
    object_obj->field_e4 = NFS_AT(rdata_008B264C, 0xc);
    for (unsigned offset = 0xf8u; offset <= 0x108u; offset += 4u) {
        At<unsigned>(self, offset) = 0u;
    }
    // 0x007201F9: the same three words from 0x008A2FB4, twice.
    for (unsigned word = 0; word < 3u; ++word) {
        At<unsigned>(self, 0x10cu + word * 4u) =
            ::nfs::math::vectorConstants.ZeroVectorBits(word);
    }
    for (unsigned word = 0; word < 3u; ++word) {
        At<unsigned>(self, 0x124u + word * 4u) =
            ::nfs::math::vectorConstants.ZeroVectorBits(word);
    }
    object_obj->field_130 = 0u;
    object_obj->field_134 = 0u;
    At<unsigned>(self, 0x138) = 1u;
    object_obj->field_13c = 0u;
    object_obj->field_144 = 0u;
    object_obj->field_14c = 0u;
    object_obj->field_150 = 0u;
    object_obj->field_154 = 0u;
    object_obj->field_158 = 0u;
    object_obj->field_15c = 0u;
    object_obj->field_15d = 0u;
    object_obj->field_164 = 0u;
    CodeAt<BindFn>(0x004ab1c0u)(base + 0x168, nullptr, 0u, nullptr);
    CodeAt<BindFn>(0x006fe680u)(base + 0x17c, nullptr, 0u, nullptr);
    CodeAt<BindFn>(0x006fe980u)(base + 0x190, nullptr, 0u, nullptr);

    At<unsigned>(self, 0x1d4) = 2u;
    object_obj->field_1d8 = 5u;
    object_obj->field_1e4 = 0u;
    object_obj->field_1ec = 0u;
    object_obj->field_1f0 = 0u;
    object_obj->field_1f8 = 0u;
    for (unsigned offset = 0x1fcu; offset <= 0x20cu; offset += 4u) {
        At<unsigned>(self, offset) = 0u;
    }
    object_obj->field_1e8 = 0xffffffffu;
    object_obj->field_1f4 = 0xffffffffu;
    for (unsigned offset = 0x210u; offset <= 0x224u; offset += 4u) {
        At<unsigned>(self, offset) = 0u;
    }
    object_obj->field_228 = Global<unsigned>(NFS_AT(publishedWorldClockTicks));
    object_obj->field_22c = 0u;
    At<unsigned>(self, 0x230) = 0u;
    At<unsigned>(self, 0x234) = 0u;
    ::nfs::StoreWord<unsigned>(self, 0x238, 0u);

    // 0x00720357..0x00720479: the handler, a zero adjustment, the key.
    object_obj->field_23c = CodeAt<ListenFn>(0x00706570u)(
        self, CodeAddress(0x00700f70u), 0u, 0x20d60dbfu, 0u);
    {
        const unsigned key = ::nfs::Named<HashFn>(&::nfs::HashString)(
            ::nfs::ai::RacerBustedPursuitRecord().field_04);
        object_obj->field_240 = CodeAt<ListenFn>(0x00706570u)(
            self, CodeAddress(0x0070ad10u), 0u, key, 0u);
    }
    object_obj->field_248 = CodeAt<ListenFn>(0x00706600u)(
        self, CodeAddress(0x0071f6c0u), 0u, 0x20d60dbfu, 0u);
    {
        const unsigned key = ::nfs::Named<HashFn>(&::nfs::HashString)(
            reinterpret_cast<const char*>(NFS_AT(rdata_008A7DB8)));
        object_obj->field_24c = CodeAt<ListenFn>(0x00706690u)(
            self, CodeAddress(0x00700fd0u), 0u, key, 0u);
    }
    {
        const unsigned key = ::nfs::Named<HashFn>(&::nfs::HashString)(
            reinterpret_cast<const char*>(NFS_AT(soundAIFactoryName)));
        object_obj->field_250 = CodeAt<ListenFn>(0x00706720u)(
            self, CodeAddress(0x0071b940u), 0u, key, 0u);
    }
    {
        const unsigned key = ::nfs::Named<HashFn>(&::nfs::HashString)(
            reinterpret_cast<const char*>(NFS_AT(rdata_008A7CB0)));
        object_obj->field_254 = CodeAt<ListenFn>(0x007067b0u)(
            self, CodeAddress(0x007132a0u), 0u, key, 0u);
    }
    NFS_OBJ(bss_009922B4, .field_00) = 1u;

    // 0x00720489: the vector at +0xEC released and emptied; it was zeroed
    // above, so the release never runs.
    {
        void* const first = At<void*>(self, 0xec);
        if (first != nullptr) {
            const unsigned words = static_cast<unsigned>(
                (At<int>(self, 0xf4) - At<int>(self, 0xec)) >> 2);
            ::nfs::memory::FastMemFree(::nfs::memory::kFastMem,
                                        first, words * 4u, nullptr);
        }
    }
    At<unsigned>(self, 0xec) = 0u;
    object_obj->field_f0 = 0u;
    At<unsigned>(self, 0xf4) = 0u;
    object_obj->field_1dc = 0x46fffe00u;  // 32767.0f
    object_obj->field_1e0 = 0u;
    object_obj->field_1e4 = 0u;

    ::nfs::CodeAt<SetFn>(0x0045a760u)(base + 0x17c,
                               ::nfs::Named<::nfs::attrib::FindCollectionOrDefaultFn>(&::nfs::attrib::FindCollectionOrDefault)(0xbc683501u, 0u));
    ::nfs::CodeAt<SetFn>(0x0045a760u)(base + 0x190,
                               ::nfs::Named<::nfs::attrib::FindCollectionOrDefaultFn>(&::nfs::attrib::FindCollectionOrDefault)(0x551e22b3u, 0u));

    object_obj->field_238 = ::nfs::Named<NewPoolFn>(&::nfs::memory::OpenNamedPool_4662e0)(
        0xa0u, 0xau, reinterpret_cast<const char*>(NFS_AT(rdata_008B2730)),
        Global<unsigned>(NFS_AT(data_008EE558)));
    At<unsigned>(object_obj->field_238, 0x14) &= ~1u;
    At<unsigned>(object_obj->field_238, 0x14) &= ~8u;

    // 0x00720551: a record from the pool of the speech AI when it has one
    // free, the shared block at 0x00911FBC otherwise.
    {
        void* memory = nullptr;
        void* const owner = Global<void*>(NFS_ADDR(::nfs::audio::CurrentSoundAI()));
        bool taken = false;
        if (owner != nullptr) {
            void* const pool = At<void*>(owner, 0x238);
            if (At<unsigned>(pool, 0x18) != At<unsigned>(pool, 0x2c)) {
                memory = ::nfs::Named<MallocFn>(&::nfs::memory::TakeChunks_465fd0)(pool, 1, nullptr);
                taken = true;
            }
        }
        if (!taken) {
            memory = NFS_OBJ(bss_00911FBC, .field_00);
        }
        object_obj->field_d8 =
            memory != nullptr ? ::nfs::CodeAt<NodeFn>(0x00700370u)(memory, 1u)
                              : nullptr;
    }

    // 0x0072058D..0x00720671: five owned parts, each constructed when the
    // allocation came.
    {
        void* const memory = ::nfs::memory::runtime::Allocate(0x20u);
        object_obj->field_1fc =
            memory != nullptr ? PursuitSpeechFlow::Construct(memory)
                              : nullptr;
    }
    {
        void* const memory = ::nfs::memory::runtime::Allocate(0x48u);
        object_obj->field_200 =
            memory != nullptr ? ::nfs::Named<PlainNewFn>(&::nfs::message::Construct_707eb0)(memory)
                              : nullptr;
    }
    {
        void* const memory = ::nfs::memory::runtime::Allocate(0xa0u);
        object_obj->field_204 =
            memory != nullptr ? ::nfs::Named<PlainNewFn>(&::nfs::message::Construct_71fec0)(memory)
                              : nullptr;
    }
    {
        void* const memory = ::nfs::memory::runtime::Allocate(0x44u);
        object_obj->field_208 =
            memory != nullptr ? ::nfs::Named<PlainNewFn>(&::nfs::audio::Construct_708180)(memory)
                              : nullptr;
    }
    {
        void* const memory = ::nfs::memory::runtime::Allocate(0x64u);
        object_obj->field_20c =
            memory != nullptr ? ::nfs::audio::SpeechFlowController::Construct(
                                   static_cast<::nfs::audio::SpeechFlowController*>(memory))
                              : nullptr;
    }

    for (unsigned pair = 0; pair < 2u; ++pair) {
        const unsigned step = pair * 8u;
        At<int>(self, 0x1a4u + step) = ::nfs::Named<LatchFn>(&::nfs::math::LatchStickDirection)(self, 0);
        At<unsigned>(self, 0x1b4u + step) = 0u;
        At<unsigned>(self, 0x1b8u + step) = 0u;
        At<unsigned>(self, 0x1a8u + step) = 0u;
    }
    object_obj->field_1cc = 0u;
    object_obj->field_1c4 = 0u;
    object_obj->field_1d0 = 0u;
    object_obj->field_1c8 = 0u;

    // 0x007206C0: push_back of 3..9 into the vector at +0x68.
    void* const order = base + 0x68;
    for (unsigned value = 3u; value < 10u; ++value) {
        unsigned* const first = At<unsigned*>(self, 0x6c);
        unsigned* const last = At<unsigned*>(self, 0x70);
        const unsigned size =
            first != nullptr ? static_cast<unsigned>(last - first) : 0u;
        if (first != nullptr &&
            size < static_cast<unsigned>(At<unsigned*>(self, 0x74) - first)) {
            ::nfs::containers::FillWords(last, 1u, &value);
            At<unsigned*>(self, 0x70) = last + 1;
        } else {
            CodeAt<InsertFn>(0x00710b90u)(order, last, 1u, &value);
        }
    }

    // 0x0072072D: each place swapped with a random one while the values
    // differ; the bound is read again on every step.
    for (unsigned index = 0;; ++index) {
        unsigned* const first = At<unsigned*>(self, 0x6c);
        if (first == nullptr ||
            index >= static_cast<unsigned>(At<unsigned*>(self, 0x70) - first)) {
            break;
        }
        const unsigned pick = ::nfs::Named<RandomFn>(&::nfs::math::RandomBelow)(
            static_cast<unsigned>(At<unsigned*>(self, 0x70) - first));
        unsigned* const values = At<unsigned*>(self, 0x6c);
        const unsigned mine = values[index];
        const unsigned other = values[pick];
        if (other != mine) {
            values[index] = other;
            At<unsigned*>(self, 0x6c)[pick] = mine;
        }
    }

    ::nfs::sim::TaskQueue::SetPeriodEncoded(
        reinterpret_cast<unsigned>(object_obj->field_4c), 0x3dcccccdu);
    ::nfs::sim::TaskQueue::SetPeriodEncoded(
        reinterpret_cast<unsigned>(object_obj->field_50), 0x3e800000u);
    return self;
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x007200c0, nfs::audio::Construct_7200c0);
NFS_DIAGNOSTIC_CODE(0x007200c0, nfs::audio::Construct_7200c0);
