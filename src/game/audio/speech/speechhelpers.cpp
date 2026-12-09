#include "game/time/published_clock_ticks.h"
#include "game/audio/original_data/low_rdata.h"
#include "game/audio/speech/current_sound_ai.h"
#include "game/audio/speech/speech_event_list.h"
#include "game/memory/runtime_memory.h"
#include "game/audio/banks/message_bank_storage.h"
#include "game/audio/banks/message_bank_runtime.h"
#include "game/audio/streams/sound_stream_channel.h"
#include "game/sim/physics/collision_events.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/audio/speech/speech_cache_slot.h"
#include "game/audio/speech/speech_module_slots.h"
#include "game/attrib/instances/attrib.h"
#include "game/audio/speech/speech_speechflow.h"
#include "game/audio/speech/speech_speechsampledata.h"
#include "game/audio/legacy/class_008b1f28.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

#include "game/audio/legacy/audiomem.h"


// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::sweep28 {
}  // namespace nfs::sweep28


// Bodies of zSpeech.obj that have no file of their own yet.

namespace nfs::audio {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x006FE3E0, 23 bytes. Constructor: words +0x00 and +0x04 zero, +0x08
// and +0x0C minus one, half-word +0x10 zero. Thiscall, `ret`, answers
// this.
void* NFS_THISCALL Construct_6fe3e0(void* self) {
    At<unsigned>(self, 0x4u) = 0u;
    At<unsigned>(self, 0x0u) = 0u;
    At<unsigned>(self, 0x8u) = 0xffffffffu;
    At<unsigned>(self, 0xcu) = 0xffffffffu;
    At<unsigned short>(self, 0x10u) = 0;
    return self;
}

}  // namespace nfs::audio

namespace nfs::audio {
// 0x006FE470, 17 bytes. One when the word at +0x24 is below (unsigned)
// that of the argument. Thiscall, one stack word, `ret 0x4`.
unsigned NFS_THISCALL Before_6fe470(void* self, void* other) {
    return At<unsigned>(self, 0x24u) < At<unsigned>(other, 0x24u) ? 1u : 0u;
}

}  // namespace nfs::audio

namespace nfs::audio {
namespace {
template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(*static_cast<void**>(object), offset);
}


}  // namespace

}  // namespace nfs::audio

