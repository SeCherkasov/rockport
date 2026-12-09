#include "game/audio/state/audio_clock_state.h"
#include "game/audio/registry/audio_group_registry_slots.h"
#include "game/audio/commands/sound_track_commands.h"
#include "game/audio/registry/audio_group_registry.h"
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
int GetVoiceProperty_82ea50(int property, int kind, void* object, void* other);
using GetVoiceProperty_82ea50Fn = int (int property, int kind, void* object, void* other);
int Place_82faf0(int step, int divisor, int offset, void* record);
using Place_82faf0Fn = int (int step, int divisor, int offset, void* record);
int Reset_829260(void* self);
using Reset_829260Fn = int (void* self);
int StepPastMarkers_830260(int position, int wanted, int carried, int flags);
using StepPastMarkers_830260Fn = int (int position, int wanted, int carried, int flags);
void SetVoiceProperty_82ed40(int property, int kind, int value, void* first, void* second);
using SetVoiceProperty_82ed40Fn = void (int property, int kind, int value, void* first, void* second);
}  // namespace nfs::audio



// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::audio {
int QueryReady_82e350(void* entry);
int Restart_82ff80(void* voice);

}  // namespace nfs::audio



// Run, EA library unit 22.

// Sound path condition/action interpreter (unassigned_22.obj).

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

// Every callee below is cdecl: the original clears the pushed words
// itself after each call.
using Eval82efb0Fn = int(int operand, unsigned mode, void* object,
                         void* context);
using Clock82efb0Fn = int NFS_THISCALL(void* self);
using Nudge82efb0Fn = void NFS_THISCALL(void* self);
using Toggle82efb0Fn = void NFS_THISCALL(void* self, unsigned flag);
using Describe82efb0Fn = int(void* object, void* frame);
using Scale82efb0Fn = int(unsigned a, unsigned b, unsigned c, void* frame);
using Trace82efb0Fn = void(unsigned format, void* name, int index);

// The rule's +0x8 is stored as a halfword (`mov WORD PTR [esi+0x8],ax` at
// 0x0082F157) and later or-ed as a word (0x0082F17F..0x0082F188); the halfword
// goes through memcpy so that the word read sees it under -O3.
inline void StoreHalf82efb0(void* base, unsigned offset, short value) {
    __builtin_memcpy(static_cast<unsigned char*>(base) + offset, &value,
                     sizeof value);
}
using Object82efb0Fn = void(void* object);
using Ready82efb0Fn = int(void* object);
using Start82efb0Fn = int(int voice, int index, unsigned kind, int one);
using Setter82efb0Fn = void(void* object, unsigned a, int value, int b);
using Lookup82efb0Fn = void*(int key, int mask);
using Post82efb0Fn = void(unsigned key, void* record);
using Store82efb0Fn = void(unsigned slot, unsigned mode, int value,
                           void* object, void* context);
using Signal82efb0Fn = void(unsigned key, int a, int b);
using Finish82efb0Fn = void(void* rule, unsigned flag, void* track);
using Match82efb0Fn = int(void* rule, void* context);

int Eval_82efb0(int operand, unsigned mode, void* object, void* context) {
    return ::nfs::Named<::nfs::audio::GetVoiceProperty_82ea50Fn>(&::nfs::audio::GetVoiceProperty_82ea50)(operand, mode, object,
                                                    context);
}

void MarkDone_82efb0(void* rule) {
    At<unsigned>(rule, 0x4) |= 0x8000u;
}

void* Track_82efb0(void* context) {
    const unsigned index = At<unsigned char>(context, 0xf);
    return static_cast<unsigned char*>(context) + index * 12u + 8u;
}

// Opcodes 4..6: an 8-bit field index and a signed 7-bit extra, the value
// from bits 16..31 (`shr eax,0x10`).
template <unsigned Target>
void SetField_82efb0(void* object, void* rule, unsigned control,
                     unsigned operand, void* context) {
    const int value =
        Eval_82efb0(static_cast<int>(operand >> 16), (control >> 0x12) & 3u,
                    object, context);
    ::nfs::CodeAt<Setter82efb0Fn>(Target)(
        object, operand & 0xffu, value,
        static_cast<int>(operand << 17) >> 25);
    MarkDone_82efb0(rule);
}

