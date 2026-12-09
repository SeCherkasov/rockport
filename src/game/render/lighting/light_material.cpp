#include "game/memory/pools/slotpool.h"
#include "game/render/lighting/light_material.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/render/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::memory {
}

namespace nfs::render {

LightMaterialState* LightMaterial::Default() {
    return static_cast<LightMaterialState*>(
        *reinterpret_cast<void* const volatile*>(NFS_AT(data_008F23E8)));
}

// 0x006BE180: publish only after the allocated block has been cleared.
void LightMaterial::Initialize(LightMaterialState& material) {
    void* const pool = *reinterpret_cast<void* volatile*>(NFS_AT(bss_00982A8C));
    void* const block = reinterpret_cast<::nfs::memory::SlotPool*>(pool)->Allocate();
    if (block != nullptr) FillWords(block, 0, 0x20);
    material.platformData = block;
}

// 0x006BE1B0: unknown hashes leave both material words unchanged.
void LightMaterial::Update(LightMaterialState& material) {
    unsigned first = 0u;
    unsigned second = 0u;
    switch (material.nameHash) {
        case 0x2388dd82u:
        case 0x23e6a3f4u:
        case 0x23e6b396u:
        case 0x6cf41096u:
        case 0x8062e2c0u:
        case 0x8cb61dcdu:
        case 0x8cb694edu:
        case 0x8cb95e6bu:
        case 0x8cbc02ecu:
        case 0x8cbe3497u:
        case 0xb3645f81u:
        case 0xc9d2b801u:
            first = NFS_AT(data_008F91F0);
            second = NFS_AT(data_008F9200);
            break;
        case 0x33a26cb6u:
        case 0xa6348ee3u:
            first = NFS_AT(data_008F9204);
            second = NFS_AT(data_008F9208);
            break;
        case 0x12c9453cu:
        case 0x3ed70c43u:
        case 0x471a1dcau:
            first = NFS_AT(data_008F91E4);
            second = NFS_AT(data_008F91F4);
            break;
        case 0x89946400u:
        case 0x89f23a14u:
            first = NFS_AT(data_008F91E8);
            second = NFS_AT(data_008F91F8);
            break;
        case 0x8050ca3fu:
        case 0x8a616c4cu:
        case 0xd68ea0c1u:
        case 0xd6ec76d5u:
            first = NFS_AT(data_008F91EC);
            second = NFS_AT(data_008F91FC);
            break;
        default:
            return;
    }
    material.firstState = *reinterpret_cast<volatile unsigned*>(first);
    material.secondState = *reinterpret_cast<volatile unsigned*>(second);
}


void NFS_THISCALL eLightMaterialPlatInterface_CreatePlatInfo(void* self) {
    LightMaterial::Initialize(*static_cast<LightMaterialState*>(self));
}
void NFS_THISCALL eLightMaterialPlatInterface_UpdatePlatInfo(void* self) {
    LightMaterial::Update(*static_cast<LightMaterialState*>(self));
}

}  // namespace nfs::render

NFS_BIND_CODE(0x006be180, nfs::render::eLightMaterialPlatInterface_CreatePlatInfo);
NFS_DIAGNOSTIC_CODE(0x006be180, nfs::render::eLightMaterialPlatInterface_CreatePlatInfo);
NFS_BIND_CODE(0x006be1b0, nfs::render::eLightMaterialPlatInterface_UpdatePlatInfo);
NFS_DIAGNOSTIC_CODE(0x006be1b0, nfs::render::eLightMaterialPlatInterface_UpdatePlatInfo);
