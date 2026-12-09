#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "core/original_data/shared/shared_float_operands.h"
#include "game/time/published_clock_ticks.h"
#include "game/audio/speech/current_sound_ai.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/audio/legacy/soundai.h"
#include "core/original_data/shared/objects.h"

#include "game/attrib/instances/attrib.h"

namespace nfs::audio {
bool CopSpeechFree_7040c0();;
using CopSpeechFree_7040c0Fn = bool();;
unsigned NFS_THISCALL Forward_717530(void* self);;
using Forward_717530Fn = unsigned NFS_THISCALL(void* self);;
}  // namespace nfs::audio

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::audio {
void NFS_THISCALL PickPair_704e70(void* self);
void ReleaseVectorTable_70e570();
}  // namespace nfs::audio
namespace nfs::math {
long double RandomScaled(float scale);
unsigned RandomBelow(unsigned bound);
}  // namespace nfs::math
namespace nfs::sweep28 {
void NFS_THISCALL UpdateBlend_704ad0(void* self);
}  // namespace nfs::sweep28



// SoundAI_SyncPursuit, zSpeech.obj.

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

void** VtableOf(void* self) { return *reinterpret_cast<void***>(self); }

// Every indirect call here is `mov eax,[ecx]; call [eax+N]`: a real vtable,
// with the object in ecx.
template <class Fn>
Fn* Slot(void* self, unsigned offset) {
    return reinterpret_cast<Fn*>(VtableOf(self)[offset / 4]);
}

// +0x8C, +0x34, +0x28, +0x60, +0x70 -- all answered in al and all tested as a
// byte, so none of them is wider than that.
using AskFn = unsigned char NFS_THISCALL(void* self);
// +0x114 -- answered in eax and compared against 2 and 4.
using KindFn = int NFS_THISCALL(void* self);
// +0x20 -- the answer stays in st(0) and the next instruction is `fcomp` or
// `fucompp`, never `fstp DWORD PTR`, so it is used at the full width.
using LevelFn = long double NFS_THISCALL(void* self);
// +0xC -- one stack argument beside the object.
using TellFn = void NFS_THISCALL(void* self, int what);
// +0xF4 -- no stack argument.
using ShutFn = void NFS_THISCALL(void* self);

// 0x00704E70, 0x00704AD0, 0x00717530: thiscall, bare `ret`, nothing on the
// stack; what they leave in eax no caller reads.
using StepThisFn = void NFS_THISCALL(void* self);
// 0x00717530 answers in eax; the named seats drop it.
using Step717530Fn = unsigned NFS_THISCALL(void* self);
// 0x00704E00: thiscall, bare `ret`; the answer is tested against zero.
using AskThisFn = int NFS_THISCALL(void* self);
// 0x0071F6E0 and 0x0071CB10: thiscall with one stack argument, `ret 0x4`.
using TurnFn = void NFS_THISCALL(void* self, int what);
// 0x0070E570 and the six at 0x0071DC00..0x0071DCA0: cdecl, no argument. The
// `push ecx` those six open with is the slot for their own local, not an
// argument -- 0x0071DC0D reads it back as `lea eax,[esp+0xF]`.
using PlainFn = void();
// 0x007040C0: cdecl, no argument, answered in al.
using BusyFn = bool ();
// 0x0045DA70: cdecl, one float argument (`fmul DWORD PTR [esp+0xC]` reaches
// the caller's word), and the answer is left in st(0) at full width.
using RollFn = long double(float);
// 0x0045DA30: cdecl, one argument, the remainder of a division.
using PickFn = unsigned(unsigned);
// 0x00452940 Attrib_ArrayGetCount: `movzx eax,WORD PTR [ecx+2]`, so the count
// is sixteen bits and both comparisons against it are unsigned.
using CountFn = unsigned NFS_THISCALL(const void* array);
// 0x006269B0 Attrib_DefaultValuePtr: the shared block of zeros.
using DefaultFn = const float*(unsigned width);

// A borrowed synchronization turn. The three shared values are already rounded
// through the original volatile float slots before they cross a stage boundary.
class PursuitSynchronization {
public:
    explicit PursuitSynchronization(void* incoming)
        : self(incoming), soundAI(static_cast<SoundAI*>(incoming)) {}

