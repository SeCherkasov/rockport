#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "core/original_data/shared/shared_float_operands.h"
#include "core/original_data/shared/collision_numeric_operands.h"
#include "game/world/roads/wroadnav.h"
#include "game/world/roads/road_profile_storage.h"
#include "game/world/roads/road_network_publication.h"
#include "game/race/status/active_race.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/original.h"
#include "core/x87.h"
#include "core/original_data/shared/objects.h"
#include "core/preserve.h"
#include "game/world/original_data/objects.h"

namespace nfs::math {
float InverseLerp_401ae0(float value, float low, float high);;
using InverseLerp_401ae0Fn = float(float value, float low, float high);;
}  // namespace nfs::math

namespace nfs::math {
void ResetBounds2D_45f800(void* least, void* greatest);;
using ResetBounds2D_45f800Fn = void(void* least, void* greatest);;
}  // namespace nfs::math

namespace nfs::math {
void NormalisePlanar(float* result, const float* source);
}  // namespace nfs::math

namespace nfs::world {
long double Normalize_762300(float* vector);
}  // namespace nfs::world

namespace nfs::math {
void NormalisePlanar(float* result, const float* source);;
using NormalisePlanarFn = void(float* result, const float* source);;
}  // namespace nfs::math

namespace nfs::math {
float AbsoluteValue(float value);
float InverseLerp_401ae0(float value, float low, float high);
float Larger(float left, float right);
float LargerThenCapped(float left, float right, float cap);
void Scale3(const float* v, float amount, float* result);
void UMath_ScaleAdd(const float* a, float amount, const float* b, float* result);
}  // namespace nfs::math

namespace nfs::stl {
void* NFS_THISCALL SortedFindValue8(void* self, unsigned key);
}  // namespace nfs::stl

namespace nfs::world {
int NFS_THISCALL FetchAvoidables_775a20(void* self, void** out, int room);
}  // namespace nfs::world

