#if defined(__x86_64__)
#include "game/anim/blending/rotation_sampler.h"
namespace nfs::math {
unsigned char Sample_4a58c0(void* self,float time,void* output,void* mask){return anim::SamplePackedRotation(*static_cast<anim::PackedRotationSampler*>(self),time,output,static_cast<const unsigned*>(mask));}
}
#else
#include "game/anim/blending/reverse_sample_policy.h"
#include "game/math/scalar/integer_conversion.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/anim/legacy/class_008958b8.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::sweep39 {
}  // namespace nfs::sweep39



// Sample, zEAXSound.obj.

// 0x004A58C0 -- thiscall, three stack arguments, `ret 0xC` at 0x004A5D2B; the
// answer is the `mov al,0x1` at 0x004A5D25, so it is a byte and always one.
// Its only caller in the image is 0x004A9550.
//
// The object caches the last key it landed on. The third argument -- the bit
// table that says which channels are wanted -- is compared against +0x3C, and
// a different table throws the cache away (+0x1C and +0x28 go to -1).
//
// The clip sits at +0x0C: a byte count of channels at +0x06, a byte count of
// a second kind at +0x07, the channel id table at +0x0C, an optional table of
// key times at +0x08, the number of keys as a word at +0x04, and the width of
// the fraction in the key number as a byte at +0x10.
//
// The key number is _ftol of the time. Without a time table it is the key
// number itself, clamped to 0 .. keys-1. With one, the body walks the table
// from the cached position -- forwards while the entry is not past the time,
// backwards while it is -- and takes the position it stops at plus one. The
// walk is written exactly as the original walks it, including the first read
// that repeats the entry the direction was chosen by.
//
// The key number then splits at +0x10 bits: the top part indexes a frame, the
// bottom part is a fraction inside it. Three shapes follow. If +0x28 already
// names this key, the two buffers at +0x24 and +0x30 are swapped and nothing
// is decoded. If +0x1C names the next key, the second buffer is refilled from
// the first, sixteen bytes a channel. Otherwise, unless the cached frame is
// the same one and the walk did not go backwards, every wanted channel is
// primed from 0x00496D90 and the fraction is stepped from zero; the step goes
// through 0x00497430 forwards and 0x00497510 backwards.
//
// 0x008EE4E4 decides whether a backwards walk is allowed to reuse the frame:
// while it is clear, a key below the cached one forces the full rebuild.
//
// The blend factor is the time measured against the two keys around it -- the
// key number itself when there is no time table, the first entry when the key
// is zero, and the pair (index-1, index) otherwise. Landing exactly on the
// lower key skips the interpolation entirely and copies the first buffer
// straight into the output, and so does standing on the last key. Otherwise
// 0x00497600 advances the object and 0x00496C10 blends the two buffers into
// the output; that one takes three pointers in eax, edx and ecx and the factor
// on the stack, which is regparm(3) with the caller cleaning up.
//
// The output is the second argument plus 0x10, and a channel's slot inside it
// is its id times 0x30. The tail does the same for the second kind of channel:
// ids at +0x34, six-byte records at +0x38, one call to 0x00496D90 apiece.

namespace nfs::math {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// 0x00496D90 -- thiscall, one stack argument, `ret 0x4`.
using PrimeFn = void NFS_THISCALL(void* record, void* slot);
// 0x00496C10 -- three pointers in eax, edx, ecx and one stack argument, bare
// `ret`: regparm(3), caller cleans up. It reads the stack slot as a float.
using BlendFn = void NFS_REGPARM3(void* from, void* to, void* slot, float at);
// 0x00497430 and 0x00497510 -- thiscall, six stack arguments, `ret 0x18`.
using StepFn = void NFS_THISCALL(void* self, void* cursor, void* clip, int from,
                                 int to, void* buffer, void* mask);
// 0x00497600 -- thiscall, five stack arguments, `ret 0x14`.
using AdvanceFn = void NFS_THISCALL(void* self, void* clip, int next, int frame,
                                    int fraction, void* mask);

constexpr auto kZero = NFS_DATA_LOCATION(sharedFloatZero);  // 0.0f


inline bool Wanted(void* mask, unsigned id) {
    const int bit = 1 << (static_cast<int>(id) & 0x1f);
    const int* const words = static_cast<const int*>(mask);
    return (words[static_cast<int>(id) >> 5] & bit) != 0;
}

inline void CopySlot(void* from, void* to) {
    At<int>(to, 0x00) = At<int>(from, 0x00);
    At<int>(to, 0x04) = At<int>(from, 0x04);
    At<int>(to, 0x08) = At<int>(from, 0x08);
    At<int>(to, 0x0c) = At<int>(from, 0x0c);
}

}  // namespace

