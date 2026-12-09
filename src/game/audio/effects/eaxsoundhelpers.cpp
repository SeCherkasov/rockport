#include "game/anim/original_data/channel_tables.h"
#include "game/anim/resources/animation_library_allocators.h"
#include "game/anim/skeleton/skeleton_pose.h"
#include "game/anim/resources/animation_scratch_buffers.h"
#include "game/anim/channels/delta_accumulators.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/x87.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::anim {
unsigned short* NFS_THISCALL ReadTag_48ec00(void* self, unsigned short* out);
}  // namespace nfs::anim
namespace nfs::dead {
void* NFS_THISCALL FindNamedEntry_4a0f60(void* self, const char* name);
}  // namespace nfs::dead



// Bodies of zEAXSound.obj that have no file of their own yet.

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
// The word at 0x008EE4D4 holds the block free function, cdecl (block,
// bytes).
using FreeFn = void(void* block, unsigned bytes);

}  // namespace

// 0x0049E270, 44 bytes. Drop a reference: count +0x8 down; when the block
// at +0x0 is set and the count is no longer above zero, free it (+0x4
// bytes, the function held at 0x008EE4D4) and clear the field. thiscall,
// bare `ret`.
void NFS_THISCALL Release_49e270(void* self) {
    const int count = At<int>(self, 0x8) - 1;
    At<int>(self, 0x8) = count;
    void* const block = At<void*>(self, 0x0);
    if (block == nullptr || count > 0) {
        return;
    }
    ::nfs::anim::ReadAnimationReleaser<FreeFn>()(block, At<unsigned>(self, 0x4));
    At<void*>(self, 0x0) = nullptr;
}

}  // namespace nfs::audio

namespace nfs::audio {
namespace {// 0x0048EB40: binary search of a key table, thiscall, `ret 0x4`, the
// half-word key in a by-value word.
using FindKeyFn = unsigned char* NFS_THISCALL(void* table, unsigned key);

}  // namespace

// 0x004A0610, 46 bytes. Look the half-word key up in this table
// (0x0048EB40); a hit stores the entry's low byte +0x4 through `out` and
// answers true, a miss answers false. thiscall, `ret 0x8`.
bool NFS_THISCALL Lookup_4a0610(void* self, unsigned key,
                                unsigned char* out) {
    unsigned char* const entry = ::nfs::CodeAt<FindKeyFn>(0x0048eb40u)(
        self, static_cast<unsigned short>(key));
    if (entry == nullptr) {
        return false;
    }
    *out = At<unsigned char>(entry, 0x4);
    return true;
}

}  // namespace nfs::audio

namespace nfs::audio {
// The audio free routine stored at 0x008EE4D4: cdecl (block, size).
using Free4a0680Fn = void(void* block, unsigned size);

// 0x004A0680, 34 bytes. Scalar deleting destructor: puts back the base
// table 0x00895568 and, with bit 0 of `flags`, frees the four-byte object
// through the routine at 0x008EE4D4. Answers `self`. Thiscall, `ret 0x4`.
void* NFS_THISCALL Destroy_4a0680(void* self, unsigned char flags) {
    At<unsigned>(self, 0x0u) = ::nfs::anim::channel_tables::kChannelBank.Address();
    if ((flags & 1u) != 0) {
        ::nfs::anim::ReadAnimationReleaser<Free4a0680Fn>()(self, 4u);
    }
    return self;
}

}  // namespace nfs::audio

namespace nfs::audio {
// 0x004A0DC0, 0x004A0E10, 0x004A0EC0 and 0x004A0F10, 68 bytes each and
// byte for byte the same apart from their addresses: MSVC instantiated
// one member four times. The halfword key (E+4) is looked up in this
// table (FindKey 0x0048EB40, thiscall, `ret 0x4`, reads only the low
// halfword of its word); on a hit the record's +0x2 bytes at [+0x4] are
// copied to the destination (E+8) as `rep movs` dwords then bytes, and
// the answer is true, else false. The parameter keeps one body per
// address. thiscall, `ret 0x8`.
using Fetch4a0dc0FindFn = void* NFS_THISCALL(void* self, unsigned key);

template <unsigned Address>
bool NFS_THISCALL Fetch_4a0dc0(void* self, unsigned short key,
                               void* destination) {
    void* const record =
        ::nfs::CodeAt<Fetch4a0dc0FindFn>(0x0048eb40u)(self, key);
    if (record == nullptr) {
        return false;
    }
    ::nfs::CopyBlock(destination, At<void*>(record, 0x4),
                     At<unsigned short>(record, 0x2));
    return true;
}

}  // namespace nfs::audio