    void SettleDriverPair() {
        // 0x00704E70 is skipped only when the first member is there and reports
        // true while the second is there and reports false; every other shape of
        // the pair, the null ones included, runs it.
        bool settled = false;
        {
            void* const held = soundAI->field_130;
            if (held != nullptr && Slot<AskFn>(held, 0x8c)(held) != 0) {
                void* const mate = soundAI->field_134;
                if (mate != nullptr && Slot<AskFn>(mate, 0x8c)(mate) == 0) {
                    settled = true;
                }
            }
        }
        if (!settled) {
            ::nfs::Named<StepThisFn>(&::nfs::audio::PickPair_704e70)(self);
        }
    }

    void UpdatePhase() {
        void* const driver = soundAI->field_130;
        if (driver == nullptr) {
            const int phase = soundAI->field_1d4;
            if (phase != 3 && phase != 2) {
                if (soundAI->field_134 != nullptr &&
                    static_cast<signed char>(soundAI->field_15d) > 0) {
                    soundAI->field_1d4 = 3;
                } else {
                    soundAI->field_22c = Global<unsigned>(NFS_AT(publishedWorldClockTicks));
                    soundAI->field_1d4 = 2;
                }
            }
        } else {
            bool waiting;
            if (Slot<AskFn>(driver, 0x34)(driver) != 0) {
                waiting = true;
            } else {
                void* const again = soundAI->field_130;
                if (Slot<AskFn>(again, 0x28)(again) == 0) {
                    waiting = true;
                } else {
                    void* const third = soundAI->field_130;
                    waiting = Slot<KindFn>(third, 0x114)(third) == 2;
                }
            }

            unsigned char mood = 0;
            void* const rider = soundAI->field_e0;
            if (rider != nullptr && Slot<AskFn>(rider, 0x60)(rider) != 0) {
                void* const same = soundAI->field_e0;
                mood = Slot<AskFn>(same, 0x70)(same);
            }

            if (waiting) {
                soundAI->field_1d4 = 1;
            } else {
                // The word at +0x148 is compared signed: `cmp cx,di` with `jg`.
                const short pending = soundAI->field_148;
                if (pending == 0 && mood == 0) {
                    soundAI->field_1d4 = 1;
                } else {
                    bool clear = true;
                    if (pending <= 0 && mood != 1) {
                        clear = ::nfs::CodeAt<AskThisFn>(0x00704e00u)(self) != 0;
                    }
                    if (clear) {
                        if (soundAI->field_1d4 != 0) {
                            const int span = static_cast<int>(
                                Global<unsigned>(NFS_AT(publishedWorldClockTicks)) -
                                soundAI->field_22c);
                            soundAI->field_164 = static_cast<float>(span) *
                                                     NFS_OBJ(sharedQuarterMillisecond);
                        }
                        soundAI->field_1d4 = 0;
                    }
                }
            }

            const int phase = soundAI->field_1d4;
            if (phase == 0 || phase == 1) {
                soundAI->field_14c = 0;
                soundAI->field_150 = 0;
            }
        }
    }

    void BuildTimingWindow() {
        const unsigned now = Global<unsigned>(NFS_AT(publishedWorldClockTicks));
        const int since = static_cast<int>(now - soundAI->field_218);
        volatile float slice_slot =
            static_cast<float>(since) * NFS_OBJ(sharedQuarterMillisecond);
        slice = slice_slot;
        if (soundAI->field_1d4 == 0) {
            soundAI->field_22c = now;
            soundAI->field_218 = now;
        } else {
            soundAI->field_21c = now;
        }

        void* const first_record = soundAI->field_184;
        const float* first;
        if (::nfs::CodeAt<CountFn>(0x00452940u)(
                static_cast<unsigned char*>(first_record) + 0x10) > 0) {
            first = &At<float>(first_record, 0x18);
        } else {
            first = ::nfs::CodeAt<DefaultFn>(0x006269b0u)(4);
        }

        void* const near_record = soundAI->field_184;
        volatile float near_slot = At<float>(near_record, 0x7c) + *first;
        near_limit = near_slot;

        const float* second;
        if (::nfs::CodeAt<CountFn>(0x00452940u)(
                static_cast<unsigned char*>(near_record) + 0x10) > 1) {
            second = &At<float>(near_record, 0x1c);
        } else {
            second = ::nfs::CodeAt<DefaultFn>(0x006269b0u)(4);
        }

        void* const far_record = soundAI->field_184;
        volatile float far_slot = At<float>(far_record, 0x7c) + *second;
        far_limit = far_slot;
    }

