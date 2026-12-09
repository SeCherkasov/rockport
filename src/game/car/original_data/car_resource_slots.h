#pragma once

#include "core/original_data/shared/objects.h"

namespace nfs::copy {

struct __attribute__((packed)) NisCarLightOverrideStorage {
    uint8_t enabled;
    uint8_t unk_01[3];
};
static_assert(sizeof(NisCarLightOverrideStorage) == sizeof(Bss_009B0978));
static_assert(offsetof(NisCarLightOverrideStorage, enabled) == offsetof(Bss_009B0978, unk_00));
static_assert(offsetof(NisCarLightOverrideStorage, unk_01) == offsetof(Bss_009B0978, unk_01));

struct __attribute__((packed)) VehicleDamageZonePoolStorage {
    NfsPtr pool;
    uint8_t unk_04[4];
};
static_assert(sizeof(VehicleDamageZonePoolStorage) == sizeof(Bss_009B0A7C));
static_assert(offsetof(VehicleDamageZonePoolStorage, pool) == offsetof(Bss_009B0A7C, field_00));
static_assert(offsetof(VehicleDamageZonePoolStorage, unk_04) == offsetof(Bss_009B0A7C, unk_04));

extern NfsPtr partModelPool __asm__("partModelPool");
extern NisCarLightOverrideStorage nisCarLightOverrideStorage __asm__("nisCarLightOverrideStorage");
extern float nisCarLightPositionX __asm__("nisCarLightPositionX");
extern float nisCarLightPositionY __asm__("nisCarLightPositionY");
extern float nisCarLightPositionZ __asm__("nisCarLightPositionZ");
extern uint32_t alternateVinylResourceMode __asm__("alternateVinylResourceMode");
extern NfsPtr vehicleDamagePartPool __asm__("vehicleDamagePartPool");
extern VehicleDamageZonePoolStorage vehicleDamageZonePoolStorage __asm__("vehicleDamageZonePoolStorage");
extern Bss_009B26A8 carPartTableCatalog __asm__("carPartTableCatalog");

namespace raw {
extern unsigned char partModelPool[] __asm__("partModelPool");
extern unsigned char nisCarLightOverrideStorage[] __asm__("nisCarLightOverrideStorage");
extern unsigned char nisCarLightPositionX[] __asm__("nisCarLightPositionX");
extern unsigned char nisCarLightPositionY[] __asm__("nisCarLightPositionY");
extern unsigned char nisCarLightPositionZ[] __asm__("nisCarLightPositionZ");
extern unsigned char alternateVinylResourceMode[] __asm__("alternateVinylResourceMode");
extern unsigned char vehicleDamagePartPool[] __asm__("vehicleDamagePartPool");
extern unsigned char vehicleDamageZonePoolStorage[] __asm__("vehicleDamageZonePoolStorage");
extern unsigned char carPartTableCatalog[] __asm__("carPartTableCatalog");
}  // namespace raw

namespace at {
inline constexpr unsigned partModelPool = 0x009B091Cu;
inline constexpr unsigned nisCarLightOverrideStorage = 0x009B0978u;
inline constexpr unsigned nisCarLightPositionX = 0x009B097Cu;
inline constexpr unsigned nisCarLightPositionY = 0x009B0980u;
inline constexpr unsigned nisCarLightPositionZ = 0x009B0984u;
inline constexpr unsigned alternateVinylResourceMode = 0x009B09FCu;
inline constexpr unsigned vehicleDamagePartPool = 0x009B0A78u;
inline constexpr unsigned vehicleDamageZonePoolStorage = 0x009B0A7Cu;
inline constexpr unsigned carPartTableCatalog = 0x009B26A8u;
}  // namespace at

}  // namespace nfs::copy