namespace nfs::audio {
// 0x004A1070, 46 bytes. Find the entry named `name` (0x004A0F60,
// thiscall, `ret 0x4`, the same ecx); a hit reads its tag (0x0048EC00,
// thiscall, `ret 0x4`, into the first argument's own stack word) and
// stores the half-word through `out`, answering true; a miss answers
// false. thiscall, `ret 0x8`.
using Tag4a1070FindFn = void* NFS_THISCALL(void* self, const char* name);
using Tag4a1070ReadFn = unsigned short* NFS_THISCALL(void* self,
                                                     unsigned short* out);

bool NFS_THISCALL Tag_4a1070(void* self, const char* name,
                             unsigned short* out) {
    void* const entry =
        ::nfs::Named<Tag4a1070FindFn>(&::nfs::dead::FindNamedEntry_4a0f60)(self, name);
    if (entry == nullptr) {
        return false;
    }
    unsigned tag = 0u;
    *out = *::nfs::Named<Tag4a1070ReadFn>(&::nfs::anim::ReadTag_48ec00)(
        entry, reinterpret_cast<unsigned short*>(&tag));
    return true;
}

}  // namespace nfs::audio

namespace nfs::audio {
// 0x004A1440, 69 bytes. Seek a delta-compressed channel to a frame: the
// frame (E+4) is clamped to [0, count-1] with the count the halfword +0x8
// of the data at +0xC, the values decompressed (0x004909F0, thiscall on
// the data's +0x4, `ret 0x1c`: the output E+8, the current frame +0x10,
// the new frame, +0x14 twice, +0x18, +0x1C) and the frame kept at +0x10.
// The third and fourth stack words are not read. thiscall, `ret 0x10`.

void NFS_THISCALL Seek_4a1440(void* self, int frame, unsigned out,
                              unsigned, unsigned) {
    void* const data = At<void*>(self, 0xc);
    void* const codec = At<void*>(data, 0x4);
    const int count = At<unsigned short>(data, 0x8);
    if (frame >= count) {
        frame = count - 1;
    } else if (frame < 0) {
        frame = 0;
    }
    const unsigned stride = At<unsigned>(self, 0x14);
    ::nfs::anim::MorphTargetAccumulator::Accumulate(
        codec, __builtin_bit_cast(int, out), At<int>(self, 0x10), frame,
        reinterpret_cast<const void*>(stride), reinterpret_cast<void*>(stride),
        At<int>(self, 0x18), At<void*>(self, 0x1c));
    At<int>(self, 0x10) = frame;
}

}  // namespace nfs::audio

namespace nfs::audio {
// 0x004A1A60, 50 bytes. Decompress a channel from the frame at +0x10 to
// the first argument (0x004909F0, thiscall on the descriptor at +0x4 of
// the data +0xC, `ret 0x1c`: kind = second argument, from, to, source
// +0x14, target +0x14, count +0x18, list +0x1C) and keep the frame. The
// third and fourth arguments are not read. thiscall, `ret 0x10`.

void NFS_THISCALL Seek_4a1a60(void* self, int frame, int kind,
                              unsigned unused3, unsigned unused4) {
    static_cast<void>(unused3);
    static_cast<void>(unused4);
    ::nfs::anim::MorphTargetAccumulator::Accumulate(
        At<void*>(At<void*>(self, 0xc), 0x4), kind, At<int>(self, 0x10),
        frame, At<void*>(self, 0x14), At<void*>(self, 0x14),
        At<int>(self, 0x18), At<void*>(self, 0x1c));
    At<int>(self, 0x10) = frame;
}

}  // namespace nfs::audio