namespace nfs::audio {
namespace {

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// ---------------------------------------------------------------------------
// 0x006FF350, 70 bytes. cdecl, bare `ret`, the answer is `out`. The word
// at 0x00925AE8 is read first; the entry `index` of the table at
// 0x0099222C gives its +0x40 instead, unless the entry is none or its
// stream (+0x2C, tested at +0x04 by SndStrmWrapper::IsPlaying, 0x004B21B0,
// thiscall) is playing. The entry is read again after the test.
unsigned* Pick_6ff350(unsigned* out, int index) {
    const unsigned fallback = Global<unsigned>(NFS_AT(publishedWorldClockTicks));
    void* const entry = ReadSpeechModuleSlot(index);
    if (entry != nullptr) {
        void* const stream = At<void*>(entry, 0x2c);
        using PlayingFn = bool NFS_THISCALL(void* self);
        if (stream == nullptr ||
            !reinterpret_cast<::nfs::audio::SoundStreamBuffer*>(static_cast<unsigned char*>(stream) + 0x4)->IsPlaying()) {
            *out = At<unsigned>(ReadSpeechModuleSlot(index), 0x40);
            return out;
        }
    }
    *out = fallback;
    return out;
}

}  // namespace nfs::audio

namespace nfs::audio {
namespace {

// The audio memory manager at 0x00912840.
void* AudioMemory() {
    return ::nfs::audio::kPool;
}

}  // namespace

// ---------------------------------------------------------------------------
// 0x006FF3A0, 122 bytes. cdecl, bare `ret`. Nothing while the flag at
// 0x0099223C is clear. Otherwise 0x00832EC7 runs; in mode 1 (0x00992234)
// the objects at 0x00992230 and 0x0099222C are deleted through their slot
// +0x00 with 1 and both words cleared, in mode 3 only the second; the
// block at 0x00992240 goes back to the audio memory manager
// (AudioMemoryManager::FreeMemory, 0x004AC0E0, thiscall, `ret 0x4`) -- the
// word is left as it is -- and the flag is cleared.
void Release_6ff3a0() {
    if (Global<unsigned char>(NFS_AT(bss_0099223C)) == 0u) {
        return;
    }
    MessageBankRuntime::Shutdown();
    using DeleteFn = void NFS_THISCALL(void* self, unsigned flags);
    const unsigned mode = ::nfs::audio::SpeechManagerPhase();
    if (mode == 1u) {
        void* const first = NFS_OBJ(bss_00992230);
        if (first != nullptr) {
            Slot<DeleteFn>(first, 0x0)(first, 1u);
        }
        NFS_OBJ(bss_00992230) = nullptr;
        void* const second = NFS_OBJ(bss_0099222C);
        if (second != nullptr) {
            Slot<DeleteFn>(second, 0x0)(second, 1u);
        }
        NFS_OBJ(bss_0099222C) = nullptr;
    } else if (mode == 3u) {
        void* const second = NFS_OBJ(bss_0099222C);
        if (second != nullptr) {
            Slot<DeleteFn>(second, 0x0)(second, 1u);
        }
        NFS_OBJ(bss_0099222C) = nullptr;
    }
    void* const block = NFS_OBJ(bss_00992240);
    if (block != nullptr) {
        using FreeFn = void NFS_THISCALL(void* pool, void* block);
        ::nfs::CodeAt<FreeFn>(0x004ac0e0u)(AudioMemory(), block);
    }
    Global<unsigned char>(NFS_AT(bss_0099223C)) = 0u;
}

}  // namespace nfs::audio

namespace nfs::audio {
namespace {

}  // namespace


}  // namespace nfs::audio

namespace nfs::audio {
namespace {using ThisFn_7008c0 = void NFS_THISCALL(void* self);

}  // namespace

}  // namespace nfs::audio

namespace nfs::audio {
namespace {using WordFn = void NFS_THISCALL(void* self, int word);

}  // namespace

// 0x00700C80, 38 bytes. vtable 0x008B1D98 slot 105. Clear +0xC, +0x24,
// +0x28 and +0x2C, set +0x20 to 32767.0f, call own slot +0xC with -1
// (thiscall, one stack word: nothing is popped after it) and clear +0xC
// again. thiscall, bare `ret`.
void NFS_THISCALL Reset_700c80(void* self) {
    auto* const flow = static_cast<::nfs::audio::Speech_SpeechFlow*>(self);
    auto* const object = static_cast<::nfs::audio::Class_008B1F28*>(self);
    flow->field_c = 0u;
    object->field_24 = 0u;
    object->field_20 = 32767.0f;
    object->field_28 = 0u;
    object->field_2c = 0u;
    Slot<WordFn>(self, 0xc)(self, -1);
    flow->field_c = 0u;
}

}  // namespace nfs::audio

namespace nfs::audio {
// 0x00700ED0, 19 bytes. Unless the word at +0x3C is five to seven
// (signed), tail-jumps into slot +0x14. Thiscall, `ret`.
void NFS_THISCALL Step_700ed0(void* self) {
    const int state = At<int>(self, 0x3cu);
    if (state < 5 || state > 7) {
        Slot<ThisFn_7008c0>(self, 0x14u)(self);
    }
}

}  // namespace nfs::audio

namespace nfs::audio {
// 0x00700FE0, 33 bytes. Register this+0x48 (null for a null self) as a
// collision listener of the argument under the name at 0x00890FC0
// (Sim::Collision::AddListener, 0x006FBEA0, cdecl, no answer). thiscall,
// `ret 0x4`.
void NFS_THISCALL Listen_700fe0(void* self, void* owner) {
    void* const subject =
        self != nullptr ? static_cast<unsigned char*>(self) + 0x48 : nullptr;
    ::nfs::sim::CollisionEvents::AddListener(
        subject, owner, reinterpret_cast<const char*>(NFS_AT(soundAIFactoryName)));
}

}  // namespace nfs::audio

namespace nfs::audio {
// ---------------------------------------------------------------------------
// 0x007029C0, 99 bytes. thiscall, `ret 0x4`. The array (+0x00 data, +0x04
// capacity, +0x08 count, +0x0C flags) takes `capacity` sixteen-byte
// records from the audio pool at 0x00912840 (0x004AC040, thiscall,
// `ret 0xc`, named by 0x008B1CCC), keeping only bit 0 of the flags; the
// old records move over through 0x00708D80 (thiscall, `ret 0xc`, with 1).
// That repeats while the flags without bit 0 stay above 200. A zero
// capacity does nothing.
void NFS_THISCALL Reserve_7029c0(void* self, unsigned capacity) {
    if (capacity == 0u) {
        return;
    }
    using AllocFn = void* NFS_THISCALL(void* pool, unsigned size,
                                       const void* name, unsigned);
    using MoveFn = void NFS_THISCALL(void* self, void* old, unsigned count,
                                     unsigned flag);
    auto* const cache = SpeechCacheFromTable(self);
    do {
        const unsigned old_capacity = cache->field_20;
        void* const old = cache->field_1c;
        cache->field_28 &= 1u;
        cache->field_20 = capacity;
        cache->field_24 = 0u;
        cache->field_1c = static_cast<unsigned char*>(::nfs::CodeAt<AllocFn>(0x004ac040u)(
            ::nfs::audio::kPool, capacity << 4,
            reinterpret_cast<const void*>(NFS_AT(rdata_008B1CCC)), 0u));
        ::nfs::CodeAt<MoveFn>(0x00708d80u)(self, old, old_capacity, 1u);
    } while ((cache->field_28 & ~1u) > 200u);
}

}  // namespace nfs::audio

namespace nfs::audio {
namespace {
using PlainFn = void NFS_THISCALL(void* self);

}  // namespace

// ---------------------------------------------------------------------------
// 0x007040F0, 62 bytes. cdecl, bare `ret`. Only while 0x0099223C is set:
// 0x00831F03 runs, and the stream (+0x2C, its +0x04) of the manager at
// 0x00992230 for 0, or of the one at 0x0099222C for 2, is purged
// (SndStrmWrapper::PurgeStream, 0x004B2580, thiscall) by a tail jump.
void Purge_7040f0(int which) {
    if (*reinterpret_cast<const unsigned char*>(NFS_AT(bss_0099223C)) == 0) {
        return;
    }
    using PlainFn = void NFS_THISCALL(void* self);
    MessageBankStorage::ReleaseResidents();
    unsigned address;
    if (which == 0) {
        address = NFS_AT(bss_00992230);
    } else if (which == 2) {
        address = NFS_AT(bss_0099222C);
    } else {
        return;
    }
    void* const manager = *reinterpret_cast<void* const*>(address);
    reinterpret_cast<::nfs::audio::SoundStreamBuffer*>(At<unsigned char*>(manager, 0x2c) + 0x4)->Stop();
}

}  // namespace nfs::audio

namespace nfs::audio {
// Slot +0xC of the object's table: thiscall, one word.
using Set704710Fn = void NFS_THISCALL(void* self, unsigned state);

// 0x00704710, 34 bytes. Unless the speech manager at [0x00993CC8] is
// missing or has bit 0x100 of +0x54 set, sets +0x10 to 3 and calls slot
// +0xC of the object with 2. Thiscall, bare `ret`.
void NFS_THISCALL Stop_704710(void* self) {
    void* const manager = Global<void*>(NFS_ADDR(::nfs::audio::CurrentSoundAI()));
    if (manager == nullptr) {
        return;
    }
    if (((At<unsigned>(manager, 0x54u) >> 8) & 1u) != 0) {
        return;
    }
    void** const table = At<void**>(self, 0x0u);
    At<unsigned>(self, 0x10u) = 3u;
    reinterpret_cast<Set704710Fn*>(table[0xc / 4])(self, 2u);
}

}  // namespace nfs::audio

namespace nfs::audio {
// ---------------------------------------------------------------------------
// 0x00705060, 80 bytes. thiscall with `this` unused, `ret 0x4`; called
// from 0x0071FA90. The speech id is looked up (0x007018C0, cdecl, which
// writes two words and answers whether it knew the id); the first word
// maps through the table at 0x007050B0: 1 to 1, 2 and 4 to 2, 8 to 4. An
// unknown id or any other word answers -1.
int NFS_THISCALL Channel_705060(void*, int id) {
    using LookupFn = bool(int id, int* first, int* second);
    int first;
    int second;
    if (!::nfs::CodeAt<LookupFn>(0x007018c0u)(id, &first, &second)) {
        return -1;
    }
    switch (first) {
    case 1:
        return 1;
    case 2:
    case 4:
        return 2;
    case 8:
        return 4;
    default:
        return -1;
    }
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x006fe3e0, nfs::audio::Construct_6fe3e0);
NFS_DIAGNOSTIC_CODE(0x006fe3e0, nfs::audio::Construct_6fe3e0);
NFS_BIND_CODE(0x006fe470, nfs::audio::Before_6fe470);
NFS_DIAGNOSTIC_CODE(0x006fe470, nfs::audio::Before_6fe470);
NFS_BIND_CODE(0x006ff350, nfs::audio::Pick_6ff350);
NFS_DIAGNOSTIC_CODE(0x006ff350, nfs::audio::Pick_6ff350);
NFS_BIND_CODE(0x006ff3a0, nfs::audio::Release_6ff3a0);
NFS_DIAGNOSTIC_CODE(0x006ff3a0, nfs::audio::Release_6ff3a0);
NFS_BIND_CODE(0x00700c80, nfs::audio::Reset_700c80);
NFS_DIAGNOSTIC_CODE(0x00700c80, nfs::audio::Reset_700c80);
NFS_BIND_CODE(0x00700ed0, nfs::audio::Step_700ed0);
NFS_DIAGNOSTIC_CODE(0x00700ed0, nfs::audio::Step_700ed0);
NFS_BIND_CODE(0x00700fe0, nfs::audio::Listen_700fe0);
NFS_DIAGNOSTIC_CODE(0x00700fe0, nfs::audio::Listen_700fe0);
NFS_BIND_CODE(0x007029c0, nfs::audio::Reserve_7029c0);
NFS_DIAGNOSTIC_CODE(0x007029c0, nfs::audio::Reserve_7029c0);
NFS_BIND_CODE(0x007040f0, nfs::audio::Purge_7040f0);
NFS_DIAGNOSTIC_CODE(0x007040f0, nfs::audio::Purge_7040f0);
NFS_BIND_CODE(0x00704710, nfs::audio::Stop_704710);
NFS_DIAGNOSTIC_CODE(0x00704710, nfs::audio::Stop_704710);
NFS_BIND_CODE(0x00705060, nfs::audio::Channel_705060);
NFS_DIAGNOSTIC_CODE(0x00705060, nfs::audio::Channel_705060);
