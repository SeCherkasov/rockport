#include <cstring>

#include "game/math/geometry/native_legacy_geometry.h"
#include "game/math/legacy/best_aligned_link.h"
#include "game/math/precision_arithmetic.h"
#include "game/math/vectors/vector_transform.h"

namespace nfs::math {
namespace {
float Read(const unsigned char* record, unsigned offset) {
    float value;
    std::memcpy(&value, record + offset, sizeof value);
    volatile Calculation quiet = value;
    return static_cast<float>(quiet);
}
}  // namespace
int PickBestAlignedCameraLink(AlignedCameraGroups& groups, unsigned key,
                              const float* callerMatrix,
                              camera::PlayerCameraFrameServices& player) {
    float view[16];
    camera::CaptureNativePlayerCameraFrame(view, player);
    return PickBestAlignedCameraLink(groups, key, callerMatrix, view);
}
// 47EF70. Keep selection and all plane/alignment arithmetic in the consumer.
int PickBestAlignedCameraLink(AlignedCameraGroups& groups, unsigned key,
                              const float* callerMatrix, const float* view) {
    int bestIndex = 0;
    WithPrecision([&]<class Real> {
        for (int i = 0; i < groups.count; ++i) {
            auto* entries = groups.entries;
            if (!entries) return;
            auto& group = entries[i];
            if (group.key != key) continue;
            const int links = group.count;
            if (links < 2) return;
            float best = -1;
            for (int j = 0; j < links; ++j) {
                auto* link = group.links.next;
                for (int step = 0; step < j && link != &group.links; ++step)
                    link = link->next;
                if (link == &group.links || link->count <= 0) continue;
                const unsigned char* payload = link->payload;
                const unsigned side = payload[1] != 0;
                const unsigned char* record = payload + 0x84 * side;
                const unsigned slot = 0x0c * side;
                float points[2][4]{};
                bool replaced = false;
                for (unsigned p = 0; p != 2; ++p) {
                    auto* point = points[p];
                    const unsigned offset = slot + (p ? 0x34 : 0x1c);
                    const bool flip = groups.adjustment.directionFlip != 0;
                    point[0] = Read(record, offset);
                    point[1] = Read(record, offset + 4);
                    point[2] = Read(record, offset + 8);
                    if (flip) point[1] = -point[1];
                    const unsigned kind = record[4 + p];
                    if (kind == 3) {
                        float* const volatile borrowed = point;
                        camera::AdjustCameraTrackPoint(groups.adjustment, borrowed);
                        if (groups.entries != entries || groups.count <= i) {
                            replaced = true;
                            break;
                        }
                    }
                    if (kind == 0)
                        eMulVector3(point, view, point);
                    else if (kind == 2) {
                        for (unsigned axis = 0; axis != 3; ++axis)
                            point[axis] = StoreCalculation32(RoundCalculation<Real>(
                                Calculation(point[axis]) + view[12 + axis]));
                    } else if (kind == 3)
                        eMulVector3(point, callerMatrix, point);
                }
                if (replaced) break;
                float delta[4]{};
                for (unsigned axis = 0; axis != 2; ++axis)
                    delta[axis] = StoreCalculation32(RoundCalculation<Real>(
                        Calculation(points[0][axis]) - points[1][axis]));
                NormaliseThree(delta, delta);
                const auto x = RoundCalculation<Real>(Calculation(delta[0]) * view[0]);
                const auto y = RoundCalculation<Real>(Calculation(delta[1]) * view[1]);
                const auto z = RoundCalculation<Real>(Calculation(delta[2]) * view[2]);
                const auto xy = RoundCalculation<Real>(x + y);
                const float dot = StoreCalculation32(RoundCalculation<Real>(xy + z));
                if (dot > best) {
                    best = dot;
                    bestIndex = j;
                }
            }
        }
    });
    return bestIndex;
}
}  // namespace nfs::math
