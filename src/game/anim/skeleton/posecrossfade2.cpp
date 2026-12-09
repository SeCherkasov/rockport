#include "game/anim/skeleton/skeleton_pose.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/anim/legacy/class_00895a38.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::audio {
void NFS_THISCALL MultiplyRight_4a28e0(void* self, const void* other);
}  // namespace nfs::audio
namespace nfs::math {
void* BlendFourAndNormalize(float amount, const void* first, const void* second, void* result);
}  // namespace nfs::math
namespace nfs::sweep39 {
}  // namespace nfs::sweep39



// Slot 3 of the crossfading pose node (vtable 0x00895A38); belongs next to
// anim/posecrossfade.cpp, which holds slot 6 of the same table. Placed in
// anim by its table and callees: EAGL4Anim::Skeleton::GetStillPose
// (0x0049FF90), the matrix helpers of math/ and the pose blends.

namespace nfs::anim {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(*static_cast<void**>(object), offset);
}

unsigned char* Bytes4a63c0(void* base, unsigned offset) {
    return static_cast<unsigned char*>(base) + offset;
}

// Slot 3 of a pose node: sample the window [from, to] into a pose, `ret
// 0xc`, no answer read (see 0x004A5D90).
using Sample4a63c0Fn = void NFS_THISCALL(void* self, float from, float to,
                                         void* pose);
// 0x00493FF0, `ret 0x28`: the three scales, four quaternion words and three
// places of one pose entry (its word at +0x0C is not passed).
using Affine4a63c0Fn = void NFS_THISCALL(void* matrix, unsigned a, unsigned b,
                                         unsigned c, unsigned d, unsigned e,
                                         unsigned f, unsigned g, unsigned h,
                                         unsigned i, unsigned j);
// 0x004A28E0, `ret 0x4`: matrix = matrix * other.
using Multiply4a63c0Fn = void NFS_THISCALL(void* matrix, const void* other);
// 0x00494380, bare `ret`, cdecl: first, second, product.
using Product4a63c0Fn = void(const void* first, const void* second,
                             void* product);
// 0x00492D40, `ret 0x8`: four rotation words and four place words out.
using Split4a63c0Fn = void NFS_THISCALL(const void* matrix, void* rotation,
                                        void* place);
// 0x0048D7D0, cdecl: amount, from, to, result (four-vector, renormalised).
using Blend4a63c0Fn = void*(float amount, const void* from, const void* to,
                           void* result);

void Affine4a63c0(void* matrix, void* entry) {
    ::nfs::CodeAt<Affine4a63c0Fn>(0x00493ff0u)(
        matrix, At<unsigned>(entry, 0x00), At<unsigned>(entry, 0x04),
        At<unsigned>(entry, 0x08), At<unsigned>(entry, 0x10),
        At<unsigned>(entry, 0x14), At<unsigned>(entry, 0x18),
        At<unsigned>(entry, 0x1c), At<unsigned>(entry, 0x20),
        At<unsigned>(entry, 0x24), At<unsigned>(entry, 0x28));
}

void Store4a63c0(void* entry, const unsigned* rotation,
                 const unsigned* place) {
    At<unsigned>(entry, 0x10) = rotation[0];
    At<unsigned>(entry, 0x14) = rotation[1];
    At<unsigned>(entry, 0x18) = rotation[2];
    At<unsigned>(entry, 0x1c) = rotation[3];
    At<unsigned>(entry, 0x20) = place[0];
    At<unsigned>(entry, 0x24) = place[1];
    At<unsigned>(entry, 0x28) = place[2];
}

// One place (three floats) blended in line: (to - from) * weight + from,
// rounded once on the store.
void Lerp4a63c0(float* result, const float* from, const float* to,
                float weight) {
    result[0] = static_cast<float>(
        (static_cast<long double>(to[0]) - from[0]) * weight + from[0]);
    result[1] = static_cast<float>(
        (static_cast<long double>(to[1]) - from[1]) * weight + from[1]);
    result[2] = static_cast<float>(
        (static_cast<long double>(to[2]) - from[2]) * weight + from[2]);
}

}  // namespace

