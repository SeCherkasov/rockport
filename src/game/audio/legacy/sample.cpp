#include "game/anim/blending/reverse_sample_policy.h"
#include "game/math/scalar/integer_conversion.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/anim/legacy/class_008958b8.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::math {
unsigned char NFS_THISCALL Sample_4a58c0(void* self, float time, void* output, void* mask);
}  // namespace nfs::math
namespace nfs::sweep39 {
}  // namespace nfs::sweep39



// Sample, zEAXSound.obj.

// 0x004A9550 -- slot 26 of vtable_00895868. thiscall, three stack arguments,
// `ret 0xC` at 0x004A9923 and 0x004A993D; the answer is the `mov al,0x1` at
// 0x004A991D, so it is a byte and always one.
//
// The third argument is the bit table of wanted channels. When it is given,
// the whole body is 0x004A58C0's -- and the original simply hands the three
// arguments over to it at 0x004A9933 and returns whatever it answered, without
// touching eax. That call goes by address, so it is written with CodeAt.
//
// What is left here is the same walk with no table: every channel is taken.
// The object still caches the last key in +0x1C and +0x28, and +0x3C, which
// holds the table the cache was built against, is cleared on the way in -- a
// non-zero one there means the cache belongs to the filtered path and is
// thrown away.
//
// The clip at +0x0C is read exactly as 0x004A58C0 reads it: channel count at
// +0x06, a second count at +0x07, ids at +0x0C, optional key times at +0x08,
// key count as a word at +0x04, fraction width as a byte at +0x10. The key
// number is _ftol of the time, clamped or looked up in the time table by the
// same two-directional walk from the cached position.
//
// Three shapes again: +0x28 naming this key swaps the buffers at +0x24 and
// +0x30; +0x1C naming the next key refills the second buffer from the first;
// otherwise every channel is primed from 0x00496D90 and the fraction is
// stepped from zero, forwards through 0x00497180 and backwards through
// 0x00497240. The cached frame may be reused only when the fraction is not
// zero, when the frame is the same one, and when 0x008EE4E4 does not forbid
// it -- that middle condition is the one 0x004A58C0 does not have.
//
// The blend factor is measured the same way, and landing on the lower key or
// on the last key copies the first buffer into the output instead of blending.
// 0x004972F0 advances the object, 0x00496C10 blends -- three pointers in eax,
// edx and ecx with the factor on the stack, which is regparm(3) -- and the
// output slot of a channel is the second argument plus 0x10 plus its id times
// 0x30. The tail repeats it for the second kind: ids at +0x34, six-byte
// records at +0x38.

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

// 0x004A58C0 -- thiscall, three stack arguments, `ret 0xC`; answers in al.
using FilteredFn = unsigned char NFS_THISCALL(void* self, float time,
                                              void* output, void* mask);
// 0x00496D90 -- thiscall, one stack argument, `ret 0x4`.
using PrimeFn = void NFS_THISCALL(void* record, void* slot);
// 0x00496C10 -- three pointers in eax, edx, ecx and one stack argument, bare
// `ret`: regparm(3), caller cleans up. It reads the stack slot as a float.
using BlendFn = void NFS_REGPARM3(void* from, void* to, void* slot, float at);
// 0x00497180 and 0x00497240 -- thiscall, five stack arguments, `ret 0x14`.
using StepFn = void NFS_THISCALL(void* self, void* cursor, void* clip, int from,
                                 int to, void* buffer);
// 0x004972F0 -- thiscall, four stack arguments, `ret 0x10`.
using AdvanceFn = void NFS_THISCALL(void* self, void* clip, int next, int frame,
                                    int fraction);

constexpr auto kZero = NFS_DATA_LOCATION(sharedFloatZero);  // 0.0f


