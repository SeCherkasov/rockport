#include <bit>
#include <cstring>

#include "game/anim/skeleton/pose_crossfade.h"
#include "game/math/calculation.h"
#include "game/math/geometry/legacy_geometry.h"
#include "game/math/quaternions/quaternion_math.h"
#include "game/math/vectors/vector_operations.h"

namespace nfs::anim {
namespace {
using Word = unsigned __attribute__((may_alias));
using Float = float __attribute__((may_alias));
template <class T>
T& At(void* p, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(p) + offset);
}
unsigned char* Bytes(void* p, unsigned offset) {
    return static_cast<unsigned char*>(p) + offset;
}
unsigned char Evaluate(NativePoseNode* node, float time, void* pose, unsigned* mask) {
    return node->evaluate(node->owner, time, pose, mask);
}
void Sample(NativePoseNode* node, float from, float to, void* pose) {
    node->sample(node->owner, from, to, pose);
}
void Affine(void* matrix, void* entry) {
    const auto* words = static_cast<const volatile Word*>(entry);
    const unsigned tz = words[10], ty = words[9], tx = words[8];
    const float qw = std::bit_cast<float>(unsigned(words[7])),
                qz = std::bit_cast<float>(unsigned(words[6]));
    const float qy = std::bit_cast<float>(unsigned(words[5])),
                qx = std::bit_cast<float>(unsigned(words[4]));
    const float sz = std::bit_cast<float>(unsigned(words[2])),
                sy = std::bit_cast<float>(unsigned(words[1])),
                sx = std::bit_cast<float>(unsigned(words[0]));
    math::ScaledQuaternionArgsToAffine(matrix, sx, sy, sz, qx, qy, qz, qw, int(tx),
                                       int(ty), int(tz));
}
void Split(const void* matrix, void* rotation, void* place) {
    const auto* in = static_cast<const volatile Word*>(matrix);
    unsigned rows[9];
    for (unsigned r = 0; r != 3; ++r)
        for (unsigned c = 0; c != 3; ++c) rows[r * 3 + c] = in[r * 4 + c];
    math::MatrixToQuaternion<3u, false>(reinterpret_cast<const float*>(rows),
                                        static_cast<float*>(rotation));
    auto* out = static_cast<Word*>(place);
    for (unsigned c = 0; c != 4; ++c) out[c] = in[12 + c];
}
void MultiplyRight(void* matrix, const void* other) {
    float product[16];
    math::MultiplyMatrix4(static_cast<const float*>(matrix),
                          static_cast<const float*>(other), product);
    std::memcpy(matrix, product, sizeof(product));
}
void Product(const void* a, const void* b, void* out) {
    math::MultiplyMatrix4(static_cast<const float*>(a), static_cast<const float*>(b),
                          static_cast<float*>(out));
}
void LerpThree(float w, const void* a, const void* b, void* out) {
    math::Lerp3AmountFirst(w, static_cast<const float*>(a), static_cast<const float*>(b),
                           static_cast<float*>(out));
}
void Store(void* entry, const unsigned* rotation, const unsigned* place) {
    auto* out = static_cast<volatile Word*>(entry);
    out[4] = rotation[0];
    out[5] = rotation[1];
    out[6] = rotation[2];
    out[7] = rotation[3];
    out[8] = place[0];
    out[9] = place[1];
    out[10] = place[2];
}
void ApplyRoot(PoseCrossfade& self, void* entry) {
    unsigned matrix[16], rotation[4], place[4];
    Affine(matrix, entry);
    MultiplyRight(matrix, self.transform);
    Split(matrix, rotation, place);
    Store(entry, rotation, place);
}
void BlendRoot(PoseCrossfade& self, float weight, void* pose) {
    const int root = self.root;
    ApplyRoot(self, Bytes(self.secondPose, unsigned(root) * 0x30u));
    const unsigned offset = unsigned(self.root) * 4u + 0x20u;
    math::Lerp3AmountFirst(weight,
                           reinterpret_cast<const float*>(Bytes(self.firstPose, offset)),
                           reinterpret_cast<const float*>(Bytes(self.secondPose, offset)),
                           reinterpret_cast<float*>(Bytes(pose, offset)));
}
void BlendRotation(PoseCrossfade& self, float weight, void* pose, unsigned offset) {
    math::BlendFourAndNormalize(weight, Bytes(self.firstPose, offset),
                                Bytes(self.secondPose, offset), Bytes(pose, offset));
}
void Lerp(float* out, const float* from, const float* to, float weight) {
    math::WithPrecision([&]<class Real> {
        out[0] = (Real(to[0]) - from[0]) * weight + from[0];
        out[1] = (Real(to[1]) - from[1]) * weight + from[1];
        out[2] = (Real(to[2]) - from[2]) * weight + from[2];
    });
}
}  // namespace

