#include "game/anim/skeleton/skeleton_pose.h"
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



// A pose node that crossfades two child nodes (slot 6 of 0x00895A38, the
// same slot it calls on its children at +0x18 and +0x1C). Placed in anim by
// its callees: EAGL4Anim::Skeleton::GetStillPose (0x0049FF90), the matrix
// helpers of anim/animmatrix.cpp and the pose blends of math/.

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

unsigned char* Bytes4a5ec0(void* base, unsigned offset) {
    return static_cast<unsigned char*>(base) + offset;
}

// Slot 6 of a pose node: evaluate at a time into a pose under a mask.
// Its answer is read as al alone.
using Evaluate4a5ec0Fn = unsigned char NFS_THISCALL(void* self, float time,
                                                    void* pose,
                                                    unsigned* mask);
// 0x0048D320, thiscall on the mask, `ret 0x4`.
using TestBit4a5ec0Fn = bool NFS_THISCALL(unsigned* mask, int index);
// 0x00493FF0, `ret 0x28`: ten words, the three scales, the four quaternion
// words and the three places of one pose entry (its word at +0x0C is not
// passed).
using Affine4a5ec0Fn = void NFS_THISCALL(void* matrix, unsigned a, unsigned b,
                                         unsigned c, unsigned d, unsigned e,
                                         unsigned f, unsigned g, unsigned h,
                                         unsigned i, unsigned j);
// 0x004A28E0, `ret 0x4`: matrix = matrix * other.
using Multiply4a5ec0Fn = void NFS_THISCALL(void* matrix, const void* other);
// 0x00492D40, `ret 0x8`: four rotation words and four place words out.
using Split4a5ec0Fn = void NFS_THISCALL(const void* matrix, void* rotation,
                                        void* place);
// 0x0048D790 (three-vector) and 0x0048D7D0 (four-vector, renormalised),
// cdecl: amount, from, to, result.
using Blend4a5ec0Fn = void*(float amount, const void* from, const void* to,
                           void* result);

// 0x004A5F53..0x004A5FDD and its two copies: the root entry is turned into
// a matrix, multiplied by the node's matrix at +0x30, and split back into
// its rotation (+0x10..+0x1C) and place (+0x20..+0x28).
void ApplyRoot4a5ec0(void* self, void* entry) {
    unsigned matrix[16];
    unsigned rotation[4];
    unsigned place[4];
    ::nfs::CodeAt<Affine4a5ec0Fn>(0x00493ff0u)(
        matrix, At<unsigned>(entry, 0x00), At<unsigned>(entry, 0x04),
        At<unsigned>(entry, 0x08), At<unsigned>(entry, 0x10),
        At<unsigned>(entry, 0x14), At<unsigned>(entry, 0x18),
        At<unsigned>(entry, 0x1c), At<unsigned>(entry, 0x20),
        At<unsigned>(entry, 0x24), At<unsigned>(entry, 0x28));
    ::nfs::Named<Multiply4a5ec0Fn>(&::nfs::audio::MultiplyRight_4a28e0)(matrix,
                                                 Bytes4a5ec0(self, 0x30));
    ::nfs::CodeAt<Split4a5ec0Fn>(0x00492d40u)(matrix, rotation, place);
    At<unsigned>(entry, 0x10) = rotation[0];
    At<unsigned>(entry, 0x14) = rotation[1];
    At<unsigned>(entry, 0x18) = rotation[2];
    At<unsigned>(entry, 0x1c) = rotation[3];
    At<unsigned>(entry, 0x20) = place[0];
    At<unsigned>(entry, 0x24) = place[1];
    At<unsigned>(entry, 0x28) = place[2];
}

// The root entry of the second child's pose is fixed up, then its place is
// blended at +0x20 plus FOUR times the root index -- not 0x30 times, which
// is what the original computes (`lea eax,[eax*4+0x20]` at 0x004A612B and
// 0x004A62CD); kept as it is.
void BlendRoot4a5ec0(void* self, float weight, void* pose) {
    const int root = At<int>(self, 0x28);
    ApplyRoot4a5ec0(self, Bytes4a5ec0(At<void*>(self, 0x14),
                                      static_cast<unsigned>(root) * 0x30u));
    const unsigned offset =
        static_cast<unsigned>(At<int>(self, 0x28)) * 4u + 0x20u;
    ::nfs::CodeAt<Blend4a5ec0Fn>(0x0048d790u)(
        weight, Bytes4a5ec0(At<void*>(self, 0x10), offset),
        Bytes4a5ec0(At<void*>(self, 0x14), offset),
        Bytes4a5ec0(pose, offset));
}

void BlendRotation4a5ec0(void* self, float weight, void* pose,
                         unsigned offset) {
    ::nfs::Named<Blend4a5ec0Fn>(&::nfs::math::BlendFourAndNormalize)(
        weight, Bytes4a5ec0(At<void*>(self, 0x10), offset),
        Bytes4a5ec0(At<void*>(self, 0x14), offset),
        Bytes4a5ec0(pose, offset));
}

}  // namespace

