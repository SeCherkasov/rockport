#include "game/anim/skeleton/skeleton_pose.h"
#include "game/math/precision_arithmetic.h"
#include "game/math/quaternions/quaternion_math.h"

namespace nfs::anim {
namespace {
using Word = unsigned __attribute__((may_alias));
using Float = float __attribute__((may_alias));
const volatile Word* Words(const void* p) { return static_cast<const volatile Word*>(p); }
float LoadFloat(const void* p) { return *static_cast<const volatile Float*>(p); }
// FLD/FSTP quiets a signalling NaN even though it performs no arithmetic.
float QuietLoad(const void* p) {
    volatile math::Calculation wide = LoadFloat(p);
    return static_cast<float>(wide);
}
void Transpose(unsigned char* matrix) {
    auto* m = reinterpret_cast<volatile Word*>(matrix);
    auto* f = reinterpret_cast<volatile Float*>(matrix);
    float upper = QuietLoad(matrix + 4);
    const unsigned first = m[4];
    f[4] = upper;
    upper = QuietLoad(matrix + 8);
    const unsigned second = m[8], third = m[12];
    f[8] = upper;
    upper = QuietLoad(matrix + 12);
    m[1] = first;
    const unsigned fourth = m[9];
    f[12] = upper;
    upper = QuietLoad(matrix + 24);
    m[2] = second;
    const unsigned fifth = m[13];
    f[9] = upper;
    upper = QuietLoad(matrix + 28);
    m[3] = third;
    const unsigned sixth = m[14];
    f[13] = upper;
    upper = QuietLoad(matrix + 44);
    f[14] = upper;
    m[6] = fourth;
    m[7] = fifth;
    m[11] = sixth;
}
}  // namespace

void SkeletonPose::GetStillPoseView(const SkeletonPoseView& skeleton, void* destination,
                                    const unsigned* selection) {
    const bool sidePresent = skeleton.sideArray != nullptr;
    const int count = skeleton.count;
    auto* output = static_cast<volatile Word*>(destination);
    const auto* mask = static_cast<const volatile unsigned*>(selection);
    for (int index = 0; index < count; ++index) {
        if (mask && !(mask[index >> 5] & (1u << (index & 31)))) continue;
        const auto* record = Words(skeleton.records + unsigned(index) * 0x70u);
        auto* row = output + index * 12;
        row[0] = record[0];
        row[1] = record[1];
        row[2] = record[2];
        row[3] = sidePresent
                     ? static_cast<const volatile Word*>(skeleton.sideArray)[index]
                     : 0x3f800000u;
        row[4] = record[4];
        row[5] = record[5];
        row[6] = record[6];
        row[7] = record[7];
        row[8] = record[8];
        row[9] = record[9];
        row[10] = record[10];
        row[11] = 0x3f800000u;
    }
}

void SkeletonPose::ComposeTransposedView(const SkeletonPoseView& skeleton,
                                         const unsigned char* sources,
                                         unsigned char* destination,
                                         const unsigned* selection) {
    const int count = skeleton.count;
    const auto* mask = static_cast<const volatile Word*>(selection);
    const unsigned char* bind = skeleton.records + 0x30;
    for (int index = 0; index < count;
         ++index, sources += 0x40, destination += 0x40, bind += 0x70) {
        if (mask && !(mask[unsigned(index) >> 5] & (1u << (index & 31)))) continue;
        skeleton.compose(destination, sources, bind);
        Transpose(destination);
    }
}

void SkeletonPose::PoseKeyedView(const SkeletonPoseView& skeleton, const void* records,
                                 void* matrices, const unsigned* selection) {
    const int count = skeleton.count;
    auto* matrix = static_cast<unsigned char*>(matrices);
    const auto* record = static_cast<const unsigned char*>(records);
    const auto* parent = skeleton.records + 0x0c;
    const auto* mask = static_cast<const volatile Word*>(selection);
    math::WithPrecision([&]<class Real> {
        for (int index = 0; index < count;
             ++index, record += 0x30, parent += 0x70, matrix += 0x40) {
            if (mask && !(mask[unsigned(index) >> 5] & (1u << (index & 31)))) continue;
            // Capture the ten incoming words before the matrix provider can
            // publish into an overlapping sample record.
            const unsigned tz = Words(record)[10], ty = Words(record)[9],
                           tx = Words(record)[8];
            const float qw = LoadFloat(record + 0x1c), qz = LoadFloat(record + 0x18);
            const float qy = LoadFloat(record + 0x14), qx = LoadFloat(record + 0x10);
            const float sz = LoadFloat(record + 8), sy = LoadFloat(record + 4),
                        sx = LoadFloat(record);
            math::ScaledQuaternionArgsToAffine(matrix, sx, sy, sz, qx, qy, qz, qw,
                                               int(tx), int(ty), int(tz));
            auto* m = reinterpret_cast<volatile Float*>(matrix);
            const auto* r = reinterpret_cast<const volatile Float*>(record);
            m[0] = math::StoreCalculation32(math::RoundCalculation<Real>(
                mask ? math::Calculation(m[0]) * r[3]
                     : math::Calculation(r[3]) * m[0]));
            m[4] = math::StoreCalculation32(math::RoundCalculation<Real>(
                math::Calculation(m[4]) * r[3]));
            m[8] = math::StoreCalculation32(math::RoundCalculation<Real>(
                math::Calculation(r[3]) * m[8]));
            const int parentIndex = int(*Words(parent));
            if (parentIndex >= 0)
                skeleton.compose(
                    matrix,
                    static_cast<unsigned char*>(matrices) + unsigned(parentIndex) * 0x40u,
                    matrix);
        }
    });
}
}  // namespace nfs::anim
