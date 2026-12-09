#include "game/audio/state/audio_clock_state.h"
#include "game/audio/registry/audio_group_registry_slots.h"
#include "game/audio/banks/csis_instance_registry.h"
#include "game/audio/voices/voice_fade_state.h"
#include "game/audio/banks/message_bank_directory_lookup.h"
#include "game/audio/banks/message_bank_runtime.h"
#include "game/audio/banks/message_bank_layout.h"
#include "game/audio/banks/message_bank_node_lists.h"
#include "game/audio/registry/audio_group_registry.h"
#include "game/audio/commands/sound_track_commands.h"
#include "game/thread/semaphore.h"
#include "game/file/async/async_file.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::audio {
int QueuedBytes_82fd50(void* record);

void RestartVoiceEntry_830440(int index);
void* SlotOf_8293c0(int index);
}  // namespace nfs::audio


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

template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(*static_cast<void**>(object), offset);
}

// The gate every entry of this sound registry takes: 0x009C2974 says the
// registry is up, 0x009C29B0 is the semaphore, 0x00834E6D waits on it and
// answers zero when it got it, 0x00834EC8 gives it back.

void Leave829ac0() {
    void* const gate = Global<NfsPtr>(::nfs::audio::kAudioGroupRegistrySemaphore.Address());
    Global<void*>(::nfs::audio::ActiveBankAddress()) = nullptr;
    ::nfs::thread::Semaphore::Release(static_cast<::nfs::thread::Semaphore*>(gate), 1);
}

}  // namespace

// 0x0082A020, 221 bytes. Take the sound registry down: flush kind 0x0F
// through 0x00829500 when it is up, and when 0x0082CCA0 reports nothing still
// busy, delete the two objects at 0x009C29A8/0x009C29AC (slot 0, flag 1),
// give the gate back, close it (0x00834DE4), hand it to the release hook at
// 0x009C298C and clear the gate and the ready flag. Answers 1 when the
// registry is down. cdecl, `ret`.
int Shutdown_82a020() {
    using DeleteFn = void NFS_THISCALL(void*, int);
    using HookFn = void(void*);

    if (Global<uint8_t>(::nfs::audio::kAudioGroupRegistryOpen.Address()) != 0) {
        AudioGroupRegistry::RemoveBanks(0x0f000000);
    }
    if (AudioGroupRegistry::CountEntries(0x0f000000u) == 0) {
        bool go = true;
        if (Global<uint8_t>(::nfs::audio::kAudioGroupRegistryOpen.Address()) != 0) {
            unsigned deadline = 0;
            go = ::nfs::thread::Semaphore::WaitUntil(static_cast<::nfs::thread::Semaphore*>(Global<NfsPtr>(::nfs::audio::kAudioGroupRegistrySemaphore.Address())), reinterpret_cast<const volatile unsigned*>(&deadline)) == 0;
        }
        if (go) {
            void* const first = NFS_OBJ(bss_009C29A8);
            NFS_OBJ(bss_009C29A8) = nullptr;
            if (first != nullptr) {
                Slot<DeleteFn>(first, 0)(first, 1);
            }
            void* const second = NFS_OBJ(bss_009C29AC);
            NFS_OBJ(bss_009C29AC) = nullptr;
            if (second != nullptr) {
                Slot<DeleteFn>(second, 0)(second, 1);
            }
            if (Global<uint8_t>(::nfs::audio::kAudioGroupRegistryOpen.Address()) != 0) {
                Leave829ac0();
            }
            void* const gate = Global<NfsPtr>(::nfs::audio::kAudioGroupRegistrySemaphore.Address());
            if (gate != nullptr) {
                ::nfs::thread::Semaphore::Close(static_cast<::nfs::thread::Semaphore*>(gate));
                HookFn* const hook = Global<HookFn*>(NFS_AT(bss_009C298C));
                if (hook != nullptr) {
                    hook(gate);
                }
            }
            Global<NfsPtr>(::nfs::audio::kAudioGroupRegistrySemaphore.Address()) = nullptr;
            Global<uint8_t>(::nfs::audio::kAudioGroupRegistryOpen.Address()) = 0;
        }
    }
    return Global<uint8_t>(::nfs::audio::kAudioGroupRegistryOpen.Address()) == 0 ? 1 : 0;
}

