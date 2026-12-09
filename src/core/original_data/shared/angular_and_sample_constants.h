#pragma once

#include "core/original_data/copy.h"
#include <cstddef>
#include <cstdint>

namespace nfs::copy {

struct CameraCurveHalf { float half; std::uint32_t unk_04[7]; };
static_assert(sizeof(CameraCurveHalf) == 32);

struct TurnConversionScales { float radiansPerTurn; std::uint32_t turnsPerRadianBits; };
static_assert(sizeof(TurnConversionScales) == 8);

struct GeometryAndArticulation { float epsilon; std::uint32_t piBits; NfsCodePtr jointDispatch; };
static_assert(sizeof(GeometryAndArticulation) == 12);

static_assert(offsetof(GeometryAndArticulation, jointDispatch) == 8);

struct QuaternionAndJoint { float oppositeDotThreshold; NfsCodePtr jointDispatch; };
static_assert(sizeof(QuaternionAndJoint) == 8);

static_assert(offsetof(QuaternionAndJoint, jointDispatch) == 4);

struct AnimationByteScale { float unitPerByte; std::uint32_t unk_04; };
static_assert(sizeof(AnimationByteScale) == 8);

struct DegreeConversionAndChannel { float radiansPerDegree; NfsCodePtr channelDispatch; std::uint8_t unk_08[4]; };
static_assert(sizeof(DegreeConversionAndChannel) == 12);

static_assert(offsetof(DegreeConversionAndChannel, channelDispatch) == 4);

struct LobbySharedLimits { std::uint8_t playerLimitAndPlatformId; std::uint8_t unk_01[3]; std::uint32_t unk_04; };
static_assert(sizeof(LobbySharedLimits) == 8);

extern NFS_COPY_READONLY CameraCurveHalf cameraCurveHalfRecord __asm__("cameraCurveHalfRecord");
extern NFS_COPY_READONLY TurnConversionScales turnConversionScales __asm__("turnConversionScales");
extern NFS_COPY_READONLY GeometryAndArticulation geometryAndArticulation __asm__("geometryAndArticulation");
extern NFS_COPY_READONLY NfsCodePtr articulationJointDispatch __asm__("articulationJointDispatch");
extern NFS_COPY_READONLY QuaternionAndJoint quaternionAndJoint __asm__("quaternionAndJoint");
extern NFS_COPY_READONLY NfsCodePtr twoAngleJointDispatch __asm__("twoAngleJointDispatch");
extern NFS_COPY_READONLY AnimationByteScale animationByteScale __asm__("animationByteScale");
extern NFS_COPY_READONLY DegreeConversionAndChannel degreeConversionAndChannel __asm__("degreeConversionAndChannel");
extern NFS_COPY_READONLY NfsCodePtr animationChannelDispatch __asm__("animationChannelDispatch");
extern NFS_COPY_READONLY LobbySharedLimits lobbySharedLimits __asm__("lobbySharedLimits");
extern NFS_COPY_READONLY NfsDouble sharedDoubleNegative32 __asm__("sharedDoubleNegative32");

namespace raw {
extern unsigned char cameraCurveHalfRecord[] __asm__("cameraCurveHalfRecord");
extern unsigned char turnConversionScales[] __asm__("turnConversionScales");
extern unsigned char geometryAndArticulation[] __asm__("geometryAndArticulation");
extern unsigned char articulationJointDispatch[] __asm__("articulationJointDispatch");
extern unsigned char quaternionAndJoint[] __asm__("quaternionAndJoint");
extern unsigned char twoAngleJointDispatch[] __asm__("twoAngleJointDispatch");
extern unsigned char animationByteScale[] __asm__("animationByteScale");
extern unsigned char degreeConversionAndChannel[] __asm__("degreeConversionAndChannel");
extern unsigned char animationChannelDispatch[] __asm__("animationChannelDispatch");
extern unsigned char lobbySharedLimits[] __asm__("lobbySharedLimits");
extern unsigned char sharedDoubleNegative32[] __asm__("sharedDoubleNegative32");
}  // namespace raw

namespace at {
inline constexpr unsigned cameraCurveHalfRecord = 0x00894594u;
inline constexpr unsigned turnConversionScales = 0x008953ecu;
inline constexpr unsigned geometryAndArticulation = 0x008953f4u;
inline constexpr unsigned articulationJointDispatch = 0x008953fcu;
inline constexpr unsigned quaternionAndJoint = 0x00895400u;
inline constexpr unsigned twoAngleJointDispatch = 0x00895404u;
inline constexpr unsigned animationByteScale = 0x008954f8u;
inline constexpr unsigned degreeConversionAndChannel = 0x0089551cu;
inline constexpr unsigned animationChannelDispatch = 0x00895520u;
inline constexpr unsigned lobbySharedLimits = 0x0089f6fcu;
inline constexpr unsigned sharedDoubleNegative32 = 0x0089eb88u;
}  // namespace at

}  // namespace nfs::copy
