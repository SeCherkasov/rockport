#include "game/frontend/map/native_track_map.h"
#include "core/log.h"

#include "game/frontend/packages/native_package_registry.h"
#include "game/math/precision_arithmetic.h"
#include "game/math/scalar/tableangle.h"

#include <algorithm>
#include <bit>
#include <cmath>
#include <chrono>
#include <cstring>

namespace nfs::frontend::native {
namespace {
template<class T> T ReadAt(const std::uint8_t* bytes, std::size_t offset) {
    T value;
    std::memcpy(&value, bytes + offset, sizeof value);
    return value;
}
}

bool NativeTrackMapFrame::Register(std::span<const std::uint8_t> payload,
                                   std::string& error) {
    if (payload.size() % 0x120 != 0) {
        error = "invalid world descriptor chunk length";
        return false;
    }
    for (std::size_t offset = 0; offset < payload.size(); offset += 0x120) {
        const auto* record = payload.data() + offset;
        if (ReadAt<std::int16_t>(record, 0x8a) != 2000) continue;
        const NativeTrackMapFrame next{ReadAt<float>(record, 0xac),
            ReadAt<float>(record, 0xb0), ReadAt<float>(record, 0xb4)};
        if (!std::isfinite(next.originX) || !std::isfinite(next.originY) ||
            !std::isfinite(next.span) || next.span <= 0) {
            error = "invalid track-map world frame";
            return false;
        }
        *this = next;
        break;
    }
    return true;
}

bool NativeTrackMap::Bind(NativePackage& package, const NativeTrackMapFrame& frame,
        render::TextureArchive& textures, const std::filesystem::path& root,
        std::string& error) {
    image_ = package.FindHash(NativePackageRegistry::NameHash("TRACK_MAP"));
    if (!image_ || (image_->kind != 1 && image_->kind != 12) || frame.span <= 0) {
        error = "Track_Select requires its authored TRACK_MAP and world frame";
        return false;
    }
    package_ = &package; textures_ = &textures; frame_ = frame; root_ = root;
    transform_.target = &art_; transform_.bounds = this;
    // InitializeTransforms, 55A280: four tag-zero curves with damping one;
    // the scale's current pair starts at one, its target is initially zero.
    for (auto* part : {&transform_.scale, &transform_.pan})
        for (auto& axis : part->axis) {
            const camera::CameraMotionTag tag = 1;
            const unsigned value = 0x3f800000u;
            axis.Initialize(tag, value);
            axis.tag = 0;
        }
    for (auto& axis : transform_.scale.axis) axis.currentValueWord = 0x3f800000u;
    image_->flags |= 0x02400001u;
    error.clear();
    return true;
}

bool NativeTrackMap::Select(const race::native::NativeQuickRaceEvent* event,
                            std::string& error) {
    if (!image_) { error = "track map has no FNG image"; return false; }
    image_->flags |= 0x02400001u;
    if (!event) { error.clear(); return true; }
    // SelectMapKey_51DAE0 uses EventTextKey with the TRACK_MAP_ prefix.
    std::string name = "TRACK_MAP_" + event->eventId;
    std::replace(name.begin(), name.end(), '.', '_');
    const auto key = NativePackageRegistry::NameHash(name);
    const auto readStarted=std::chrono::steady_clock::now();
    if (!textures_->Find(key) &&
        !textures_->Load(root_/"TRACKS/L2RA/TrackMaps.bin",error,key)) return false;
    const auto uploadStarted=std::chrono::steady_clock::now();
    // UITrackMapStreamer requests the selected key, not every map in its
    // reservation. Keep the remaining decoded maps off the graphics device.
    if (!textures_->EnsureImage(key,error)) return false;
    const auto geometryStarted=std::chrono::steady_clock::now();
    race::native::NativeRaceRoute geometry;
    if (!geometry.LoadGeometry(root_, *event, error)) return false;
    float low[3], high[3];
    if (!geometry.Bounds(low, high)) { error = "selected track has no map bounds"; return false; }
    // RaceParameters::BoundingBox (5FCEA0): world XYZ -> (Z,-X), then
    // ToViewSpace (567510). The vertical order reverses during projection.
    math::WithPrecision([&]<class Real>() {
        low_[0] = math::StoreCalculation32((Real(low[2]) - frame_.originX) / Real(frame_.span));
        low_[1] = math::StoreCalculation32((Real(frame_.originY) + high[0]) / Real(frame_.span) + Real(1));
        high_[0] = math::StoreCalculation32((Real(high[2]) - frame_.originX) / Real(frame_.span));
        high_[1] = math::StoreCalculation32((Real(frame_.originY) + low[0]) / Real(frame_.span) + Real(1));
    });
    image_->resourceHash = key;
    image_->flags = (image_->flags & ~1u) | 0x02400000u;
    transform_.Reflow(false);
    transform_.Reflow(true);
    Update(0);
    LogInfo("Frontend track map %s: read/decode %.3f ms, GPU %.3f ms, geometry %.3f ms",name.c_str(),
        std::chrono::duration<double,std::milli>(uploadStarted-readStarted).count(),
        std::chrono::duration<double,std::milli>(geometryStarted-uploadStarted).count(),
        std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-geometryStarted).count());
    error.clear();
    return true;
}

bool NativeTrackMap::SelectPlacement(const race::native::NativeRacePose& pose,std::string& error) {
    // RapSheetRaceEvents::PreviewSelection, ViewPlacement 5E44D0.
    const auto key=NativePackageRegistry::NameHash("TRACK_MAP");
    if(!image_){error="missing city map for bounty placement";return false;}
    if(!textures_->Find(key)&&!textures_->Load(root_/"TRACKS/L2RA/TrackMaps.bin",error,key))return false;
    if(!textures_->EnsureImage(key,error))return false;
    image_->resourceHash=key;
    image_->flags=(image_->flags&~1u)|0x02400000u;
    const float full[]{1.f,1.f},scale[]{.27f,.27f};
    float center[2];
    math::WithPrecision([&]<class Real>(){
        center[0]=math::StoreCalculation32((Real(pose.position[2])-frame_.originX)/Real(frame_.span));
        center[1]=math::StoreCalculation32((Real(frame_.originY)+pose.position[0])/Real(frame_.span)+Real(1));
    });
    transform_.keep=0;
    transform_.Commit(full,false);
    transform_.pan.Publish(center);
    transform_.scale.Publish(scale);
    if(auto* arrow=package_->FindHash(0xaf51dd73u)){
        const auto angle=static_cast<unsigned short>(math::TableAngle(-pose.forward[0],pose.forward[2]));
        SetMapHeading(*arrow,float(angle)*(360.f/65536.f));
    }
    Update(0);
    error.clear();return true;
}

void NativeTrackMap::Read(float* low, float* high) {
    std::copy_n(low_, 2, low); std::copy_n(high_, 2, high);
}

void NativeTrackMap::Update(float seconds) {
    if (!image_) return;
    transform_.InitializeParts(std::bit_cast<unsigned>(seconds));
    if (image_->slots.size() < 0x54 / 4) image_->slots.resize(0x54 / 4);
    for (unsigned axis = 0; axis < 2; ++axis) {
        image_->slots[0x44 / 4 + axis] = std::bit_cast<unsigned>(art_.lower[axis]);
        image_->slots[0x4c / 4 + axis] = std::bit_cast<unsigned>(art_.upper[axis]);
    }
    image_->flags |= 0x00400000u;
}

} // namespace nfs::frontend::native
