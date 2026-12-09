#include "core/original_data/shared/shared_float_operands.h"
#include "game/time/published_clock_ticks.h"
#include "game/audio/speech/current_sound_ai.h"
#include "game/audio/legacy/soundai.h"
#include "game/audio/speech/speech_code_groups.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::audio {
bool IsVehicleTypeOK_7050d0();;
using IsVehicleTypeOK_7050d0Fn = bool();;
unsigned NFS_THISCALL EAXDispatch_NoVehicleDescription(void* self);;
using EAXDispatch_NoVehicleDescriptionFn = unsigned NFS_THISCALL(void* self);;
}  // namespace nfs::audio
namespace nfs::nis {
unsigned NFS_THISCALL EAXDispatch_VehicleDescription(void* self);;
using EAXDispatch_VehicleDescriptionFn = unsigned NFS_THISCALL(void* self);;
}  // namespace nfs::nis
namespace nfs::sweep28 {
int PickCount_71da00(int requested);;
using PickCount_71da00Fn = int(int requested);;
}  // namespace nfs::sweep28

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::audio {
void NFS_THISCALL Apply_70ad40(void* self);
}  // namespace nfs::audio
namespace nfs::math {
long double RandomScaled(float scale);
}  // namespace nfs::math
namespace nfs::sweep28 {
int PickCount_71da50(int requested);
}  // namespace nfs::sweep28



// Handle, zSpeech.obj.

// 0x0071EA00, 528 bytes. thiscall, `ret 0x4` -- one stack argument, the
// message, and the object in ecx (`mov esi,ecx` right after the argument is
// read).
//
// A message handler. The message carries its body at [message+0x10]; a null
// body leaves at once, and it is the only exit taken before `push ebx`, which
// is why the head of the body has two returns four bytes apart.
//
// The selector is [body+0x8], and MSVC compiled it as a two-level table: the
// code is offset by 0x50 (`add eax,0xFFFFFFB0`), refused above 0xB3, and then
// read through the byte table at 0x0071EC40 into the twelve-entry jump table at
// 0x0071EC10. Both were read out of the image; the sixteen codes that reach an
// arm are
//
//     0x50, 0xF5, 0x103  -> the gate on [0x00993CC8]
//     0x59, 0xDE, 0x5F, 0xD5 -> copy the payload word into [self+0x5C]
//     0x62               -> the same, but only the value 0x40, and as 1
//     0x66               -> 0x0071DA50 and the close at 0x0070AD40
//     0x6A, 0x6C, 0xA9   -> raise bit 5 of [self+0x4C], once
//     0x71               -> the two-way arm on the payload's first word
//     0xA0               -> drop bit 5 and hand 0x6B to 0x0070C520
//     0xA6               -> merge the payload word into the mask at [self+0x44]
//     0xE8               -> the coin flip between 0x007179B0 and 0x00717A10
//
// and every other code in 0x50..0x103 falls straight through to the epilogue.
//
// [self+0x5C] is set to 2 before the switch, so an arm that does not touch it
// leaves 2 behind. Nine of the arms end at the shared tail 0x0071EA7B -- bit 2
// of [self+0x4C] up and the stamp from [0x00925AE8] into [self+0x3C]; the other
// five return without it.
//
// 0x004B1D60 is the payload accessor: `lea eax,[ecx+0x40]`, and it writes 0x40
// through the size pointer when one is given. The call sites here pass none, so
// the `test eax,eax` that follows can never fail -- it is the original's and is
// kept.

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

inline float Constant(unsigned address) {
    return *reinterpret_cast<const float*>(address);
}

// 0x004B1D60 -- `ret 0x4`, the message body in ecx.
using PayloadFn = void* NFS_THISCALL(void* body, int* size);
// 0x00708430 -- `ret 0x4`, the object in ecx.
// 0x0071DA50, 0x0071DA00 -- bare `ret`, one stack argument.
using OpenFn = int(int kind);
using CloseFn = int (int handle);
// 0x0070AD40 -- bare `ret`, no stack arguments, the object in ecx.
using FinishFn = void NFS_THISCALL(void* self);
// 0x007050D0 -- bare `ret`, no stack arguments, answer in al.
using ReadyFn = bool ();
// 0x0045DA70 -- bare `ret`, one float argument, the answer left in st(0) by
// `fmul [0x00894158]`, so it is taken at full width.
using RandomFn = long double(float);
// 0x007179B0, 0x00717A10 -- bare `ret`, no stack arguments, object in ecx.
using PlayFn = unsigned NFS_THISCALL (void* self);

// The tail nine of the arms share.
void Publish(void* self) {
    At<unsigned>(self, 0x4cu) |= 4u;
    At<unsigned>(self, 0x3cu) = Global<unsigned>(NFS_AT(publishedWorldClockTicks));
}

void* Payload(void* body) {
    return ::nfs::CodeAt<PayloadFn>(0x004b1d60u)(body, nullptr);
}

}  // namespace

