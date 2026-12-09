#include "game/frontend/garage/state_storage.h"
#include "game/frontend/garage/vehicle_heat_record.h"
#include "game/frontend/garage/customization_mode.h"
#include "game/frontend/widgets/heat_level_meter.h"
#include "game/frontend/garage/customize_screen.h"

#include <bit>
#include "core/original.h"
#include "platform/runtime_cleanup.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {
namespace {
using Word __attribute__((may_alias)) = unsigned;
using Float __attribute__((may_alias)) = float;
using Short __attribute__((may_alias)) = short;
using FindScreen = void*(const char*);
using RecordAt = void* NFS_THISCALL(void*, unsigned char);
using Rate = long double NFS_THISCALL(void*);

template <class T> volatile T& Global(unsigned address) {
    return *reinterpret_cast<volatile T*>(address);
}
template <class T> volatile T& At(void* base, unsigned offset) {
    return Global<T>(reinterpret_cast<unsigned>(base) + offset);
}

struct Construction {
    CustomizeScreen* screen;
    void*& recordArgument;
    void* record;
    volatile int stage = -1;
};
void ReleaseRemaining(void* payload);
void ReleaseCredit(void* payload) {
    auto& state = *static_cast<Construction*>(payload);
    if (state.stage == 1) {
        state.stage = 0;
        state.screen->heatMeter.Destroy();
    } else if (state.stage == 0) {
        state.stage = -1;
        state.screen->menu.Destroy();
    }
}
void ReleaseRemaining(void* payload) {
    auto& state = *static_cast<Construction*>(payload);
    if (state.stage >= 0) {
        platform::RunWithRuntimeCleanup(ReleaseCredit, ReleaseRemaining, payload);
    }
}
void Construct(void* payload) {
    auto& state = *static_cast<Construction*>(payload);
    auto* const self = state.screen;
    auto* const fields = static_cast<volatile CustomizeScreen*>(self);
    self->menu.Initialize(state.record);
    fields->menu.base.table = NFS_AT(rdata_008B7DF8, 0x50);
    fields->loadRequested = 0;
    fields->returnPackageWord = 0;
    auto& meter = fields->heatMeter;
    meter.table = NFS_AT(rdata_008B7240, 4);
    meter.minimumWord = 0;
    meter.maximumWord = 0x3f800000u;
    meter.valueWord = 0;
    meter.targetWord = 0;
    meter.previousTargetWord = 0;
    meter.unk_18 = 5;
    meter.unk_1c = 0;
    meter.indicatorObject = nullptr;
    state.stage = 0;
    meter.unk_24 = 0;
    meter.unk_28 = 0;
    meter.unk_2c = 0;
    meter.unk_30 = 0;
    meter.unk_34 = 0;
    meter.unk_38 = 0;
    meter.unk_3c = 0;
    meter.unk_40 = 0;
    meter.unk_44 = 0;
    meter.unk_48 = 0;
    const unsigned category = At<Word>(state.record, 8) & 0xffffu;
    fields->category = category;
    const int initialSelection = At<Short>(state.record, 0xa);
    state.stage = 1;
    fields->initialSelection = initialSelection;
    if (category != 0 || ::nfs::frontend::customization_mode::IsBackRoom() == 0) {
        void* const screen = CodeAt<FindScreen>(0x00591e90u)(
            reinterpret_cast<const char*>(NFS_AT(rdata_0089B2C8)));
        const unsigned currentCategory = fields->category;
        At<Word>(screen, 0x88) = currentCategory;
    }

    void* const source = NFS_OBJ(carCustomizationStorage, .manager.field_4);
    void* record = nullptr;
    if (source != nullptr) {
        void* const database = NFS_OBJ(bss_0091CF90, .field_00);
        void* const profile = At<void*>(database, 0x10);
        const unsigned char index = At<unsigned char>(source, 0x11);
        record = CodeAt<RecordAt>(0x0056f120u)(
            reinterpret_cast<void*>(reinterpret_cast<unsigned>(profile) + 0x414u), index);
    }
    if (record != nullptr) {
        const long double value = ReadVehicleHeat(record);
        *reinterpret_cast<volatile Float*>(&state.recordArgument) = value;
    } else {
        *reinterpret_cast<volatile Word*>(&state.recordArgument) = 0xbf800000u;
    }
    const char* const package = fields->menu.base.packageName;
    const long double rate = CodeAt<Rate>(0x007afc90u)(
        reinterpret_cast<void*>(NFS_AT(carCustomizationStorage)));
    const unsigned heatWord = *reinterpret_cast<const volatile Word*>(&state.recordArgument);
    volatile float trailing = rate;
    self->heatMeter.Bind(package, 1.0f, 5.0f, std::bit_cast<float>(heatWord), trailing);
    state.stage = -1;
}
}  // namespace

CustomizeScreen* CustomizeScreen::Initialize(void* record) {
    return InitializeArgument(record);
}
CustomizeScreen* CustomizeScreen::InitializeArgument(void*& recordArgument) {
    void* const record = static_cast<void* const volatile&>(recordArgument);
    Construction state{this, recordArgument, record};
    platform::RunWithRuntimeCleanup(Construct, ReleaseRemaining, &state);
    return this;
}
void* NFS_THISCALL CustomizeScreen::DestroyEntry(CustomizeScreen* self) {
    auto* const fields = static_cast<volatile CustomizeScreen*>(self);
    fields->menu.base.table = NFS_AT(rdata_008B7DF8, 0x50);
    fields->heatMeter.table = NFS_AT(rdata_008B7240, 4);
    return reinterpret_cast<void*>(self->menu.Destroy());
}
void CustomizeScreen::Destroy() {
    (void)DestroyEntry(this);
}
}  // namespace nfs::frontend
