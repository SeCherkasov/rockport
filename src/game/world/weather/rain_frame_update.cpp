#if defined(__i386__)
#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/split_scalar_operands.h"
#include "core/original_data/shared/shared_float_operands.h"
#include "game/runtime/flow/manager.h"
#include "game/world/weather/rain_settings_storage.h"
#include "game/math/scalar/fixed_point16_scale.h"
#include "core/field.h"
#include "game/world/roads/trackpathmanager.h"
#include "game/math/matrices/matrix.h"
#include "game/math/vectors/spanvector.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/world/legacy/rain.h"
#include "core/original_data/shared/objects.h"
#include "game/world/original_data/objects.h"

#include <bit>

namespace nfs::math {
void* eMulVector3(void* result, const void* matrix, const void* vector);;
using eMulVector3Fn = void*(void* result, const void* matrix, const void* vector);;
}  // namespace nfs::math

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::math {
float* NFS_THISCALL Add3IntoFirstFromSelf(const float* self, float* result, const float* left);
float* NFS_THISCALL Subtract3InPlaceOwn(float* self, const float* value);
float* NFS_THISCALL Scale3IntoFirstFromSelf(const float* source, float* result, float amount);
float* NFS_THISCALL Scale3InPlaceOwn(float* vector, float amount);
void NFS_THISCALL StepDriftTarget_753b50(void* self, float seconds);
long double RandomScaled(float scale);
int ArcSine_45dd10(float sine);
void NormaliseThree(float* result, const float* source);
void fInvertMatrix(float* destination, const float* source);
void* eCreateRotationZ(float* result, unsigned angle);
}  // namespace nfs::math
namespace nfs::world {
void Cross_740240(float* out, const float* left, const float* right);
void NFS_THISCALL ResetScatterState_74ab20(void* self);
void* NFS_THISCALL TrackPathManager_FindZone(void* self, const float* point, int kind, void* cursor);
}  // namespace nfs::world



// The rain's step for one frame: where the camera looks from, whether it is
// under a roof (the track path zones 3, 4, 5 and 7), the wind, the tilt of
// the drops, and every drop moved, wrapped round the box about the eye or
// sent back to the sky.

namespace nfs::world {

unsigned Rain::SetIntensityOverrideBits(unsigned intensityBits) {
    using IntensityWord = unsigned __attribute__((may_alias));
    *reinterpret_cast<volatile IntensityWord*>(::nfs::world::kRainIntensityOverride.Address()) = intensityBits;
    return intensityBits;
}

namespace {
constinit std::uint16_t previousCameraHeadings[2]{};

std::uint16_t& PreviousCameraHeading(bool secondView) {
    return previousCameraHeadings[secondView];
}

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(*static_cast<void**>(object), offset);
}

inline float Constant(unsigned address) {
    return *reinterpret_cast<const float*>(address);
}

inline long double Wide(float value) { return value; }

}  // namespace

// Slot +0x10 of the focus: the object whose basis the rain follows.
using Update757770TargetFn = void* NFS_THISCALL(void* self);
// Slot +0x30 of the focus: tested as a 16-bit answer (`test ax,ax`).
using Update757770FlagFn = unsigned short NFS_THISCALL(void* self);
// 0x00444FE0 -- cdecl (destination, source), sixteen words.
using Update757770CopyFn = void(void* destination, const void* source);
// 0x004668E0 -- thiscall, subtracts the word's vector in place, `ret 4`.
using Update757770SubtractFn = float* NFS_THISCALL(float* self,
                                                   const float* value);
// 0x00470020 -- thiscall on the vector, (result, left), `ret 8`.
using Update757770AddFn = float* NFS_THISCALL(const float* self,
                                              float* result,
                                              const float* left);
// 0x00727480 -- TrackPathManager::FindZone, thiscall, `ret 0xC`.
using Update757770ZoneFn = void* NFS_THISCALL(void* self, const float* point,
                                              int kind, void* cursor);
// 0x0045E610 -- fInvertMatrix, cdecl (destination, source).
using Update757770InvertFn = void(float* destination, const float* source);
// 0x006BD940 -- eMulVector, cdecl (result, matrix, vector); the import
// behind it writes sixteen bytes.
using Update757770MulVectorFn = void*(float* result, const void* matrix,
                                      const void* vector);
