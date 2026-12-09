#include "game/audio/effects/common_sound.h"
#include "game/audio/state/audio_feature_gates.h"
#include "game/audio/effects/eax_sound_tables.h"
#include "game/string/formatting/formatter.h"
#include "game/audio/effects/frontend_sound.h"
#include "game/audio/effects/playback_gain.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/audio/effects/eaxsound.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs {
unsigned HashString(const char* text);
}  // namespace nfs
namespace nfs::audio {
void NFS_THISCALL Done_4e0850(void* self);
void OfferCars_4c2100();
void* EAXSound_GetSndBase_Object(unsigned handle);
void* NFS_STDCALL Lookup_4aeaa0(unsigned key);
}  // namespace nfs::audio
namespace nfs::frontend {
void NFS_THISCALL Hermes_Message_Deliver(void* self);
}  // namespace nfs::frontend
namespace nfs::message {
void* NFS_THISCALL MControlPathfinder_MControlPathfinder(void* self, unsigned char first, unsigned second, unsigned third, unsigned fourth);
}  // namespace nfs::message


// EAXSound, zEAXSound.obj.

namespace nfs::audio {
long double NFS_THISCALL PlaybackGain(const EAXSound* sound) {
    struct GainLevels {
        float master;
        unsigned reserved;
        float inGame;
        float other;
    };
    static_assert(offsetof(EAXSound, unk_24) == 0x24);
    const auto& levels = *reinterpret_cast<const GainLevels*>(sound->unk_24);
    // Only the selected input is read, as an x87 load can raise an exception.
    const float selected = sound->mode == 1
        ? static_cast<const volatile float&>(levels.inGame)
        : static_cast<const volatile float&>(levels.other);
    return static_cast<long double>(selected) * levels.master;
}

namespace {


int FormatLine(char* buffer, int capacity, const char* format, ...) {
    __builtin_va_list arguments;
    __builtin_va_start(arguments, format);
    const int written = ::nfs::str::format::PrintfFormatter::FormatBounded(buffer, capacity - 1, format,
                                            arguments);
    buffer[capacity - 1] = '\0';
    __builtin_va_end(arguments);
    return written;
}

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

// 0x004AE940, 60 bytes. Stops a UI effect by number, nothing while the
// sound flag at 0x008F86F8 is clear. Numbers below 0x17 (signed `jge`)
// go to the player at +0x5C, the rest, less 0x17, to the player at +0x58;
// either through its vtable slot +0x10 as a tail jump that keeps the
// stack word, so the slot is thiscall with one word. A null player does
// nothing. The one caller (0x0052C6A6) never reads eax. Thiscall,
// `ret 0x4`.

void NFS_THISCALL StopUi_4ae940(void* self, int number) {
    auto* const eaxsound = static_cast<::nfs::audio::EAXSound*>(self);
    if (Global<int>(NFS_ADDR(::nfs::audio::AudioGates().masterMask)) == 0) {
        return;
    }
    if (number < 0x17) {
        void* const player = eaxsound->unk_5c;
        if (player != nullptr) {
            static_cast<CommonSound*>(player)->StopToken(static_cast<unsigned>(number));
        }
        return;
    }
    void* const player = eaxsound->unk_58;
    if (player != nullptr) {
        static_cast<FrontEndSound*>(player)->StopToken(
            static_cast<unsigned>(number - 0x17));
    }
}

}  // namespace nfs::audio

namespace nfs::audio {
namespace {
using PlainFn = void NFS_THISCALL(void* self);

}  // namespace

// 0x004AEFE0, 53 bytes. Deliver a 0x20-byte MControlPathfinder message
// (0x00405DA0, thiscall, `ret 0x10`: 1, 0, 0, 0) whose +0x4 is the hash
// (0x005CC240, cdecl) of the name at 0x008969C0 (0x0065FAF0, thiscall).
// The argument is not read. stdcall, `ret 0x4`.
using Send4aefe0HashFn = unsigned(const char* text);
using Send4aefe0MakeFn = void* NFS_THISCALL(void* self, unsigned char first,
                                            unsigned second, unsigned third,
                                            unsigned fourth);

void NFS_THISCALL Send_4aefe0(void* /*self*/, unsigned unused) {
    static_cast<void>(unused);
    unsigned char storage[0x20];
    const unsigned named = ::nfs::Named<Send4aefe0HashFn>(&::nfs::HashString)(
        reinterpret_cast<const char*>(NFS_AT(rdata_008969BC, 0x4)));
    void* const message = ::nfs::Named<Send4aefe0MakeFn>(&::nfs::message::MControlPathfinder_MControlPathfinder)(
        storage, 1u, 0u, 0u, 0u);
    At<unsigned>(message, 0x4) = named;
    ::nfs::Named<PlainFn>(&::nfs::frontend::Hermes_Message_Deliver)(message);
}

}  // namespace nfs::audio

namespace nfs::audio {
// 0x004AF0E0, 39 bytes. EAXSound::DestroyEAXHeli: when 0x008F86F8 is set,
// look the key up (0x004D96B0, thiscall on [0x00911F8C], `ret 0x4`) and
// call slot +0x1C of what was found. stdcall, `ret 0x4`.
using Find4af0e0Fn = void* NFS_THISCALL(void* self, unsigned key);

void NFS_STDCALL DestroyHeli_4af0e0(unsigned key) {
    if (Global<unsigned>(NFS_ADDR(::nfs::audio::AudioGates().masterMask)) == 0u) {
        return;
    }
    void* const node = ::nfs::CodeAt<Find4af0e0Fn>(0x004d96b0u)(
        NFS_OBJ(bss_00911F8C), key);
    if (node != nullptr) {
        Slot<PlainFn>(node, 0x1c)(node);
    }
}

}  // namespace nfs::audio

namespace nfs::audio {
namespace {// 0x004AEAA0, EAXSound::GetSFXBase_Object: stdcall, `ret 0x4`.
using LookupFn = void* NFS_STDCALL(unsigned key);

}  // namespace

// 0x004E0850: thiscall, bare `ret`.
using Countdown4b8bf0Fn = void NFS_THISCALL(void* object);

// 0x004B8BF0, 68 bytes. EAXSound::START_321Countdown. Only when both words
// 0x008F86F8 and 0x008F86FC are set: marks bit 0 of +0x114 in the object of
// 0x40010010 (if there is one) and hands the object of 0x40000050 to
// 0x004E0850 (a tail jump). Thiscall, bare `ret`; `this` is not read.
void NFS_THISCALL Start321Countdown_4b8bf0(void*) {
    if (Global<int>(NFS_ADDR(::nfs::audio::AudioGates().masterMask)) == 0) {
        return;
    }
    if (Global<int>(NFS_ADDR(::nfs::audio::AudioGates().streamedAudioMask)) == 0) {
        return;
    }
    void* const first = ::nfs::Named<LookupFn>(&::nfs::audio::Lookup_4aeaa0)(0x40010010u);
    if (first != nullptr) {
        At<unsigned>(first, 0x114u) |= 1u;
    }
    void* const second = ::nfs::Named<LookupFn>(&::nfs::audio::Lookup_4aeaa0)(0x40000050u);
    if (second != nullptr) {
        ::nfs::Named<Countdown4b8bf0Fn>(&::nfs::audio::Done_4e0850)(second);
    }
}

}  // namespace nfs::audio

namespace nfs::audio {
// 0x004B8DB0, 45 bytes. Print the object's name and its +0x20 into
// 0x00911E9C with the format 0x00896F74 (" %s, 0x%x ", bSPrintf 0x004647C0,
// cdecl) and point 0x008EE560 at that buffer. The name comes from slot +0x8,
// thiscall with no stack words: the word pushed before that call is the
// last bSPrintf argument, laid out early, and `add esp,0x10` at 0x004B8DCD
// takes it off with the other three. No caller reads eax. stdcall,
// `ret 0x4`.
using Name4b8db0SlotFn = const char* NFS_THISCALL(void* self);

void NFS_THISCALL SetCsisName_4b8db0(void* /*self*/, void* object) {
    const unsigned tag = At<unsigned>(object, 0x20);
    const char* const name = Slot<Name4b8db0SlotFn>(object, 0x8)(object);
    constexpr int kLineCapacity = static_cast<int>(
        sizeof(::nfs::copy::Bss_00911E9C::text));
    FormatLine(
        &NFS_OBJ(bss_00911E9C, .text[0]), kLineCapacity,
        reinterpret_cast<const char*>(NFS_AT(rdata_00896F74)), name, tag);
    Global<unsigned>(NFS_AT(data_008EE560)) = NFS_AT(bss_00911E9C);
}

}  // namespace nfs::audio

namespace nfs::audio {
namespace {using ObjectFn_4b8ed0 = void*(unsigned key);

}  // namespace

// 0x004B8ED0, 27 bytes. Word +0x0C of the sound object for the key
// (0x004AEB10, cdecl), or 0x009143C0 without one. Cdecl, `ret`.
unsigned GetPointer_4b8ed0(unsigned key) {
    void* const object = ::nfs::Named<ObjectFn_4b8ed0>(&::nfs::audio::EAXSound_GetSndBase_Object)(key);
    if (object == nullptr) {
        return NFS_AT(bss_0091436C, 0x54);
    }
    return At<unsigned>(object, 0xcu);
}

}  // namespace nfs::audio

namespace nfs::audio {
// 0x004B8EF0, 71 bytes. Hand the out-callback block (E+8) to the sound
// object of the given key (EAXSound::GetSndBase_Object 0x004AEB10, cdecl)
// at its +0xC when there is one, and clear the block's fifteen words
// either way. The object stays in eax; the body is stored as a callback,
// so the answer is kept. cdecl, bare `ret`.
using SetOut4b8ef0FindFn = void*(unsigned key);

void* SetOutCallback_4b8ef0(unsigned key, unsigned* block) {
    void* const object =
        ::nfs::Named<SetOut4b8ef0FindFn>(&::nfs::audio::EAXSound_GetSndBase_Object)(key);
    if (object != nullptr) {
        At<unsigned*>(object, 0xc) = block;
    }
    ::nfs::FillWords(block, 0u, 15u);
    return object;
}

}  // namespace nfs::audio

namespace nfs::audio {
// 0x004B8F40, 49 bytes. Find the sound object of the id (0x004AEB10,
// cdecl); none answers false. Otherwise keep the callback at +0x10 (a set
// callback gets 1 at its +0x3C) and answer the byte +0x38 of the object
// at +0x14 as it is, 0 when there is none. cdecl, bare `ret`.
using Callback4b8f40FindFn = void*(unsigned handle);

unsigned char SetInputCallback_4b8f40(unsigned handle, void* callback) {
    void* const object =
        ::nfs::Named<Callback4b8f40FindFn>(&::nfs::audio::EAXSound_GetSndBase_Object)(handle);
    if (object == nullptr) {
        return 0u;
    }
    At<void*>(object, 0x10) = callback;
    if (callback != nullptr) {
        At<unsigned>(callback, 0x3c) = 1u;
    }
    void* const input = At<void*>(object, 0x14);
    if (input == nullptr) {
        return 0u;
    }
    return At<unsigned char>(input, 0x38);
}

}  // namespace nfs::audio

namespace nfs::audio {
// 0x004C75E0, 50 bytes. Mix-map ready: clear the byte 0x00911FFA, connect
// the orphans of every state manager in the thirteen slots from
// 0x00911F60 up to 0x00911F94 that is set (0x004D9570, thiscall), then
// tail-jump to 0x004C2100 (cdecl, no arguments; the ecx it is given,
// 0x00911FA8's word, is not read there). cdecl, bare `ret`.
using Ready4c75e0OfferFn = void();

void MixMapReady_4c75e0() {
    NFS_OBJ(bss_00911FFA, .field_00) = 0u;
    auto& managers = SoundStateManagerSlots();
    void** const managerEnd = ::nfs::Opaque(managers + kSoundStateManagerSlotCount);
    for (void** slot = ::nfs::Opaque(managers + 0); slot != managerEnd; ++slot) {
        void* const manager = *::nfs::Opaque(slot);
        if (manager != nullptr) {
            ::nfs::CodeAt<PlainFn>(0x004d9570u)(manager);
        }
    }
    ::nfs::Named<Ready4c75e0OfferFn>(&::nfs::audio::OfferCars_4c2100)();
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x004ae940, nfs::audio::StopUi_4ae940);
NFS_DIAGNOSTIC_CODE(0x004ae940, nfs::audio::StopUi_4ae940);
NFS_BIND_CODE(0x004aebb0, nfs::audio::PlaybackGain);
NFS_DIAGNOSTIC_CODE(0x004aebb0, nfs::audio::PlaybackGain);
NFS_BIND_CODE(0x004aefe0, nfs::audio::Send_4aefe0);
NFS_DIAGNOSTIC_CODE(0x004aefe0, nfs::audio::Send_4aefe0);
NFS_BIND_CODE(0x004af0e0, nfs::audio::DestroyHeli_4af0e0);
NFS_DIAGNOSTIC_CODE(0x004af0e0, nfs::audio::DestroyHeli_4af0e0);
NFS_BIND_CODE(0x004b8bf0, nfs::audio::Start321Countdown_4b8bf0);
NFS_DIAGNOSTIC_CODE(0x004b8bf0, nfs::audio::Start321Countdown_4b8bf0);
NFS_BIND_CODE(0x004b8db0, nfs::audio::SetCsisName_4b8db0);
NFS_DIAGNOSTIC_CODE(0x004b8db0, nfs::audio::SetCsisName_4b8db0);
NFS_BIND_CODE(0x004b8ed0, nfs::audio::GetPointer_4b8ed0);
NFS_DIAGNOSTIC_CODE(0x004b8ed0, nfs::audio::GetPointer_4b8ed0);
NFS_BIND_CODE(0x004b8ef0, nfs::audio::SetOutCallback_4b8ef0);
NFS_DIAGNOSTIC_CODE(0x004b8ef0, nfs::audio::SetOutCallback_4b8ef0);
NFS_BIND_CODE(0x004b8f40, nfs::audio::SetInputCallback_4b8f40);
NFS_DIAGNOSTIC_CODE(0x004b8f40, nfs::audio::SetInputCallback_4b8f40);
NFS_BIND_CODE(0x004c75e0, nfs::audio::MixMapReady_4c75e0);
NFS_DIAGNOSTIC_CODE(0x004c75e0, nfs::audio::MixMapReady_4c75e0);