namespace nfs::world {
namespace {
using RawWord = unsigned __attribute__((may_alias));
using RawFloat = float __attribute__((may_alias));
unsigned ReadWord(const volatile float& value) {
    return *reinterpret_cast<const volatile RawWord*>(&value);
}
float& FloatWord(unsigned& value) { return *reinterpret_cast<RawFloat*>(&value); }
}

namespace updateoccluded_detail {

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

inline long double Wide(float value) { return value; }

// A float the original reads out of the image at the point of use.
inline long double Constant(unsigned address) {
    return *reinterpret_cast<const volatile float*>(address);
}

constexpr auto kZero = NFS_DATA_LOCATION(sharedFloatZero);        // 0.0f
constexpr auto kOne = NFS_DATA_LOCATION(sharedUnitAndBaseInterface);         // 1.0f
constexpr auto kLookMin = NFS_DATA_LOCATION(earlySharedFloatTwo);     // 2.0f
constexpr auto kBlendFloor = NFS_DATA_LOCATION(earlySharedFloat0p001);  // 0.001f
constexpr auto kParamScale = NFS_DATA_LOCATION(rdata_00899DDC);  // 1/65535, the place scale
// A variable in .bss: the scale of a segment's 16-bit length.
constexpr auto kLengthScale = NFS_DATA_LOCATION(roadSegmentLengthScale);

inline void CopyCookieWord(void* to, unsigned toOffset, const void* from,
                            unsigned fromOffset) {
    unsigned word;
    __builtin_memcpy(&word,
                     static_cast<const unsigned char*>(from) + fromOffset,
                     sizeof word);
    ::nfs::StoreWord<unsigned>(to, toOffset, word);
}

// The vehicle's simable interface (+0x4C) slot 1, the simable's slot 0x54,
// the rigid body's slots 0x34 (forward out), 0x24 (linear velocity) and
// 0x20 (position): all thiscall.
using Occluded776600SimableFn = void* NFS_THISCALL(void* iface);
using Occluded776600BodyFn = void* NFS_THISCALL(void* simable);
using Occluded776600ForwardFn = void NFS_THISCALL(void* body, float* out);
using Occluded776600VectorFn = const float* NFS_THISCALL(void* body);
// 0x00762300: normalise a 2-vector in place, cdecl; the clamped length is
// left on the register stack and dropped by the caller.
using Occluded776600NormalizeFn = long double(float* vector);
// 0x00775BE0 WRoadNav::HolePunchAvoidables, thiscall, four words,
// `ret 0x10`.
// 0x0045F800 bInitializeBoundingBox and 0x0045F850 bExpandBoundingBox,
// cdecl, two and three words.
using Occluded776600BoxExpandFn = void(float* low, float* high,
                                       const void* point);
// 0x0045F3C0 bNormalize, cdecl (out, in), nothing on the register stack.
using Occluded776600Normalize2Fn = void(float* out, const float* in);
// 0x00401AE0 UMath::Ramp, cdecl, three floats, answered on st(0).

// 0x00776600, 4181 bytes. thiscall (the navigator), one word (occlude the
// avoidables, a byte), `ret 4`.
//
// 0x00776600..0x00776664: nothing without the trail flag (+0x55); the
//   occlusion words (+0x58, +0x5C, +0x60 byte, +0x64) are cleared, and the
//   vehicle (+0x84), its simable, its body and a positive trail count
//   (+0x8 -> +0x0) are required.
// 0x00776665..0x007766F0: the car's position (forward*0 + position, as
//   floats), the look limits by the navigation type (+0x78 == 1: traffic).
// 0x007766F0..0x00776BB3: from +0x4 on, each cookie the car is past moves
//   the index there and widens the look-ahead, which the original keeps wide
//   on the register stack; the walk stops behind the look-ahead. MSVC
//   unrolled it four times (0x00776718..0x00776AA7) with the tail loop at
//   0x00776AC0.
// 0x00776BB5..0x00776F55: the current cookie at +0xC is blended from the
//   cookie at +0x4 and the next one (0x00776BE6..0x00776EBA), or pushed
//   ahead along the last one (0x00776EBF..0x00776F55).
// 0x00776F58..0x00776FB4: how far the car is outside the cookie (+0x4C).
// 0x00776FBA..0x007770EF: the rest of the trail copied onto the stack, the
//   avoidables punched in, the bounding box (+0x68, +0x70) restarted.
// 0x00777110..0x007772D6: the visibility cone from the car along the
//   copied cookies, the navigator's own position (+0x98) closing it.
// 0x007772DC..0x00777618: the apex (+0x158), the occlusion words and the
//   occluded position (+0x164).
// 0x00777636..0x00777644: without avoidable occlusion the flag and the
//   trail speed go back to zero.
}  // namespace updateoccluded_detail

// 0x00776600: preserved physical contract is in road_nav_entries.cpp.
void WRoadNav::UpdateOccluded(unsigned char avoidables) {
    using namespace updateoccluded_detail;
    if (this->trailEnabled == 0) {
        return;
    }
    void* const vehicle = this->vehicle;
    this->occlusionSide[0] = 0;
    this->occlusionSide[1] = 0;
    this->field_60 = 0;
    ::nfs::StoreWord(&this->unk_64, 0, 0u);
    if (vehicle == nullptr) {
        return;
    }
    void* const iface = static_cast<unsigned char*>(vehicle) + 0x4c;
    void* const simable =
        Slot<Occluded776600SimableFn>(iface, 0x4)(iface);
    if (simable == nullptr) {
        return;
    }
    void* const body = Slot<Occluded776600BodyFn>(simable, 0x54)(simable);
    if (body == nullptr) {
        return;
    }
    void* const trail = this->cookieTrail;
    const int count = At<int>(trail, 0x0);
    if (count <= 0) {
        return;
    }

    float forward[3];
    Slot<Occluded776600ForwardFn>(body, 0x34)(body, forward);
    const float* const velocity =
        Slot<Occluded776600VectorFn>(body, 0x24)(body);
    const float* const position =
        Slot<Occluded776600VectorFn>(body, 0x20)(body);
    volatile float carX = Wide(forward[0]) * Constant(NFS_LOCATION_ADDRESS(kZero)) + position[0];
    volatile float carY = Wide(forward[1]) * Constant(NFS_LOCATION_ADDRESS(kZero)) + position[1];
    volatile float carZ = Wide(forward[2]) * Constant(NFS_LOCATION_ADDRESS(kZero)) + position[2];

    volatile float lookMax;
    volatile float outBounds;
    if (this->navigationMode == 1) {
        lookMax = 4.0f;
        outBounds = 1.5f;
    } else {
        lookMax = 8.0f;
        outBounds = 1.0f;
    }

    // 0x007766F0..0x00776BB3: the walk along the trail.
    long double lookAhead = Constant(NFS_LOCATION_ADDRESS(kLookMin));
    volatile float currentDot = 0.0f;
    int n = this->field_4;
    for (; n < count; ++n) {
        unsigned char* const cookie = reinterpret_cast<unsigned char*>(static_cast<CookieTrail*>(trail)->NthOldest(n));
        const volatile float dx = Wide(carX) - At<float>(cookie, 0x30);
        const long double dz = Wide(carZ) - At<float>(cookie, 0x38);
        const long double dot =
            dz * At<float>(cookie, 0x14) + Wide(dx) * At<float>(cookie, 0x10);
        const volatile float dotRounded = dot;
        if (dot >= Constant(NFS_LOCATION_ADDRESS(kZero))) {
            this->field_4 = n;
            currentDot = dotRounded;
            const long double offset = Wide(dx) * At<float>(cookie, 0x14) -
                                       dz * At<float>(cookie, 0x10);
            const volatile float leftGap =
                Wide(At<float>(cookie, 0x20)) - offset;
            const long double rightGap = offset - At<float>(cookie, 0x24);
            long double outside = Wide(leftGap);
            if (rightGap > Wide(leftGap)) {
                outside = rightGap;
            }
            outside = outside + outBounds;
            long double excess = outside;
            if (Constant(NFS_LOCATION_ADDRESS(kZero)) > outside) {
                excess = Constant(NFS_LOCATION_ADDRESS(kZero));
            }
            const long double reach = (excess + excess) + lookAhead;
            lookAhead = reach;
            if (Wide(lookMax) < reach) {
                lookAhead = Wide(lookMax);
            }
        }
        if (-lookAhead > Wide(dotRounded)) {
            break;
        }
    }

    // 0x00776BB0..0x00776F55: the current cookie.
    const int index = this->field_4;
    unsigned char* const current = reinterpret_cast<unsigned char*>(static_cast<CookieTrail*>(trail)->NthOldest(index));
    if (index + 1 < count) {
        unsigned char* const next =
            reinterpret_cast<unsigned char*>(static_cast<CookieTrail*>(trail)->NthOldest(index + 1));
        const volatile float dx = Wide(carX) - At<float>(next, 0x30);
        const long double dz = Wide(carZ) - At<float>(next, 0x38);
        const long double sum =
            __builtin_fabsl(dz * At<float>(current, 0x14) +
                            Wide(dx) * At<float>(current, 0x10)) +
            currentDot;
        volatile float blend;
        if (sum > Constant(NFS_LOCATION_ADDRESS(kBlendFloor))) {
            blend = Constant(NFS_LOCATION_ADDRESS(kOne)) - Wide(currentDot) / sum;
        } else {
            blend = 1.0f;
        }

        // 0x00776C43..0x00776CBF: left, right and forward blended with the
        // next cookie's weight kept wide; the forward normalised.
        const long double nextWeight = Constant(NFS_LOCATION_ADDRESS(kOne)) - blend;
        const volatile float nextWeightRounded = nextWeight;
        for (unsigned word = 0; word < 6; ++word) {
            FloatWord(currentCookie.words[word]) =
                Wide(blend) * At<float>(current, word * 4) +
                nextWeight * At<float>(next, word * 4);
        }
        ::nfs::Named<Occluded776600NormalizeFn>(&::nfs::world::Normalize_762300)(
            &FloatWord(currentCookie.words[4]));

        // 0x00776CC4..0x00776D1E: the centre by the rounded weight, the two
        // offsets by the blend.
        for (unsigned word = 0; word < 3; ++word) {
            FloatWord(currentCookie.words[12 + word]) =
                Wide(blend) * At<float>(current, 0x30 + word * 4) +
                Wide(nextWeightRounded) * At<float>(next, 0x30 + word * 4);
        }
        for (unsigned word = 0; word < 2; ++word) {
            const long double from = At<float>(current, 0x20 + word * 4);
            FloatWord(currentCookie.words[8 + word]) =
                (Wide(At<float>(next, 0x20 + word * 4)) - from) * blend +
                from;
        }

        // 0x00776D21..0x00776EBA: the segment and the place on it.
        const unsigned nextNumber = At<unsigned short>(next, 0x3e) & 0x7fffu;
        const unsigned currentNumber =
            At<unsigned short>(current, 0x3e) & 0x7fffu;
        if (currentNumber == nextNumber) {
            currentCookie.SetSegmentNumber(currentNumber);
            currentCookie.CopyDirectionFrom(*reinterpret_cast<const NavCookie*>(current));
            const long double from =
                static_cast<long double>(At<short>(current, 0x3c)) *
                Constant(NFS_LOCATION_ADDRESS(kParamScale));
            const long double to =
                static_cast<long double>(At<short>(next, 0x3c)) *
                Constant(NFS_LOCATION_ADDRESS(kParamScale));
            const volatile float parameter = static_cast<float>((to - from) * blend + from);
            currentCookie.SetSegmentParameter(ReadWord(parameter));
        } else {
            unsigned char* const segments =
                reinterpret_cast<unsigned char*>(::nfs::world::PublishedRoadNetwork().segments);
            const volatile float nextLength =
                static_cast<long double>(
                    At<unsigned short>(segments + nextNumber * 0x16, 0x4)) *
                Global<float>(NFS_LOCATION_ADDRESS(kLengthScale));
            const volatile float currentLength =
                static_cast<long double>(At<unsigned short>(
                    segments + currentNumber * 0x16, 0x4)) *
                Global<float>(NFS_LOCATION_ADDRESS(kLengthScale));
            const long double currentDistance =
                (static_cast<long double>(At<short>(current, 0x3c)) *
                     Constant(NFS_LOCATION_ADDRESS(kParamScale)) -
                 Constant(NFS_LOCATION_ADDRESS(kOne))) *
                currentLength;
            const long double nextDistance =
                static_cast<long double>(At<short>(next, 0x3c)) *
                Constant(NFS_LOCATION_ADDRESS(kParamScale)) * nextLength;
            const long double distance =
                (nextDistance - currentDistance) * blend + currentDistance;
            if (distance < Constant(NFS_LOCATION_ADDRESS(kZero))) {
                currentCookie.SetSegmentNumber(currentNumber);
                currentCookie.CopyDirectionFrom(*reinterpret_cast<const NavCookie*>(current));
                const volatile float parameter = static_cast<float>((distance + currentLength) / currentLength);
                currentCookie.SetSegmentParameter(ReadWord(parameter));
            } else {
                currentCookie.SetSegmentNumber(nextNumber);
                currentCookie.CopyDirectionFrom(*reinterpret_cast<const NavCookie*>(next));
                const volatile float parameter = static_cast<float>(distance / nextLength);
                currentCookie.SetSegmentParameter(ReadWord(parameter));
            }
        }
    } else {
        // 0x00776EBF..0x00776F55: the last cookie pushed ahead by the dot.
        CopyCookieWord(&currentCookie.words[4], 0, current, 0x10);
        CopyCookieWord(&currentCookie.words[5], 0, current, 0x14);
        CopyCookieWord(&field_2c, 0, current, 0x20);
        CopyCookieWord(&field_30, 0, current, 0x24);
        currentCookie.SetSegmentNumber(At<unsigned short>(current, 0x3e));
        currentCookie.CopyDirectionFrom(*reinterpret_cast<const NavCookie*>(current));
        this->field_c =
            Wide(currentDot) * At<float>(current, 0x10) +
            At<float>(current, 0x0);
        this->field_10 =
            Wide(currentDot) * At<float>(current, 0x14) +
            At<float>(current, 0x4);
        this->field_14 =
            Wide(currentDot) * At<float>(current, 0x10) +
            At<float>(current, 0x8);
        this->field_18 =
            Wide(currentDot) * At<float>(current, 0x14) +
            At<float>(current, 0xc);
        this->field_3c =
            Wide(currentDot) * At<float>(current, 0x10) +
            At<float>(current, 0x30);
        this->field_44 =
            Wide(currentDot) * At<float>(current, 0x14) +
            At<float>(current, 0x38);
        CopyCookieWord(&currentCookie.words[13], 0, current, 0x34);
    }

    // 0x00776F58..0x00776FB1: outside the current cookie, plus the half
    // width at +0x88.
    const volatile float centreX = Wide(carX) - this->field_3c;
    const long double centreZ = Wide(carZ) - this->field_44;
    const volatile float currentOffset =
        Wide(centreX) * FloatWord(currentCookie.words[5]) -
        centreZ * FloatWord(currentCookie.words[4]);
    const long double leftGap =
        Wide(this->field_2c) - currentOffset;
    const long double rightGap = Wide(currentOffset) - this->field_30;
    const volatile float rightGapRounded = rightGap;
    long double outside = leftGap;
    if (rightGap > leftGap) {
        outside = Wide(rightGapRounded);
    }
    this->field_4c = outside + this->field_88;
    if (n >= count) {
        return;
    }

    // 0x00776FBA..0x00777060: the slot past the trail cleared, the rest of
    // the trail copied in.
    unsigned cookies[33 * 16];
    ::nfs::FillWords(&cookies[count * 16], 0u, 16);
    for (int i = n; i < count; ++i) {
        ::nfs::CopyWords(&cookies[i * 16],
                         reinterpret_cast<unsigned char*>(static_cast<CookieTrail*>(this->cookieTrail)->NthOldest(i)), 16);
    }

    volatile float velocityX = velocity[0];
    volatile float velocityZ = velocity[2];
    if (avoidables != 0) {
        const volatile float drift = Wide(velocityX) * FloatWord(currentCookie.words[5]) -
                                     Wide(velocityZ) * FloatWord(currentCookie.words[4]);
        HolePunch(&cookies[n * 16], count - n, ReadWord(currentOffset), ReadWord(drift));
    }

    // 0x007770B1..0x007770EF: velocity*0 onto the car position, the box
    // restarted.
    carX = Wide(velocity[0]) * Constant(NFS_LOCATION_ADDRESS(kZero)) + carX;
    carY = Wide(velocity[1]) * Constant(NFS_LOCATION_ADDRESS(kZero)) + carY;
    carZ = Wide(velocity[2]) * Constant(NFS_LOCATION_ADDRESS(kZero)) + carZ;
    float* const boxLow = &this->trailMinimum[0];
    float* const boxHigh = &this->trailMaximum[0];
    ::nfs::Named<::nfs::math::ResetBounds2D_45f800Fn>(&::nfs::math::ResetBounds2D_45f800)(boxLow, boxHigh);

    // 0x00777110..0x007772D6: the cone.
    const int firstIndex = n;
    int lastVisible = n;
    int occludingIndex = n;
    int leftIndex = n;
    int rightIndex = n;
    volatile float* occluder = nullptr;
    bool leftOcclusion = false;
    volatile float leftLimit[2];
    volatile float rightLimit[2];
    for (;;) {
        unsigned char* const cookie =
            reinterpret_cast<unsigned char*>(&cookies[n * 16]);
        unsigned left[2];
        unsigned right[2];
        left[0] = At<unsigned>(cookie, 0x0);
        left[1] = At<unsigned>(cookie, 0x4);
        right[0] = At<unsigned>(cookie, 0x8);
        right[1] = At<unsigned>(cookie, 0xc);
        volatile float toLeft[2];
        volatile float toRight[2];
        toLeft[0] = Wide(At<float>(cookie, 0x0)) - carX;
        toLeft[1] = Wide(At<float>(cookie, 0x4)) - carZ;
        toRight[0] = Wide(At<float>(cookie, 0x8)) - carX;
        toRight[1] = Wide(At<float>(cookie, 0xc)) - carZ;
        if (n < count) {
            ::nfs::CodeAt<Occluded776600BoxExpandFn>(0x0045f850u)(
                boxLow, boxHigh, left);
            ::nfs::CodeAt<Occluded776600BoxExpandFn>(0x0045f850u)(
                boxLow, boxHigh, right);
        }
        if (n == firstIndex) {
            leftLimit[0] = toLeft[0];
            leftLimit[1] = toLeft[1];
            rightLimit[0] = toRight[0];
            rightLimit[1] = toRight[1];
        } else {
            const bool atNavigator = n == count;
            float* const centre =
                atNavigator ? &this->position[0]
                            : reinterpret_cast<float*>(cookie + 0x30);
            const volatile float toCentreX = Wide(centre[0]) - carX;
            const long double toCentreZ = Wide(centre[2]) - carZ;
            if (!atNavigator) {
                if (Wide(toLeft[1]) * leftLimit[0] -
                        Wide(leftLimit[1]) * toLeft[0] <
                    Constant(NFS_LOCATION_ADDRESS(kZero))) {
                    leftLimit[0] = toLeft[0];
                    leftLimit[1] = toLeft[1];
                    leftIndex = n;
                }
                if (Wide(toRight[1]) * rightLimit[0] -
                        Wide(rightLimit[1]) * toRight[0] >
                    Constant(NFS_LOCATION_ADDRESS(kZero))) {
                    rightLimit[0] = toRight[0];
                    rightLimit[1] = toRight[1];
                    rightIndex = n;
                }
            }
            if (Wide(leftLimit[1]) * toCentreX - toCentreZ * leftLimit[0] <
                Constant(NFS_LOCATION_ADDRESS(kZero))) {
                occludingIndex = leftIndex;
                occluder = leftLimit;
                leftOcclusion = true;
            } else if (Wide(rightLimit[1]) * toCentreX -
                           toCentreZ * rightLimit[0] >
                       Constant(NFS_LOCATION_ADDRESS(kZero))) {
                occludingIndex = rightIndex;
                occluder = rightLimit;
                leftOcclusion = false;
            } else {
                lastVisible = n;
            }
        }
        if (Wide(rightLimit[1]) * leftLimit[0] -
                Wide(leftLimit[1]) * rightLimit[0] >
            Constant(NFS_LOCATION_ADDRESS(kZero))) {
            break;
        }
        ++n;
        if (n > count) {
            break;
        }
    }

    if (lastVisible < count && occluder != nullptr) {
        // 0x007772F2..0x0077738C: the apex at the occluder, at the height
        // of its cookie's centre.
        unsigned char* const apex =
            reinterpret_cast<unsigned char*>(&cookies[occludingIndex * 16]);
        const volatile float occluderX = occluder[0];
        const volatile float occluderZ = occluder[1];
        const volatile float rise = Wide(At<float>(apex, 0x34)) - carY;
        this->occlusionApex[0] = Wide(occluderX) + carX;
        this->occlusionApex[1] = Wide(rise) + carY;
        this->occlusionApex[2] = Wide(occluderZ) + carZ;

        // 0x0077738F..0x007773D3: the cookie's flags (+0x28) say whether the
        // road or an avoidable occludes, and bit 1 whether from behind.
        const unsigned flags = At<unsigned>(apex, 0x28);
        int road = 0;
        if ((flags & 1u) == 0) {
            road = leftOcclusion ? -1 : 1;
        }
        this->occlusionSide[0] = road;
        int avoid = 0;
        if ((flags & 1u) != 0) {
            avoid = leftOcclusion ? -1 : 1;
        }
        this->occlusionSide[1] = avoid;
        this->field_60 =
            (avoid != 0 && (flags & 2u) != 0) ? 1 : 0;

        if (this->trailEnabled != 0 && (road != 0 || avoid != 0)) {
            // 0x007773ED..0x0077757A: the point past the apex, as far from
            // it as the car, projected across the bend.
            const volatile float width = __builtin_fabsl(
                Wide(At<float>(apex, 0x24)) - At<float>(apex, 0x20));
            const volatile float apexX = this->occlusionApex[0];
            const volatile float apexZ = this->occlusionApex[2];
            float fromCar[2];
            fromCar[0] = Wide(apexX) - carX;
            fromCar[1] = Wide(apexZ) - carZ;
            float toCar[2];
            ::nfs::Named<Occluded776600Normalize2Fn>(&::nfs::math::NormalisePlanar)(toCar,
                                                                   fromCar);
            const volatile float toCarX = toCar[0];
            const volatile float toCarZ = toCar[1];
            float fromNav[2];
            fromNav[0] = Wide(apexX) - this->position[0];
            fromNav[1] = Wide(apexZ) - this->position[2];
            float toNav[2];
            ::nfs::Named<Occluded776600Normalize2Fn>(&::nfs::math::NormalisePlanar)(toNav,
                                                                   fromNav);
            const long double distance = ::nfs::SquareRoot(
                Wide(fromCar[0]) * fromCar[0] + Wide(fromCar[1]) * fromCar[1]);
            const volatile float reachX = Wide(toNav[0]) * distance;
            const volatile float reachZ = Wide(toNav[1]) * distance;
            const volatile float desiredX = Wide(reachX) + apexX;
            const volatile float desiredZ = Wide(apexZ) + reachZ;
            float bisector[2];
            bisector[0] = Wide(toCarX) + toNav[0];
            bisector[1] = Wide(toCarZ) + toNav[1];
            float across[2];
            ::nfs::Named<Occluded776600Normalize2Fn>(&::nfs::math::NormalisePlanar)(across,
                                                                   bisector);
            const long double projected =
                (Wide(desiredZ) - apexZ) * across[1] +
                (Wide(desiredX) - apexX) * across[0];
            volatile float projection;
            if (projected < Wide(width)) {
                projection = projected;
            } else {
                projection = width;
            }

            // 0x00777597..0x007775E2: an avoidable ahead scales it by how
            // fast the car closes on it (+0x64).
            if (this->occlusionSide[1] != 0) {
                const long double trailing =
                    Wide(toCarX) * velocityX + Wide(toCarZ) * velocityZ;
                const long double ratio =
                    ::nfs::Named<::nfs::math::InverseLerp_401ae0Fn>(&::nfs::math::InverseLerp_401ae0)(
                        trailing - FloatWord(this->unk_64), 0.0f,
                        trailing + trailing);
                const long double scaled = (ratio + ratio) * projection;
                projection = scaled;
                if (!(scaled < Wide(width))) {
                    projection = width;
                }
            }

            // 0x007775E6..0x00777612.
            CopyCookieWord(&occludedPosition[1], 0, &occlusionApex[1], 0);
            this->occludedPosition[0] =
                Wide(across[0]) * projection + this->occlusionApex[0];
            this->occludedPosition[2] =
                Wide(across[1]) * projection + this->occlusionApex[2];
        } else {
            CopyCookieWord(&occludedPosition[0], 0, &this->position[0], 0);
            CopyCookieWord(&occludedPosition[1], 0, &this->position[1], 0);
            CopyCookieWord(&occludedPosition[2], 0, &this->position[2], 0);
        }
    }
    if (this->occlusionSide[1] == 0) {
        ::nfs::StoreWord(&this->unk_64, 0, 0u);
        this->field_60 = 0;
    }
}

namespace holepunch_detail {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

inline float Field(const void* base, unsigned offset) {
    return *reinterpret_cast<const float*>(
        static_cast<const unsigned char*>(base) + offset);
}

inline float Constant(unsigned address) {
    return *reinterpret_cast<const float*>(address);
}

template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(*static_cast<void**>(object), offset);
}

inline long double Wide(float value) { return value; }

// Every `fstp DWORD PTR` of the original is a rounding; a named float is not
// one at -O3.
inline float Narrow(long double value) {
    volatile float slot = static_cast<float>(value);
    return slot;
}

// A `mov` pair of the original: the word goes over as bits, not through the
// register stack.
inline void CopyWord(void* to, const void* from) {
    __builtin_memcpy(to, from, 4);
}

// The out buffers get four words each although the original leaves three or
// four between them: its own layout shows no callee writes more than three,
// and a fourth costs nothing here.
struct Vector4 {
    float at[4];
};

struct Matrix4 {
    float at[16];
};

// 0x00775A20: thiscall, ret 8; the count in eax.
using Fetch775be0Fn = int NFS_THISCALL(void* self, void** out, int room);
// 0x005D59F0: thiscall on the list, ret 4.
using Find775be0Fn = void* NFS_THISCALL(void* list, unsigned key);
// 0x0076EED0: thiscall, ret 0x10; the index in eax, or below zero.
// 0x0045F3C0: cdecl, two words, both the same vector here.
// 0x00401D10, 0x00402060, 0x00401AE0, 0x00402000: cdecl, answer in st0.
using Abs775be0Fn = float(float value);
using Clamp775be0Fn = float(float value, float low, float high);
using Ramp775be0Fn = float(float value, float low, float high);
using Max775be0Fn = float(float left, float right);
// 0x00401C10: cdecl, out = along * scale + base.
using ScaleAdd775be0Fn = void(const float* along, float scale,
                              const float* base, float* out);
// 0x00401B80: cdecl, out = in * scale.
using Scale775be0Fn = void(const float* in, float scale, float* out);
// 0x00765CC0: thiscall, ret 0x14; al read.
// 0x00765E40: ret 8. The original loads ecx with the navigator first, so
// this does too.
using ClampCentres775be0Fn = void NFS_THISCALL(void* self, void* records,
                                               int count);
// Slots: +0x20/+0x24/+0x44 answer a pointer, +0x58 a number, +0x2C an st0
// value; +0x04/+0x08/+0x10/+0x34/+0x38/+0x4C fill one out buffer (ret 4).
using Pointer775be0Fn = void* NFS_THISCALL(void* self);
using Number775be0Fn = int NFS_THISCALL(void* self);
using Value775be0Fn = long double NFS_THISCALL(void* self);
using Fill775be0Fn = void NFS_THISCALL(void* self, void* out);

// 0x0076F010 takes ecx, esi, eax and edx besides one stack word, and answers
// in st0 (math/closestapproach.cpp).
NFS_PASS_ECX_ESI_EAX_EDX_CDECL_R(
    1, long double, TimeToClosestCall,
    ([[maybe_unused]] float* crossed, [[maybe_unused]] const float* from,
     [[maybe_unused]] const float* to, [[maybe_unused]] const float* motion,
     [[maybe_unused]] const void* velocity),
    0x0076f010u)

// thiscall, ret 0x10. For every avoidable in reach it finds the cookie the
// object stands beside, decides from the widths and the closing time whether
// it is in the way, and if so cuts the cookies from the one ahead of it on.
}  // namespace holepunch_detail