// 0x00402240 -- cdecl length of three floats, answers on the stack.
using Update757770LengthFn = decltype(::nfs::math::Length3);
// 0x0045F490 -- bNormalize, cdecl (result, source).
using Update757770NormaliseFn = void(float* result, const float* source);
// 0x0074AB20 -- thiscall, no stack words.
using Update757770ResetFn = void NFS_THISCALL(void* self);
// 0x0045DD10 -- bASin, cdecl, a packed angle in eax.
using Update757770ArcSineFn = int(float sine);
// 0x006BDB50 -- eCreateRotationZ, cdecl (result, packed angle).
using Update757770RotateFn = void*(float* result, unsigned angle);
// 0x00740240 -- cdecl (out, left, right), three floats out.
using Update757770CrossFn = void(float* out, const float* left,
                                 const float* right);

// One frame owns its scratch vectors and float-width handoff slots.
// Rain keeps the persistent buffers, quotas and shelter state. No wide
// intermediate crosses a stage boundary: only existing float stores do.
class Rain::FrameUpdate {
public:
    explicit FrameUpdate(Rain* rain)
        : rain_(rain), bytes_(reinterpret_cast<unsigned char*>(rain)) {}

    void Run() {
        UpdateFade();
        CaptureFocus();
        PlaceBasis();
        FindCoveringZones();
        UpdateWind();
        UpdateHeading();
        SwapDropBuffers();
        ReconcileQuotas();
        PublishShelter();
        AdvanceDrops();
    }

private:
    void UpdateFade() {
        // 0x0075779D..0x007577F5: the fade, 1 - (1 - min(t * 30, 1))^3.
        long double amount =
            Wide(NFS_OBJ(bss_00925970)) * Constant(NFS_AT(sharedFloat30));
        if (amount > Constant(NFS_AT(sharedUnitAndBaseInterface))) {
            amount = Constant(NFS_AT(sharedUnitAndBaseInterface));
        }
        const long double rest = Constant(NFS_AT(sharedUnitAndBaseInterface)) - amount;
        fade_ = Constant(NFS_AT(sharedUnitAndBaseInterface)) - rest * rest * rest;
    }

    void CaptureFocus() {
        // 0x007577C4..0x0075780C: the eye matrix of the owner (+0x288, its
        // matrix at +0x40) and the focus: the first entry of the list at +0x44
        // less four, or none.
        void* const owner = rain_->field_288;
        frame_ = At<unsigned char*>(owner, 0x40);
        eye_ = reinterpret_cast<const float*>(frame_ + 0x40);
        up_ = reinterpret_cast<const float*>(frame_ + 0x200);
        unsigned char* const head = static_cast<unsigned char*>(owner) + 0x44;
        unsigned char* const first = *reinterpret_cast<unsigned char**>(head);
        focus_ = nullptr;
        if (first != head && first != nullptr) {
            focus_ = first - 4;
        }
    }

    void PlaceBasis() {
        // 0x0075780C..0x0075790C: the basis and the place to rain around.
        void* const target = Slot<Update757770TargetFn>(focus_, 0x10)(focus_);
        if (At<int>(focus_, 0xc) == 1 && target != nullptr) {
            const float* const basis = reinterpret_cast<const float*>(
                static_cast<unsigned char*>(target) + 0x50);
            ::nfs::math::CopyMatrixInto(bytes_ + 0x3610, basis);
            position_[0] = At<float>(target, 0x20);
            position_[1] = At<float>(target, 0x24);
            position_[2] = At<float>(target, 0x28);
            direction_[0] = basis[0];
            direction_[1] = basis[1];
            direction_[2] = basis[2];
            if (Slot<Update757770FlagFn>(focus_, 0x30)(focus_) != 0) {
                float* const back = ::nfs::math::Scale3IntoFirstFromSelf(
                    direction_, scaled_, 10.0f);
                ::nfs::Named<Update757770SubtractFn>(&::nfs::math::Subtract3InPlaceOwn)(position_, back);
            }
        } else {
            // 0x00757890..0x00757908: the eye itself, level.
            ::nfs::Named<Update757770CopyFn>(&::nfs::math::CopyMatrix4x4_444fe0)(bytes_ + 0x3610, frame_);
            rain_->field_3640 = 0.0f;
            rain_->field_3644 = 0.0f;
            rain_->field_3648 = 0.0f;
            rain_->field_364c = 1.0f;
            direction_[0] = At<float>(frame_, 0x50);
            direction_[1] = At<float>(frame_, 0x54);
            direction_[2] = At<float>(frame_, 0x58);
            float ahead[3];  // E-0x74
            float* const step = ::nfs::math::Scale3IntoFirstFromSelf(
                direction_, scaled_,
                std::bit_cast<float>(NFS_OBJ(data_00904AE0, .unk_00)));
            const float* const sum =
                ::nfs::Named<Update757770AddFn>(&::nfs::math::Add3IntoFirstFromSelf)(eye_, ahead, step);
            position_[0] = sum[0];
            position_[1] = sum[1];
            position_[2] = sum[2];
        }
    }

