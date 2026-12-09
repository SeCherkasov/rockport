#include "game/attrib/instances/default_value.h"
#include "game/attrib/collections/collection_handle.h"
#include "game/render/lighting/xbox360_environment.h"
#include "core/hook.h"
#include "core/original.h"



// 0x00768EE0 -- blend two sky states into a third. Every field of the answer is
// the same one-line lerp, `(to - from) * t + from`, and the only thing worth
// reading in the body is which field comes from where.
//
// thiscall, `ret 0xc`: three stack arguments, `this` is the answer and is taken
// with `mov esi,ecx` before anything writes ecx. It answers nothing -- all
// three call sites in 0x00769580 write eax with a `lea` on the instruction
// after the `call`.
//
//   this  the answer
//   arg0  t, the blend, a float
//   arg1  the state blended *from*
//   arg2  the state blended *to*
//
// Both states keep their fields behind a pointer at +0x08, and the original
// re-reads that pointer for almost every group of fields rather than holding it
// across the body: `mov eax,DWORD PTR [ebx+0x8]` appears ten times. The
// attribute lookups in the middle are calls, and a call is free to have moved
// the block, so the re-reads are kept here group for group.
//
// -- the field map -----------------------------------------------------------
//
// Neither side's layout matches the answer's, which is the whole reason this
// function exists rather than a loop over words:
//
//   answer +0x00 +0x04 +0x08  <- state +0x10 +0x14 +0x18
//   answer +0x10 +0x14 +0x18  <- state +0x20 +0x24 +0x28
//   answer +0x20 +0x24 +0x28  <- state +0x00 +0x04 +0x08
//   answer +0x40              <- state +0x60
//   answer +0x44              <- state +0x5C
//   answer +0x60 +0x64 +0x68  <- state +0x30 +0x34 +0x38
//   answer +0x70              <- state +0x58
//   answer +0x74              <- state +0x54
//   answer +0x80              <- state +0x50
//   answer +0x90 +0x94 +0x98  <- state +0x40 +0x44 +0x48
//
// The first three groups are a rotation: the answer's first vector is the
// state's second, its second is the state's third, its third is the state's
// first. +0x0C, +0x1C, +0x2C..+0x3C, +0x48..+0x4C, +0x5C, +0x6C, +0x84..+0x8C
// are not written at all.
//
// -- the four fields that are attributes -------------------------------------
//
// Four of the answer's fields do not live in the block; they are looked up on
// the state objects themselves:
//
//   answer +0x50 +0x54 +0x58  <- attribute 0x1D76EA96, default 0x10 bytes
//   answer +0x78              <- attribute 0x00756239, default 0x04 bytes
//   answer +0x7C              <- attribute 0x2EF8A8BF, default 0x04 bytes
//
// The supplied 4.2 preset identifies these as FogSkyColour, FogInLightScatter
// and FogSunFalloff. The override resolves their exact VLT hashes.
//
//   0x00454810(state, hash, 0)   thiscall, `ret 0x8`
//   0x006269B0(size)             cdecl, `ret`, and it ignores its argument --
//                                the whole body is `mov eax,0x9205E0 ; ret`
//
// The lookup is made on arg2 first and arg1 second, so the `from` side is the
// one left in eax and the `to` side is the one carried in ebp, which is why the
// subtraction below reads them in that order. Both are called through their
// addresses rather than by the names they have elsewhere in this tree: the
// original reaches them by address, and going by name would step over a
// neighbouring plugin that had taken one of them over.
//
// MSVC interleaved the argument pushes for the *next* lookup into the middle of
// the arithmetic for the previous field -- `push 0x0` between an `fld` and an
// `fsub` at 0x0076900... and again at 0x007690D2. Nothing depends on that; it
// is noted only because it is what makes the frame offset for `t` read as
// `[esp+0x1C]` in some places and `[esp+0x14]` in others. It is the same
// argument throughout.