// Opcodes 16..17: a 14-bit field index and a signed 3-bit extra, the
// value from bits 18..31 (`shr eax,0x12`).
template <unsigned Target>
void SetWide_82efb0(void* object, void* rule, unsigned control,
                    unsigned operand, void* context) {
    const int value =
        Eval_82efb0(static_cast<int>(operand >> 18), (control >> 0x12) & 3u,
                    object, context);
    ::nfs::CodeAt<Setter82efb0Fn>(Target)(
        object, operand & 0x3fffu, value,
        static_cast<int>(operand << 15) >> 29);
    MarkDone_82efb0(rule);
}

}  // namespace


// 0x0082EFB0, 2368 bytes. Runs one rule (arg 2) of a sound path in the
// context (arg 1). Each of the 24 target bits of rule+0x00 names an
// object (0x0082CAA0 on the key built with the mask at [0x009C2964]+0x14);
// objects without a handler at +0x12C, or refused by the two flag tests
// at 0x0082F044..0x0082F05F, are passed over. The opcode is bits 8..14 of
// rule+0x04 minus one, an 18-way table at 0x0082F8F0 (entries 9..11
// share one body); operands come from 0x0082EA50 and the dword rule+0x08,
// read once on entry into [ebp-0x4]. Opcode 0 is the condition (table at
// 0x0082F94C: always, equal, unequal, greater, less, not less, not
// greater) and returns from inside the loop; opcode 13 folds its two
// operands through the table at 0x0082F938 (+, -, *, /, %). Opcode 3
// saves the 0x140-byte object and the cursor [0x009C2964]+0x1100 and puts
// both back when the voice cannot start. Bit 15 of rule+0x04 is the
// result, answered in eax at every exit. Cdecl, bare `ret`.
int Run_82efb0(void* context, void* rule) {
    unsigned char saved[0x140];
    unsigned char frame[0x1c];
    const unsigned savedCursor =
        At<unsigned>(Global<void*>(::nfs::audio::ActiveBankAddress()), 0x1100);
    const unsigned operand = At<unsigned>(rule, 0x8);
    const int low16 = static_cast<short>(operand);
    for (unsigned i = 0; i < 0x18u; ++i) {
        const unsigned targets = At<unsigned>(rule, 0x0);
        const unsigned bit = 1u << i;
        if ((bit & targets) == 0) {
            continue;
        }
        const unsigned mask = At<unsigned>(Global<void*>(::nfs::audio::ActiveBankAddress()), 0x14);
        const unsigned key =
            (((targets & 0xff000000u) | 0xf0000000u) & mask) | bit;
        void* const object = ::nfs::audio::AudioGroupRegistry::FindCommand(key);
        if (object == nullptr) {
            continue;
        }
        void* const handler = At<void*>(object, 0x12c);
        if (handler == nullptr) {
            continue;
        }
        const unsigned high = At<unsigned>(rule, 0x0) & 0xf0000000u;
        const bool single = ((high >> 28) & 1u) != 0;
        const bool any = (high & 0xe0000000u) != 0;
        if (single && (At<unsigned char>(object, 0xb) & 0x80u) == 0) {
            continue;
        }
        if (any && !single && At<int>(object, 0x8) < 0) {
            continue;
        }
        const unsigned control = At<unsigned>(rule, 0x4);
        switch (((control >> 8) & 0x7fu) - 1u) {
            case 0: {
                const unsigned kind = (control >> 20) & 7u;
                if (kind == 3u) {
                    MarkDone_82efb0(rule);
                    return 1;
                }
                if (kind == 4u) {
                    MarkDone_82efb0(rule);
                    if (::nfs::CodeAt<Match82efb0Fn>(0x0082e8e0u)(
                            rule, context) != 0) {
                        const unsigned now = At<unsigned>(context, 0x8);
                        if (now == ::nfs::audio::AudioGroupTimestamp()) {
                            At<unsigned>(context, 0x8) = now + 1u;
                        }
                        At<unsigned>(rule, 0x4) &= 0xffff7fffu;
                        NFS_OBJ(bss_009C29C8) =
                            ::nfs::audio::AudioGroupTimestamp();
                    }
                    return static_cast<int>(
                        (At<unsigned>(rule, 0x4) >> 15) & 1u);
                }
                const int left = Eval_82efb0(low16, (control >> 16) & 3u,
                                             object, context);
                const int right = Eval_82efb0(
                    static_cast<int>(operand) >> 16,
                    (At<unsigned>(rule, 0x4) >> 0x12) & 3u, object, context);
                if ((At<unsigned char>(rule, 0x6) & 3u) == 1u &&
                    static_cast<short>(operand) == 0x11) {
                    const int state =
                        ::nfs::CodeAt<Ready82efb0Fn>(0x0082e980u)(object);
                    if (right == 4 && state == 1) {
                        MarkDone_82efb0(rule);
                    }
                }
                const unsigned current = At<unsigned>(rule, 0x4);
                const unsigned test = (current >> 23) & 7u;
                if (test <= 6u) {
                    bool result;
                    switch (test) {
                        case 0:
                            result = true;
                            break;
                        case 1:
                            result = left == right;
                            break;
                        case 2:
                            result = left != right;
                            break;
                        case 3:
                            result = left > right;
                            break;
                        case 4:
                            result = left < right;
                            break;
                        case 5:
                            result = left >= right;
                            break;
                        default:
                            result = left <= right;
                            break;
                    }
                    At<unsigned>(rule, 0x4) =
                        (current & ~0x8000u) | (result ? 0x8000u : 0u);
                }
                const unsigned after = At<unsigned>(rule, 0x4);
                if ((after & 0x700000u) != 0) {
                    ::nfs::CodeAt<Finish82efb0Fn>(0x0082e850u)(
                        rule, (after >> 15) & 1u, Track_82efb0(context));
                    MarkDone_82efb0(rule);
                    continue;
                }
                if ((At<unsigned>(rule, 0x4) & 0x8000u) == 0) {
                    ::nfs::CodeAt<Finish82efb0Fn>(0x0082e850u)(
                        rule, 0u, Track_82efb0(context));
                }
                At<unsigned>(rule, 0x4) ^= 0x8000u;
                NFS_OBJ(bss_009C29C4) = ::nfs::audio::AudioGroupTimestamp();
                return 1;
            }
            case 1: {
                int value = Eval_82efb0(low16, (control >> 0x12) & 3u,
                                        object, context);
                const int limit = static_cast<int>(operand) >> 16;
                if (limit > 0 && limit < value) {
                    value = 0;
                }
                if ((At<unsigned>(rule, 0x4) & 0xc0000u) == 0x40000u &&
                    low16 >= 0x14 && low16 <= 0x16) {
                    const int kept = At<short>(rule, 0xa);
                    if (kept == 0 || kept > value) {
                        At<short>(rule, 0xa) = static_cast<short>(value);
                    }
                    if (value > 0) {
                        value = static_cast<int>(
                            ::nfs::audio::AudioGroupTimestamp() + 0xbb8u);
                    }
                }
                void* const clock = NFS_OBJ(bss_009C29A8);
                const int now = Slot<Clock82efb0Fn>(clock, 0x10)(clock);
                if (value > now - At<int>(context, 0x8)) {
                    continue;
                }
                At<short>(rule, 0xa) = 0;
                MarkDone_82efb0(rule);
                continue;
            }
            case 2: {
                if (static_cast<short>(operand) == 0) {
                    Slot<Nudge82efb0Fn>(handler, 0x8)(handler);
                    if (::nfs::CodeAt<Describe82efb0Fn>(0x0082fa40u)(
                            object, frame) < 0) {
                        MarkDone_82efb0(rule);
                        continue;
                    }
                    const int scaled = ::nfs::Named<::nfs::audio::Place_82faf0Fn>(&::nfs::audio::Place_82faf0)((operand >> 16) & 0xfu,
                                     1u << ((operand >> 20) & 0xfu),
                                     (operand >> 24) & 0xfu, frame);
                    StoreHalf82efb0(rule, 0x8, static_cast<short>(scaled));
                    continue;
                }
                void* const clock = NFS_OBJ(bss_009C29A8);
                const int now = Slot<Clock82efb0Fn>(clock, 0x10)(clock);
                if (low16 > now - At<int>(context, 0x8)) {
                    continue;
                }
                At<unsigned>(rule, 0x4) |= 0x8000u;
                At<unsigned>(rule, 0x8) |= 0xffffu;
                continue;
            }
            case 3: {
                ::nfs::CopyWords(saved, object, 0x50u);
                int index = Eval_82efb0(low16, (control >> 16) & 3u, object,
                                        context);
                const int group = Eval_82efb0(
                    static_cast<int>(operand << 8) >> 24,
                    (At<unsigned>(rule, 0x4) >> 0x12) & 3u, object, context);
                if (index < -1 ||
                    index > static_cast<int>(At<unsigned short>(
                                At<void*>(Global<void*>(::nfs::audio::ActiveBankAddress()), 0x18),
                                0x12))) {
                    if ((NFS_OBJ(data_0090D1E4, .field_00) & 0x20u) != 0) {
                        ::nfs::CodeAt<Trace82efb0Fn>(0x0082f9b0u)(
                            NFS_AT(rdata_008C613C, 0x4),
                            static_cast<unsigned char*>(object) + 0xfc,
                            index);
                    }
                    index = -1;
                }
                if (index >= 0) {
                    void* record = nullptr;
                    if (group < 0) {
                        record = ::nfs::audio::AudioGroupRegistry::FindRecord(
                            index);
                    } else {
                        const int count = At<unsigned short>(
                            At<void*>(Global<void*>(::nfs::audio::ActiveBankAddress()), 0x18),
                            0x12);
                        int slot = 0;
                        bool found = false;
                        for (; slot < count; ++slot) {
                            record = ::nfs::audio::AudioGroupRegistry::FindRecord(slot);
                            if (((At<unsigned>(record, 0x0) >> 0x15) &
                                 0x3fu) == static_cast<unsigned>(group) &&
                                At<short>(record, 0x0) == 0) {
                                if (--index == 0) {
                                    found = true;
                                    break;
                                }
                            }
                        }
                        if (!found) {
                            continue;
                        }
                        index = slot;
                    }
                    if (record == nullptr) {
                        continue;
                    }
                    if ((At<unsigned char>(record, 0x2) & 0x1fu) !=
                        At<unsigned char>(object, 0x0)) {
                        continue;
                    }
                }
                if ((At<unsigned>(object, 0x8) & 0x4000000u) != 0) {
                    continue;
                }
                const int voice = At<short>(object, 0x4);
                if ((operand & 0x1000000u) != 0) {
                    ::nfs::Named<::nfs::audio::Reset_829260Fn>(&::nfs::audio::Reset_829260)(object);
                }
                if (::nfs::Named<Ready82efb0Fn>(&::nfs::audio::QueryReady_82e350)(object) != 0) {
                    const unsigned kind = At<unsigned char>(object, 0x1);
                    At<unsigned>(object, 0x8) |= 0x1f00000u;
                    At<short>(object, 0x4) = static_cast<short>(
                        ::nfs::Named<::nfs::audio::StepPastMarkers_830260Fn>(&::nfs::audio::StepPastMarkers_830260)(
                            voice, index, kind, 1));
                    if (::nfs::Named<Ready82efb0Fn>(&::nfs::audio::Restart_82ff80)(object) >=
                        0) {
                        MarkDone_82efb0(rule);
                        continue;
                    }
                }
                At<unsigned>(Global<void*>(::nfs::audio::ActiveBankAddress()), 0x1100) =
                    savedCursor;
                ::nfs::CopyWords(object, saved, 0x50u);
                continue;
            }
            case 4:
                SetField_82efb0<0x0082d6c0u>(object, rule, control, operand,
                                             context);
                continue;
            case 5:
                SetField_82efb0<0x0082d740u>(object, rule, control, operand,
                                             context);
                continue;
            case 6:
                SetField_82efb0<0x0082d700u>(object, rule, control, operand,
                                             context);
                continue;
            case 16:
                SetWide_82efb0<0x0082d780u>(object, rule, control, operand,
                                            context);
                continue;
            case 17:
                SetWide_82efb0<0x0082d7d0u>(object, rule, control, operand,
                                            context);
                continue;
            case 7: {
                const int value = Eval_82efb0(low16, (control >> 0x12) & 3u,
                                              object, context);
                const unsigned marked = At<unsigned>(rule, 0x4) | 0x8000u;
                At<unsigned>(rule, 0x4) = marked;
                ::nfs::Named<::nfs::audio::SetVoiceProperty_82ed40Fn>(&::nfs::audio::SetVoiceProperty_82ed40)(
                    (operand >> 16) & 0xffu, (marked >> 16) & 3u, value,
                    object, context);
                continue;
            }
            case 8: {
                const unsigned wanted = operand & 0xffffffu;
                const int value =
                    Eval_82efb0(static_cast<int>(wanted),
                                (control >> 16) & 3u, object, context);
                const int limit =
                    static_cast<unsigned>(value) == wanted ? -1 : 0xffff;
                void* const entry =
                    AudioGroupRegistry::FindCommandInCurrentGroup(value, limit);
                if (entry != nullptr) {
                    void* const record =
                        AudioGroupRegistry::CopyRecordToCurrentArena(entry);
                    if (record != nullptr) {
                        const unsigned mine = At<unsigned>(
                            Global<void*>(::nfs::audio::ActiveBankAddress()), 0x14);
                        AudioGroupRegistry::SubmitRecord(
                            mine | 0xf0000000u, record);
                    }
                }
                MarkDone_82efb0(rule);
                continue;
            }
            case 9:
            case 10:
            case 11: {
                const unsigned wanted = operand & 0xffffffu;
                if (wanted == 0) {
                    AudioGroupRegistry::ClearCurrentRecordFlags();
                } else {
                    void* const entry =
                        AudioGroupRegistry::FindCommandInCurrentGroup(
                            static_cast<int>(wanted), -1);
                    if (entry != nullptr) {
                        AudioGroupRegistry::SetRecordFlag(
                            entry, (operand >> 24) & 1u);
                    }
                }
                MarkDone_82efb0(rule);
                continue;
            }
            case 12: {
                const int first = Eval_82efb0(
                    static_cast<int>(operand >> 16), (control >> 0x12) & 3u,
                    object, context);
                const int second = Eval_82efb0(
                    low16, At<unsigned char>(rule, 0x6) & 3u, object,
                    context);
                Signal82efb0Fn* const signal =
                    Global<Signal82efb0Fn*>(NFS_AT(bss_009C2970));
                if (signal != nullptr) {
                    signal(key, first, second);
                }
                MarkDone_82efb0(rule);
                continue;
            }
            case 13: {
                const unsigned slot = operand & 0xffu;
                const int left = Eval_82efb0(static_cast<int>(slot),
                                             (control >> 16) & 3u, object,
                                             context);
                const int right = Eval_82efb0(
                    static_cast<int>(operand) >> 16,
                    (At<unsigned>(rule, 0x4) >> 0x12) & 3u, object, context);
                const unsigned marked = At<unsigned>(rule, 0x4) | 0x8000u;
                At<unsigned>(rule, 0x4) = marked;
                int value;
                switch (((operand >> 8) & 0xffu) - 1u) {
                    case 0:
                        value = left + right;
                        break;
                    case 1:
                        value = left - right;
                        break;
                    case 2:
                        value = right * left;
                        break;
                    case 3:
                        value = left / right;
                        break;
                    case 4:
                        value = left % right;
                        break;
                    default:
                        value = left;
                        break;
                }
                ::nfs::Named<::nfs::audio::SetVoiceProperty_82ed40Fn>(&::nfs::audio::SetVoiceProperty_82ed40)(
                    slot, (marked >> 16) & 3u, value, object, context);
                continue;
            }
            case 14: {
                const int value =
                    Eval_82efb0(static_cast<int>(operand & 0xffffu),
                                (control >> 0x12) & 3u, object, context);
                At<unsigned>(rule, 0x4) |= 0x8000u;
                if (value <= 0) {
                    const unsigned flags = At<unsigned>(object, 0x8);
                    At<unsigned>(object, 0x8) =
                        flags ^ (((operand << 9) ^ flags) & 0x2000000u);
                    void* const owner = At<void*>(object, 0x12c);
                    Slot<Toggle82efb0Fn>(owner, 0x10)(owner,
                                                      (operand >> 16) & 1u);
                } else if ((operand & 0x10000u) != 0) {
                    At<int>(object, 0x70) =
                        static_cast<int>(::nfs::audio::AudioGroupTimestamp()) +
                        value;
                } else {
                    At<int>(object, 0x74) =
                        static_cast<int>(::nfs::audio::AudioGroupTimestamp()) +
                        value;
                }
                continue;
            }
            case 15: {
                const int value =
                    Eval_82efb0(static_cast<int>(operand & 0xffu),
                                (control >> 0x12) & 3u, object, context);
                At<unsigned>(rule, 0x4) |= 0x8000u;
                if ((operand & 0xff00u) != 0) {
                    ::nfs::audio::SoundTrackCommands::RetireLoadedTrack(
                        static_cast<::nfs::audio::SoundTrackRecord*>(object), value);
                } else {
                    ::nfs::audio::SoundTrackCommands::LoadSubBank(object, value);
                }
                continue;
            }
            default:
                At<unsigned>(rule, 0x4) = control | 0x8000u;
                continue;
        }
    }
    return static_cast<int>((At<unsigned>(rule, 0x4) >> 15) & 1u);
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x0082efb0, nfs::audio::Run_82efb0);
NFS_DIAGNOSTIC_CODE(0x0082efb0, nfs::audio::Run_82efb0);
