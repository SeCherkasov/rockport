#include "game/car/original_data/car_resource_slots.h"
#include "game/message/original_data/objects.h"
#include "game/frontend/garage/car_render_record_index.h"
#include "game/message/events/event_record_storage.h"
#include "game/frontend/legacy/feplayercardb.h"
#include "game/frontend/legacy/rideinfo.h"
#include "game/frontend/screens/customtuningscreen.h"

#include "core/opaque.h"
#include "core/original.h"
#include "platform/runtime_cleanup.h"
#include "core/original_data/shared/objects.h"

namespace nfs::memory {
void* BumpAllocate(unsigned size);
}
namespace nfs::frontend {
void* NFS_THISCALL Construct_50de20(void* self);
void* NFS_THISCALL ElementAt_747c00(void* self, int index);

namespace {
using Word __attribute__((may_alias)) = unsigned;

volatile Word& RawWord(const void* base, unsigned offset) {
    return *reinterpret_cast<volatile Word*>(
        reinterpret_cast<unsigned>(base) + offset);
}

template <class T>
volatile T& Field(void* base, unsigned offset) {
    return *reinterpret_cast<volatile T*>(
        reinterpret_cast<unsigned>(base) + offset);
}

struct SettingsEvent {
    CustomTuningScreen* screen;
    void* block = nullptr;
    volatile bool armed = false;
};

void ReleaseFailedSettingsEvent(void* payload) {
    auto& event = *static_cast<SettingsEvent*>(payload);
    if (event.armed) {
        event.armed = false;
        using ReleaseEvent = void(void*, unsigned);
        CodeAt<ReleaseEvent>(0x00627420u)(event.block, 0x10);
    }
}

void ConstructSettingsEvent(void* payload) {
    auto& event = *static_cast<SettingsEvent*>(payload);
    event.block = memory::BumpAllocate(0x10);
    event.armed = true;
    if (event.block != nullptr) {
        void* const settings =
            static_cast<volatile CustomTuningScreen*>(event.screen)->settings;
        const unsigned preset = RawWord(settings, 0x18c);
        void* const end = reinterpret_cast<void*>(
            reinterpret_cast<unsigned>(settings) + 0x138u + preset * 0x1cu);
        ::nfs::message::EventRecordStorage::InitializeTwo(
            event.block,
            NFS_AT_INT(rdata_008A7690, __builtin_offsetof(::nfs::copy::Rdata_008A7690, field_14)),
            nullptr,
            end);
    }
    event.armed = false;
}
}  // namespace

void CustomTuningScreen::StoreSettings() {
    auto* const fields = static_cast<volatile CustomTuningScreen*>(this);
    for (unsigned row = 0; row < 3; ++row) {
        for (unsigned column = 0; column < 6; ++column) {
            void* const destination = fields->settings;
            const unsigned word = RawWord(this, 0x268u + row * 0x1cu + column * 4u);
            RawWord(destination, 0x138u + row * 0x1cu + column * 4u) = word;
        }
        // Native 576239 loads the seventh float before reloading settings.
        auto& source = *reinterpret_cast<const volatile float*>(
            reinterpret_cast<unsigned>(this) + 0x280u + row * 0x1cu);
        long double value;
        asm volatile("flds %1" : "=t"(value) : "m"(source) : "memory");
        void* const destination = fields->settings;
        auto& output = Field<float>(destination, 0x150u + row * 0x1cu);
        asm volatile("fstps %0" : "=m"(output) : "t"(value) : "st", "memory");
    }
    const unsigned preset = fields->presetWord;
    void* const destination = fields->settings;
    RawWord(destination, 0x18c) = preset;
    SettingsEvent event{this};
    platform::RunWithRuntimeCleanup(
        ConstructSettingsEvent, ReleaseFailedSettingsEvent, &event);
}

bool CustomTuningScreen::SettingsDidNotChange() const {
    const auto* const fields = static_cast<const volatile CustomTuningScreen*>(this);
    void* const other = fields->settings;
    for (unsigned row = 0; row < 3; ++row) {
        for (unsigned column = 0; column < 7; ++column) {
            const unsigned offset = row * 0x1cu + column * 4u;
            const auto* const source = reinterpret_cast<const volatile float*>(
                reinterpret_cast<unsigned>(this) + 0x268u + offset);
            const long double local = *source;
            const long double saved = Field<float>(other, 0x138u + offset);
            if (!(local == saved)) {
                return false;
            }
        }
    }
    const unsigned preset = fields->presetWord;
    return preset == RawWord(other, 0x18c);
}

unsigned CustomTuningScreen::ApplyPresetScript(unsigned code) {
    if (code > 2u) {
        return code - 2u;
    }
    void* const name = static_cast<volatile CustomTuningScreen*>(this)->package;
    using Script = unsigned(unsigned, unsigned, unsigned);
    return CodeAt<Script>(0x00525220u)(
        reinterpret_cast<unsigned>(name), 0x05cdded4u, 0x40230063u + code);
}

bool CustomTuningScreen::IsTuningAvailable(
    void* players, void* record, unsigned which) {
    if (record == nullptr) {
        return false;
    }
    const unsigned slot = Field<unsigned char>(record, 0x10);
    if (slot > 0x4bu) {
        return false;
    }
    void* const customization = ::nfs::Opaque(reinterpret_cast<void*>(
        reinterpret_cast<unsigned>(players) + slot * 0x198u + 0xfa0u));
    if (customization == nullptr || which > 6u) {
        return false;
    }
    switch (which) {
    case 0:
    case 1:
    case 3:
        return Field<int>(customization, 0x120) > 0;
    case 2:
        return Field<int>(customization, 0x11c) > 0;
    case 5:
        return Field<int>(customization, 0x130) > 0;
    case 6:
        return Field<int>(customization, 0x12c) > 0;
    default:
        break;
    }

    alignas(8) unsigned char ride[0x310];
    Construct_50de20(ride);
    ::nfs::frontend::FEPlayerCarDB::BuildRideForPlayer(
        reinterpret_cast<::nfs::frontend::FEPlayerCarDB*>(players), RawWord(record, 0),
        0, ride);
    RideInfo::ApplyDefaultParts(reinterpret_cast<RideInfo*>(ride));
    const auto* const stockRide = reinterpret_cast<const RideInfo*>(ride);
    void* wanted = RideInfo::PartAt(stockRide, 0x2c);
    FindCarRenderRecordIndex(record);
    const int firstIndex = Field<short>(customization, 0x58);
    void* fitted = ElementAt_747c00(
        reinterpret_cast<void*>(NFS_AT(carPartTableCatalog)), firstIndex);
    if (fitted != nullptr && fitted != wanted) {
        return true;
    }
    wanted = RideInfo::PartAt(stockRide, 0x17);
    FindCarRenderRecordIndex(record);
    const int secondIndex = Field<short>(customization, 0x2e);
    fitted = ElementAt_747c00(
        reinterpret_cast<void*>(NFS_AT(carPartTableCatalog)), secondIndex);
    return fitted != nullptr && fitted != wanted;
}

unsigned CustomTuningScreen::SliderKey(unsigned index, unsigned char flag) {
    switch (index) {
        case 0u:
            return 0xc56c5b36u;
        case 1u:
            return 0xfceebe1au;
        case 2u:
            return 0x2ee2a74du;
        case 3u:
            return 0xcf6215d1u;
        case 4u:
            return 0x7196acb4u;
        case 5u:
            return 0x934fcfa9u;
        case 6u:
            return 0xe3a932e0u + (flag != 0 ? 0xa2eb2241u : 0u);
        default:
            return 0u;
    }
}

unsigned CustomTuningScreen::SliderRowKey(unsigned index, unsigned char row, unsigned char flag) {
    if (row != 0) {
        switch (index) {
            case 0u:
                return 0x4a1f18beu;
            case 1u:
                return 0x81a17ba2u;
            case 2u:
                return 0x473862d5u;
            case 3u:
                return 0xd6c24659u;
            case 4u:
                return 0x64fcee3cu;
            case 5u:
                return 0xb65cfc31u;
            case 6u:
                return 0xd70f7468u + (flag != 0 ? 0xdecd4b41u : 0u);
            default:
                return 0u;
        }
    }
    switch (index) {
        case 0u:
            return 0x221d7e85u;
        case 1u:
            return 0x18c12069u;
        case 2u:
            return 0xc213a6dcu;
        case 3u:
            return 0xb6d02c60u;
        case 4u:
            return 0xc6a99483u;
        case 5u:
            return 0xb8124038u;
        case 6u:
            return 0xe3f577afu + (flag != 0 ? 0xd3e18001u : 0u);
        default:
            return 0u;
    }
}

}  // namespace nfs::frontend