// 0x0082CF50, 141 bytes. Check that a file on disk matches a bank entry: load
// its first 0x100 bytes through the loader at 0x009C29A8 (slot +0x20) and
// compare the leading word with the entry's stamp -- word +0x14 of the
// `index`th 16-byte record, or +0x8 when `index` is negative -- of the record
// picked by the low byte of *`bank` the way 0x008293C0 picks it (null when out
// of range, read through regardless as the original does). Answers 0 on a
// match and -43 otherwise; the loaded block goes back through 0x008294A0.
// cdecl, `ret`.
int Verify_82cf50(const unsigned* bank, int index, const char* path) {
    using LoadFn = void* NFS_THISCALL(void*, const char*, int);
    using FreeFn = int (void*);

    void* const loader = NFS_OBJ(bss_009C29A8);
    if (loader == nullptr) {
        return -43;
    }
    void* const block = Slot<LoadFn>(loader, 0x20)(loader, path, 0x100);
    if (block == nullptr) {
        return -43;
    }
    const unsigned stamp = *static_cast<unsigned*>(block);
    const unsigned kind = *bank & 0xffu;
    unsigned char* record = nullptr;
    void* const table = Global<void*>(::nfs::audio::ActiveBankAddress());
    unsigned char* const header = At<unsigned char*>(table, 0x18);
    if (static_cast<int>(kind) < static_cast<int>(header[0xd])) {
        record = header + At<unsigned*>(table, 0x34)[kind] * 4u;
    }
    record = ::nfs::Opaque(record);
    unsigned expected;
    if (index >= 0) {
        expected = At<unsigned>(record, index * 16u + 0x14u);
    } else {
        expected = At<unsigned>(record, 0x8);
    }
    const int answer = expected == stamp ? 0 : -43;
    AudioGroupRegistry::Free(block);
    return answer;
}

// 0x0082D1A0, 193 bytes. Under the registry gate (0x00829410 / 0x00829450)
// attach `owner` to the voice `handle` (+0x12C) and, when the voice's kind
// (low byte of +0) has a record (0x008293C0), feed the owner its two blocks
// (+0xFC to slot +0x5C, +0x7C to slot +0x60), the record (slot +0x4) and the
// product of the signed bytes +2 and +3 over 100 (slot +0x30). Answers -18
// without the gate, 0 once fed, -8 otherwise. cdecl, `ret`.
int Attach_82d1a0(unsigned handle, void* owner) {

    using LeaveFn = int ();
    using RecordFn = void*(int);
    using PointerFn = void NFS_THISCALL(void*, void*);
    using LevelFn = void NFS_THISCALL(void*, int);

    if (::nfs::audio::AudioGroupRegistry::Acquire() == 0) {
        return -18;
    }
    int answer = -8;
    if (::nfs::audio::AudioGroupRegistry::SelectForRequest(handle) != 0) {
        unsigned char* const voice =
            static_cast<unsigned char*>(::nfs::audio::AudioGroupRegistry::FindCommand(handle));
        if (voice != nullptr) {
            At<void*>(voice, 0x12c) = owner;
            if (owner != nullptr) {
                void* const record = ::nfs::Named<RecordFn>(&::nfs::audio::SlotOf_8293c0)(
                    static_cast<int>(At<unsigned>(voice, 0) & 0xffu));
                if (record != nullptr) {
                    Slot<PointerFn>(owner, 0x5c)(owner, voice + 0xfc);
                    Slot<PointerFn>(owner, 0x60)(owner, voice + 0x7c);
                    Slot<PointerFn>(owner, 0x4)(owner, record);
                    const int level =
                        static_cast<signed char>(voice[2]) *
                        static_cast<signed char>(voice[3]) / 100;
                    Slot<LevelFn>(owner, 0x30)(owner, level);
                    answer = 0;
                }
            }
        }
    }
    ::nfs::audio::AudioGroupRegistry::Release();
    return answer;
}