// 0x004A5EC0, 1272 bytes. Evaluates the node at `time` into `pose` (0x30
// bytes an entry: scale, rotation at +0x10, place at +0x20) under `mask`
// (a bitset, may be null). Thiscall, three stack words, `ret 0xc`; answers
// in al. The original aligns its frame only to place its locals.
//
// Up to the fade start +0x70 only the first child (+0x18) plays, at `time`
// less +0x20. From the fade end +0x78 on only the second (+0x1C), at `time`
// less +0x24, and the root entry (+0x28, when not negative and in the mask)
// is carried by the node's matrix at +0x30. In between both play into their
// own poses (+0x10, +0x14; filled with the still pose first when the bytes
// +0x7C / +0x7D say so) and are blended entry by entry with the weight
// (time - +0x70) / +0x74, counted down from the skeleton's (+0x0C) count at
// +0x08.
//
// Compares: 0x004A5ED0 `test ah,0x41; jp` goes on to the fade when time >
// +0x70 or unordered; 0x004A5F08 `test ah,0x1; jne` takes the fade when
// time < +0x78 or unordered.
bool NFS_THISCALL Evaluate_4a5ec0(void* self, float time, void* pose,
                                  unsigned* mask) {
    auto* const blend = static_cast<::nfs::anim::Class_00895A38*>(self);
    if (time <= blend->field_70) {
        void* const first = blend->field_18;
        return Slot<Evaluate4a5ec0Fn>(first, 0x18)(
                   first,
                   static_cast<float>(static_cast<long double>(time) -
                                      blend->field_20),
                   pose, mask) != 0;
    }

    if (time >= blend->field_78) {
        // 0x004A5F19: the second child alone.
        void* const second = blend->field_1c;
        if (Slot<Evaluate4a5ec0Fn>(second, 0x18)(
                second,
                static_cast<float>(static_cast<long double>(time) -
                                   blend->field_24),
                pose, mask) == 0) {
            return false;
        }
        const int root = At<int>(self, 0x28);
        if (root < 0) {
            return true;
        }
        if (mask != nullptr &&
            !::nfs::CodeAt<TestBit4a5ec0Fn>(0x0048d320u)(mask, root)) {
            return true;
        }
        ApplyRoot4a5ec0(self,
                        Bytes4a5ec0(pose, static_cast<unsigned>(root) * 0x30u));
        return true;
    }

    // 0x004A5FE8: the fade.
    volatile float weight = static_cast<float>(
        (static_cast<long double>(time) - blend->field_70) /
        blend->field_74);
    if (blend->field_7c != 0) {
        ::nfs::anim::SkeletonPose::GetStillPose(
            At<void*>(self, 0xc), At<void*>(self, 0x10), mask);
    }
    if (blend->field_7d != 0) {
        ::nfs::anim::SkeletonPose::GetStillPose(
            At<void*>(self, 0xc), At<void*>(self, 0x14), mask);
    }
    {
        void* const first = blend->field_18;
        if (Slot<Evaluate4a5ec0Fn>(first, 0x18)(
                first,
                static_cast<float>(static_cast<long double>(time) -
                                   blend->field_20),
                At<void*>(self, 0x10), mask) == 0) {
            return false;
        }
    }
    {
        void* const second = blend->field_1c;
        if (Slot<Evaluate4a5ec0Fn>(second, 0x18)(
                second,
                static_cast<float>(static_cast<long double>(time) -
                                   blend->field_24),
                At<void*>(self, 0x14), mask) == 0) {
            return false;
        }
    }

    const int last = At<int>(At<void*>(self, 0xc), 0x8) - 1;
    if (mask == nullptr) {
        if (At<int>(self, 0x28) >= 0) {
            // 0x004A6071: with a root.
            for (int index = last; index >= 0; --index) {
                if (index == At<int>(self, 0x28)) {
                    BlendRoot4a5ec0(self, weight, pose);
                }
                BlendRotation4a5ec0(
                    self, weight, pose,
                    static_cast<unsigned>(index) * 0x30u + 0x10u);
            }
            return true;
        }
        // 0x004A618E: without one, the first entry's place blended too.
        for (int index = last; index >= 0; --index) {
            BlendRotation4a5ec0(self, weight, pose,
                                static_cast<unsigned>(index) * 0x30u + 0x10u);
        }
        ::nfs::CodeAt<Blend4a5ec0Fn>(0x0048d790u)(
            weight, Bytes4a5ec0(At<void*>(self, 0x10), 0x20),
            Bytes4a5ec0(At<void*>(self, 0x14), 0x20),
            Bytes4a5ec0(pose, 0x20));
        return true;
    }

    // 0x004A61F3: the same under the mask; `sar` picks the word, so the
    // index is signed.
    if (At<int>(self, 0x28) >= 0) {
        for (int index = last; index >= 0; --index) {
            if ((mask[index >> 5] &
                 (1u << (static_cast<unsigned>(index) & 0x1fu))) == 0) {
                continue;
            }
            if (index == At<int>(self, 0x28)) {
                BlendRoot4a5ec0(self, weight, pose);
            }
            BlendRotation4a5ec0(self, weight, pose,
                                static_cast<unsigned>(index) * 0x30u + 0x10u);
        }
        return true;
    }
    for (int index = last; index >= 0; --index) {
        if ((mask[index >> 5] &
             (1u << (static_cast<unsigned>(index) & 0x1fu))) != 0) {
            BlendRotation4a5ec0(self, weight, pose,
                                static_cast<unsigned>(index) * 0x30u + 0x10u);
        }
    }
    // 0x004A6386 tests the first byte only.
    if ((*reinterpret_cast<unsigned char*>(mask) & 1u) != 0) {
        ::nfs::CodeAt<Blend4a5ec0Fn>(0x0048d790u)(
            weight, Bytes4a5ec0(At<void*>(self, 0x10), 0x20),
            Bytes4a5ec0(At<void*>(self, 0x14), 0x20),
            Bytes4a5ec0(pose, 0x20));
    }
    return true;
}

}  // namespace nfs::anim

NFS_BIND_CODE(0x004a5ec0, nfs::anim::Evaluate_4a5ec0);
NFS_DIAGNOSTIC_CODE(0x004a5ec0, nfs::anim::Evaluate_4a5ec0);