inline void CopySlot(void* from, void* to) {
    At<int>(to, 0x00) = At<int>(from, 0x00);
    At<int>(to, 0x04) = At<int>(from, 0x04);
    At<int>(to, 0x08) = At<int>(from, 0x08);
    At<int>(to, 0x0c) = At<int>(from, 0x0c);
}

}  // namespace

unsigned char NFS_THISCALL Sample_4a9550(void* self, float time, void* output,
                                         void* mask) {
    auto* const channel = static_cast<::nfs::anim::Class_008958B8*>(self);
    if (mask != nullptr) {
        return ::nfs::Named<FilteredFn>(&::nfs::math::Sample_4a58c0)(self, time, output, mask);
    }

    if (channel->field_3c != nullptr) {
        channel->field_1c = -1;
        channel->field_28 = -1;
        channel->field_3c = nullptr;
    }

    unsigned char* const slots = static_cast<unsigned char*>(output) + 0x10;
    void* const clip = channel->field_c;
    unsigned char* const ids = At<unsigned char*>(clip, 0x0c);

    if (At<unsigned char>(clip, 0x06) != 0) {
        const int key = ::nfs::math::IntegerConversion::ToInt32FromFloat(static_cast<float>(time));
        unsigned short* const times = At<unsigned short*>(clip, 0x08);

        int index;
        if (times == nullptr) {
            if (key < 0) {
                index = 0;
            } else {
                const int keys = At<unsigned short>(clip, 0x04);
                index = (key < keys) ? key : (keys - 1);
            }
        } else if (key < static_cast<int>(times[0])) {
            index = 0;
        } else {
            int cursor = channel->field_1c;
            cursor = (cursor < 1) ? 0 : (cursor - 1);
            unsigned short* walk = times + cursor;
            if (static_cast<int>(*walk) > key) {
                while (cursor > 0) {
                    if (static_cast<int>(*walk) <= key) {
                        break;
                    }
                    --cursor;
                    --walk;
                }
            } else {
                const int last =
                    static_cast<int>(At<unsigned short>(clip, 0x04)) - 2;
                if (cursor < last) {
                    ++walk;
                    for (;;) {
                        if (static_cast<int>(*walk) > key) {
                            break;
                        }
                        ++cursor;
                        ++walk;
                        if (cursor >= last) {
                            break;
                        }
                    }
                }
            }
            index = cursor + 1;
        }

        const int shift = At<unsigned char>(clip, 0x10);
        const int fieldMask = static_cast<int>(0x7fffffffu >> (31 - shift));
        const int frame = index >> shift;
        const int fraction = fieldMask & index;
        const int cached = channel->field_1c;
        const int cachedFrame = cached >> shift;
        const int next = index + 1;

        bool stepped = true;
        if (channel->field_28 == index) {
            void* const first = At<void*>(self, 0x30);
            void* const second = At<void*>(self, 0x24);
            ::nfs::StoreWord(self, 0x30, second);
            ::nfs::StoreWord(self, 0x24, first);
            channel->field_28 = cached;
            stepped = false;
        }

        if (stepped) {
            if (cached == next) {
                unsigned offset = 0;
                int taken = 0;
                if (At<unsigned char>(clip, 0x06) != 0) {
                    do {
                        CopySlot(At<unsigned char*>(self, 0x24) + offset,
                                 At<unsigned char*>(self, 0x30) + offset);
                        ++taken;
                        offset += 0x10;
                    } while (taken <
                             static_cast<int>(At<unsigned char>(clip, 0x06)));
                }
                channel->field_28 = channel->field_1c;
            }

            unsigned char* const base =
                channel->field_14 + channel->field_18 * frame;

            bool rewound = false;
            if (index < cached) {
                rewound = ::nfs::anim::AllowCachedFrameWhenRewinding() == 0;
            }

            int from = 0;
            if (cached != -1 && frame == cachedFrame && fraction != 0 &&
                !rewound) {
                from = cached & fieldMask;
            } else if (At<unsigned char>(clip, 0x06) != 0) {
                unsigned offset = 0;
                unsigned char* cursor = base;
                int taken = 0;
                do {
                    ::nfs::CodeAt<PrimeFn>(0x00496d90u)(
                        cursor, At<unsigned char*>(self, 0x24) + offset);
                    cursor += 6;
                    ++taken;
                    offset += 0x10;
                } while (taken <
                         static_cast<int>(At<unsigned char>(clip, 0x06)));
            }

            if (from < fraction) {
                ::nfs::CodeAt<StepFn>(0x00497180u)(self, base, clip, from,
                                                   fraction,
                                                   At<void*>(self, 0x24));
            } else if (from > fraction) {
                ::nfs::CodeAt<StepFn>(0x00497240u)(self, base, clip, from,
                                                   fraction,
                                                   At<void*>(self, 0x24));
            }
        }

        channel->field_1c = index;

        bool exact;
        float blend = 0.0f;
        if (times == nullptr) {
            exact = static_cast<long double>(time) ==
                    static_cast<long double>(key);
            if (!exact) {
                volatile float rounded = static_cast<float>(
                    static_cast<long double>(time) -
                    static_cast<long double>(key));
                blend = rounded;
            }
        } else if (index == 0) {
            exact = static_cast<long double>(time) ==
                    static_cast<long double>(Global<float>(NFS_LOCATION_ADDRESS(kZero)));
            if (!exact) {
                const int first = times[0];
                volatile float rounded = static_cast<float>(
                    static_cast<long double>(time) /
                    static_cast<long double>(first));
                blend = rounded;
            }
        } else {
            const int low = times[index - 1];
            exact = static_cast<long double>(time) ==
                    static_cast<long double>(low);
            if (!exact) {
                const int high = times[index];
                volatile float rounded = static_cast<float>(
                    (static_cast<long double>(time) -
                     static_cast<long double>(low)) /
                    (static_cast<long double>(high) -
                     static_cast<long double>(low)));
                blend = rounded;
            }
        }

        const bool interpolate =
            !exact &&
            index < static_cast<int>(At<unsigned short>(clip, 0x04)) - 1;

        if (interpolate) {
            ::nfs::CodeAt<AdvanceFn>(0x004972f0u)(self, clip, next, frame,
                                                   fraction);
            if (At<unsigned char>(clip, 0x06) != 0) {
                unsigned offset = 0;
                int taken = 0;
                do {
                    const unsigned id = ids[taken];
                    ::nfs::CodeAt<BlendFn>(0x00496c10u)(
                        At<unsigned char*>(self, 0x24) + offset,
                        At<unsigned char*>(self, 0x30) + offset,
                        slots + id * 0x30, blend);
                    ++taken;
                    offset += 0x10;
                } while (taken <
                         static_cast<int>(At<unsigned char>(clip, 0x06)));
            }
        } else if (At<unsigned char>(clip, 0x06) != 0) {
            unsigned offset = 0;
            int taken = 0;
            do {
                const unsigned id = ids[taken];
                CopySlot(At<unsigned char*>(self, 0x24) + offset,
                         slots + id * 0x30);
                ++taken;
                offset += 0x10;
            } while (taken < static_cast<int>(At<unsigned char>(clip, 0x06)));
        }
    }

    if (At<unsigned char>(clip, 0x07) != 0) {
        unsigned offset = 0;
        int taken = 0;
        do {
            unsigned char* const table = channel->field_34;
            const unsigned id = table[taken];
            ::nfs::CodeAt<PrimeFn>(0x00496d90u)(
                channel->field_38 + offset, slots + id * 0x30);
            ++taken;
            offset += 6;
        } while (taken < static_cast<int>(At<unsigned char>(clip, 0x07)));
    }

    return 1;
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x004a9550, nfs::audio::Sample_4a9550);
NFS_DIAGNOSTIC_CODE(0x004a9550, nfs::audio::Sample_4a9550);