// 0x0082E510, 502 bytes. One service pass over the 24 voices of the current
// bank (table at 0x009C2964, words +0x40..+0x9C). Mode 'B' at 0x0090D1E1 is
// the streaming pass (period from +0x10); otherwise the period is +0xC and
// 0x0082C7B0 is pumped once before and until it answers 0 after. Per voice
// with an owner (+0x12C): live ones (halfword +4 not negative, +0x60 set) run
// the five envelope steps whose halfwords +0x1C..+0x5C are not negative;
// due pause (+0x70) and resume (+0x74) times within half a period of the
// clock 0x009C2980 go to owner slot +0x10 and flip bit 0x02000000 of +0x8;
// in the plain pass a queued restart (+0x11C) goes to 0x00830640. A live,
// running voice of this pass's kind (bit 0x08000000 equal to the mode) with
// no restart queued and a ready owner (slot +0x1C) is measured through
// 0x0082FD50 and, when its deadline +0x6C has come (or, without one, that
// measure is below the low 15 bits of +0x8), restarted by index through
// 0x00830440, first marking +0x1A as -1 when it is 0 and the owner's slot
// +0x2C says so. The measure is 0x0082FD50's own answer (the sum of the
// owner's slot +0x20 over its entries): the `cmp eax,ecx` at 0x0082E6B0
// reads eax after that call, not the ready answer. cdecl, `ret`.
void Service_82e510() {
    using StepFn = void(void*);
    using PauseFn = void NFS_THISCALL(void*, int);
    using RestartFn = int (void*, int);
    using AskFn = int NFS_THISCALL(void*);
    using MeasureFn = int(void*);
    using KickFn = void(int);

    // Kept in a frame byte and read back per voice, as [ebp-0x1] is; a
    // register copy lets GCC split the whole loop in two by the mode.
    volatile bool stream = NFS_OBJ(data_0090D1E1, .field_00) == 0x42;
    unsigned period;
    if (stream) {
        period = At<unsigned>(Global<void*>(::nfs::audio::ActiveBankAddress()), 0x10);
    } else {
        period = At<unsigned>(Global<void*>(::nfs::audio::ActiveBankAddress()), 0xc);
        AudioGroupRegistry::ServiceCurrentRecords();
    }
    int index = 0;
    for (unsigned offset = 0x40; offset < 0xa0u; offset += 4, ++index) {
        unsigned char* const voice =
            At<unsigned char*>(Global<void*>(::nfs::audio::ActiveBankAddress()), offset);
        if (voice == nullptr || At<void*>(voice, 0x12c) == nullptr) {
            continue;
        }
        bool live = false;
        if (At<short>(voice, 0x4) >= 0 && At<unsigned>(voice, 0x60) != 0) {
            live = true;
            if (At<short>(voice, 0x1c) >= 0) {
                ::nfs::audio::VoiceFadeState::StepVolume(
                    reinterpret_cast<::nfs::audio::VoiceFadeState*>(voice));
            }
            if (At<short>(voice, 0x2c) >= 0) {
                ::nfs::audio::VoiceFadeState::StepChannel(
                    reinterpret_cast<::nfs::audio::VoiceFadeState*>(voice));
            }
            if (At<short>(voice, 0x3c) >= 0) {
                ::nfs::CodeAt<StepFn>(0x0082dbb0u)(voice);
            }
            if (At<short>(voice, 0x4c) >= 0) {
                ::nfs::CodeAt<StepFn>(0x0082dd50u)(voice);
            }
            if (At<short>(voice, 0x5c) >= 0) {
                ::nfs::CodeAt<StepFn>(0x0082def0u)(voice);
            }
        }
        const unsigned pauseAt = At<unsigned>(voice, 0x70);
        if (pauseAt != 0 &&
            pauseAt <= (period >> 1) + ::nfs::audio::AudioGroupTimestamp()) {
            void* const owner = At<void*>(voice, 0x12c);
            Slot<PauseFn>(owner, 0x10)(owner, 1);
            At<unsigned>(voice, 0x8) |= 0x2000000u;
            At<unsigned>(voice, 0x70) = 0;
        }
        const unsigned resumeAt = At<unsigned>(voice, 0x74);
        if (resumeAt != 0 &&
            resumeAt <= (period >> 1) + ::nfs::audio::AudioGroupTimestamp()) {
            void* const owner = At<void*>(voice, 0x12c);
            Slot<PauseFn>(owner, 0x10)(owner, 0);
            At<unsigned>(voice, 0x8) &= 0xfdffffffu;
            At<unsigned>(voice, 0x74) = 0;
        }
        if (!stream && At<int>(voice, 0x11c) >= 0) {
            SoundTrackCommands::CompleteTrackLoad(reinterpret_cast<SoundTrackRecord*>(voice),
                                                  At<int>(voice, 0x11c));
        }
        const unsigned flags = At<unsigned>(voice, 0x8);
        if (((flags & 0x8000000u) != 0) != stream || !live ||
            (flags & 0x2000000u) != 0 || At<int>(voice, 0x11c) >= 0) {
            continue;
        }
        void* const owner = At<void*>(voice, 0x12c);
        const int ready = Slot<AskFn>(owner, 0x1c)(owner);
        if (ready == 0) {
            continue;
        }
        const int queued = ::nfs::Named<MeasureFn>(&::nfs::audio::QueuedBytes_82fd50)(voice);
        const unsigned deadline = At<unsigned>(voice, 0x6c);
        if (deadline != 0) {
            if (deadline > ::nfs::audio::AudioGroupTimestamp()) {
                continue;
            }
        } else if (queued >=
                   static_cast<int>(At<unsigned>(voice, 0x8) & 0x7fffu)) {
            continue;
        }
        if (At<short>(voice, 0x1a) == 0) {
            void* const again = At<void*>(voice, 0x12c);
            if (Slot<AskFn>(again, 0x2c)(again) == 0) {
                At<short>(voice, 0x1a) = -1;
            }
        }
        ::nfs::Named<KickFn>(&::nfs::audio::RestartVoiceEntry_830440)(index);
    }
    if (!stream) {
        while (AudioGroupRegistry::ServiceCurrentRecords() != 0) {
        }
    }
}