namespace nfs::audio {
// 0x004A1EA0, 39 bytes. vtable slot: decompress one value through
// DeltaCompressedData::DecompressValues (0x0048FF00, thiscall on the
// caller's ecx, `ret 0x18`: first, 1, second, third, &fourth, &third) and
// answer the float it left in the third argument's slot (`fld`). thiscall,
// `ret 0x10`.

// The native output is original S+C itself; its seed is original S+10.
// Private float/unsigned mirrors lose both the caller-cell mutation and the
// late FLD. Keep this narrow physical boundary and the C++ accumulation owner.
__attribute__((naked)) float NFS_THISCALL Decompress_4a1ea0(
    void*, int, int, unsigned, unsigned) {
    asm volatile(
        "lea 12(%%esp),%%eax\n\t"
        "push %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "mov 16(%%esp),%%eax\n\t"
        "lea 20(%%esp),%%edx\n\t"
        "push %%edx\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "mov 16(%%esp),%%edx\n\t"
        "push %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "mov 16(%%esp),%%eax\n\t"
        "push %%edx\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "push $1\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "push %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "call %P[accumulate]\n\t"
        // Accumulate is thiscall RET18h: its reply preserves the full EAX.
        ".cfi_adjust_cfa_offset -24\n\t"
        "flds 12(%%esp)\n\t"
        "ret $16\n\t"
        : : [accumulate] "i"(&::nfs::anim::QuantisedRangeAccumulator::Accumulate)
        : "memory");
}

}  // namespace nfs::audio

namespace nfs::audio {
namespace {
template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(*static_cast<void**>(object), offset);
}

// 0x00890968 holds 0.0f.
constexpr auto kZero4b1040 = NFS_DATA_LOCATION(sharedFloatZero);

}  // namespace

// 0x004A6BA0, 213 bytes. Poses a blend. The first source (+0x18, slot
// +0x18 with the first argument, the skeleton at 0x00911800 and 0) must
// answer true in al, else nothing happens. The skeleton's four words at
// +0x10 are copied aside; when the weight +0x28 equals 0.0 (`fucompp`,
// `test ah,0x44` + `jnp` at 0x004A6BF7: unordered is not equal) they go
// straight to *out. Otherwise the still pose is taken (0x0049FF90 on
// +0x34, `ret 0x8`), the second source (+0x1C, slot +0x18 with the second
// argument) must answer true, and 0x0048D7D0 (cdecl) blends the saved
// words with the words re-read after the calls by the weight into *out.
// Thiscall, `ret 0xc`.
using Pose4a6ba0SourceFn = unsigned char NFS_THISCALL(void* self,
                                                      unsigned what,
                                                      void* skeleton,
                                                      unsigned flags);
// The weight goes as its raw word (`mov edx,[esi+0x28]; push edx`), not
// through the coprocessor.
using Pose4a6ba0BlendFn = void(unsigned amount, const void* first,
                               const void* second, void* result);

void NFS_THISCALL Pose_4a6ba0(void* self, unsigned first, unsigned second,
                              unsigned* out) {
    void* const skeleton = anim::AnimationScratchBuffers()[0].memory;
    void* const one = At<void*>(self, 0x18);
    if (Slot<Pose4a6ba0SourceFn>(one, 0x18)(one, first, skeleton, 0u) == 0) {
        return;
    }
    const unsigned* const words =
        reinterpret_cast<const unsigned*>(static_cast<unsigned char*>(
                                              skeleton) +
                                          0x10);
    unsigned saved[4];
    saved[0] = words[0];
    saved[1] = words[1];
    saved[2] = words[2];
    saved[3] = words[3];
    if (At<float>(self, 0x28) == Global<float>(NFS_LOCATION_ADDRESS(kZero4b1040))) {
        out[0] = saved[0];
        out[1] = saved[1];
        out[2] = saved[2];
        out[3] = saved[3];
        return;
    }
    ::nfs::anim::SkeletonPose::GetStillPose(At<void*>(self, 0x34),
                                                  skeleton, nullptr);
    void* const two = At<void*>(self, 0x1c);
    if (Slot<Pose4a6ba0SourceFn>(two, 0x18)(two, second, skeleton, 0u) ==
        0) {
        return;
    }
    unsigned posed[4];
    posed[0] = words[0];
    posed[1] = words[1];
    posed[2] = words[2];
    posed[3] = words[3];
    ::nfs::CodeAt<Pose4a6ba0BlendFn>(0x0048d7d0u)(At<unsigned>(self, 0x28),
                                                  saved, posed, out);
}

}  // namespace nfs::audio

