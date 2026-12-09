#pragma once

#include "game/world/render/world_model_storage.h"
#include "core/original_data/shared/objects.h"

namespace nfs::copy {

struct __attribute__((packed)) CarEffectPositionPoolStorage {
    NfsPtr pool;
    uint8_t unk_04[12];
};
static_assert(sizeof(CarEffectPositionPoolStorage) == sizeof(Bss_009B0950));
static_assert(offsetof(CarEffectPositionPoolStorage, pool) == offsetof(Bss_009B0950, field_00));
static_assert(offsetof(CarEffectPositionPoolStorage, unk_04) == offsetof(Bss_009B0950, unk_04));

struct __attribute__((packed)) GroundShadowFadeStorage {
    float fade;
    uint8_t unk_04[12];
};
static_assert(sizeof(GroundShadowFadeStorage) == sizeof(Bss_009B09A0));
static_assert(offsetof(GroundShadowFadeStorage, fade) == offsetof(Bss_009B09A0, field_00));
static_assert(offsetof(GroundShadowFadeStorage, unk_04) == offsetof(Bss_009B09A0, unk_04));

struct __attribute__((packed)) HelicopterPolygonRing {
    NfsPtr next;
    NfsPtr previous;
};
static_assert(sizeof(HelicopterPolygonRing) == sizeof(Bss_009B0BC0));
static_assert(offsetof(HelicopterPolygonRing, next) == offsetof(Bss_009B0BC0, field_00));
static_assert(offsetof(HelicopterPolygonRing, previous) == offsetof(Bss_009B0BC0, field_04));

struct __attribute__((packed)) WorldModelRing {
    NfsPtr next;
    NfsPtr previous;
};
static_assert(sizeof(WorldModelRing) == sizeof(Bss_009B0F90));
static_assert(offsetof(WorldModelRing, next) == offsetof(Bss_009B0F90, field_00));
static_assert(offsetof(WorldModelRing, previous) == offsetof(Bss_009B0F90, field_04));

struct __attribute__((packed)) FrontendRenderingCarRing {
    NfsPtr next;
    NfsPtr previous;
};
static_assert(sizeof(FrontendRenderingCarRing) == sizeof(Bss_009B27EC));
static_assert(offsetof(FrontendRenderingCarRing, next) == offsetof(Bss_009B27EC, field_00));
static_assert(offsetof(FrontendRenderingCarRing, previous) == offsetof(Bss_009B27EC, field_04));

extern NfsPtr activeWorldInstance __asm__("activeWorldInstance");
extern CarEffectPositionPoolStorage carEffectPositionPoolStorage __asm__("carEffectPositionPoolStorage");
extern GroundShadowFadeStorage groundShadowFadeStorage __asm__("groundShadowFadeStorage");
extern HelicopterPolygonRing helicopterPolygonRing __asm__("helicopterPolygonRing");
extern FrontendRenderingCarRing frontendRenderingCarRing __asm__("frontendRenderingCarRing");
extern Bss_009B2C00 carLoaderStorage __asm__("carLoaderStorage");

namespace raw {
extern unsigned char activeWorldInstance[] __asm__("activeWorldInstance");
extern unsigned char carEffectPositionPoolStorage[] __asm__("carEffectPositionPoolStorage");
extern unsigned char groundShadowFadeStorage[] __asm__("groundShadowFadeStorage");
extern unsigned char worldModelPool[] __asm__("worldModelPool");
extern unsigned char helicopterPolygonRing[] __asm__("helicopterPolygonRing");
extern unsigned char worldModelRing[] __asm__("worldModelRing");
extern unsigned char frontendRenderingCarRing[] __asm__("frontendRenderingCarRing");
extern unsigned char carLoaderStorage[] __asm__("carLoaderStorage");
}  // namespace raw

namespace at {
inline constexpr unsigned activeWorldInstance = 0x009B0858u;
inline constexpr unsigned carEffectPositionPoolStorage = 0x009B0950u;
inline constexpr unsigned groundShadowFadeStorage = 0x009B09A0u;
inline constexpr unsigned worldModelPool = 0x009B0A2Cu;
inline constexpr unsigned helicopterPolygonRing = 0x009B0BC0u;
inline constexpr unsigned worldModelRing = 0x009B0F90u;
inline constexpr unsigned frontendRenderingCarRing = 0x009B27ECu;
inline constexpr unsigned carLoaderStorage = 0x009B2C00u;
}  // namespace at

}  // namespace nfs::copy