    void FindCoveringZones() {
        // 0x0075790C..0x00757A3F: under a roof? Zone 3 above the place is taken
        // outright; zones 4, 5 and 7 when above it and lower than the best so
        // far (zone 7 does not lower the best).
        roofProbe_ = reinterpret_cast<float*>(bytes_ + 0x260);
        roofProbe_[0] = eye_[0];
        roofProbe_[1] = eye_[1];
        rain_->field_23c = 0;
        rain_->field_240 = 0;
        volatile float nearest = 9999.0f;  // E-0xD0
        void* const paths = &::nfs::world::TrackPathManager::Get();
        void* zone =
            ::nfs::Named<Update757770ZoneFn>(&::nfs::world::TrackPathManager_FindZone)(paths, roofProbe_, 3, nullptr);
        if (zone != nullptr && At<float>(zone, 0x14) > position_[2]) {
            nearest = At<float>(zone, 0x14);
            rain_->field_23c = 1;
            rain_->field_244 = zone;
        }
        zone = ::nfs::Named<Update757770ZoneFn>(&::nfs::world::TrackPathManager_FindZone)(paths, roofProbe_, 4, nullptr);
        if (zone != nullptr && At<float>(zone, 0x14) > position_[2] &&
            At<float>(zone, 0x14) < nearest) {
            nearest = At<float>(zone, 0x14);
            rain_->field_244 = zone;
            rain_->field_240 = 1;
        }
        zone = ::nfs::Named<Update757770ZoneFn>(&::nfs::world::TrackPathManager_FindZone)(paths, roofProbe_, 5, nullptr);
        if (zone != nullptr && At<float>(zone, 0x14) > position_[2] &&
            At<float>(zone, 0x14) < nearest) {
            nearest = At<float>(zone, 0x14);
            rain_->field_244 = zone;
            rain_->field_240 = 1;
        }
        zone = ::nfs::Named<Update757770ZoneFn>(&::nfs::world::TrackPathManager_FindZone)(paths, roofProbe_, 7, nullptr);
        if (zone != nullptr && At<float>(zone, 0x14) > position_[2] &&
            At<float>(zone, 0x14) < nearest) {
            rain_->field_244 = zone;
            rain_->field_240 = 1;
        }
    }

    void UpdateWind() {
        // 0x00757A3F..0x00757A6C
        float* const inverse = reinterpret_cast<float*>(bytes_ + 0x3650);
        ::nfs::Named<Update757770InvertFn>(&::nfs::math::fInvertMatrix)(
            inverse, reinterpret_cast<const float*>(bytes_ + 0x3610));
        ::nfs::math::StepDriftTarget_753b50(
            rain_, NFS_OBJ(bss_00925970));
        Rain::StoreDriftAngle(rain_, 0, NFS_OBJ(data_00904AD8, .field_00));

        // 0x00757A71..0x00757AE6: the wind, level and at most unit length,
        // its length kept at +0x3690.
        wind_ = reinterpret_cast<float*>(bytes_ + 0x270);
        if (At<int>(focus_, 0xc) == 1) {
            ::nfs::Named<::nfs::math::eMulVector3Fn>(&::nfs::math::eMulVector3)(wind_, inverse, up_);
            ::nfs::math::Scale3InPlaceOwn(
                wind_, std::bit_cast<float>(NFS_OBJ(data_00904ACC)));
            wind_[1] = 0.0f;
            const long double length =
                ::nfs::Named<Update757770LengthFn>(&::nfs::math::Length3)(wind_);
            rain_->field_3690 = static_cast<float>(length);
            if (length > Constant(NFS_AT(sharedUnitAndBaseInterface))) {
                rain_->field_3690 = 1.0f;
                ::nfs::Named<Update757770NormaliseFn>(&::nfs::math::NormaliseThree)(wind_, wind_);
            }
        } else {
            wind_[0] = 0.0f;
            wind_[1] = 0.0f;
            wind_[2] = 0.0f;
        }
        if (Global<int>(NFS_AT(bss_009B0A30)) != 0) {
            ::nfs::Named<Update757770ResetFn>(&::nfs::world::ResetScatterState_74ab20)(rain_);
        }
    }

