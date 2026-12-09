#include "core/hook.h"
#include "core/original.h"
#include "game/audio/mixer/nfsmixmap.h"
#include "game/audio/original_data/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::audio {
int Lookup_4e4120(int value);
long double Curve_4e4060(int steps);
}  // namespace nfs::audio



// 0x004E9B30, 764 bytes, thiscall -- `this` in ecx at 0x004E9B34
// (`mov ebx,ecx`) -- and a bare `ret` at 0x004E9E29 with nothing on the stack:
// the farthest frame slot the body reads is [esp+0x2C] at 0x004E9DAB, which is
// four below the return address and is the copy of `this` the prologue parks
// at 0x004E9B45. One caller, 0x004F4270.
//
// Three jump tables sit immediately behind the `ret`, at 0x004E9E2C,
// 0x004E9E40 and 0x004E9E54, five words each; they are read below as the three
// switches they are.
//
// The body walks the pairs at self+0x16C -- eight bytes each, self+0x188 of
// them, both re-read every turn (0x004E9E08, 0x004E9E0E) -- and packs one
// sixteen-bit setting per descriptor into the halves of the words at
// second+0x10.
//
// Each pair is {first, second}. first+0x0C points at a run of words whose
// head carries two fields: the count in the low nibble and the kind in the
// nibble at bit 24 (0x004E9B6F, 0x004E9B78). The descriptors themselves start
// one word later (0x004E9B75).
//
// The bit at (second+0x10)+0x3C decides between the two halves of the body
// (0x004E9B7B).
//
// Clear: one setting is written and it comes from the kind alone -- table
// 0x004E9E54 gives 0 for kind 1, 25000 for kind 2 and -10000 for everything
// else, the default included. The descriptor it is packed against is the
// first one (0x004E9DCD reads the pointer the head left behind).
//
// Set: every descriptor in the run is packed in turn. Each carries its slot in
// bits 26..30, its index in bits 21..25 and a signed sixteen-bit trim in its
// low half (0x004E9BAF, 0x004E9BDD, 0x004E9BEA). The slot picks both the word
// -- (second+0x10) + (slot >> 1)*4 -- and the half of it: the value is shifted
// by (slot & 1)*16 and the other half is kept through 0xFFFF shifted by
// ((slot - 1) & 1)*16 (0x004E9BBD, 0x004E9BCF, 0x004E9D7E..0x004E9D8F).
//
// Which value is packed depends on whether the descriptor's index is inside
// the limit in the signed byte at first+0x0A, masked to five bits
// (0x004E9BA4). Inside, the entry at (second+0x0C)[index] joins in, and a
// descriptor with its top bit set short-circuits to the half-word at
// ((entry+0x04)+0x08) (0x004E9C10). Outside, only second+0x08 and the trim
// are used.
//
// The two switches that follow (tables 0x004E9E2C and 0x004E9E40) agree on
// their shape and differ in their clamps. Kind 0 and kind 4 share an arm in
// both; kind 3 and anything above 4 fall to the default.
//
// One asymmetry is deliberate and is worth naming, because it looks like a
// mistake in either direction: kind 1 inside the limit sends a sum below
// -4800 to zero (0x004E9C9E), while kind 1 outside the limit sends the same
// sum to -4800 (0x004E9D31). The two arms are otherwise the same clamp.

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

// Both are ours already (carsfxleaves.cpp) and both are reached by address
// here, which is what CodeAt says.

// 0x004E4120. cdecl, bare `ret`, the answer in eax.
using LookupFn = int(int value);

// 0x004E4060. cdecl, and the answer is left in st(0) at full width --
// 0x004E40E4 and 0x004E410F are `fmulp` immediately before the `ret`.
using CurveFn = long double(int steps);

// 0x007C4B80 is __ftol: st(0) truncated into eax with the value popped.
int Truncate(long double value) {
    return static_cast<int>(value);
}

int Clamp(int value, int low, int high) {
    if (value < low) {
        return low;
    }
    return value > high ? high : value;
}

}  // namespace

