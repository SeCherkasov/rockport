#include "game/camera/controllers/camera_influence.h"
#include "game/camera/controllers/cubiccameramover.h"
#include "game/math/precision_arithmetic.h"
#include "game/math/geometry/geometry_kernels.h"
#include "game/math/geometry/legacy_geometry.h"
#include "game/math/geometry/native_legacy_geometry.h"
#include "game/math/transforms/transform.h"
#include "game/math/vectors/vector_arithmetic.h"
#include <bit>
#include <cstring>
#if defined(__i386__)
namespace nfs::math { void NormaliseThree(float*, const float*); }
#endif
namespace nfs::camera {
namespace {
using Number = math::Calculation;
template<class Real> Number R(Number value) { return math::RoundCalculation<Real>(value); }
float F(Number value) { return math::StoreCalculation32(value); }
float Constant(unsigned bits) { return std::bit_cast<float>(bits); }
float Read(const void* object, unsigned offset) {
    float value; std::memcpy(&value, static_cast<const char*>(object)+offset, sizeof value); return value;
}
template<class Real> float Clamp(Number wide) {
    const float rounded = F(wide);
    if (!(wide > 0)) return 0;
    return rounded > 1 ? 1 : rounded;
}
}
bool CameraEntryEncloses(CubicCameraMover& self, const CameraEnclosureContext& context) {
    return math::WithPrecision([&]<class Real>() {
        auto& owners = context.owners;
        const unsigned initialCount = owners.Count();
        auto* cursor = owners.Entries();
        if (cursor == cursor + initialCount) return false;
        for (;;) {
            do {
                CameraInfluenceEntry* entry;
                std::memcpy(&entry, cursor, sizeof entry);
                if (!owners.Enabled(entry) || owners.Excluded(entry)) break;
                auto* volume = owners.Volume(entry);
                if (!volume) break;
                const void* const observer = self.receiverAnchor;
                const void* const held = owners.HeldToken(observer);
                if (owners.Token(volume) == held) break;
                auto* const geometry = owners.Geometry(volume);
                if (!geometry) break;
                const float* const source = owners.Place(entry);
                float place[4];
                std::memcpy(place, source, 3*sizeof(float)); place[3] = 1;
                float extent[3], matrix[16], transposed[16], direction[3];
                owners.Extents(geometry, extent);
                owners.Matrix(geometry, matrix);
                math::Transpose4x4_4665b0(matrix, transposed);
                owners.Direction(geometry, direction);
                const auto* axis = reinterpret_cast<const float*>(static_cast<const char*>(self.field_1c)+0x50);
                const Number alignment = R<Real>(R<Real>(R<Real>(Number(direction[1])*axis[2]) +
                    R<Real>(-Number(direction[0])*axis[1])) + R<Real>(Number(direction[2])*axis[0]));
                if (!(std::fabs(alignment) < Constant(0x3f34fdf4))) break;
                const float scale = Constant(0x3d4ccccd);
                // 474332 reloads the owner after the metadata callbacks.
                const void* const position = self.receiverAnchor;
                // 474360 stores the complete X sum; 474357 stores scaled Z.
                const float first = F(R<Real>(R<Real>(Number(Read(position,0))*scale) + Read(position,0x20)));
                const Number second = R<Real>(R<Real>(Number(Read(position,4))*scale) + Read(position,0x24));
                const float thirdScaled = F(R<Real>(Number(Read(position,8))*scale));
                const Number third = R<Real>(Number(thirdScaled) + Read(position,0x28));
                float difference[4]{F(R<Real>(-second-place[0])), F(R<Real>(third-place[1])),
                    F(R<Real>(first-place[2])), F(R<Real>(Number(1)-place[3]))};
                const float length = math::geometry::LengthFour(difference);
                if (!(owners.Radius(geometry) > length)) break;
                float rotated[4]; math::RotatePoint(difference,transposed,rotated);
                if (!(std::fabs(rotated[0]) < extent[0])) break;
                if (std::fabs(rotated[2]) < extent[2]) return true;
            } while (false);
            ++cursor;
            // Retain the cursor when callbacks replace or extend the registry.
            auto* const base = owners.Entries();
            if (cursor == base + owners.Count()) return false;
        }
    });
}
float* AccumulateCameraNearbyPull(CameraNearbyPullContext& context, const float* point, const float* direction) {
    return math::WithPrecision([&]<class Real>() {
        if ((static_cast<unsigned char>(context.visited)&1u)==0) context.visited = context.visited|1u;
        float* const total = context.total;
        total[2]=0; total[1]=0; total[0]=0;
        auto& owners=context.owners;
        auto* sentinel=owners.Sentinel();
        auto* node=sentinel->next;
        while (node!=sentinel) {
            do {
                auto* const subject=node->subject;
                float placement[16], rebased[16]; owners.Placement(subject,placement);
                math::PermuteMatrixAxes(rebased,placement);
                const float x=F(R<Real>(Number(rebased[12])-point[0]));
                const float y=F(R<Real>(Number(rebased[13])-point[1]));
                const Number zw=R<Real>(Number(rebased[14])-point[2]);
                const float z=F(zw);
                float delta[3]{x,y,z};
                const Number squared=R<Real>(R<Real>(R<Real>(zw*z)+R<Real>(Number(x)*x))+R<Real>(Number(y)*y));
                const float narrow=F(squared);
                if (!(squared>Constant(0x3f23d70b)) || !(narrow<49)) break;
                math::NormaliseThree(delta,delta);
                float facing[3]; math::NormaliseThree(facing,direction);
                const Number square=R<Real>(R<Real>(R<Real>(Number(facing[2])*delta[2])+
                    R<Real>(Number(delta[0])*facing[0]))+R<Real>(Number(facing[1])*delta[1]));
                if (!(square>0.5)) break;
                const float nearness=Clamp<Real>(R<Real>(Number(Constant(0x409ae148))/narrow));
                float aim[4]; owners.Aim(subject,aim);
                float rebasedAim[3]{aim[2],F(-Number(aim[0])),aim[1]};
                const float farness=Clamp<Real>(R<Real>(R<Real>(math::Distance3(direction,rebasedAim)-15)*Constant(0x3c40c0c1)));
                float aimUnit[3]; math::NormaliseThree(aimUnit,rebasedAim); math::NormaliseThree(facing,direction);
                const float alignment=F(R<Real>(R<Real>(R<Real>(Number(aimUnit[2])*facing[2])+
                    R<Real>(Number(aimUnit[1])*facing[1]))+R<Real>(Number(aimUnit[0])*facing[0])));
                const Number opposition=alignment<0 ? -Number(alignment):Number(0);
                const float amount=F(R<Real>(R<Real>(Number(farness)+opposition)*nearness));
                math::MultiplyAdd3IntoFirst(total,total,delta,amount);
            } while (false);
            node=node->next;
            sentinel=owners.Sentinel();
        }
        return total;
    });
}
}