    void UpdateHeading() {
        // 0x00757AFC..0x00757B4D: the heading of the basis as a packed angle.
        ::nfs::Named<Update757770NormaliseFn>(&::nfs::math::NormaliseThree)(direction_, direction_);
        volatile float lean =  // E-0xC8
            (Wide(direction_[2]) + direction_[1]) * Constant(NFS_AT(sharedFloatZero)) + direction_[0];
        heading_ = 0x4000u - static_cast<unsigned>(
                                       ::nfs::Named<Update757770ArcSineFn>(&::nfs::math::ArcSine_45dd10)(lean));
        if (direction_[1] < Constant(NFS_AT(sharedFloatZero))) {
            heading_ = 0xfbb4u - heading_;
        }

        // 0x00757B4D..0x00757BAC: the rain's matrix, turned about z and placed.
        ::nfs::Named<Update757770RotateFn>(&::nfs::math::eCreateRotationZ)(turn_, heading_);
        turn_[12] = position_[0];
        turn_[14] = position_[2];
        turn_[13] = position_[1];
        turn_[15] = 1.0f;
        ::nfs::Named<Update757770CopyFn>(&::nfs::math::CopyMatrix4x4_444fe0)(bytes_ + 0x3610, turn_);
        ::nfs::Named<Update757770CrossFn>(&::nfs::world::Cross_740240)(
            scaled_, direction_, reinterpret_cast<const float*>(bytes_ + 0x3410));

        // 0x00757BB1..0x00757C39: how far the heading turned since the last
        // frame of this player (0x009B37A8, one halfword per player), folded
        // into -400..400.
        const bool secondView = At<int>(rain_->field_288, 0x4) != 1;
        std::uint16_t& last = PreviousCameraHeading(secondView);
        const unsigned turned = static_cast<unsigned short>(last - heading_);
        last = static_cast<unsigned short>(heading_);
        turnDelta_ = static_cast<float>(static_cast<int>(turned));
        if (turnDelta_ >= Constant(NFS_AT(rdata_00894AC4))) {
            turnDelta_ = Wide(turnDelta_) - Constant(::nfs::math::FixedPoint16ScaleAddress());
        }
        if (turnDelta_ > Constant(NFS_AT(rdata_008B2FEC))) {
            turnDelta_ = 400.0f;
        } else if (turnDelta_ < Constant(NFS_AT(rdata_008B50BC))) {
            turnDelta_ = -400.0f;
        }
    }

    void SwapDropBuffers() {
        // 0x00757C39..0x00757CAB: the box about the eye, and the two halves of
        // the drop array swap.
        const unsigned front = At<unsigned>(bytes_, 0x298);
        const unsigned rear = At<unsigned>(bytes_, 0x29c);
        rain_->field_34b4 =
            Wide(NFS_OBJ(data_00904A60)) * Constant(NFS_AT(sharedGeneralHalf)) +
            NFS_OBJ(data_00904A6C, .field_00);
        rain_->field_34bc =
            Wide(NFS_OBJ(data_00904A60)) * Constant(NFS_AT(sharedFloatNegativeHalf)) +
            NFS_OBJ(data_00904A6C, .field_00);
        rain_->field_34b8 =
            Wide(NFS_OBJ(data_00904A64)) * Constant(NFS_AT(sharedGeneralHalf)) +
            NFS_OBJ(bss_009B0A34);
        const float low =
            Wide(NFS_OBJ(data_00904A64)) * Constant(NFS_AT(sharedFloatNegativeHalf)) +
            NFS_OBJ(bss_009B0A34);
        At<unsigned>(bytes_, 0x29c) = front;
        At<unsigned>(bytes_, 0x298) = rear;
        rain_->field_34c0 = low;
    }

