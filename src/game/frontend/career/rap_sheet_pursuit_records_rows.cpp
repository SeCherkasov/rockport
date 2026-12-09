#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/frontend/language/package_text.h"
#include "game/attrib/profiles/user_profile.h"
#include "game/frontend/packages/package_manager.h"
#include "game/frontend/legacy/feplayercardb.h"
#include "game/frontend/career/rap_sheet_pursuit_records.h"

#include "game/frontend/widgets/feobject.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::str {
unsigned HashFormatted(const char* format, ...);
}
namespace nfs::frontend {
unsigned FindOrFallback(unsigned key);
void* NFS_THISCALL FormatElapsedTime_6547a0(void* self, void* sink, unsigned flags);
unsigned GetFECarNameHashFromFEKey(void* key);
void* NFS_THISCALL LookupName(void* engine, const char* name);
void* NFS_THISCALL FindByMatcher(void* owner, const void* key);
void MarkSubtree(void* node);
namespace {
template<class T> volatile T& At(void* base, unsigned offset) {
    return *reinterpret_cast<volatile T*>(static_cast<unsigned char*>(base) + offset);
}
template<class T> volatile T& Global(unsigned address) {
    return *reinterpret_cast<volatile T*>(address);
}
const char* Text(unsigned address) {
    return reinterpret_cast<const char*>(address);
}
const char* Localized(unsigned key) {
    return reinterpret_cast<const char*>(FindOrFallback(key));
}
void Publish(const char* package, unsigned key, const char* format, const void* value) {
    FormatPackageText(const_cast<char*>(package), key, format, value);
}
void Publish(const char* package, unsigned key, const char* format, unsigned value) {
    FormatPackageText(const_cast<char*>(package), key, format, value);
}
void Publish(const char* package, unsigned key, const char* format) {
    FormatPackageText(const_cast<char*>(package), key, format);
}
const char* Package(const volatile RapSheetPursuitRecordsScreen* screen) {
    return static_cast<const char*>(screen->menu.package);
}
}

void RapSheetPursuitRecordsScreen::PublishSummary(void* profile) {
    // Each package name is captured before its value/label callbacks. The
    // next field starts with a fresh package read, rather than reusing it.
    const char* package = Package(this);
    const void* const careerValue = static_cast<unsigned char*>(profile) + 0x314;
    const char* label = Localized(0xe21d083cu);
    Publish(package, 0x1232703au, label, careerValue);

    package = Package(this);
    const void* const profileValue = attrib::UserProfile::Name(
        reinterpret_cast<const attrib::UserProfile*>(profile));
    label = Localized(0x6031106eu);
    Publish(package, 0xe3da78e7u, label, profileValue);

    package = Package(this);
    const unsigned totalBounty = static_cast<unsigned>(
        ::nfs::frontend::FEPlayerCarDB::TotalBounty(reinterpret_cast<::nfs::frontend::FEPlayerCarDB*>(static_cast<unsigned char*>(profile) + 0x414)));
    label = Localized(0x364e4525u);
    Publish(package, 0xe3da78e8u, label, totalBounty);
}

void RapSheetPursuitRecordsScreen::PublishRecord(
    PursuitHistoryRecord* record, unsigned row, int elapsed) {
    int heldElapsed = elapsed;
    char duration[16];
    FormatElapsedTime_6547a0(&heldElapsed, duration, 0);
    auto* const fields = static_cast<volatile PursuitHistoryRecord*>(record);

    const unsigned carKey = fields->carKey;
    const char* package = Package(this);
    const unsigned carName = GetFECarNameHashFromFEKey(reinterpret_cast<void*>(carKey));
    const char* const car = Localized(carName);
    const char* label = Localized(0x69eab50fu);
    unsigned key = str::HashFormatted(Text(NFS_AT(rdata_0089D544)), row);
    Publish(package, key, label, car);

    const unsigned bounty = fields->bounty;
    package = Package(this);
    label = Localized(0x060c058au);
    key = str::HashFormatted(Text(NFS_AT(rdata_0089D4A0)), row);
    Publish(package, key, label, bounty);

    package = Package(this);
    label = Localized(0x41474fb1u);
    key = str::HashFormatted(Text(NFS_AT(rdata_0089D534)), row);
    Publish(package, key, label, record);

    package = Package(this);
    label = Localized(0x36175146u);
    key = str::HashFormatted(Text(NFS_AT(rdata_0089D520)), row);
    Publish(package, key, label, duration);

    auto* const screen = static_cast<volatile RapSheetPursuitRecordsScreen*>(this);
    screen->recordCount = screen->recordCount + 1u;
}

void RapSheetPursuitRecordsScreen::DisableEmptyButton(const char* package, unsigned key) {
    void* const holder = FEPackageManager::Current()->FindPackage(package);
    if (holder == nullptr) return;
    unsigned remaining = At<unsigned>(holder, 0x94);
    if (remaining == 0) return;
    void** cursor = At<void**>(holder, 0x90);
    FEObject* match = nullptr;
    do {
        auto* const candidate = static_cast<FEObject*>(*cursor++);
        if (static_cast<volatile FEObject*>(candidate)->field_10 == key)
            match = candidate;
    } while (--remaining != 0);
    // The native scan deliberately keeps the last match.
    if (match != nullptr) {
        auto* const fields = static_cast<volatile FEObject*>(match);
        fields->flags = fields->flags | 0x04000000u;
    }
}

void RapSheetPursuitRecordsScreen::PublishEmptyRecord(unsigned row) {
    const char* package = Package(this);
    unsigned key = str::HashFormatted(Text(NFS_AT(rdata_0089D408)), row);
    DisableEmptyButton(package, key);

    package = Package(this);
    const char* const emptyCar = Localized(0xe3274304u);
    key = str::HashFormatted(Text(NFS_AT(rdata_0089D544)), row);
    Publish(package, key, emptyCar);

    package = Package(this);
    key = str::HashFormatted(Text(NFS_AT(rdata_0089D4A0)), row);
    Publish(package, key, Text(NFS_AT(sharedZeroSentinel)));
    package = Package(this);
    key = str::HashFormatted(Text(NFS_AT(rdata_0089D534)), row);
    Publish(package, key, Text(NFS_AT(sharedZeroSentinel)));
    package = Package(this);
    key = str::HashFormatted(Text(NFS_AT(rdata_0089D520)), row);
    Publish(package, key, Text(NFS_AT(sharedZeroSentinel)));
}

void RapSheetPursuitRecordsScreen::HideEmptyGroup(unsigned key) {
    const char* const package = Package(this);
    if (package == nullptr) return;
    void* const owner = LookupName(Global<void*>(NFS_AT(publishedFrontendController)), package);
    if (owner == nullptr) return;
    auto* const group = static_cast<FEObject*>(
        FindByMatcher(owner, reinterpret_cast<const void*>(key)));
    if (group == nullptr) return;
    auto* const fields = static_cast<volatile FEObject*>(group);
    const unsigned flags = fields->flags;
    const unsigned kind = fields->kind;
    fields->flags = flags | 0x02400001u;
    if (kind != 5) return;
    void* child = At<void*>(group, 0x64);
    int remaining = At<int>(group, 0x60);
    if (remaining <= 0) return;
    do {
        MarkSubtree(child);
        child = At<void*>(child, 4);
    } while (--remaining != 0);
}

void RapSheetPursuitRecordsScreen::Populate() {
    void* const configuration = Global<void*>(NFS_AT(bss_0091CF90));
    void* const profile = At<void*>(configuration, 0x10);
    PublishSummary(profile);
    for (unsigned row = 1; row <= 5; ++row) {
        auto* const record = reinterpret_cast<PursuitHistoryRecord*>(
            static_cast<unsigned char*>(profile) + 0x9b0c +
            static_cast<unsigned short>(row - 1u) * sizeof(PursuitHistoryRecord));
        const int elapsed = static_cast<volatile PursuitHistoryRecord*>(record)->elapsedTime;
        if (elapsed != 0) PublishRecord(record, row, elapsed);
        else PublishEmptyRecord(row);
    }
    if (static_cast<volatile RapSheetPursuitRecordsScreen*>(this)->recordCount != 0)
        return;
    HideEmptyGroup(0xeb5e7757u);
    HideEmptyGroup(0x73dcb662u);
}
}  // namespace nfs::frontend