namespace nfs::attrib {
namespace {

template <class T>
inline T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

// `fld to ; fsub from ; fmul t ; fadd from ; fstp` -- one narrowing, at the end.
inline float Blend(float from, float to, float t) {
    return static_cast<float>(
        (static_cast<long double>(to) - from) * t + from);
}

inline unsigned char* Block(void* state) {
    return At<unsigned char*>(state, 0x08);
}

// 0x00454810 -- thiscall, `ret 0x8`; falls back to 0x006269B0, cdecl, `ret`.
inline const float* Lookup(void* state, unsigned hash, unsigned size) {
    const auto* const handle = static_cast<const CollectionHandle*>(state);
    if (const float* profile =
            ::nfs::render::xbox360_environment::TryGetTimeOfDayOverride(*handle, hash))
        return profile;

    const float* found = static_cast<const float*>(handle->ValuePointer(hash, 0u));
    if (found == nullptr) {
        found = static_cast<const float*>(DefaultValuePtr(size));
    }
    return found;
}

inline const float* BlockField(void* state, unsigned offset) {
    const auto& handle = *static_cast<const CollectionHandle*>(state);
    if (const float* profile =
            ::nfs::render::xbox360_environment::TryGetTimeOfDayOverrideAtOffset(handle, offset))
        return profile;
    return reinterpret_cast<const float*>(Block(state) + offset);
}
inline float BlockValue(void* state, unsigned offset) {
    return *BlockField(state, offset);
}

}  // namespace

void NFS_THISCALL BlendSkyStates_768ee0(void* self, float blend, void* from,
                                        void* to) {
    {
        const float* const a = BlockField(from, 0x10);
        const float* const b = BlockField(to, 0x10);
        At<float>(self, 0x00) =
            Blend(a[0], b[0], blend);
        At<float>(self, 0x04) =
            Blend(a[1], b[1], blend);
        At<float>(self, 0x08) =
            Blend(a[2], b[2], blend);
    }
    {
        const float* const a = BlockField(from, 0x20);
        const float* const b = BlockField(to, 0x20);
        At<float>(self, 0x10) =
            Blend(a[0], b[0], blend);
        At<float>(self, 0x14) =
            Blend(a[1], b[1], blend);
        At<float>(self, 0x18) =
            Blend(a[2], b[2], blend);
    }
    {
        const float* const a = BlockField(from, 0);
        const float* const b = BlockField(to, 0);
        At<float>(self, 0x20) =
            Blend(a[0], b[0], blend);
        At<float>(self, 0x24) =
            Blend(a[1], b[1], blend);
        At<float>(self, 0x28) =
            Blend(a[2], b[2], blend);
    }
    At<float>(self, 0x40) = Blend(BlockValue(from, 0x60),
                                  BlockValue(to, 0x60), blend);
    At<float>(self, 0x44) = Blend(BlockValue(from, 0x5c),
                                  BlockValue(to, 0x5c), blend);

    {
        const float* const b = Lookup(to, 0x1d76ea96u, 0x10u);
        const float* const a = Lookup(from, 0x1d76ea96u, 0x10u);
        At<float>(self, 0x50) = Blend(a[0], b[0], blend);
        At<float>(self, 0x54) = Blend(a[1], b[1], blend);
        At<float>(self, 0x58) = Blend(a[2], b[2], blend);
    }
    {
        const float* const a = BlockField(from, 0x30);
        const float* const b = BlockField(to, 0x30);
        At<float>(self, 0x60) =
            Blend(a[0], b[0], blend);
        At<float>(self, 0x64) =
            Blend(a[1], b[1], blend);
        At<float>(self, 0x68) =
            Blend(a[2], b[2], blend);
    }
    At<float>(self, 0x70) = Blend(BlockValue(from, 0x58),
                                  BlockValue(to, 0x58), blend);
    At<float>(self, 0x74) = Blend(BlockValue(from, 0x54),
                                  BlockValue(to, 0x54), blend);

    {
        const float* const b = Lookup(to, 0x00756239u, 0x04u);
        const float* const a = Lookup(from, 0x00756239u, 0x04u);
        At<float>(self, 0x78) = Blend(a[0], b[0], blend);
    }
    {
        const float* const b = Lookup(to, 0x2ef8a8bfu, 0x04u);
        const float* const a = Lookup(from, 0x2ef8a8bfu, 0x04u);
        At<float>(self, 0x7c) = Blend(a[0], b[0], blend);
    }

    At<float>(self, 0x80) = Blend(BlockValue(from, 0x50u),
                                  BlockValue(to, 0x50u), blend);
    {
        const float* const a = BlockField(from, 0x40);
        const float* const b = BlockField(to, 0x40);
        At<float>(self, 0x90) =
            Blend(a[0], b[0], blend);
        At<float>(self, 0x94) =
            Blend(a[1], b[1], blend);
        At<float>(self, 0x98) =
            Blend(a[2], b[2], blend);
    }
}

}  // namespace nfs::attrib

NFS_BIND_CODE(0x00768ee0, nfs::attrib::BlendSkyStates_768ee0);
NFS_DIAGNOSTIC_CODE(0x00768ee0, nfs::attrib::BlendSkyStates_768ee0);