    void ReconcileQuotas() {
        // 0x00757CB1..0x00757D10: the two quotas at +0x33E4 brought back to 350
        // in total: the first that can give the surplus gives it; with no
        // surplus the first at most 350 takes nothing.
        quotas_ = &At<unsigned>(bytes_, 0x33e4);
        counts_ = &At<unsigned>(bytes_, 0x33dc);
        const unsigned gap = 0x15eu - (quotas_[1] + quotas_[0]);
        if (gap != 0) {
            for (int k = 0; k < 2; ++k) {
                if (quotas_[k] >= gap) {
                    quotas_[k] = quotas_[k] - gap;
                    break;
                }
            }
        } else {
            for (int k = 0; k < 2; ++k) {
                if (quotas_[k] <= gap + 0x15eu) {
                    quotas_[k] = quotas_[k] + gap;
                    break;
                }
            }
        }

        // 0x00757D17..0x00757D35: settled when both counts meet their quotas.
        settled_ = 1;  // E-0xC8
        for (int k = 0; k < 2; ++k) {
            if (counts_[k] != quotas_[k]) {
                settled_ = 0;
                break;
            }
        }
    }

    void PublishShelter() {
        // 0x00757D39..0x00757D9B: covered when any roof zone was found.
        rain_->field_234 = 0;
        roofProbe_[0] = position_[0];
        roofProbe_[1] = position_[1];
        if (rain_->field_240 != 0 || rain_->field_23c != 0) {
            rain_->field_234 = 1;
        }
        if (At<int>(rain_->field_288, 0x4) == 1) {
            Global<int>(NFS_AT(bss_009B0A4C)) = rain_->field_234;
        }
        rain_->field_238 = rain_->field_234;
        At<int>(bytes_, 0x284) = 0;
    }

