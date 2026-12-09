#include "game/frontend/garage/state_storage.h"
#include "game/frontend/garage/vehicle_heat_record.h"
#include "core/hook.h"
#include "game/frontend/widgets/heat_meter_panel.h"

#include <bit>
#include "core/original.h"
#include "platform/runtime_cleanup.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {
namespace {
using Word __attribute__((may_alias)) = unsigned;
using Float __attribute__((may_alias)) = float;
using RecordAt = void* NFS_THISCALL(void*, unsigned char);
using Value = long double NFS_THISCALL(void*);

template <class T> volatile T& Global(unsigned address) {
    return *reinterpret_cast<volatile T*>(address);
}
template <class T> volatile T& At(void* base, unsigned offset) {
    return Global<T>(reinterpret_cast<unsigned>(base) + offset);
}
struct Construction {
    HeatMeterPanel* panel;
    void*& packageArgument;
    void* package;
    volatile bool armed = false;
};
void ReleaseMeter(void* payload) {
    auto& state = *static_cast<Construction*>(payload);
    if (state.armed) {
        state.armed = false;
        state.panel->meter.Destroy();
    }
}
void Construct(void* payload) {
    auto& state = *static_cast<Construction*>(payload);
    auto* const fields = static_cast<volatile HeatMeterPanel*>(state.panel);
    fields->table = NFS_AT(rdata_008B7240, 8);
    fields->packageName = static_cast<const char*>(state.package);
    fields->unk_08 = 0;
    fields->unk_0c = 0;
    fields->unk_0d = 0;
    state.panel->meter.Initialize();
    void* const car = NFS_OBJ(carCustomizationStorage, .manager.field_4);
    state.armed = true;
    void* record = nullptr;
    if (car != nullptr) {
        void* const world = NFS_OBJ(bss_0091CF90, .field_00);
        void* const profile = At<void*>(world, 0x10);
        const unsigned char index = At<unsigned char>(car, 0x11);
        record = CodeAt<RecordAt>(0x0056f120u)(
            reinterpret_cast<void*>(reinterpret_cast<unsigned>(profile) + 0x414u), index);
    }
    if (record != nullptr) {
        const long double heat = ReadVehicleHeat(record);
        *reinterpret_cast<volatile Float*>(&state.packageArgument) = heat;
    } else {
        *reinterpret_cast<volatile Word*>(&state.packageArgument) = 0xbf800000u;
    }
    const char* const package = fields->packageName;
    const long double rate = CodeAt<Value>(0x007afc90u)(
        reinterpret_cast<void*>(NFS_AT(carCustomizationStorage)));
    const unsigned heatWord = *reinterpret_cast<const volatile Word*>(&state.packageArgument);
    volatile float target = rate;
    state.panel->meter.Bind(package, 1.0f, 5.0f, std::bit_cast<float>(heatWord), target);
    state.armed = false;
}
}  // namespace

HeatMeterPanel* HeatMeterPanel::Initialize(void* package) {
    return InitializeArgument(package);
}
HeatMeterPanel* HeatMeterPanel::InitializeArgument(void*& packageArgument) {
    void* const package = static_cast<void* const volatile&>(packageArgument);
    Construction state{this, packageArgument, package};
    platform::RunWithRuntimeCleanup(Construct, ReleaseMeter, &state);
    return this;
}
void HeatMeterPanel::Destroy() {
    static_cast<volatile HeatMeterPanel*>(this)->table = NFS_AT(rdata_008B7240, 8);
    meter.Destroy();
}
HeatMeterPanel* HeatMeterPanel::Delete(const unsigned& flags) {
    Destroy();
    if ((*reinterpret_cast<const volatile unsigned char*>(&flags) & 1u) != 0) {
        CodeAt<void(void*)>(0x00652b00u)(this);
    }
    return this;
}
HeatMeterPanel* NFS_THISCALL HeatMeterPanel::InitializeStorage(HeatMeterPanel* panel, void* package) {
    return panel->InitializeArgument(package);
}
void NFS_THISCALL HeatMeterPanel::DestroyStorage(HeatMeterPanel* panel) {
    panel->Destroy();
}
HeatMeterPanel* NFS_THISCALL HeatMeterPanel::DeleteStorage(HeatMeterPanel* panel, unsigned flags) {
    return panel->Delete(flags);
}
}  // namespace nfs::frontend

NFS_BIND_CODE(0x007b12b0, nfs::frontend::HeatMeterPanel::InitializeStorage);
NFS_DIAGNOSTIC_CODE(0x007b12b0, nfs::frontend::HeatMeterPanel::InitializeStorage);
NFS_BIND_CODE(0x007a2cc0, nfs::frontend::HeatMeterPanel::DestroyStorage);
NFS_DIAGNOSTIC_CODE(0x007a2cc0, nfs::frontend::HeatMeterPanel::DestroyStorage);
NFS_BIND_CODE(0x007a2d10, nfs::frontend::HeatMeterPanel::DeleteStorage);
NFS_DIAGNOSTIC_CODE(0x007a2d10, nfs::frontend::HeatMeterPanel::DeleteStorage);