namespace nfs::audio {
// 0x004A6CA0, 63 bytes. Picks the pair of tables for the current index
// at +0x30 from the array at +0x10 and hands their 16-bit counts at +0x4,
// less one and converted to float, to 0x004A6BA0 (thiscall on this
// object, `ret 0xC`: count of the first table, count of the second, the
// argument). Thiscall, `ret 0x4`.
using Extent4a6ca0Fn = void NFS_THISCALL(void* self, float first,
                                         float second, void* out);

void NFS_THISCALL Extent_4a6ca0(void* self, void* out) {
    unsigned char* const pair =
        At<unsigned char*>(self, 0x10) + At<int>(self, 0x30) * 4;
    const int second = At<unsigned short>(At<void*>(pair, 0x4), 0x4) - 1;
    const int first = At<unsigned short>(At<void*>(pair, 0x0), 0x4) - 1;
    ::nfs::CodeAt<Extent4a6ca0Fn>(0x004a6ba0u)(
        self, static_cast<float>(first), static_cast<float>(second), out);
}

}  // namespace nfs::audio

namespace nfs::audio {
namespace {using AnswerFn = void* NFS_THISCALL(void* self);

// Shared by 0x004A7520 and 0x004A7B20: when the latched byte at +0x13 is
// clear, slot +0x3C (thiscall, no stack words) answers a key table which is
// searched for key 1; a found entry's low byte at +0x4 is latched. The
// latch is answered either way.
inline unsigned char Latched(void* self) {
    if (At<unsigned char>(self, 0x13) == 0u) {
        void* const table = Slot<AnswerFn>(self, 0x3c)(self);
        if (table != nullptr) {
            unsigned char* const entry =
                ::nfs::CodeAt<FindKeyFn>(0x0048eb40u)(table, 1u);
            if (entry != nullptr) {
                At<unsigned char>(self, 0x13) = At<unsigned char>(entry, 0x4);
            }
        }
    }
    return At<unsigned char>(self, 0x13);
}

}  // namespace

// 0x004A7520, 55 bytes. The latch at +0x13 (see Latched). thiscall, bare
// `ret`.
unsigned char NFS_THISCALL Latched_4a7520(void* self) {
    return Latched(self);
}

}  // namespace nfs::audio

namespace nfs::audio {
// 0x004A7B20, 55 bytes. Byte for byte the same as 0x004A7520. thiscall,
// bare `ret`.
unsigned char NFS_THISCALL Latched_4a7b20(void* self) {
    return Latched(self);
}

}  // namespace nfs::audio