    void AdvanceDrops() {
        // 0x00757DA1..0x007580E9: every drop, four bytes each from +0x2E60:
        // state, group, lane.
        for (int i = 0; i < At<int>(bytes_, 0x33d8); ++i) {
            unsigned char* const drop = bytes_ + 0x2e60 + i * 4;
            const unsigned char state = drop[0];
            const unsigned group = drop[1];
            const unsigned lane = drop[2];
            if (state == 0) {
                // 0x00757EAE..0x0075809E: falling.
                ++At<int>(bytes_, 0x284);
                const long double push = Wide(turnDelta_) * Constant(NFS_AT(rdata_008B2FE8));
                const unsigned twice = static_cast<unsigned>(i) * 2u + 0x2au;
                float* const top = reinterpret_cast<float*>(
                    bytes_ + ((At<unsigned>(bytes_, 0x298) + twice) << 4));
                float* const tail = reinterpret_cast<float*>(
                    bytes_ + ((At<unsigned>(bytes_, 0x29c) + twice) << 4));
                top[1] = push * top[0] + top[1];
                const long double rise = push * tail[0] + tail[1];
                tail[1] = static_cast<float>(rise);
                const float weight = At<float>(bytes_, 0x33f4 + (lane + group * 2) * 4);
                const int slot = i % 10;
                volatile float spreadY = Wide(weight) * At<float>(bytes_, 0x3484);
                volatile float spreadZ = Wide(weight) * At<float>(bytes_, 0x3488);
                const float* const gust = reinterpret_cast<const float*>(
                    bytes_ + 0x36c8 + ((slot + group * 10) << 4));
                const long double gx = Wide(weight) * At<float>(bytes_, 0x3480) +
                                       gust[0];
                const long double gy = Wide(spreadY) + gust[1];
                volatile float gz = Wide(spreadZ) + gust[2];     // E-0x7C
                volatile float dx = gx * fade_;                   // E-0x74
                const long double dy = gy * fade_;
                volatile float dz = Wide(gz) * fade_;             // E-0x6C
                const long double cx = Wide(wind_[0]) + tail[0];
                volatile float ny = rise + wind_[1];              // E-0x50
                volatile float nz = Wide(wind_[2]) + tail[2];     // E-0x4C
                volatile float nx = cx + dx;                     // E-0xC4
                top[0] = nx;
                volatile float ny2 = Wide(ny) + dy;              // E-0xC0
                top[1] = ny2;
                const long double height = Wide(nz) + dz;
                top[2] = static_cast<float>(height);
                if (height < Constant(NFS_AT(sharedFloatZero))) {
                    // 0x00757FEF: below the ground -- back to the sky.
                    drop[0] = 1;
                    --At<int>(bytes_, 0x284);
                } else if (nx > rain_->field_34b4) {
                    top[0] = Wide(nx) - NFS_OBJ(data_00904A60);
                    tail[0] = Wide(tail[0]) - NFS_OBJ(data_00904A60);
                } else if (nx < rain_->field_34bc) {
                    top[0] = Wide(nx) + NFS_OBJ(data_00904A60);
                    tail[0] = Wide(NFS_OBJ(data_00904A60)) + tail[0];
                } else if (ny2 > rain_->field_34b8) {
                    top[1] = Wide(ny2) - NFS_OBJ(data_00904A64);
                    tail[1] = Wide(tail[1]) - NFS_OBJ(data_00904A64);
                } else if (ny2 < rain_->field_34c0) {
                    top[1] = Wide(ny2) + NFS_OBJ(data_00904A64);
                    tail[1] = Wide(NFS_OBJ(data_00904A64)) + tail[1];
                }
            } else if (state <= 2) {
                // 0x00757DD0..0x00757E0E: unsettled -- move to the first other
                // group under its quota.
                if (settled_ == 0) {
                    for (unsigned k = 0; k < 2; ++k) {
                        if (group != k && counts_[k] < quotas_[k]) {
                            --counts_[group];
                            drop[1] = static_cast<unsigned char>(k);
                            ++counts_[k];
                            break;
                        }
                    }
                }
                const unsigned twice = static_cast<unsigned>(i) * 2u;
                if (drop[1] == 1) {
                    // 0x00757E72..0x00757EA9: group 1 in state 1 gets a new
                    // random height.
                    if (drop[0] == 1) {
                        const long double height =
                            ::nfs::math::RandomScaled(RainDropHeightSpan()) +
                            NFS_OBJ(rainDropHeightBias);
                        At<float>(bytes_, ((At<unsigned>(bytes_, 0x298) + twice) << 4) +
                                          0x2a8) = static_cast<float>(height);
                        drop[0] = 2;
                    }
                } else {
                    // 0x00757E18..0x00757E6D: raised by 0x00904A68, both halves,
                    // and falling again.
                    if (drop[0] == 1) {
                        float& near = At<float>(
                            bytes_, ((At<unsigned>(bytes_, 0x298) + twice) << 4) + 0x2a8);
                        near = Wide(RainDropHeightSpan()) + near;
                        float& far = At<float>(
                            bytes_, ((At<unsigned>(bytes_, 0x29c) + twice) << 4) + 0x2a8);
                        far = Wide(RainDropHeightSpan()) + far;
                    }
                    drop[0] = 0;
                    ++At<int>(bytes_, 0x284);
                }
            }

            // 0x007580A2..0x007580CE: under a roof every drop goes to group 1,
            // state 2.
            if (rain_->field_234 != 0) {
                if (drop[0] == 0) {
                    --At<int>(bytes_, 0x284);
                }
                --counts_[drop[1]];
                drop[1] = 1;
                ++counts_[1];
                drop[0] = 2;
            }
        }
    }

    Rain* const rain_;
    unsigned char* const bytes_;
    unsigned char* frame_;
    const float* eye_;
    const float* up_;
    void* focus_;
    float direction_[3];
    float position_[3];
    float scaled_[3];
    float turn_[16];
    float* roofProbe_;
    float* wind_;
    unsigned heading_;
    unsigned* quotas_;
    unsigned* counts_;
    int settled_;
    volatile float fade_;
    volatile float turnDelta_;
};

// 0x00757770: void thiscall0, preserving the existing mode/pause gates.
void NFS_THISCALL Rain::UpdateFrame(Rain* rain) {
    // 0x0075777C..0x00757797: only in game mode 6 and not while paused.
    if (Global<int>(NFS_AT(publishedGameFlow, __builtin_offsetof(::nfs::game::GameFlowManager, state))) != 6) {
        return;
    }
    if (Global<int>(NFS_AT(bss_009B085C)) != 0) {
        return;
    }
    FrameUpdate(rain).Run();
}

}  // namespace nfs::world

NFS_BIND_CODE(0x00757770, nfs::world::Rain::UpdateFrame);
NFS_DIAGNOSTIC_CODE(0x00757770, nfs::world::Rain::UpdateFrame);

NFS_BIND_CODE(0x0073c970, nfs::world::Rain::SetIntensityOverrideBits);
NFS_DIAGNOSTIC_CODE(0x0073c970, nfs::world::Rain::SetIntensityOverrideBits);
#endif