// 0x004A63C0, 912 bytes. Samples the node over [from, to] into `pose` (0x30
// bytes an entry: scale, rotation at +0x10, place at +0x20). Thiscall,
// three stack words, `ret 0xc`, no answer. The original aligns its frame
// only to place its locals.
//
// While `to` has not passed the fade start +0x70 only the first child
// (+0x18) samples, shifted back by +0x20. From the fade end +0x78 on only the
// second (+0x1C), shifted back by +0x24, and the root entry (+0x28, when not
// negative) is carried by the node's matrix at +0x30. In between both sample
// into their own poses (+0x10, +0x14; filled with the still pose first when
// the bytes +0x7C / +0x7D say so) and are blended entry by entry with the
// weight (to - +0x70) / +0x74.
//
// Compares: 0x004A63E0 `test ah,0x41; jp` goes on when to > +0x70 or
// unordered; 0x004A6415 `test ah,0x1; jne` takes the fade when to < +0x78
// or unordered.
void NFS_THISCALL Sample_4a63c0(void* self, float from, float to,
                                void* pose) {
    auto* const blend = static_cast<::nfs::anim::Class_00895A38*>(self);
    if (to <= blend->field_70) {
        void* const first = blend->field_18;
        Slot<Sample4a63c0Fn>(first, 0xc)(
            first,
            static_cast<float>(static_cast<long double>(from) -
                               blend->field_20),
            static_cast<float>(static_cast<long double>(to) -
                               blend->field_20),
            pose);
        return;
    }

    if (to >= blend->field_78) {
        // 0x004A641E..0x004A64D6: the second child alone, then the root
        // entry through the matrix at +0x30.
        void* const second = blend->field_1c;
        Slot<Sample4a63c0Fn>(second, 0xc)(
            second,
            static_cast<float>(static_cast<long double>(from) -
                               blend->field_24),
            static_cast<float>(static_cast<long double>(to) -
                               blend->field_24),
            pose);
        const int root = At<int>(self, 0x28);
        if (root < 0) {
            return;
        }
        void* const entry =
            Bytes4a63c0(pose, static_cast<unsigned>(root) * 0x30u);
        unsigned matrix[16];
        unsigned rotation[4];
        unsigned place[4];
        Affine4a63c0(matrix, entry);
        ::nfs::Named<Multiply4a63c0Fn>(&::nfs::audio::MultiplyRight_4a28e0)(matrix,
                                                     Bytes4a63c0(self, 0x30));
        ::nfs::CodeAt<Split4a63c0Fn>(0x00492d40u)(matrix, rotation, place);
        Store4a63c0(entry, rotation, place);
        return;
    }

    // 0x004A64D9: the fade.
    volatile float weight = static_cast<float>(
        (static_cast<long double>(to) - blend->field_70) /
        blend->field_74);
    if (blend->field_7c != 0) {
        ::nfs::anim::SkeletonPose::GetStillPose(
            At<void*>(self, 0xc), At<void*>(self, 0x10), nullptr);
    }
    if (blend->field_7d != 0) {
        ::nfs::anim::SkeletonPose::GetStillPose(
            At<void*>(self, 0xc), At<void*>(self, 0x14), nullptr);
    }
    {
        void* const first = blend->field_18;
        Slot<Sample4a63c0Fn>(first, 0xc)(
            first,
            static_cast<float>(static_cast<long double>(from) -
                               blend->field_20),
            static_cast<float>(static_cast<long double>(to) -
                               blend->field_20),
            At<void*>(self, 0x10));
    }
    {
        void* const second = blend->field_1c;
        Slot<Sample4a63c0Fn>(second, 0xc)(
            second,
            static_cast<float>(static_cast<long double>(from) -
                               blend->field_24),
            static_cast<float>(static_cast<long double>(to) -
                               blend->field_24),
            At<void*>(self, 0x14));
    }

    if (At<int>(self, 0x28) >= 0) {
        // 0x004A655C..0x004A66C5: counted down from the skeleton's (+0x0C)
        // count at +0x08.
        const int last = At<int>(At<void*>(self, 0xc), 0x8) - 1;
        for (int index = last; index >= 0; --index) {
            if (index == At<int>(self, 0x28)) {
                // 0x004A658B..0x004A6681: the root entry of the second
                // child's pose is carried by the matrix at +0x30 (through
                // a product into a second matrix, copied back word by
                // word), then its place is blended in line at +0x20 plus
                // FOUR times the root index -- as the original computes it
                // (`lea ecx,[ecx*4+0x20]` at 0x004A6643).
                const int root = At<int>(self, 0x28);
                void* const entry = Bytes4a63c0(
                    At<void*>(self, 0x14), static_cast<unsigned>(root) * 0x30u);
                unsigned matrix[16];
                unsigned product[16];
                unsigned rotation[4];
                unsigned place[4];
                Affine4a63c0(matrix, entry);
                ::nfs::CodeAt<Product4a63c0Fn>(0x00494380u)(
                    matrix, Bytes4a63c0(self, 0x30), product);
                ::nfs::CopyWords(matrix, product, 16);
                ::nfs::CodeAt<Split4a63c0Fn>(0x00492d40u)(matrix, rotation,
                                                          place);
                Store4a63c0(entry, rotation, place);
                const unsigned offset =
                    static_cast<unsigned>(At<int>(self, 0x28)) * 4u + 0x20u;
                Lerp4a63c0(
                    reinterpret_cast<float*>(Bytes4a63c0(pose, offset)),
                    reinterpret_cast<const float*>(
                        Bytes4a63c0(At<void*>(self, 0x10), offset)),
                    reinterpret_cast<const float*>(
                        Bytes4a63c0(At<void*>(self, 0x14), offset)),
                    weight);
            }
            // 0x004A668A: the rotation of every entry.
            const unsigned offset =
                static_cast<unsigned>(index) * 0x30u + 0x10u;
            ::nfs::Named<Blend4a63c0Fn>(&::nfs::math::BlendFourAndNormalize)(
                weight, Bytes4a63c0(At<void*>(self, 0x10), offset),
                Bytes4a63c0(At<void*>(self, 0x14), offset),
                Bytes4a63c0(pose, offset));
        }
        return;
    }

    // 0x004A66C8..0x004A6744: without a root every rotation, then the first
    // entry's place in line.
    const int last = At<int>(At<void*>(self, 0xc), 0x8) - 1;
    for (int index = last; index >= 0; --index) {
        const unsigned offset = static_cast<unsigned>(index) * 0x30u + 0x10u;
        ::nfs::Named<Blend4a63c0Fn>(&::nfs::math::BlendFourAndNormalize)(
            weight, Bytes4a63c0(At<void*>(self, 0x10), offset),
            Bytes4a63c0(At<void*>(self, 0x14), offset),
            Bytes4a63c0(pose, offset));
    }
    Lerp4a63c0(reinterpret_cast<float*>(Bytes4a63c0(pose, 0x20)),
               reinterpret_cast<const float*>(
                   Bytes4a63c0(At<void*>(self, 0x10), 0x20)),
               reinterpret_cast<const float*>(
                   Bytes4a63c0(At<void*>(self, 0x14), 0x20)),
               weight);
}

}  // namespace nfs::anim

NFS_BIND_CODE(0x004a63c0, nfs::anim::Sample_4a63c0);
NFS_DIAGNOSTIC_CODE(0x004a63c0, nfs::anim::Sample_4a63c0);
