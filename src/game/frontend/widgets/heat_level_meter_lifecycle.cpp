#include "game/frontend/widgets/heat_level_meter.h"

#include "core/hook.h"
#include "core/original.h"
#include "game/frontend/original_data/objects.h"

namespace nfs::frontend {
HeatLevelMeter* HeatLevelMeter::Initialize() {
    auto* const fields = static_cast<volatile HeatLevelMeter*>(this);
    fields->table = NFS_AT(rdata_008B7240, 4);
    fields->minimumWord = 0;
    fields->maximumWord = 0x3f800000u;
    fields->valueWord = 0;
    fields->targetWord = 0;
    fields->previousTargetWord = 0;
    fields->unk_18 = 5;
    fields->levelImage = nullptr;
    fields->indicatorObject = nullptr;
    for (unsigned index = 0; index < 10; ++index) {
        fields->leds[index] = nullptr;
    }
    // overlayImage is deliberately untouched until Bind selects it.
    return this;
}
void HeatLevelMeter::Destroy() {
    static_cast<volatile HeatLevelMeter*>(this)->table = NFS_AT(rdata_008B7240, 4);
}
HeatLevelMeter* HeatLevelMeter::Delete(const unsigned& flagsArgument) {
    const unsigned char flags = *reinterpret_cast<const volatile unsigned char*>(&flagsArgument);
    Destroy();
    if ((flags & 1u) != 0) {
        CodeAt<void(void*)>(0x00652b00u)(this);
    }
    return this;
}

HeatLevelMeter* NFS_THISCALL HeatLevelMeter::InitializeStorage(HeatLevelMeter* self) {
    return self->Initialize();
}
void NFS_THISCALL HeatLevelMeter::DestroyStorage(HeatLevelMeter* self) {
    self->Destroy();
}
HeatLevelMeter* NFS_THISCALL HeatLevelMeter::DeleteStorage(HeatLevelMeter* self, unsigned flags) {
    return self->Delete(flags);
}
}  // namespace nfs::frontend

NFS_BIND_CODE(0x007a59d0, nfs::frontend::HeatLevelMeter::InitializeStorage);
NFS_DIAGNOSTIC_CODE(0x007a59d0, nfs::frontend::HeatLevelMeter::InitializeStorage);

NFS_BIND_CODE(0x007a2c20, nfs::frontend::HeatLevelMeter::DestroyStorage);
NFS_DIAGNOSTIC_CODE(0x007a2c20, nfs::frontend::HeatLevelMeter::DestroyStorage);

NFS_BIND_CODE(0x007a2c30, nfs::frontend::HeatLevelMeter::DeleteStorage);
NFS_DIAGNOSTIC_CODE(0x007a2c30, nfs::frontend::HeatLevelMeter::DeleteStorage);
