#pragma once

#include "core/original_data/copy.h"

namespace nfs::copy {

// Original shared address points in simulation and world dispatch data.
// Consumers name the interface they publish without changing the backing table.
using SimulationObjectDispatch = NfsCodePtr[23];
// The address points can be published independently. Keep the complete runs
// together so the legacy aliases still refer to the original pointer slots.
struct WorldParameterAndListenerDispatch {
    NfsCodePtr parameterBlend[7];
    NfsCodePtr parameterDistanceBlend[7];
    NfsCodePtr renderViewListeners[6];
};

struct VehiclePartsAndHelicopterDispatch {
    NfsCodePtr vehiclePartDamage[10];
    NfsCodePtr carRenderSecondary;
    NfsCodePtr carRenderPrimary[8];
    NfsCodePtr helicopterRender[8];
};

struct WorldCollisionAndTreeDispatch {
    NfsCodePtr firstColliderArray[6];
    NfsCodePtr worldColliderArray[6];
    NfsCodePtr worldBodyConnection[3];
    NfsCodePtr worldEffect[3];
    NfsCodePtr worldConnectionAndNetTree[2];
};

struct SimulationActivityDispatchStorage {
    NfsCodePtr entries[149];
    std::uint8_t reserved[4];
};

static_assert(sizeof(SimulationObjectDispatch) == 0x5c);
static_assert(offsetof(WorldParameterAndListenerDispatch, parameterDistanceBlend) == 0x1c);
static_assert(offsetof(WorldParameterAndListenerDispatch, renderViewListeners) == 0x38);
static_assert(sizeof(WorldParameterAndListenerDispatch) == 0x50);
static_assert(offsetof(VehiclePartsAndHelicopterDispatch, carRenderSecondary) == 0x28);
static_assert(offsetof(VehiclePartsAndHelicopterDispatch, carRenderPrimary) == 0x2c);
static_assert(offsetof(VehiclePartsAndHelicopterDispatch, helicopterRender) == 0x4c);
static_assert(offsetof(WorldCollisionAndTreeDispatch, worldColliderArray) == 0x18);
static_assert(offsetof(WorldCollisionAndTreeDispatch, worldBodyConnection) == 0x30);
static_assert(offsetof(WorldCollisionAndTreeDispatch, worldEffect) == 0x3c);
static_assert(offsetof(WorldCollisionAndTreeDispatch, worldConnectionAndNetTree) == 0x48);
static_assert(sizeof(VehiclePartsAndHelicopterDispatch) == 0x6c);
static_assert(sizeof(WorldCollisionAndTreeDispatch) == 0x50);
static_assert(offsetof(SimulationActivityDispatchStorage, reserved) == 0x254);
static_assert(sizeof(SimulationActivityDispatchStorage) == 0x258);

namespace raw {
extern unsigned char simObjectDispatch[] __asm__("simObjectDispatch");
extern unsigned char simObjectTaskDispatch[] __asm__("simObjectTaskDispatch");
extern unsigned char simConnectionDispatch[] __asm__("simConnectionDispatch");
extern unsigned char worldSimObjectDispatch[] __asm__("worldSimObjectDispatch");
extern unsigned char simEffectCollectionLinkDispatch[] __asm__("simEffectCollectionLinkDispatch");
extern unsigned char simModelDispatch[] __asm__("simModelDispatch");
extern unsigned char simModelAttachmentDispatch[] __asm__("simModelAttachmentDispatch");
extern unsigned char simModelTaskDispatch[] __asm__("simModelTaskDispatch");
extern unsigned char simModelObjectDispatch[] __asm__("simModelObjectDispatch");
extern unsigned char quickGameControlsDispatch[] __asm__("quickGameControlsDispatch");
extern unsigned char quickGameVehicleCacheDispatch[] __asm__("quickGameVehicleCacheDispatch");
extern unsigned char quickGameStateDispatch[] __asm__("quickGameStateDispatch");
extern unsigned char quickGameTimeDispatch[] __asm__("quickGameTimeDispatch");
extern unsigned char quickGameListenerDispatch[] __asm__("quickGameListenerDispatch");
extern unsigned char quickGameActivityDispatch[] __asm__("quickGameActivityDispatch");
extern unsigned char quickGameTaskDispatch[] __asm__("quickGameTaskDispatch");
extern unsigned char quickGameObjectDispatch[] __asm__("quickGameObjectDispatch");
extern unsigned char derivedQuickGameControlsDispatch[] __asm__("derivedQuickGameControlsDispatch");
extern unsigned char derivedQuickGameVehicleCacheDispatch[] __asm__("derivedQuickGameVehicleCacheDispatch");
extern unsigned char derivedQuickGameStateDispatch[] __asm__("derivedQuickGameStateDispatch");
extern unsigned char derivedQuickGameTimeDispatch[] __asm__("derivedQuickGameTimeDispatch");
extern unsigned char derivedQuickGameListenerDispatch[] __asm__("derivedQuickGameListenerDispatch");
extern unsigned char derivedQuickGameActivityDispatch[] __asm__("derivedQuickGameActivityDispatch");
extern unsigned char derivedQuickGameTaskDispatch[] __asm__("derivedQuickGameTaskDispatch");
extern unsigned char derivedQuickGameObjectDispatch[] __asm__("derivedQuickGameObjectDispatch");
extern unsigned char onlineGameControlsDispatch[] __asm__("onlineGameControlsDispatch");
extern unsigned char onlineGameVehicleCacheDispatch[] __asm__("onlineGameVehicleCacheDispatch");
extern unsigned char onlineGameLoadingDispatch[] __asm__("onlineGameLoadingDispatch");
extern unsigned char onlineGameTimeDispatch[] __asm__("onlineGameTimeDispatch");
extern unsigned char onlineGameListenerDispatch[] __asm__("onlineGameListenerDispatch");
extern unsigned char onlineGameActivityLinkDispatch[] __asm__("onlineGameActivityLinkDispatch");
extern unsigned char onlineGameTaskDispatch[] __asm__("onlineGameTaskDispatch");
extern unsigned char onlineGameObjectDispatch[] __asm__("onlineGameObjectDispatch");
extern unsigned char onlineActivityListenerDispatch[] __asm__("onlineActivityListenerDispatch");
extern unsigned char onlineActivityLinkDispatch[] __asm__("onlineActivityLinkDispatch");
extern unsigned char onlineActivityTaskDispatch[] __asm__("onlineActivityTaskDispatch");
extern unsigned char onlineActivityObjectDispatch[] __asm__("onlineActivityObjectDispatch");
extern unsigned char localPlayerCollisionDispatch[] __asm__("localPlayerCollisionDispatch");
extern unsigned char parameterBlendDispatch[] __asm__("parameterBlendDispatch");
extern unsigned char parameterDistanceBlendDispatch[] __asm__("parameterDistanceBlendDispatch");
extern unsigned char renderViewListenerArrayDispatch[] __asm__("renderViewListenerArrayDispatch");
extern unsigned char vehiclePartDamageDispatch[] __asm__("vehiclePartDamageDispatch");
extern unsigned char carRenderSecondaryDispatch[] __asm__("carRenderSecondaryDispatch");
extern unsigned char carRenderPrimaryDispatch[] __asm__("carRenderPrimaryDispatch");
extern unsigned char helicopterRenderDispatch[] __asm__("helicopterRenderDispatch");
extern unsigned char worldColliderArrayDispatch[] __asm__("worldColliderArrayDispatch");
extern unsigned char worldBodyConnectionDispatch[] __asm__("worldBodyConnectionDispatch");
extern unsigned char worldEffectDispatch[] __asm__("worldEffectDispatch");
extern unsigned char worldConnectionAndNetTreeDispatch[] __asm__("worldConnectionAndNetTreeDispatch");
}  // namespace raw

namespace at {
inline constexpr unsigned simObjectDispatch = 0x008b0590u;
inline constexpr unsigned simObjectTaskDispatch = 0x008b0598u;
inline constexpr unsigned simConnectionDispatch = 0x008b05a0u;
inline constexpr unsigned worldSimObjectDispatch = 0x008b05acu;
inline constexpr unsigned simEffectCollectionLinkDispatch = 0x008b05e4u;
inline constexpr unsigned simModelDispatch = 0x008b08b8u;
inline constexpr unsigned simModelAttachmentDispatch = 0x008b0938u;
inline constexpr unsigned simModelTaskDispatch = 0x008b0954u;
inline constexpr unsigned simModelObjectDispatch = 0x008b095cu;
inline constexpr unsigned quickGameControlsDispatch = 0x008b0978u;
inline constexpr unsigned quickGameVehicleCacheDispatch = 0x008b0984u;
inline constexpr unsigned quickGameStateDispatch = 0x008b0994u;
inline constexpr unsigned quickGameTimeDispatch = 0x008b09a0u;
inline constexpr unsigned quickGameListenerDispatch = 0x008b09a8u;
inline constexpr unsigned quickGameActivityDispatch = 0x008b09c4u;
inline constexpr unsigned quickGameTaskDispatch = 0x008b09d8u;
inline constexpr unsigned quickGameObjectDispatch = 0x008b09e0u;
inline constexpr unsigned derivedQuickGameControlsDispatch = 0x008b09e8u;
inline constexpr unsigned derivedQuickGameVehicleCacheDispatch = 0x008b09f4u;
inline constexpr unsigned derivedQuickGameStateDispatch = 0x008b0a04u;
inline constexpr unsigned derivedQuickGameTimeDispatch = 0x008b0a10u;
inline constexpr unsigned derivedQuickGameListenerDispatch = 0x008b0a18u;
inline constexpr unsigned derivedQuickGameActivityDispatch = 0x008b0a34u;
inline constexpr unsigned derivedQuickGameTaskDispatch = 0x008b0a48u;
inline constexpr unsigned derivedQuickGameObjectDispatch = 0x008b0a50u;
inline constexpr unsigned onlineGameControlsDispatch = 0x008b0a58u;
inline constexpr unsigned onlineGameVehicleCacheDispatch = 0x008b0a64u;
inline constexpr unsigned onlineGameLoadingDispatch = 0x008b0a74u;
inline constexpr unsigned onlineGameTimeDispatch = 0x008b0a80u;
inline constexpr unsigned onlineGameListenerDispatch = 0x008b0a88u;
inline constexpr unsigned onlineGameActivityLinkDispatch = 0x008b0aa4u;
inline constexpr unsigned onlineGameTaskDispatch = 0x008b0ab8u;
inline constexpr unsigned onlineGameObjectDispatch = 0x008b0ac0u;
inline constexpr unsigned onlineActivityListenerDispatch = 0x008b0ac8u;
inline constexpr unsigned onlineActivityLinkDispatch = 0x008b0ae4u;
inline constexpr unsigned onlineActivityTaskDispatch = 0x008b0af8u;
inline constexpr unsigned onlineActivityObjectDispatch = 0x008b0b00u;
inline constexpr unsigned localPlayerCollisionDispatch = 0x008b0b08u;
inline constexpr unsigned parameterBlendDispatch = 0x008b5170u;
inline constexpr unsigned parameterDistanceBlendDispatch = 0x008b518cu;
inline constexpr unsigned renderViewListenerArrayDispatch = 0x008b51a8u;
inline constexpr unsigned vehiclePartDamageDispatch = 0x008b5228u;
inline constexpr unsigned carRenderSecondaryDispatch = 0x008b5250u;
inline constexpr unsigned carRenderPrimaryDispatch = 0x008b5254u;
inline constexpr unsigned helicopterRenderDispatch = 0x008b5274u;
inline constexpr unsigned worldColliderArrayDispatch = 0x008b5d6cu;
inline constexpr unsigned worldBodyConnectionDispatch = 0x008b5d84u;
inline constexpr unsigned worldEffectDispatch = 0x008b5d90u;
inline constexpr unsigned worldConnectionAndNetTreeDispatch = 0x008b5d9cu;
}  // namespace at

}  // namespace nfs::copy