// 0x0071EA00, 528 bytes. thiscall, `ret 0x4`.
void NFS_THISCALL Handle_71ea00(void* self, void* message) {
    void* const body = At<void*>(message, 0x10u);
    if (body == nullptr) {
        return;
    }
    At<int>(self, 0x5cu) = 2;

    const unsigned code = static_cast<unsigned>(At<int>(body, 8u));
    if (code - 0x50u > 0xb3u) {
        return;
    }

    switch (code) {
        case 0x50u:
        case 0xf5u:
        case 0x103u: {
            void* const owner = Global<void*>(NFS_ADDR(::nfs::audio::CurrentSoundAI()));
            if (owner != nullptr) {
                void* const held = At<void*>(owner, 0x208u);
                if (held != nullptr &&
                    ((At<unsigned>(held, 0x24u) >> 4) & 1u) != 0u) {
                    return;
                }
            }
            Publish(self);
            return;
        }

        case 0x59u:
        case 0x5fu:
        case 0xdeu:
        case 0xd5u: {
            void* const payload = Payload(body);
            if (payload != nullptr) {
                At<int>(self, 0x5cu) = At<int>(payload, 4u);
            }
            Publish(self);
            return;
        }

        case 0x62u: {
            void* const payload = Payload(body);
            if (payload != nullptr && At<int>(payload, 4u) == 0x40) {
                At<int>(self, 0x5cu) = 1;
            }
            Publish(self);
            return;
        }

        case 0x66u: {
            Global<int>(NFS_AT(bss_00993F5C)) = ::nfs::Named<OpenFn>(&::nfs::sweep28::PickCount_71da50)(0);
            void* const owner = Global<void*>(NFS_ADDR(::nfs::audio::CurrentSoundAI()));
            if (owner == nullptr) {
                return;
            }
            ::nfs::Named<FinishFn>(&::nfs::audio::Apply_70ad40)(owner);
            return;
        }

        case 0x6au:
        case 0x6cu:
        case 0xa9u: {
            const unsigned flags = At<unsigned>(self, 0x4cu);
            if ((flags & 0x20u) != 0u) {
                return;
            }
            At<unsigned>(self, 0x4cu) = flags | 0x20u;
            return;
        }

        case 0x71u: {
            void* const payload = Payload(body);
            if (payload == nullptr) {
                return;
            }
            if (At<int>(payload, 0u) == 2) {
                At<unsigned>(self, 0x4cu) &= 0xfffffff7u;
            } else {
                At<unsigned>(self, 0x4cu) |= 8u;
                void* const owner = Global<void*>(NFS_ADDR(::nfs::audio::CurrentSoundAI()));
                if (owner != nullptr) {
                    const int found = reinterpret_cast<int>(::nfs::audio::SoundAI::FindCopById(
                        owner, At<int>(payload, 0u)));
                    At<int>(self, 0x60u) = found;
                    if (found != 0) {
                        At<unsigned>(owner, 0x54u) |= 0x400u;
                    }
                }
            }
            At<int>(self, 0x5cu) = At<int>(payload, 4u);
            Publish(self);
            return;
        }

        case 0xa0u: {
            const unsigned flags = At<unsigned>(self, 0x4cu);
            if ((flags & 0x20u) != 0u) {
                At<unsigned>(self, 0x4cu) = flags & 0xffffffdfu;
            }
            if (::nfs::audio::SpeechCodeGroups::Contains(0x6b, 4) == 0) {
                return;
            }
            ::nfs::audio::SpeechCodeGroups::RemoveCode(0x6bu);
            return;
        }

        case 0xa6u: {
            void* const payload = Payload(body);
            if (payload == nullptr) {
                return;
            }
            const unsigned bits = At<unsigned>(payload, 4u);
            const unsigned held = At<unsigned>(self, 0x44u);
            if ((bits & held) != 0u) {
                return;
            }
            At<unsigned>(self, 0x44u) = held | bits;
            return;
        }

        case 0xe8u: {
            // The only arm that drops the object: the original reloads esi from
            // [0x00993CC8] here and never touches `self` again.
            void* const owner = Global<void*>(NFS_ADDR(::nfs::audio::CurrentSoundAI()));
            if (owner == nullptr) {
                return;
            }
            if (At<void*>(owner, 0x1d4u) == nullptr) {
                return;
            }

            bool loud = false;
            void* const queue = At<void*>(owner, 0x230u);
            if (queue != nullptr && At<unsigned>(queue, 0u) > 0u &&
                ::nfs::Named<::nfs::audio::IsVehicleTypeOK_7050d0Fn>(&::nfs::audio::IsVehicleTypeOK_7050d0)() != 0) {
                // `test ah,0x41` with `jne` sends "equal", "less" and
                // "unordered" to the quiet arm, so the loud one is the strict
                // `>` and NaN goes with the quiet one, as it does in C++.
                loud = ::nfs::Named<RandomFn>(&::nfs::math::RandomScaled)(1.0f) >
                       Constant(NFS_AT(sharedFloatHalf));
            }

            if (loud) {
                ::nfs::Named<::nfs::nis::EAXDispatch_VehicleDescriptionFn>(&::nfs::nis::EAXDispatch_VehicleDescription)(At<void*>(owner, 0xd8u));
            } else {
                ::nfs::Named<::nfs::audio::EAXDispatch_NoVehicleDescriptionFn>(&::nfs::audio::EAXDispatch_NoVehicleDescription)(At<void*>(owner, 0xd8u));
            }

            const int handle = Global<int>(NFS_AT(bss_00993F5C));
            if (handle <= 0) {
                return;
            }
            ::nfs::Named<::nfs::sweep28::PickCount_71da00Fn>(&::nfs::sweep28::PickCount_71da00)(handle);
            return;
        }

        default:
            return;
    }
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x0071ea00, nfs::audio::Handle_71ea00);
NFS_DIAGNOSTIC_CODE(0x0071ea00, nfs::audio::Handle_71ea00);
