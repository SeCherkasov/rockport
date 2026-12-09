#include "core/original_data/shared/text_tokens.h"
#include "game/frontend/garage/state_storage.h"
#include "game/frontend/language/package_text.h"
#include "game/frontend/garage/carcustomizemanager.h"
#include "game/frontend/garage/car_render_record_index.h"
#include "game/frontend/screens/car_part_browser_screen.h"
#include "game/frontend/legacy/rideinfo.h"

#include "core/original.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::car {
const char* GetCarPartNameFromID(int);
}
namespace nfs::frontend {
void NFS_THISCALL FECustomizationRecord_WriteRideIntoRecord(void*, void*);
}

namespace nfs::frontend {
namespace {
template<class T>
volatile T& Field(const void* object, unsigned offset) {
    return *reinterpret_cast<volatile T*>(reinterpret_cast<unsigned>(object) + offset);
}

template<class T>
volatile T& Global(unsigned address) {
    return *reinterpret_cast<volatile T*>(address);
}

void* CurrentDatabase() {
    void* const settings = Global<void*>(NFS_AT(bss_0091CF90));
    return reinterpret_cast<void*>(
        reinterpret_cast<unsigned>(Field<void*>(settings, 0x10)) + 0x414u);
}

void* Package(volatile CarPartBrowserScreen* screen) {
    return const_cast<char*>(screen->base.packageName);
}

const char* Text(unsigned address) {
    return reinterpret_cast<const char*>(address);
}

using FindRecord = void* NFS_THISCALL(void*, unsigned);
using SetField = int(void*, unsigned, const char*, ...);
}  // namespace

void CarPartBrowserScreen::RefreshCar() {
    auto* const fields = static_cast<volatile CarPartBrowserScreen*>(this);
    BrowserNode* const car = fields->currentCar;
    if (car == nullptr) {
        return;
    }
    void* const database = CurrentDatabase();
    const unsigned handle = static_cast<volatile BrowserNode*>(car)->carHandle;
    void* const record = CodeAt<FindRecord>(0x0056ecc0u)(database, handle);
    if (Field<unsigned char>(record, 0x10) != 0xff) {
        fields->hadCustomization = 1;
    } else {
        void* const custom = fields->customizationRecord;
        fields->hadCustomization = 0;
        Field<unsigned char>(record, 0x10) = Field<unsigned char>(custom, 0x194);
        alignas(4) unsigned char ride[0x310];
        RideInfo::Initialize(reinterpret_cast<RideInfo*>(ride), 0xffffffffu, 0, 0, 0);
        const int type = FindCarRenderRecordIndex(record);
        RideInfo::Initialize(reinterpret_cast<RideInfo*>(ride),
                              static_cast<unsigned>(type), 0, 0, 0);
        auto* const rideInfo = reinterpret_cast<RideInfo*>(ride);
        RideInfo::SetRandomPaint(rideInfo);
        RideInfo::ApplyDefaultParts(rideInfo);
        void* const freshCustom = fields->customizationRecord;
        FECustomizationRecord_WriteRideIntoRecord(freshCustom, ride);
    }
    void* const garage = reinterpret_cast<void*>(NFS_AT(carCustomizationStorage));
    static_cast<CarCustomizeManager*>(garage)->ReleaseAttachedPreview();
    static_cast<CarCustomizeManager*>(garage)->LoadPreview(1, record);
}

void CarPartBrowserScreen::ApplySelectedPart(bool persist) {
    auto* const fields = static_cast<volatile CarPartBrowserScreen*>(this);
    void* const database = CurrentDatabase();
    BrowserNode* const car = fields->currentCar;
    const unsigned handle = static_cast<volatile BrowserNode*>(car)->carHandle;
    void* const record = CodeAt<FindRecord>(0x0056ecc0u)(database, handle);
    if (Field<unsigned char>(record, 0x10) == 0xff) {
        return;
    }
    if (fields->parts.first == reinterpret_cast<BrowserNode*>(&parts)) {
        return;
    }
    BrowserNode* const selected = fields->currentPart;
    void* const part = static_cast<volatile BrowserNode*>(selected)->part;
    using PartKey = unsigned NFS_THISCALL(void*);
    const unsigned key = CodeAt<PartKey>(0x00739860u)(part);
    (void)CodeAt<void*(unsigned)>(0x00739940u)(key);
    BrowserNode* const lookup = fields->currentLookupOption;
    const unsigned index = reinterpret_cast<volatile BrowserLabelRow*>(lookup)->id;
    auto* const garage = reinterpret_cast<CarCustomizeManager*>(NFS_AT(carCustomizationStorage));
    if (persist)
        garage->StoreAndPublishPart(index, part);
    else
        garage->PublishPart(index, part);
}

void CarPartBrowserScreen::PreviewPart() {
    ApplySelectedPart(false);
}

void CarPartBrowserScreen::ApplyPart() {
    ApplySelectedPart(true);
}

void CarPartBrowserScreen::RefreshPartInfo() {
    auto* const fields = static_cast<volatile CarPartBrowserScreen*>(this);
    ::nfs::frontend::FormatPackageText(Package(fields), 0x036db742u, Text(NFS_AT(rdata_008B7B20)));
    ::nfs::frontend::FormatPackageText(Package(fields), 0x036db743u, Text(NFS_AT(rdata_008B7B10)));
    void* const database = CurrentDatabase();
    BrowserNode* const carNode = fields->currentCar;
    const unsigned handle = static_cast<volatile BrowserNode*>(carNode)->carHandle;
    void* const car = CodeAt<FindRecord>(0x0056ecc0u)(database, handle);
    const char* name = Text(NFS_AT(rdata_0089424C));
    if (car != nullptr) {
        using CarName = const char* NFS_THISCALL(void*);
        name = CodeAt<CarName>(0x00581bf0u)(car);
    }
    ::nfs::frontend::FormatPackageText(Package(fields), 0x03e40712u, name);
    BrowserNode* const lookup = fields->currentLookupOption;
    const char* const label = reinterpret_cast<BrowserLabelRow*>(lookup)->text;
    void* const labelPage = Package(fields);
    ::nfs::frontend::FormatPackageText(labelPage, 0x03e40713u, label);
    BrowserNode* const current = fields->currentPart;
    auto* const sentinel = reinterpret_cast<BrowserNode*>(&parts);
    if (current == sentinel || car == nullptr || Field<unsigned char>(car, 0x10) == 0xff) {
        ::nfs::frontend::FormatPackageText(Package(fields), 0xd6d32016u, Text(NFS_AT(rdata_008B7AEC)));
        ::nfs::frontend::FormatPackageText(Package(fields), 0xeffe7224u, Text(NFS_AT(rdata_008B7AEC)));
        ::nfs::frontend::FormatPackageText(Package(fields), 0xb1027477u, Text(NFS_AT(rdata_008B7AEC)));
        ::nfs::frontend::FormatPackageText(Package(fields), 0x06a81554u, Text(NFS_AT(rdata_008B7AEC)));
        ::nfs::frontend::FormatPackageText(Package(fields), 0x036db746u, Text(NFS_AT(rdata_008B7AD8)));
        return;
    }
    void* const part = static_cast<volatile BrowserNode*>(current)->part;
    using PartKey = unsigned NFS_THISCALL(void*);
    const unsigned key = CodeAt<PartKey>(0x00739860u)(part);
    const char* const stageName = CodeAt<const char*(unsigned)>(0x00739940u)(key);
    ::nfs::frontend::FormatPackageText(Package(fields), 0xd6d32016u, Text(NFS_AT(singleStringFormat)), stageName);

    const int partNameId = Field<signed char>(part, 4);
    void* const partNamePage = Package(fields);
    const char* const partName = car::GetCarPartNameFromID(partNameId);
    ::nfs::frontend::FormatPackageText(partNamePage, 0xeffe7224u, Text(NFS_AT(singleStringFormat)), partName);

    void* const namePage = Package(fields);
    using Name = const char* NFS_THISCALL(void*);
    const char* const selectedName = CodeAt<Name>(0x00739850u)(part);
    ::nfs::frontend::FormatPackageText(namePage, 0xb1027477u, Text(NFS_AT(singleStringFormat)), selectedName);

    const unsigned high = Field<unsigned short>(part, 2);
    const unsigned low = Field<unsigned short>(part, 0);
    void* const idPage = Package(fields);
    ::nfs::frontend::FormatPackageText(idPage, 0x06a81554u, Text(NFS_AT(rdata_008B7B08)), (high << 16) | low);
    BrowserNode* const chosen = fields->currentPart;
    using Position = int NFS_THISCALL(void*, void*);
    const int position = CodeAt<Position>(0x0045d3a0u)(&parts, chosen);
    void* const countPage = Package(fields);
    const int total = CodeAt<Position>(0x0045d3a0u)(&parts, nullptr);
    ::nfs::frontend::FormatPackageText(countPage, 0x036db746u, Text(NFS_AT(rdata_008B7AF4)), position, total);
}
}  // namespace nfs::frontend