namespace nfs::audio {
// 0x004A7F00, 287 bytes. Binds three bones of a skeleton: the skeleton
// and the three bone indices go to +0x0..+0xC, four words from *extra to
// +0x18..+0x24; the still pose goes into the pose buffer (0x0049FF90,
// `ret 0x8`) and 0x0049FCF0 (`ret 0xc`) fills the 64-byte matrices from
// it. The lengths from the first bone to the second (+0x10) and from the
// second to the third (+0x14) are the roots of the translations' (+0x30)
// differences: the x difference rounded (`fstp` at 0x004A7F9A and
// 0x004A7FE9), y and z kept wide, summed as z*z + x*x + y*y. Thiscall,
// `ret 0x1c`.

namespace {

// The length between two translations, as described above.
inline float Length4a7f00(const float* from, const float* to) {
    volatile float slot =
        static_cast<float>(static_cast<long double>(to[0]) - from[0]);
    const float dx = slot;
    const long double dy = static_cast<long double>(to[1]) - from[1];
    const long double dz = static_cast<long double>(to[2]) - from[2];
    return static_cast<float>(::nfs::SquareRoot(
        dz * dz + static_cast<long double>(dx) * dx + dy * dy));
}

}  // namespace

void NFS_THISCALL Bind_4a7f00(void* self, void* skeleton, int first,
                              int second, int third, const unsigned* extra,
                              void* pose, unsigned char* matrices) {
    At<unsigned>(self, 0x18) = extra[0];
    At<unsigned>(self, 0x1c) = extra[1];
    At<unsigned>(self, 0x20) = extra[2];
    At<unsigned>(self, 0x24) = extra[3];
    At<int>(self, 0xc) = third;
    At<void*>(self, 0x0) = skeleton;
    At<int>(self, 0x4) = first;
    At<int>(self, 0x8) = second;
    ::nfs::anim::SkeletonPose::GetStillPose(skeleton, pose, nullptr);
    ::nfs::anim::SkeletonPose::PoseKeyedEntry(skeleton, pose, matrices, nullptr);
    const float* const one = reinterpret_cast<const float*>(
        matrices + (static_cast<unsigned>(At<int>(self, 0x4)) << 6) + 0x30);
    const float* const two = reinterpret_cast<const float*>(
        matrices + (static_cast<unsigned>(At<int>(self, 0x8)) << 6) + 0x30);
    At<float>(self, 0x10) = Length4a7f00(one, two);
    const float* const three = reinterpret_cast<const float*>(
        matrices + (static_cast<unsigned>(At<int>(self, 0xc)) << 6) + 0x30);
    At<float>(self, 0x14) = Length4a7f00(two, three);
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x0049e270, nfs::audio::Release_49e270);
NFS_DIAGNOSTIC_CODE(0x0049e270, nfs::audio::Release_49e270);
NFS_BIND_CODE(0x004a0610, nfs::audio::Lookup_4a0610);
NFS_DIAGNOSTIC_CODE(0x004a0610, nfs::audio::Lookup_4a0610);
NFS_BIND_CODE(0x004a0680, nfs::audio::Destroy_4a0680);
NFS_DIAGNOSTIC_CODE(0x004a0680, nfs::audio::Destroy_4a0680);
NFS_BIND_CODE(0x004a0dc0, nfs::audio::Fetch_4a0dc0<0x004a0dc0u>);
NFS_DIAGNOSTIC_CODE(0x004a0dc0, nfs::audio::Fetch_4a0dc0<0x004a0dc0u>);
NFS_BIND_CODE(0x004a0e10, nfs::audio::Fetch_4a0dc0<0x004a0e10u>);
NFS_DIAGNOSTIC_CODE(0x004a0e10, nfs::audio::Fetch_4a0dc0<0x004a0e10u>);
NFS_BIND_CODE(0x004a0ec0, nfs::audio::Fetch_4a0dc0<0x004a0ec0u>);
NFS_DIAGNOSTIC_CODE(0x004a0ec0, nfs::audio::Fetch_4a0dc0<0x004a0ec0u>);
NFS_BIND_CODE(0x004a0f10, nfs::audio::Fetch_4a0dc0<0x004a0f10u>);
NFS_DIAGNOSTIC_CODE(0x004a0f10, nfs::audio::Fetch_4a0dc0<0x004a0f10u>);
NFS_BIND_CODE(0x004a1070, nfs::audio::Tag_4a1070);
NFS_DIAGNOSTIC_CODE(0x004a1070, nfs::audio::Tag_4a1070);
NFS_BIND_CODE(0x004a1440, nfs::audio::Seek_4a1440);
NFS_DIAGNOSTIC_CODE(0x004a1440, nfs::audio::Seek_4a1440);
NFS_BIND_CODE(0x004a1a60, nfs::audio::Seek_4a1a60);
NFS_DIAGNOSTIC_CODE(0x004a1a60, nfs::audio::Seek_4a1a60);
NFS_BIND_CODE(0x004a1ea0, nfs::audio::Decompress_4a1ea0);
NFS_DIAGNOSTIC_CODE(0x004a1ea0, nfs::audio::Decompress_4a1ea0);
NFS_BIND_CODE(0x004a6ba0, nfs::audio::Pose_4a6ba0);
NFS_DIAGNOSTIC_CODE(0x004a6ba0, nfs::audio::Pose_4a6ba0);
NFS_BIND_CODE(0x004a6ca0, nfs::audio::Extent_4a6ca0);
NFS_DIAGNOSTIC_CODE(0x004a6ca0, nfs::audio::Extent_4a6ca0);
NFS_BIND_CODE(0x004a7520, nfs::audio::Latched_4a7520);
NFS_DIAGNOSTIC_CODE(0x004a7520, nfs::audio::Latched_4a7520);
NFS_BIND_CODE(0x004a7b20, nfs::audio::Latched_4a7b20);
NFS_DIAGNOSTIC_CODE(0x004a7b20, nfs::audio::Latched_4a7b20);
NFS_BIND_CODE(0x004a7f00, nfs::audio::Bind_4a7f00);
NFS_DIAGNOSTIC_CODE(0x004a7f00, nfs::audio::Bind_4a7f00);