    void AdvanceDispatch() {
        do {
            // `test bl,ah` with bl = 5 and `jp` past the block: the mask takes C0
            // and C2, and parity sends {greater, equal, unordered} away, so only
            // "less" runs it.
            if (soundAI->field_138 == 0x29a &&
                soundAI->field_1d4 == 0 &&
                soundAI->field_164 < far_limit) {
                At<unsigned>(self, 0x54) &= 0xffffedffu;
                soundAI->field_138 = 1;
                soundAI->field_1d8 = 5;
                ::nfs::Named<PlainFn>(&::nfs::audio::ReleaseVectorTable_70e570)();
                void* const board = Global<void*>(NFS_ADDR(::nfs::audio::CurrentSoundAI()));
                void* const panel = soundAI->field_1fc;
                // `mov edx,[eax+0x54]; shr edx,8; test dl,1` -- bit 0x100.
                if (board != nullptr &&
                    (At<unsigned>(board, 0x54) & 0x100u) == 0) {
                    At<int>(panel, 0x10) = 3;
                    Slot<TellFn>(panel, 0xc)(panel, 2);
                }
                ::nfs::Named<StepThisFn>(&::nfs::sweep28::UpdateBlend_704ad0)(soundAI->field_20c);
            }

            // Every comparison below is `test ah,0x41` with `jne` past the block:
            // C3 and C0 are both clear only on "greater", so the block runs on
            // "greater" alone and a not-a-number never reaches it.
            if (soundAI->field_138 == 2) {
                const int phase = soundAI->field_1d4;
                if ((phase == 1 || phase == 2) && slice > near_limit) {
                    void* const owner = soundAI->field_130;
                    bool fire = true;
                    if (owner != nullptr) {
                        if (Slot<KindFn>(owner, 0x114)(owner) != 2) {
                            fire = false;
                        } else {
                            void* const again = soundAI->field_130;
                            const long double level =
                                Slot<LevelFn>(again, 0x20)(again);
                            fire = level > NFS_OBJ(sharedFloatZero);
                        }
                    }
                    if (fire) {
                        SoundAI::SynchronizePursuitSpeech(self, 0);
                        break;
                    }
                }
            }

            if (soundAI->field_138 != 0x29a) {
                break;
            }

            bool stepped = false;
            {
                const int phase = soundAI->field_1d4;
                // `test ah,0x5` with `jp` past the block again: only "less" runs
                // the second limit, so the window is (near_limit, far_limit).
                if ((phase == 1 || phase == 2) && slice > near_limit &&
                    slice < far_limit &&
                    ::nfs::Named<::nfs::audio::CopSpeechFree_7040c0Fn>(&::nfs::audio::CopSpeechFree_7040c0)() == 0) {
                    void* const owner = soundAI->field_130;
                    bool open = true;
                    if (owner != nullptr) {
                        if (Slot<KindFn>(owner, 0x114)(owner) != 2) {
                            open = false;
                        } else {
                            void* const again = soundAI->field_130;
                            const long double level =
                                Slot<LevelFn>(again, 0x20)(again);
                            open = level > NFS_OBJ(sharedFloatZero);
                        }
                    }
                    if (open) {
                        stepped = true;
                        switch (soundAI->field_1d8) {
                            case 0:
                                ::nfs::CodeAt<PlainFn>(0x0071dc00u)();
                                soundAI->field_1d8 = 1;
                                break;
                            case 1: {
                                const long double roll =
                                    ::nfs::Named<RollFn>(&::nfs::math::RandomScaled)(1.0f);
                                if (roll > NFS_OBJ(sharedFloatHalf)) {
                                    soundAI->field_1d8 = 3;
                                    ::nfs::CodeAt<PlainFn>(0x0071dc80u)();
                                } else {
                                    soundAI->field_1d8 = 2;
                                    const unsigned pick =
                                        ::nfs::Named<PickFn>(&::nfs::math::RandomBelow)(3);
                                    if (pick == 0) {
                                        ::nfs::CodeAt<PlainFn>(0x0071dc20u)();
                                    } else if (pick == 1) {
                                        ::nfs::CodeAt<PlainFn>(0x0071dc40u)();
                                    } else {
                                        ::nfs::CodeAt<PlainFn>(0x0071dc60u)();
                                    }
                                }
                                break;
                            }
                            case 3:
                                ::nfs::CodeAt<PlainFn>(0x0071dca0u)();
                                soundAI->field_1d8 = 4;
                                break;
                            default:
                                soundAI->field_1d8 = 4;
                                break;
                        }
                    }
                }
            }
            if (stepped) {
                break;
            }

            if (soundAI->field_138 != 0x29a) {
                break;
            }
            const int phase = soundAI->field_1d4;
            if (phase != 1 && phase != 2) {
                break;
            }
            void* const owner = soundAI->field_130;
            if (owner != nullptr) {
                if (Slot<KindFn>(owner, 0x114)(owner) != 2) {
                    break;
                }
                void* const again = soundAI->field_130;
                const long double level = Slot<LevelFn>(again, 0x20)(again);
                // `fld 0.0; fucompp; test ah,0x44; jp` away: C3 and C2 leave only
                // "equal" behind, and a not-a-number leaves with the rest.
                if (!(level == NFS_OBJ(sharedFloatZero))) {
                    break;
                }
            }

            bool closed = false;
            if (soundAI->field_1d8 == 4) {
                void* const deep = soundAI->field_130;
                bool ready = true;
                if (deep != nullptr && Slot<KindFn>(deep, 0x114)(deep) != 4) {
                    ready = false;
                }
                if (ready && (At<unsigned>(self, 0x54) & 0x1000u) == 0) {
                    ::nfs::Named<PlainFn>(&::nfs::audio::ReleaseVectorTable_70e570)();
                    ::nfs::Named<::nfs::audio::Forward_717530Fn>(&::nfs::audio::Forward_717530)(soundAI->field_d8);
                    At<unsigned>(self, 0x54) |= 0x1000u;
                    soundAI->field_1d8 = 5;
                    closed = true;
                }
            }
            if (!closed && slice > far_limit) {
                ::nfs::CodeAt<TurnFn>(0x0071cb10u)(self, 0);
            }
        } while (false);
    }

