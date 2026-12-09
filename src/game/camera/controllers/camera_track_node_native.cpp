#if defined(__x86_64__)
#include "core/hook.h"
#include "game/camera/controllers/camera_track_node.h"
#include "game/camera/controllers/camera_track_point.h"
#include "game/camera/controllers/camera_track_rows.h"
#include "game/camera/controllers/camera_track_connectivity.h"
#include "game/math/precision_arithmetic.h"
#include <bit>
#include <cstdint>
namespace nfs::math {
float* Subtract3IntoFirst(float*, const float*, const float*);
float* MultiplyAdd3IntoFirst(float*, const float*, const float*, float);
}
namespace nfs::camera {
namespace {
using Word = unsigned __attribute__((may_alias));
unsigned Raw(const void* value, unsigned offset) {
    return *reinterpret_cast<const volatile Word*>(static_cast<const unsigned char*>(value) + offset);
}
void Store(void* value, unsigned offset, unsigned word) {
    *reinterpret_cast<volatile Word*>(static_cast<unsigned char*>(value) + offset) = word;
}
template<class Real> math::Calculation R(math::Calculation value) { return math::RoundCalculation<Real>(value); }
template<class Real> math::Calculation StepAt(const CameraTrackNode* row, const CameraCutTrack* table) {
    float ahead = 0, here = 0;
    if (table) {
        const unsigned offset = static_cast<unsigned>(reinterpret_cast<std::uintptr_t>(row)
            - reinterpret_cast<std::uintptr_t>(table) - sizeof(CameraCutTrack));
        const int index = std::bit_cast<int>(offset) / 132;
        const int next = index + 1;
        ahead = next < 0 ? 0.0f : next >= table->count ? 1.0f : static_cast<float>(table->RecordAt(next)->key);
        here = index < 0 ? 0.0f : index >= table->count ? 1.0f : static_cast<float>(table->RecordAt(index)->key);
    }
    return R<Real>(math::Calculation(ahead) - math::Calculation(here));
}
}
void CameraTrackNode::ReadPoint(unsigned offset, unsigned kindOffset, unsigned index, void* output) {
    const unsigned at = index * 12 + offset;
    Store(output, 0, Raw(this, at)); Store(output, 4, Raw(this, at + 4)); Store(output, 8, Raw(this, at + 8));
    auto& environment = CurrentCameraTrackPointEnvironment();
    if (environment.directionFlip) {
        unsigned bits = Raw(output, 4);
        if ((bits & 0x7f800000u) == 0x7f800000u && (bits & 0x7fffffu)) bits |= 0x400000u;
        Store(output, 4, bits ^ 0x80000000u);
    }
    if (*reinterpret_cast<const volatile unsigned char*>(reinterpret_cast<const unsigned char*>(this) + kindOffset) == 3) {
        float* volatile point = static_cast<float*>(output);
        AdjustCameraTrackPoint(environment, point);
    }
}
void CameraTrackNode::ReadEye(unsigned index, void* output) { ReadPoint(0x1c, 4, index, output); }
void CameraTrackNode::ReadLook(unsigned index, void* output) { ReadPoint(0x34, 5, index, output); }
void CameraTrackNode::ReadWorldEye(unsigned index, void* output) {
    for(unsigned i=0;i<3;++i) Store(output,i*4,Raw(this,0x1c+index*12+i*4));
}
void CameraTrackNode::ReadWorldLook(unsigned index, void* output) {
    for(unsigned i=0;i<3;++i) Store(output,i*4,Raw(this,0x34+index*12+i*4));
}
float CameraTrackNode::Span(unsigned index) const { return std::bit_cast<float>(Raw(this, 0x14 + index * 4)); }
static void SampleSideImpl(CameraTrackSampleIncoming& incoming,bool worldSpace) {
    const auto ReadEye=[&](CameraTrackNode* n,unsigned side,void* out) {
        if(worldSpace)n->ReadWorldEye(side,out);else n->ReadEye(side,out);
    };
    const auto ReadLook=[&](CameraTrackNode* n,unsigned side,void* out) {
        if(worldSpace)n->ReadWorldLook(side,out);else n->ReadLook(side,out);
    };
    math::WithPrecision([&]<class Real>() {
        CameraTrackNode* const node = incoming.node;
        float first[4]{}, second[4]{};
        math::Calculation third = 0;
        float fourth = 0;
        if (node->active) {
            auto* neighbour = CameraTrackRows(static_cast<const CameraCutTrack*>(incoming.table)).StepFrom(node, incoming.side);
            bool joined = false;
            if (neighbour && neighbour->active) {
                const unsigned side = incoming.side;
                joined = CameraTrackSidesJoined(node, side, neighbour, side ^ 1);
            }
            if (joined) {
                float low[4], high[4], farEye[4], farLook[4], nearEye[4], nearLook[4];
                ReadEye(neighbour,0, low); ReadEye(neighbour,1, high); math::Subtract3IntoFirst(farEye, high, low);
                ReadLook(neighbour,0, low); ReadLook(neighbour,1, high); math::Subtract3IntoFirst(farLook, high, low);
                const float farWidth = static_cast<float>(R<Real>(math::Calculation(neighbour->width[1]) - neighbour->width[0]));
                const float farHeight = static_cast<float>(R<Real>(math::Calculation(neighbour->height[1]) - neighbour->height[0]));
                ReadEye(node,0, low); ReadEye(node,1, high); math::Subtract3IntoFirst(nearEye, high, low);
                ReadLook(node,0, low); ReadLook(node,1, high); math::Subtract3IntoFirst(nearLook, high, low);
                const float nearWidth = static_cast<float>(R<Real>(math::Calculation(node->width[1]) - node->width[0]));
                const float nearHeight = static_cast<float>(R<Real>(math::Calculation(node->height[1]) - node->height[0]));
                const float nearStep = static_cast<float>(StepAt<Real>(node, static_cast<const CameraCutTrack*>(incoming.table)));
                const auto farWide = StepAt<Real>(neighbour, static_cast<const CameraCutTrack*>(incoming.table));
                const float farStep = static_cast<float>(farWide);
                auto ratio = R<Real>(math::Calculation(nearStep) / R<Real>(farWide + nearStep));
                const auto complement = R<Real>(1.0 - ratio);
                // Read-only binary64 guard at original 0x8938e0.
                constexpr double tolerance = std::bit_cast<double>(0x3eb0c6f7a0b5ed8dull);
                if (farStep > tolerance) ratio = R<Real>(R<Real>(ratio / farStep) * nearStep);
                const float span = node->Span(incoming.side);
                const float farWeight = static_cast<float>(R<Real>(math::Calculation(span) * ratio));
                const float nearWeight = static_cast<float>(R<Real>(math::Calculation(span) * complement));
                for (unsigned i = 0; i != 3; ++i) first[i] = static_cast<float>(R<Real>(math::Calculation(farEye[i]) * farWeight));
                math::MultiplyAdd3IntoFirst(first, first, nearEye, nearWeight);
                for (unsigned i = 0; i != 3; ++i) second[i] = static_cast<float>(R<Real>(math::Calculation(farLook[i]) * farWeight));
                math::MultiplyAdd3IntoFirst(second, second, nearLook, nearWeight);
                third = R<Real>(R<Real>(math::Calculation(nearWeight) * nearWidth) + R<Real>(math::Calculation(farWeight) * farWidth));
                fourth = static_cast<float>(R<Real>(R<Real>(math::Calculation(nearWeight) * nearHeight) + R<Real>(math::Calculation(farWeight) * farHeight)));
            } else {
                float lowEye[4], highEye[4], lowLook[4], highLook[4];
                ReadEye(node,0, lowEye); ReadEye(node,1, highEye); ReadLook(node,0, lowLook); ReadLook(node,1, highLook);
                const auto x = R<Real>(math::Calculation(highEye[0]) - lowEye[0]);
                const auto y = R<Real>(math::Calculation(highEye[1]) - lowEye[1]);
                const float z = static_cast<float>(R<Real>(math::Calculation(highEye[2]) - lowEye[2]));
                float across[3];
                for (unsigned i = 0; i != 3; ++i) across[i] = static_cast<float>(R<Real>(math::Calculation(highLook[i]) - lowLook[i]));
                const float span = node->Span(incoming.side);
                first[0] = static_cast<float>(R<Real>(x * span)); first[1] = static_cast<float>(R<Real>(y * span));
                first[2] = static_cast<float>(R<Real>(math::Calculation(z) * span));
                for (unsigned i = 0; i != 3; ++i) second[i] = static_cast<float>(R<Real>(math::Calculation(across[i]) * span));
                third = R<Real>(R<Real>(math::Calculation(node->width[1]) - node->width[0]) * span);
                fourth = static_cast<float>(R<Real>(R<Real>(math::Calculation(node->height[1]) - node->height[0]) * span));
            }
        }
        void* out = incoming.eyeDelta;
        for (unsigned i = 0; i != 4; ++i) Store(out, i * 4, Raw(first, i * 4));
        out = incoming.lookDelta;
        for (unsigned i = 0; i != 3; ++i) Store(out, i * 4, Raw(second, i * 4));
        const unsigned w = Raw(second, 12);
        auto* const height = static_cast<volatile float*>(incoming.height);
        Store(out, 12, w);
        auto* const width = static_cast<volatile float*>(incoming.width);
        *width = static_cast<float>(third); *height = fourth;
    });
}
void CameraTrackNode::SampleSide(CameraTrackSampleIncoming& incoming) { SampleSideImpl(incoming,false); }
void CameraTrackNode::SampleWorldSide(CameraTrackSampleIncoming& incoming) { SampleSideImpl(incoming,true); }
void NFS_THISCALL ReadCameraTrackEye(CameraTrackNode* node, unsigned index, void* out) { node->ReadEye(index, out); }
void NFS_THISCALL ReadCameraTrackLook(CameraTrackNode* node, unsigned index, void* out) { node->ReadLook(index, out); }
void NFS_THISCALL SampleCameraTrackSide(void*, void* eye, void* look, void* width, void* height,
        CameraTrackNode* node, unsigned side, const void* table) {
    CameraTrackSampleIncoming args{eye, look, width, height, node, side, table}; CameraTrackNode::SampleSide(args);
}
} // namespace nfs::camera
NFS_BIND_CODE(0x0047edb0, nfs::camera::ReadCameraTrackEye);
NFS_DIAGNOSTIC_CODE(0x0047edb0, nfs::camera::ReadCameraTrackEye);
NFS_BIND_CODE(0x0047ee00, nfs::camera::ReadCameraTrackLook);
NFS_DIAGNOSTIC_CODE(0x0047ee00, nfs::camera::ReadCameraTrackLook);
NFS_BIND_CODE(0x0047f490, nfs::camera::SampleCameraTrackSide);
NFS_DIAGNOSTIC_CODE(0x0047f490, nfs::camera::SampleCameraTrackSide);
#endif