// 0x00830590, 164 bytes. Under the registry gate, ask whether entry `index`
// of the voice `handle`'s owner is loaded: -13 when the index is negative or
// not below the owner's count (slot +0x6C), -43 when the owner has no such
// entry (slot +0x74), else 0 when the entry's word +0x14 is set and -9999
// when not (`setne; dec; and 0xffffd8f1` at 0x0083060B). -8 without the voice
// or owner, -18 without the gate. cdecl, `ret`.
int IsLoaded_830590(unsigned handle, int index) {

    using LeaveFn = void();
    using CountFn = int NFS_THISCALL(void*);
    using EntryFn = void* NFS_THISCALL(void*, int);

    if (::nfs::audio::AudioGroupRegistry::Acquire() == 0) {
        return -18;
    }
    int answer = -8;
    if (::nfs::audio::AudioGroupRegistry::SelectForRequest(handle) != 0) {
        unsigned char* const voice =
            static_cast<unsigned char*>(::nfs::audio::AudioGroupRegistry::FindCommand(handle));
        if (voice != nullptr) {
            void* const owner = At<void*>(voice, 0x12c);
            if (owner != nullptr) {
                answer = -13;
                if (index >= 0 &&
                    index < Slot<CountFn>(owner, 0x6c)(owner)) {
                    void* const again = At<void*>(voice, 0x12c);
                    void* const entry =
                        Slot<EntryFn>(again, 0x74)(again, index);
                    if (entry == nullptr) {
                        answer = -43;
                    } else {
                        answer = At<unsigned>(entry, 0x14) != 0 ? 0 : -9999;
                    }
                }
            }
        }
    }
    ::nfs::audio::AudioGroupRegistry::Release();
    return answer;
}