bool EvaluatePoseCrossfade(PoseCrossfade& self, float time, void* pose, unsigned* mask) {
    return math::WithPrecision([&]<class Real>() -> bool {
        if (time <= self.fadeStart) {
            NativePoseNode* const first = self.first;
            return Evaluate(
                       first,
                       static_cast<float>(static_cast<Real>(time) - self.firstOffset),
                       pose, mask) != 0;
        }

        if (time >= self.fadeEnd) {
            NativePoseNode* const second = self.second;
            if (Evaluate(second,
                         static_cast<float>(static_cast<Real>(time) - self.secondOffset),
                         pose, mask) == 0) {
                return false;
            }
            const int root = self.root;
            if (root < 0) {
                return true;
            }
            if (mask != nullptr && !(mask[unsigned(root) >> 5] & (1u << (root & 31)))) {
                return true;
            }
            ApplyRoot(self, Bytes(pose, static_cast<unsigned>(root) * 0x30u));
            return true;
        }

        volatile float weight = static_cast<float>(
            (static_cast<Real>(time) - self.fadeStart) / self.fadeSpan);
        if (self.seedFirst != 0) {
            SkeletonPose::GetStillPoseView(*self.skeleton, self.firstPose, mask);
        }
        if (self.seedSecond != 0) {
            SkeletonPose::GetStillPoseView(*self.skeleton, self.secondPose, mask);
        }
        {
            NativePoseNode* const first = self.first;
            if (Evaluate(first,
                         static_cast<float>(static_cast<Real>(time) - self.firstOffset),
                         self.firstPose, mask) == 0) {
                return false;
            }
        }
        {
            NativePoseNode* const second = self.second;
            if (Evaluate(second,
                         static_cast<float>(static_cast<Real>(time) - self.secondOffset),
                         self.secondPose, mask) == 0) {
                return false;
            }
        }

        const int last = self.skeleton->count - 1;
        if (mask == nullptr) {
            if (self.root >= 0) {
                for (int index = last; index >= 0; --index) {
                    if (index == self.root) {
                        BlendRoot(self, weight, pose);
                    }
                    BlendRotation(self, weight, pose,
                                  static_cast<unsigned>(index) * 0x30u + 0x10u);
                }
                return true;
            }

            for (int index = last; index >= 0; --index) {
                BlendRotation(self, weight, pose,
                              static_cast<unsigned>(index) * 0x30u + 0x10u);
            }
            LerpThree(weight, Bytes(self.firstPose, 0x20), Bytes(self.secondPose, 0x20),
                      Bytes(pose, 0x20));
            return true;
        }

        if (self.root >= 0) {
            for (int index = last; index >= 0; --index) {
                if ((mask[index >> 5] & (1u << (static_cast<unsigned>(index) & 0x1fu))) ==
                    0) {
                    continue;
                }
                if (index == self.root) {
                    BlendRoot(self, weight, pose);
                }
                BlendRotation(self, weight, pose,
                              static_cast<unsigned>(index) * 0x30u + 0x10u);
            }
            return true;
        }
        for (int index = last; index >= 0; --index) {
            if ((mask[index >> 5] & (1u << (static_cast<unsigned>(index) & 0x1fu))) !=
                0) {
                BlendRotation(self, weight, pose,
                              static_cast<unsigned>(index) * 0x30u + 0x10u);
            }
        }

        if ((*reinterpret_cast<unsigned char*>(mask) & 1u) != 0) {
            LerpThree(weight, Bytes(self.firstPose, 0x20), Bytes(self.secondPose, 0x20),
                      Bytes(pose, 0x20));
        }
        return true;
    });
}