    void PublishAndReleaseRider() {
        // The mode is read once here and the phase after the write below it, which
        // is why the last test can see 2 in one and not in the other.
        const int mode = soundAI->field_138;
        if (mode == 0x3e7) {
            soundAI->field_1d4 = 2;
        }
        const int phase = soundAI->field_1d4;

        float shown;
        if ((phase == 0 || phase == 1) && soundAI->field_130 != nullptr) {
            const int span = static_cast<int>(Global<unsigned>(NFS_AT(publishedWorldClockTicks)) -
                                              soundAI->field_228);
            shown = static_cast<float>(span) * NFS_OBJ(sharedQuarterMillisecond);
        } else {
            shown = NFS_OBJ(earlySharedFloatNegativeOne);
        }
        soundAI->field_140 = shown;

        // 0x00720D84 reads the flag word as a byte: `mov cl,BYTE PTR
        // [esi+0x54]`.
        if ((soundAI->field_54 & 0x40u) != 0) {
            void* const rider = soundAI->field_e0;
            if (rider != nullptr && mode == 2 && phase != 2) {
                Slot<ShutFn>(rider, 0xf4)(rider);
                At<unsigned>(self, 0x54) &= 0xffffffbfu;
            }
        }
    }

private:
    void* const self;
    SoundAI* const soundAI;
    float slice;
    float near_limit;
    float far_limit;
};

}  // namespace

void NFS_THISCALL SoundAI::SynchronizePursuit(void* self) {
    PursuitSynchronization turn(self);
    turn.SettleDriverPair();
    turn.UpdatePhase();
    turn.BuildTimingWindow();
    turn.AdvanceDispatch();
    turn.PublishAndReleaseRider();
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x00720850, nfs::audio::SoundAI::SynchronizePursuit);
NFS_DIAGNOSTIC_CODE(0x00720850, nfs::audio::SoundAI::SynchronizePursuit);