// 0x00831714, 110 bytes. Create an instance of the class behind `handle`
// once 0x008313F3 accepts the handle (its negative answer is passed on):
// 16 bytes from 0x00830FBA (-1 when none) with class, count 1 and two clear
// words, every initialiser in the class's list called as fn(object, argument,
// node +0xC), then 0x00830F0B sends the parameters. The result slot is
// cleared first and filled only on success. cdecl, `ret`.
int Create_831714(void** handle, void* argument, void** out) {
    using AllocFn = void*(unsigned);
    using InitFn = void(void*, void*, void*);
    using SendFn = void NFS_THISCALL(void*, void*);

    *out = nullptr;
    const int valid = ::nfs::audio::MessageBankDirectoryLookup::CheckEntryHandle(handle, 0u);
    if (valid < 0) {
        return valid;
    }
    void* const object = ::nfs::audio::MessageBankRuntime::AllocateNode(0x10u);
    if (object == nullptr) {
        return -1;
    }
    At<unsigned>(object, 0x8) = 0;
    At<unsigned>(object, 0xc) = 0;
    At<unsigned>(object, 0x4) = 1;
    void* const type = *handle;
    At<void*>(object, 0x0) = type;
    for (void* node = *static_cast<void**>(type); node != nullptr;
         node = *static_cast<void**>(node)) {
        At<InitFn*>(node, 0x8)(object, argument, At<void*>(node, 0xc));
    }
    ::nfs::audio::MessageBankNodeLists::SendAll(object, reinterpret_cast<unsigned>(argument));
    *out = object;
    return 0;
}

// 0x0083493F, 153 bytes. Bind a loaded Csis module once (byte +0xB marks it
// done; null module or no function table at +4 does nothing). Each of the
// u16 +0x10 function records, 32 bytes apiece from module + [+4], has its
// first word rebased past the table, is set up by 0x0083196B (thiscall on
// record +8), gets the message hook 0x008348DA at +0x18 and the class
// composed from the module bytes +8/+9 and the halfword named by the
// record's index word (module +0x18 on), then is registered through
// 0x00831A4A. cdecl, `ret`.
void Bind_83493f(unsigned char* module) {
    using SetFn = void NFS_THISCALL(void*, void*);

    if (module == nullptr || At<unsigned>(module, 4) == 0 ||
        module[0xb] != 0) {
        return;
    }
    const unsigned count = At<unsigned short>(module, 0x10);
    unsigned char* const table = module + At<unsigned>(module, 4);
    const unsigned end = reinterpret_cast<unsigned>(table) + count * 32u;
    if (static_cast<int>(count) > 0) {
        const unsigned short* cursor =
            reinterpret_cast<const unsigned short*>(module + 0x18);
        unsigned char* record = table + 8;
        int i = 0;
        do {
            unsigned char* const head = record - 8;
            At<unsigned>(head, 0) += end;
            ::nfs::audio::MessageBankDirectoryLookup::FindFunctionLocked(record, head);
            At<unsigned>(record, 0x10) = CodeAddress(0x008348dau);
            const unsigned name =
                At<unsigned short>(module, *cursor * 4u);
            At<unsigned>(record, 0x14) = MessageBankLayout::ComposeRecordClass(
                module[8], module[9], name);
            ::nfs::audio::MessageBankNodeLists::PushHandleLocked(record, record + 8);
            ++cursor;
            ++i;
            record += 0x20;
        } while (i < static_cast<int>(At<unsigned short>(module, 0x10)));
    }
    module[0xb] = 1;
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x0082a020, nfs::audio::Shutdown_82a020);
NFS_DIAGNOSTIC_CODE(0x0082a020, nfs::audio::Shutdown_82a020);
NFS_BIND_CODE(0x0082cf50, nfs::audio::Verify_82cf50);
NFS_DIAGNOSTIC_CODE(0x0082cf50, nfs::audio::Verify_82cf50);
NFS_BIND_CODE(0x0082d1a0, nfs::audio::Attach_82d1a0);
NFS_DIAGNOSTIC_CODE(0x0082d1a0, nfs::audio::Attach_82d1a0);
NFS_BIND_CODE(0x0082e510, nfs::audio::Service_82e510);
NFS_DIAGNOSTIC_CODE(0x0082e510, nfs::audio::Service_82e510);
NFS_BIND_CODE(0x00830590, nfs::audio::IsLoaded_830590);
NFS_DIAGNOSTIC_CODE(0x00830590, nfs::audio::IsLoaded_830590);
NFS_BIND_CODE(0x00831714, nfs::audio::Create_831714);
NFS_DIAGNOSTIC_CODE(0x00831714, nfs::audio::Create_831714);
NFS_BIND_CODE(0x0083493f, nfs::audio::Bind_83493f);
NFS_DIAGNOSTIC_CODE(0x0083493f, nfs::audio::Bind_83493f);