// 0x00775BE0: preserved physical contract is in road_nav_entries.cpp.
__attribute__((optimize("no-partial-inlining")))
void WRoadNav::HolePunch(void* cookies, int count, unsigned leadWord, unsigned scaleWord) {
    using namespace holepunch_detail;
    if (count == 0) {
        return;
    }
    const unsigned owner = reinterpret_cast<unsigned>(this->vehicle);
    if (owner == 0) {
        return;
    }
    // `lea esi,[eax+0x4c]; test esi,esi`: a sum, tested as a sum.
    const unsigned list = owner + 0x4cu;
    if (list == 0) {
        return;
    }
    void* avoid[0x20];
    const int found =
        ::nfs::Named<Fetch775be0Fn>(&::nfs::world::FetchAvoidables_775a20)(this, avoid, 0x20);
    if (found == 0) {
        return;
    }
    void* me = ::nfs::Named<Find775be0Fn>(&::nfs::stl::SortedFindValue8)(
        At<void*>(reinterpret_cast<void*>(list), 4), CodeAddress(0x004039f0u));
    const float* position =
        static_cast<const float*>(Slot<Pointer775be0Fn>(me, 0x20)(me));
    const int first = ClosestCookieAhead(position, cookies, count, 0);
    if (first < 0) {
        return;
    }
    unsigned char* const records = static_cast<unsigned char*>(cookies);
    const unsigned char* cookie = records + first * 0x40;
    void* velocity = Slot<Pointer775be0Fn>(me, 0x24)(me);
    Vector4 facing;
    Slot<Fill775be0Fn>(me, 0x38)(me, &facing);
    // Filled and never read again in this body.
    Vector4 filled;
    Slot<Fill775be0Fn>(me, 0x34)(me, &filled);
    Vector4 extent;
    Slot<Fill775be0Fn>(me, 0x4c)(me, &extent);
    const float speed = Narrow(Slot<Value775be0Fn>(me, 0x2c)(me));

    float heading[2];
    CopyWord(&heading[0], &this->field_bc);
    CopyWord(&heading[1], &this->field_c4);
    ::nfs::Named<::nfs::math::NormalisePlanarFn>(&::nfs::math::NormalisePlanar)(heading, heading);
    int best = count;
    const int kind = this->field_7c;
    const bool chasing = kind == 2 || kind == 4;
    const bool trailing = this->navigationMode == 1;
    const bool drag = race::IsDragRaceActive() != 0;

    const float zero = Constant(NFS_AT(sharedFloatZero));
    for (int i = 0; i < found; ++i) {
        void* object = avoid[i];
        Matrix4 frame;
        Slot<Fill775be0Fn>(object, 0x04)(object, &frame);
        Vector4 spot;
        CopyWord(&spot.at[1], &frame.at[13]);
        CopyWord(&spot.at[2], &frame.at[14]);
        CopyWord(&spot.at[0], &frame.at[12]);

        const long double rise = Wide(spot.at[1]) - Field(cookie, 0x34);
        long double kept;
        if (rise > Constant(NFS_AT(earlySharedFloatNegativeFive))) {
            kept = Constant(NFS_AT(earlySharedFloatFive)) < rise ? Wide(Constant(NFS_AT(earlySharedFloatFive)))
                                                : rise;
        } else {
            kept = Constant(NFS_AT(earlySharedFloatNegativeFive));
        }
        if (!(rise == kept)) {
            continue;
        }

        Vector4 spread;
        Slot<Fill775be0Fn>(object, 0x10)(object, &spread);
        void* part = ::nfs::Named<Find775be0Fn>(&::nfs::stl::SortedFindValue8)(
            At<void*>(object, 4), CodeAddress(0x004040e0u));
        bool vehicle = false;
        if (part != nullptr) {
            const int sort = Slot<Number775be0Fn>(part, 0x58)(part);
            vehicle = sort == 1 || sort == 4;
        }
        if (chasing && vehicle) {
            const float across =
                Narrow(Wide(frame.at[0]) * Field(cookie, 0x10) +
                       Wide(frame.at[2]) * Field(cookie, 0x14));
            if (::nfs::Named<Abs775be0Fn>(&::nfs::math::AbsoluteValue)(across) >
                    Constant(NFS_AT(sharedFloat0p707)) &&
                part != nullptr &&
                *static_cast<const unsigned*>(
                    Slot<Pointer775be0Fn>(part, 0x44)(part)) ==
                    *reinterpret_cast<const unsigned*>(NFS_AT(bss_0092C504))) {
                ::nfs::Named<ScaleAdd775be0Fn>(&::nfs::math::UMath_ScaleAdd)(
                    &frame.at[8], -6.0f, spot.at, spot.at);
                // Two `mov DWORD PTR, 0x3fe66666` (1.8f): as words.
                const unsigned widened = 0x3fe66666u;
                CopyWord(&spread.at[0], &widened);
                CopyWord(&spread.at[2], &widened);
            }
        }

        const long double rx = Wide(spot.at[0]) - position[0];
        const long double ry = Wide(spot.at[1]) - position[1];
        const long double rz = Wide(spot.at[2]) - position[2];
        long double side = Wide(frame.at[8]) * Field(cookie, 0x10) +
                           Wide(frame.at[10]) * Field(cookie, 0x14);
        if (side < zero) {
            side = -side;
        }
        long double front = Wide(frame.at[0]) * Field(cookie, 0x10) +
                            Wide(frame.at[2]) * Field(cookie, 0x14);
        if (front < zero) {
            front = -front;
        }
        const float lateral =
            Narrow(((front + Constant(NFS_AT(sharedUnitAndBaseInterface))) * spread.at[0] +
                    side * spread.at[2]) +
                   Constant(NFS_AT(sharedGeneralHalf)));
        const float reach = Narrow((Wide(extent.at[2]) + extent.at[0]) +
                                   Constant(NFS_AT(sharedGeneralHalf)));
        const float ahead =
            Narrow(rz * Field(cookie, 0x14) + rx * Field(cookie, 0x10));
        long double deep = (Wide(frame.at[10]) * facing.at[2] +
                            Wide(frame.at[9]) * facing.at[1]) +
                           Wide(frame.at[8]) * facing.at[0];
        if (deep < zero) {
            deep = -deep;
        }
        long double wide = (Wide(frame.at[1]) * facing.at[1] +
                            Wide(frame.at[2]) * facing.at[2]) +
                           Wide(frame.at[0]) * facing.at[0];
        if (wide < zero) {
            wide = -wide;
        }
        float depth =
            Narrow((deep * spread.at[2] + wide * spread.at[0]) + extent.at[0]);
        long double apart = (Wide(facing.at[2]) * rz +
                             Wide(facing.at[0]) * rx) +
                            Wide(facing.at[1]) * ry;
        if (apart < zero) {
            apart = -apart;
        }
        float offset = Narrow(apart);

        unsigned mode = 0;
        if (!trailing && !(speed < Constant(NFS_AT(rdata_008B5A98)))) {
            if (Wide(ahead) - lateral <= reach) {
                mode = 2;
            }
        } else {
            if (Wide(ahead) + lateral < reach) {
                mode = 2;
            }
        }
        const long double total = Wide(reach) + lateral;
        const float span = Narrow(total);
        if (-total > ahead) {
            continue;
        }
        if (Wide(ahead) + lateral < zero && offset < depth) {
            continue;
        }

        Vector4 motion;
        Slot<Fill775be0Fn>(object, 0x08)(object, &motion);
        long double gap = Wide(ahead) - span;
        if (!(gap > zero)) {
            gap = zero;
        }
        Vector4 to;
        CopyWord(&to.at[0], &position[0]);
        CopyWord(&to.at[1], &position[1]);
        CopyWord(&to.at[2], &position[2]);
        const long double near = reach < gap ? Wide(reach) : gap;
        Vector4 from;
        CopyWord(&from.at[1], &spot.at[1]);
        CopyWord(&from.at[0], &spot.at[0]);
        CopyWord(&from.at[2], &spot.at[2]);
        to.at[0] = Narrow(near * Field(cookie, 0x10) + to.at[0]);
        to.at[2] = Narrow(near * Field(cookie, 0x14) + to.at[2]);
        const long double back = lateral < gap ? Wide(lateral) : gap;
        float crossed = 0.0f;
        from.at[0] = Narrow(Wide(from.at[0]) - back * Field(cookie, 0x10));
        from.at[2] = Narrow(Wide(from.at[2]) - back * Field(cookie, 0x14));
        float when = Narrow(TimeToClosestCall(
            &crossed, from.at, to.at, motion.at, velocity));

        bool timed = true;
        if (!(mode & 2)) {
            if (crossed <= zero) {
                long double limit = span;
                if (trailing) {
                    limit = Wide(span) + ((Wide(reach) + reach) +
                                          Wide(speed) * Constant(NFS_AT(sharedGeneralHalf)));
                }
                if (Wide(ahead) > limit) {
                    continue;
                }
                if (trailing) {
                    if (Wide(depth) + Constant(NFS_AT(sharedUnitAndBaseInterface)) < offset) {
                        continue;
                    }
                    timed = false;
                }
            } else if (trailing) {
                timed = false;
            }
        }
        if (timed && when >= Constant(NFS_AT(sharedFloatThree))) {
            continue;
        }

        const long double closing = Wide(motion.at[0]) * Field(cookie, 0x10) +
                                    Wide(motion.at[2]) * Field(cookie, 0x14);
        Vector4 probe;
        CopyWord(&probe.at[0], &spot.at[0]);
        CopyWord(&probe.at[2], &spot.at[2]);
        depth = Narrow(closing);
        const long double shift = closing * when - span;
        CopyWord(&probe.at[1], &spot.at[1]);
        probe.at[0] = Narrow(shift * Field(cookie, 0x10) + probe.at[0]);
        probe.at[2] = Narrow(shift * Field(cookie, 0x14) + probe.at[2]);
        const int next = ClosestCookieAhead(probe.at, cookies, count, 0);
        if (next <= -1) {
            continue;
        }
        const unsigned char* target = records + next * 0x40;
        Vector4 left;
        ::nfs::Named<Scale775be0Fn>(&::nfs::math::Scale3)(&frame.at[0], spread.at[0],
                                                  left.at);
        Vector4 right;
        ::nfs::Named<Scale775be0Fn>(&::nfs::math::Scale3)(&frame.at[8], spread.at[2],
                                                  right.at);
        const float lowX = Narrow(Wide(right.at[0]) - left.at[0]);
        const float lowZ = Narrow(Wide(right.at[2]) - left.at[2]);
        const float highX = Narrow(Wide(left.at[0]) + right.at[0]);
        const float highZ = Narrow(Wide(left.at[2]) + right.at[2]);
        offset = Narrow(Wide(motion.at[0]) * Field(target, 0x14) -
                        Wide(motion.at[2]) * Field(target, 0x10));
        if (next < best && ahead > span) {
            best = next;
            CopyWord(&FloatWord(this->unk_64), &depth);
        }

        when = Narrow(::nfs::Named<Clamp775be0Fn>(&::nfs::math::LargerThenCapped)(when, 0.0f,
                                                                 1.0f));
        Vector4 aim;
        CopyWord(&aim.at[0], &probe.at[0]);
        CopyWord(&aim.at[2], &probe.at[2]);
        const long double drift = Wide(offset) * when;
        offset = Narrow(drift);
        CopyWord(&aim.at[1], &spot.at[1]);
        aim.at[0] = Narrow(drift * Field(target, 0x14) *
                               Constant(NFS_AT(rdata_008B5A4C)) +
                           aim.at[0]);
        aim.at[2] = Narrow(Wide(aim.at[2]) - Wide(offset) *
                                                 Field(target, 0x10) *
                                                 Constant(NFS_AT(rdata_008B5A4C)));
        const float aimX = Narrow(Wide(aim.at[0]) - Field(target, 0x30));
        const float aimZ = Narrow(Wide(aim.at[2]) - Field(target, 0x38));
        const long double hereX = Wide(position[0]) - Field(target, 0x30);
        const long double hereZ = Wide(position[2]) - Field(target, 0x38);
        const long double aimAlong = Wide(aimZ) * Field(target, 0x14) +
                                     Wide(aimX) * Field(target, 0x10);
        const long double hereAlong =
            hereZ * Field(target, 0x14) + hereX * Field(target, 0x10);
        const float ramp = Narrow(::nfs::Named<Ramp775be0Fn>(&::nfs::math::InverseLerp_401ae0)(
            Narrow(aimAlong - hereAlong), -6.0f, 6.0f));
        const float aimAcross = Narrow(Wide(aimX) * Field(target, 0x14) -
                                       Wide(aimZ) * Field(target, 0x10));
        const float widest = ::nfs::Named<Max775be0Fn>(&::nfs::math::Larger)(
            Narrow(__builtin_fabsl(Wide(lowX) * Field(target, 0x14) -
                                   Wide(lowZ) * Field(target, 0x10))),
            Narrow(__builtin_fabsl(Wide(highX) * Field(target, 0x14) -
                                   Wide(highZ) * Field(target, 0x10))));
        const long double half =
            Wide(widest) + Wide(offset) * Constant(NFS_AT(rdata_008B5C90)) * ramp;
        const long double turn = Wide(heading[0]) * Field(target, 0x14) -
                                 Wide(heading[1]) * Field(target, 0x10);
        // Native inputs remain raw through all earlier callbacks.
        const volatile unsigned scaleCapture = scaleWord;
        const volatile unsigned leadCapture = leadWord;
        const long double centre =
            (turn + turn) + ((((Wide(ramp) * when) * __builtin_bit_cast(float, scaleCapture)) *
                              Constant(NFS_AT(sharedFloat0p2))) +
                             __builtin_bit_cast(float, leadCapture));
        const float pick =
            drag != 0 ? Constant(NFS_AT(rdata_008B5A4C)) : Constant(NFS_AT(sharedUnitAndBaseInterface));
        depth = Narrow(Wide(pick) * ramp);
        const long double outer =
            (Wide(aimAcross) - half) - Field(target, 0x20);
        const long double margin = Wide(depth) + this->field_88;
        depth = Narrow(margin);
        const long double inner =
            (Wide(Field(target, 0x24)) - aimAcross) - half;
        const bool inner_clear = inner > margin;
        const bool outer_clear = outer > margin;
        unsigned char push_far = centre < aimAcross ? 1 : 0;
        if (outer_clear != inner_clear) {
            push_far = outer_clear;
        }
        depth = Narrow(half + depth);

        for (int j = next; j < count; ++j) {
            unsigned char* each = records + j * 0x40;
            const unsigned char cut = CookieCutter(each, aim.at, ReadWord(depth), push_far, mode);
            if (cut == 0 && j == next) {
                break;
            }
            const long double past =
                ((Wide(probe.at[1]) - Field(each, 0x34)) * Field(each, 0x14) +
                 (Wide(probe.at[0]) - Field(each, 0x30)) * Field(each, 0x10)) +
                (Wide(span) + span);
            if (past < zero) {
                break;
            }
        }
    }
    ::nfs::CodeAt<ClampCentres775be0Fn>(0x00765e40u)(this, cookies, count);
}

}  // namespace nfs::world
