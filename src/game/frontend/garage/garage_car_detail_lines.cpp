#include "game/frontend/language/package_text.h"
#include "game/frontend/map/marker_record_bank.h"
#include "game/frontend/garage/garage_car_details_detail.h"

namespace nfs::frontend {
using namespace garage_car_details;

struct GarageScreen::RivalAttribute {
    GarageScreen* screen;
    attrib::CollectionHandle handle;
    unsigned index;
    bool armed = true;
};

void GarageScreen::PublishAttributeRival(void* payload) {
    auto& state = *static_cast<RivalAttribute*>(payload);
    state.screen->PublishRivalName(state.index);
    state.armed = false; // Native state -1 precedes normal Release.
    state.handle.Release();
}

void GarageScreen::ReleaseRivalAttribute(void* payload) {
    auto& state = *static_cast<RivalAttribute*>(payload);
    if (state.armed) {
        state.armed = false;
        // Native unwind relay5112D0 delegates to this same HandleRelease.
        state.handle.Release();
    }
}

void GarageScreen::PublishRivalName(unsigned index) {
    char text[0x80];
    str::FormatIgnoringSize(text, 0x80, Text(NFS_AT(rdata_008B75C4)), index);
    // Held after Format, before both localization calls (7ADDA9/7ADE39).
    void* const heldPackage = const_cast<char*>(Package(this));
    const unsigned named = FindOrFallback(str::HashUpperUnsigned(text));
    const unsigned format = FindOrFallback(0x4ef2a115u);
    FormatPackageText(heldPackage, 0x2d25b2c4u,
        reinterpret_cast<const char*>(format), named, index);
}

void GarageScreen::PublishRivalLine(void* table) {
    SelectChildByKey_524920(Package(this), Key(0xd0f7c7ccu), Key(0x001ca7c0u), 1);
    void* const record = FindCar(table, At<unsigned>(selectedCar, 8));
    if ((BothHalves_56f180(record, 0x000f0008u) & 0xffu) != 0) {
        const unsigned category = sweep51::UIQRCarSelect_GetBonusUnlockText(
            static_cast<const unsigned*>(record));
        if (category != 0x4ef2a115u) {
            Publish(this, 0x2d25b2c4u, category);
            return;
        }
        PublishRivalName(sweep51::Index_7a3c70(static_cast<const unsigned*>(record)));
        return;
    }

    RivalAttribute state;
    state.screen = this;
    CodeAt<void* NFS_THISCALL(void*, unsigned, unsigned, void*)>(0x0051e1a0u)(
        &state.handle, At<unsigned>(record, 4), 0, nullptr);
    state.index = At<unsigned char>(reinterpret_cast<void*>(state.handle.base), 0x59) + 1u;
    // State0 starts after the plain index read, immediately before Format.
    platform::RunWithRuntimeCleanup(PublishAttributeRival, ReleaseRivalAttribute, &state);
}

void GarageScreen::PublishBountyLine(void* record) {
    Publish(this, 0x72e7ea88u, 0x9db4df7du);
    Publish(this, 0x9d974df3u, 0x073b79e0u);
    const unsigned scaled = static_cast<unsigned>(ScaledAttribute_581760(record));
    FormatPackageText(const_cast<char*>(Package(this)), 0x322b18f9u,
        Text(NFS_AT(rdata_0089D89C)), static_cast<double>(scaled));
    const unsigned balance = At<unsigned>(At<void*>(Database(), 0x10), 0xb4);
    FormatPackageText(const_cast<char*>(Package(this)), 0x7044a5a4u,
        Text(NFS_AT(rdata_0089C2BC, 0x14)), balance);
    Raise(this, 0x0e9ed0a2u);
}

void GarageScreen::PublishMilestoneLine() {
    Publish(this, 0x72e7ea88u, 0x9db4df7du);
    Publish(this, 0x9d974df3u, 0x073b79e0u);
    Publish(this, 0x322b18f9u, 0xaefedad9u);
    const unsigned balance = At<unsigned>(At<void*>(Database(), 0x10), 0xb4);
    FormatPackageText(const_cast<char*>(Package(this)), 0x7044a5a4u,
        Text(NFS_AT(rdata_0089C2BC, 0x14)), balance);
    Raise(this, 0x0e9ed0a2u);

    if (static_cast<int>(CountMatches_576f10(
            OpaqueAt<void>(::nfs::frontend::CareerMarkerRecordAddress()), 0x15u, 0)) <= 0 &&
        Global<char>(NFS_AT(bss_009B9E7A)) == 0) {
        return;
    }
    // The second count is fresh even when the first count was positive.
    const unsigned count = CountMatches_576f10(
        OpaqueAt<void>(::nfs::frontend::CareerMarkerRecordAddress()), 0x15u, 0);
    Lower(this, 0xe998fe99u);
    FormatPackageText(const_cast<char*>(Package(this)), 0xcc59b910u,
        Text(NFS_AT(rdata_008B79C0, 0x10)), count);
    FormatPackageText(const_cast<char*>(Package(this)), 0xb8f9938au,
        Text(NFS_AT(rdata_008B79C0, 0x10)), count);
    Raise(this, 0x39dc21f9u);
}

void GarageScreen::PublishIdleLine(void* table, void* record) {
    Publish(this, 0x72e7ea88u, 0x17574b0eu);
    Publish(this, 0x9d974df3u, 0x915f4d26u);
    const unsigned flags = At<unsigned>(Database(), 0x12c);
    if ((flags & 0x48u) == 0) {
        sweep07::SelectAndClear(Package(this), Key(0x0e9ed0a2u));
    }
    void* const row = RecordAt_56f120(table, At<unsigned char>(record, 0x11));
    if (row == nullptr) {
        return;
    }
    const unsigned amount = At<unsigned>(row, 0x10);
    FormatPackageText(const_cast<char*>(Package(this)), 0x322b18f9u,
        Text(NFS_AT(rdata_0089C2BC, 0x14)), amount);
    void* const weightPackage = const_cast<char*>(Package(this));
    const unsigned weight = WeighInfractions_581cb0(Field(row, 0x18));
    FormatPackageText(weightPackage, 0x7044a5a4u,
        Text(NFS_AT(rdata_0089C2BC, 0x14)), weight);
}

} // namespace nfs::frontend