unsigned char NFS_THISCALL Sample_4a58c0(void* self, float time, void* output,
                                         void* mask) {
    auto* const obj = static_cast<::nfs::anim::Class_008958B8*>(self);
    if (mask != obj->field_3c) {
        obj->field_1c = -1;
        obj->field_28 = -1;
        obj->field_3c = mask;
    }

    void* const clip = obj->field_c;
    unsigned char* const ids = At<unsigned char*>(clip, 0x0c);
    unsigned char* const slots = static_cast<unsigned char*>(output) + 0x10;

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
            int cursor = obj->field_1c;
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
                const int last = static_cast<int>(At<unsigned short>(clip, 0x04)) - 2;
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
        const int cached = obj->field_1c;
        const int cachedFrame = cached >> shift;
        const int next = index + 1;

        bool stepped = true;
        if (obj->field_28 == index) {
            void* const first = At<void*>(self, 0x30);
            void* const second = At<void*>(self, 0x24);
            ::nfs::StoreWord(self, 0x30, second);
            ::nfs::StoreWord(self, 0x24, first);
            obj->field_28 = cached;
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
                    } while (taken < static_cast<int>(At<unsigned char>(clip, 0x06)));
                }
                obj->field_28 = obj->field_1c;
            }

            unsigned char* const base =
                obj->field_14 + obj->field_18 * frame;

            bool rewound = false;
            if (index < cached) {
                rewound = ::nfs::anim::AllowCachedFrameWhenRewinding() == 0;
            }

            int from = 0;
            if (cached != -1 && frame == cachedFrame && !rewound) {
                from = cached & fieldMask;
            } else if (At<unsigned char>(clip, 0x06) != 0) {
                unsigned offset = 0;
                unsigned char* cursor = base;
                int taken = 0;
                do {
                    const unsigned id = ids[taken];
                    if (Wanted(mask, id)) {
                        ::nfs::CodeAt<PrimeFn>(0x00496d90u)(
                            cursor, At<unsigned char*>(self, 0x24) + offset);
                    }
                    offset += 0x10;
                    ++taken;
                    cursor += 6;
                } while (taken < static_cast<int>(At<unsigned char>(clip, 0x06)));
            }

            if (from < fraction) {
                ::nfs::CodeAt<StepFn>(0x00497430u)(self, base, clip, from,
                                                   fraction,
                                                   At<void*>(self, 0x24), mask);
            } else if (from > fraction) {
                ::nfs::CodeAt<StepFn>(0x00497510u)(self, base, clip, from,
                                                   fraction,
                                                   At<void*>(self, 0x24), mask);
            }
        }

        obj->field_1c = index;

        bool exact;
        float blend = 0.0f;
        if (times == nullptr) {
            exact = static_cast<long double>(time) == static_cast<long double>(key);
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
            exact = static_cast<long double>(time) == static_cast<long double>(low);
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
            !exact && index < static_cast<int>(At<unsigned short>(clip, 0x04)) - 1;

        if (interpolate) {
            ::nfs::CodeAt<AdvanceFn>(0x00497600u)(self, clip, next, frame,
                                                   fraction, mask);
            if (At<unsigned char>(clip, 0x06) != 0) {
                unsigned offset = 0;
                int taken = 0;
                do {
                    const unsigned id = ids[taken];
                    if (Wanted(mask, id)) {
                        ::nfs::CodeAt<BlendFn>(0x00496c10u)(
                            At<unsigned char*>(self, 0x24) + offset,
                            At<unsigned char*>(self, 0x30) + offset,
                            slots + id * 0x30, blend);
                    }
                    offset += 0x10;
                    ++taken;
                } while (taken < static_cast<int>(At<unsigned char>(clip, 0x06)));
            }
        } else if (At<unsigned char>(clip, 0x06) != 0) {
            unsigned offset = 0;
            int taken = 0;
            do {
                const unsigned id = ids[taken];
                if (Wanted(mask, id)) {
                    CopySlot(At<unsigned char*>(self, 0x24) + offset,
                             slots + id * 0x30);
                }
                offset += 0x10;
                ++taken;
            } while (taken < static_cast<int>(At<unsigned char>(clip, 0x06)));
        }
    }

    if (At<unsigned char>(clip, 0x07) != 0) {
        unsigned offset = 0;
        int taken = 0;
        do {
            unsigned char* const table = obj->field_34;
            const unsigned id = table[taken];
            if (Wanted(mask, id)) {
                ::nfs::CodeAt<PrimeFn>(0x00496d90u)(
                    obj->field_38 + offset,
                    slots + id * 0x30);
            }
            offset += 6;
            ++taken;
        } while (taken < static_cast<int>(At<unsigned char>(clip, 0x07)));
    }

    return 1;
}

}  // namespace nfs::math

NFS_BIND_CODE(0x004a58c0, nfs::math::Sample_4a58c0);
NFS_DIAGNOSTIC_CODE(0x004a58c0, nfs::math::Sample_4a58c0);

#endif