void SamplePoseCrossfade(PoseCrossfade& self, float from, float to, void* pose) {
    return math::WithPrecision([&]<class Real>() -> void {
        if (to <= self.fadeStart) {
            NativePoseNode* const first = self.first;
            Sample(first, static_cast<float>(static_cast<Real>(from) - self.firstOffset),
                   static_cast<float>(static_cast<Real>(to) - self.firstOffset), pose);
            return;
        }

        if (to >= self.fadeEnd) {
            NativePoseNode* const second = self.second;
            Sample(second,
                   static_cast<float>(static_cast<Real>(from) - self.secondOffset),
                   static_cast<float>(static_cast<Real>(to) - self.secondOffset), pose);
            const int root = self.root;
            if (root < 0) {
                return;
            }
            void* const entry = Bytes(pose, static_cast<unsigned>(root) * 0x30u);
            unsigned matrix[16];
            unsigned rotation[4];
            unsigned place[4];
            Affine(matrix, entry);
            MultiplyRight(matrix, self.transform);
            Split(matrix, rotation, place);
            Store(entry, rotation, place);
            return;
        }

        volatile float weight =
            static_cast<float>((static_cast<Real>(to) - self.fadeStart) / self.fadeSpan);
        if (self.seedFirst != 0) {
            SkeletonPose::GetStillPoseView(*self.skeleton, self.firstPose, nullptr);
        }
        if (self.seedSecond != 0) {
            SkeletonPose::GetStillPoseView(*self.skeleton, self.secondPose, nullptr);
        }
        {
            NativePoseNode* const first = self.first;
            Sample(first, static_cast<float>(static_cast<Real>(from) - self.firstOffset),
                   static_cast<float>(static_cast<Real>(to) - self.firstOffset),
                   self.firstPose);
        }
        {
            NativePoseNode* const second = self.second;
            Sample(second,
                   static_cast<float>(static_cast<Real>(from) - self.secondOffset),
                   static_cast<float>(static_cast<Real>(to) - self.secondOffset),
                   self.secondPose);
        }

        if (self.root >= 0) {
            const int last = self.skeleton->count - 1;
            for (int index = last; index >= 0; --index) {
                if (index == self.root) {
                    const int root = self.root;
                    void* const entry =
                        Bytes(self.secondPose, static_cast<unsigned>(root) * 0x30u);
                    unsigned matrix[16];
                    unsigned product[16];
                    unsigned rotation[4];
                    unsigned place[4];
                    Affine(matrix, entry);
                    Product(matrix, self.transform, product);
                    std::memcpy(matrix, product, sizeof(matrix));
                    Split(matrix, rotation, place);
                    Store(entry, rotation, place);
                    const unsigned offset = static_cast<unsigned>(self.root) * 4u + 0x20u;
                    Lerp(reinterpret_cast<float*>(Bytes(pose, offset)),
                         reinterpret_cast<const float*>(Bytes(self.firstPose, offset)),
                         reinterpret_cast<const float*>(Bytes(self.secondPose, offset)),
                         weight);
                }

                const unsigned offset = static_cast<unsigned>(index) * 0x30u + 0x10u;
                math::BlendFourAndNormalize(weight, Bytes(self.firstPose, offset),
                                            Bytes(self.secondPose, offset),
                                            Bytes(pose, offset));
            }
            return;
        }

        const int last = self.skeleton->count - 1;
        for (int index = last; index >= 0; --index) {
            const unsigned offset = static_cast<unsigned>(index) * 0x30u + 0x10u;
            math::BlendFourAndNormalize(weight, Bytes(self.firstPose, offset),
                                        Bytes(self.secondPose, offset),
                                        Bytes(pose, offset));
        }
        Lerp(reinterpret_cast<float*>(Bytes(pose, 0x20)),
             reinterpret_cast<const float*>(Bytes(self.firstPose, 0x20)),
             reinterpret_cast<const float*>(Bytes(self.secondPose, 0x20)), weight);
    });
}

}  // namespace nfs::anim