void NFS_THISCALL PackVoiceParameters_4e9b30(void* self) {
    auto* const obj = static_cast<::nfs::audio::NFSMixMap*>(self);
    if (obj->field_188 <= 0) {
        return;
    }

    unsigned char* cursor = static_cast<unsigned char*>(At<void*>(self, 0x16c));
    int turn = 0;
    do {
        void* const first = At<void*>(cursor, 0x0);
        void* const second = At<void*>(cursor, 0x4);
        void* const bank = At<void*>(second, 0x10);

        unsigned* head = static_cast<unsigned*>(At<void*>(first, 0xc));
        const unsigned header = *head;
        const int kind = (static_cast<int>(header) >> 24) & 0xf;
        const int count = static_cast<int>(header & 0xfu);
        unsigned* descriptor = head + 1;

        if ((At<unsigned char>(bank, 0x3c) & 1) != 0) {
            int left = count;
            while (left > 0) {
                const unsigned packed = *descriptor;
                const int trim = static_cast<short>(packed);
                const int limit =
                    At<signed char>(At<void*>(cursor, 0x0), 0xa) & 0x1f;
                const int slot = (static_cast<int>(packed) >> 26) & 0x1f;
                const int index = (static_cast<int>(packed) >> 21) & 0x1f;
                const int shift = (slot & 1) * 16;
                const unsigned keep = 0xffffu << (((slot - 1) & 1) * 16);
                unsigned* const target =
                    static_cast<unsigned*>(At<void*>(second, 0x10)) +
                    (slot >> 1);

                int value;
                if (limit > 0 && index < limit) {
                    void* const entry =
                        static_cast<void**>(At<void*>(second, 0xc))[index];
                    if (static_cast<int>(packed) < 0) {
                        value = static_cast<int>(
                            At<unsigned>(At<void*>(entry, 0x4), 0x8) & 0xffffu);
                    } else {
                        switch (kind) {
                            case 0:
                            case 4: {
                                const int sum =
                                    At<int>(At<void*>(entry, 0x4), 0xc) +
                                    At<int>(second, 0x8) + trim;
                                value = ::nfs::Named<LookupFn>(&::nfs::audio::Lookup_4e4120)(
                                    Clamp(sum, -10000, 0));
                                break;
                            }
                            case 1: {
                                const int sum =
                                    At<int>(At<void*>(entry, 0x4), 0x14) +
                                    At<int>(second, 0x8) + trim;
                                if (sum > 2400) {
                                    value = 2400;
                                } else if (sum < -4800) {
                                    // Zero, not -4800: the arm outside the
                                    // limit clamps the other way.
                                    value = 0;
                                } else {
                                    value = sum;
                                }
                                break;
                            }
                            case 2:
                                value = Clamp(At<int>(second, 0x8) + trim,
                                              -10000, 0);
                                break;
                            default:
                                value = At<int>(second, 0x8);
                                break;
                        }
                    }
                } else {
                    const int sum = At<int>(second, 0x8) + trim;
                    switch (kind) {
                        case 0:
                        case 4:
                            value = ::nfs::Named<LookupFn>(&::nfs::audio::Lookup_4e4120)(
                                Clamp(sum, -10000, 0));
                            break;
                        case 1:
                            value = Clamp(sum, -4800, 2400);
                            break;
                        case 2:
                            value = Truncate(
                                ::nfs::Named<CurveFn>(&::nfs::audio::Curve_4e4060)(
                                    Clamp(sum, -10000, 0)) *
                                Global<const float>(NFS_AT(rdata_008970E8)));
                            break;
                        default:
                            value = Clamp(sum, 0, 25000);
                            break;
                    }
                }

                *target = (*target & keep) |
                          ((static_cast<unsigned>(value) & 0xffffu) << shift);
                ++descriptor;
                --left;
            }
        } else {
            int value = -10000;
            if (kind == 1) {
                value = 0;
            } else if (kind == 2) {
                value = 25000;
            }

            const unsigned packed = *descriptor;
            const int slot = (static_cast<int>(packed) >> 26) & 0x1f;
            const int shift = (slot & 1) * 16;
            const unsigned keep = 0xffffu << (((slot - 1) & 1) * 16);
            unsigned* const target =
                static_cast<unsigned*>(bank) + (slot >> 1);
            *target = (*target & keep) |
                      ((static_cast<unsigned>(value) & 0xffffu) << shift);
        }

        cursor += 8;
        ++turn;
    } while (turn < obj->field_188);
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x004e9b30, nfs::audio::PackVoiceParameters_4e9b30);
NFS_DIAGNOSTIC_CODE(0x004e9b30, nfs::audio::PackVoiceParameters_4e9b30);
