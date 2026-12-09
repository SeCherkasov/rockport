#include "core/original_data/shared/text_tokens.h"
#include "core/original_data/shared/shared_numeric_constants.h"
#include "game/frontend/garage/state_storage.h"
#include "game/time/published_clock_ticks.h"
#include "game/frontend/packages/fepackage.h"
#include "game/frontend/language/package_text.h"
#include "game/frontend/widgets/feobject.h"
#include "game/frontend/garage/car_render_record_index.h"
#include "game/frontend/garage/carcustomizemanager.h"
#include "game/frontend/garage/customize_hud_parts_screen.h"
#include "game/frontend/garage/selection_timing.h"
#include "game/frontend/garage/custom_hud_texture_packs.h"

#include <bit>
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {
void* NFS_THISCALL ElementForIndex_56f250(void*, unsigned, unsigned);
}
namespace nfs::str { unsigned Hash(const char*); }
namespace nfs::sweep13 { void* NFS_THISCALL FindOrInsert_7aec00(void*, unsigned); }

namespace nfs::frontend {
namespace {
using Word __attribute__((may_alias)) = unsigned;
using SignedWord __attribute__((may_alias)) = int;
template <class T> volatile T& At(const void* base, unsigned offset) {
    return *reinterpret_cast<volatile T*>(reinterpret_cast<unsigned>(base) + offset);
}
template <class T> volatile T& Global(unsigned address) {
    return *reinterpret_cast<volatile T*>(address);
}
void** VtableOf(void* self) { return At<void**>(self, 0); }
template <class Fn> Fn* Slot(void* self, unsigned offset) {
    return At<Fn*>(At<void*>(self, 0), offset);
}
using FindOrInsertFn = void* NFS_THISCALL(void* self, unsigned index);

using RecordAtFn = void* NFS_THISCALL(void* self, unsigned which);

using CurrentFn = void* NFS_THISCALL(void* self);

using HashFn = unsigned(const char* text);

using ComponentFn = unsigned char NFS_THISCALL(void* element, unsigned key,
                                               unsigned unused);



constexpr auto kTable = NFS_DATA_LOCATION(carCustomizationStorage);
constexpr auto kCollection = NFS_DATA_LOCATION(carCustomizationStorage, 0x4);
constexpr auto kSession = NFS_DATA_LOCATION(bss_0091CF90);

constexpr unsigned kHead = 0x84u;

void* ElementAt(unsigned index) {
    void* const collection = Global<void*>(NFS_LOCATION_ADDRESS(kCollection));
    void* const session = At<void*>(Global<void*>(NFS_LOCATION_ADDRESS(kSession)), 0x10);
    void* const record = ::nfs::CodeAt<RecordAtFn>(0x0056f100u)(
        static_cast<unsigned char*>(session) + 0x414,
        At<unsigned char>(collection, 0x10));
    return ::nfs::frontend::ElementForIndex_56f250(
        record,
        ::nfs::frontend::FindCarRenderRecordIndex(Global<void*>(NFS_LOCATION_ADDRESS(kCollection))),
        index);
}

unsigned char Component(void* element, unsigned name) {
    return ::nfs::CodeAt<ComponentFn>(0x00747ac0u)(
        element,
        ::nfs::Named<HashFn>(&::nfs::str::Hash)(
            reinterpret_cast<const char*>(name)),
        0u);
}

void Publish(void* self, unsigned key, unsigned value) {
    ::nfs::frontend::FEObject::PublishPackedColor(
        FEPackage::FindCurrentObjectByHash(
            static_cast<volatile CustomizeHudPartsScreen*>(self)->parts.menu.base.packageName, key),
        value);
}

using FormatHash = unsigned(const char*, ...);
using SetField = void(void*, unsigned);
using Attribute = unsigned NFS_THISCALL(void*, unsigned, unsigned);
using Has = int NFS_THISCALL(void*, unsigned);
using SetHash = void(const char*, unsigned, unsigned);
using Print = int(const char*, unsigned, const char*, ...);
using Format = int(char*, const char*, ...);
void SetArt(const char* package, unsigned widget, unsigned art) {
    void* const node = FEPackage::FindCurrentObjectByHash(package, widget, FEObjectKind::Image);
    CodeAt<SetField>(0x00515b90u)(node, art);
}
}  // namespace

void CustomizeHudPartsScreen::RefreshColors() {
    void* const self = this;
    void* const head = ::nfs::Named<FindOrInsertFn>(&::nfs::sweep13::FindOrInsert_7aec00)(
        reinterpret_cast<void*>(NFS_LOCATION_ADDRESS(kTable)), kHead);
    void* const element = ElementAt(kHead);

    bool matched =
        At<void*>(reinterpret_cast<CurrentFn*>(VtableOf(self)[5])(self), 0xc) ==
        element;
    if (!matched && head != nullptr) {
        void* const current = reinterpret_cast<CurrentFn*>(VtableOf(self)[5])(self);
        void* const headRecord = At<void*>(head, 0xc);
        void* const currentRecord = At<void*>(current, 0xc);
        matched = currentRecord == At<void*>(headRecord, 0xc);
    }

    if (!matched) {
        Publish(self, 0x05d19f25u, 0xffffc373u);
        Publish(self, 0xc0721eb9u, 0xffffffffu);
        Publish(self, 0xc62ad685u, 0xffffffffu);
        Publish(self, 0xb8f1f802u, 0xffffffffu);
        Publish(self, 0xd312f0cbu, 0xffffae40u);
        Publish(self, 0x8fe2a217u, 0xffffae40u);
        return;
    }

    unsigned colours[3];
    unsigned index = kHead + 1u;
    for (int left = 3; left != 0; --left) {
        void* const entry = ::nfs::Named<FindOrInsertFn>(&::nfs::sweep13::FindOrInsert_7aec00)(
            reinterpret_cast<void*>(NFS_LOCATION_ADDRESS(kTable)), index);

        void* source;
        bool useStored = false;
        if (entry != nullptr && head != nullptr) {
            void* const current = reinterpret_cast<CurrentFn*>(VtableOf(self)[5])(self);
            void* const headRecord = At<void*>(head, 0xc);
            void* const currentRecord = At<void*>(current, 0xc);
            useStored = currentRecord == At<void*>(headRecord, 0xc);
        }
        if (useStored) source = At<void*>(At<void*>(entry, 0xc), 0xc);
        else source = ElementAt(index);
        ++index;

        const unsigned red = Component(source, NFS_AT(rdata_008A15D0));
        const unsigned green = Component(source, NFS_AT(rdata_008A15C8));
        const unsigned blue = Component(source, NFS_AT(rdata_008A15C0));
        colours[3 - left] = ((((red | 0xffffff00u) << 8) | green) << 8) | blue;
    }

    Publish(self, 0x05d19f25u, colours[0]);
    Publish(self, 0xc0721eb9u, colours[2]);
    Publish(self, 0xc62ad685u, colours[2]);
    Publish(self, 0xb8f1f802u, colours[2]);
    Publish(self, 0xd312f0cbu, colours[1]);
    Publish(self, 0x8fe2a217u, colours[1]);
}

void CustomizeHudPartsScreen::RefreshTachometer() {
    auto* const fields = static_cast<volatile CustomizeHudPartsScreen*>(this);
    void* const holder = Slot<CurrentFn>(this, 0x14)(this);
    void* const owner = At<void*>(holder, 0xc);
    const unsigned indexKey = CodeAt<FormatHash>(0x00573140u)(
        reinterpret_cast<const char*>(NFS_AT(rdata_008A15F4)));
    const int hud = CodeAt<int NFS_THISCALL(void*, unsigned, int)>(0x00747ac0u)(owner, indexKey, 0);
    const int ceiling = fields->tachometerCeiling;
    const char* package = fields->parts.menu.base.packageName;
    const unsigned lines = CodeAt<FormatHash>(0x00573140u)(
        reinterpret_cast<const char*>(NFS_AT(rdata_008B7368)), ceiling, hud);
    SetArt(package, 0xc0721eb9u, lines);
    package = fields->parts.menu.base.packageName;
    const unsigned fill = CodeAt<FormatHash>(0x00573140u)(
        reinterpret_cast<const char*>(NFS_AT(rdata_008A1C48)), hud);
    SetArt(package, 0x05d19f25u, fill);
    package = fields->parts.menu.base.packageName;
    const unsigned needle = CodeAt<FormatHash>(0x00573140u)(
        reinterpret_cast<const char*>(NFS_AT(rdata_008A1C20)), hud);
    SetArt(package, 0xd312f0cbu, needle);
    if (CodeAt<bool NFS_THISCALL(void*)>(0x007afae0u)(
            reinterpret_cast<void*>(NFS_AT(carCustomizationStorage)))) {
        package = fields->parts.menu.base.packageName;
        const unsigned turboLines = CodeAt<FormatHash>(0x00573140u)(
            reinterpret_cast<const char*>(NFS_AT(rdata_008A1C34)), hud);
        SetArt(package, 0xc62ad685u, turboLines);
        package = fields->parts.menu.base.packageName;
        const unsigned turboNeedle = CodeAt<FormatHash>(0x00573140u)(
            reinterpret_cast<const char*>(NFS_AT(rdata_008A1C0C)), hud);
        SetArt(package, 0x8fe2a217u, turboNeedle);
        package = fields->parts.menu.base.packageName;
        FEObject::ShowTree(FEPackage::FindCurrentObjectByHash(package, 0xc5d551b7u));
    } else {
        package = fields->parts.menu.base.packageName;
        FEObject::HideTree(FEPackage::FindCurrentObjectByHash(package, 0xc5d551b7u));
    }
}

void CustomizeHudPartsScreen::Refresh() {
    auto* const fields = static_cast<volatile CustomizeHudPartsScreen*>(this);
    parts.Rebuild();
    const int count = CodeAt<int NFS_THISCALL(void*, unsigned)>(0x0045d3a0u)(
        &parts.menu.scroller.panel.firstLink, 0);
    if (count == fields->parts.menu.scroller.windowCount) {
        FEObject::HideTree(
            FEPackage::FindCurrentObjectByHash(fields->parts.menu.base.packageName, 0x8d1559a4u));
        FEObject::HideTree(
            FEPackage::FindCurrentObjectByHash(fields->parts.menu.base.packageName, 0x5e7b09c9u));
        FEObject::HideTree(
            FEPackage::FindCurrentObjectByHash(fields->parts.menu.base.packageName, 0xf2492598u));
        return;
    }
    void* const entry = Slot<CurrentFn>(this, 0x14)(this);
    if (CodeAt<Has>(0x00747a50u)(At<void*>(entry, 0xc), 0x6212682bu) != 0) {
        const unsigned value = CodeAt<Attribute>(0x00747ae0u)(At<void*>(entry, 0xc), 0x6212682bu, 0);
        CodeAt<SetHash>(0x00525220u)(fields->parts.menu.base.packageName, 0xb94139f4u,
            value != 0 ? 0x8098a54cu : 0x649f4a65u);
    }
    if (fields->parts.category == 0x307u) {
        RefreshTachometer();
        RefreshColors();
    } else {
        const unsigned now = NFS_OBJ(publishedWallClockTicks);
        const unsigned then = fields->parts.closeTick;
        if (SelectionElapsed(now, then, NFS_OBJ(sharedQuarterMillisecond)) >
            NFS_OBJ(sharedFloat0p3)) {
            void* const record = At<void*>(entry, 0xc);
            const unsigned index = At<Word>(entry, 0x10);
            static_cast<CarCustomizeManager*>(reinterpret_cast<void*>(NFS_AT(carCustomizationStorage)))->PublishPart(index, record);
        } else fields->parts.closePending = 1;
    }
    void* const record = At<void*>(entry, 0xc);
    const char* const languageKey = reinterpret_cast<const char*>(NFS_AT(rdata_008B7A64));
    const unsigned hash = CodeAt<HashFn>(0x00460bf0u)(languageKey);
    const int carries = CodeAt<Has>(0x00747a50u)(record, hash);
    const char* const package = fields->parts.menu.base.packageName;
    if (carries != 0) {
        void* const again = At<void*>(entry, 0xc);
        const unsigned key = CodeAt<HashFn>(0x00460bf0u)(languageKey);
        const unsigned value = CodeAt<Attribute>(0x00747ae0u)(again, key, 0);
        CodeAt<SetHash>(0x00525220u)(package, 0x5e7b09c9u, value);
    } else {
        const char* const name = CodeAt<const char* NFS_THISCALL(void*)>(0x00739850u)(At<void*>(entry, 0xc));
        ::nfs::frontend::FormatPackageText(package, 0x5e7b09c9u,
            reinterpret_cast<const char*>(NFS_AT(singleStringFormat)), name);
    }
}

void CustomizeHudPartsScreen::BeginGaugeProbe() {
    auto* const fields = static_cast<volatile CustomizeHudPartsScreen*>(this);
    char name[0x40];
    fields->gaugeProbeIndex = 0;
    CodeAt<Format>(0x004647c0u)(name,
        reinterpret_cast<const char*>(NFS_AT(rdata_008A15D4)), 0);
    const int found = CodeAt<int(const char*, void*, void*, unsigned)>(0x00507dc0u)(
        name, CodeAddress<void*>(0x007aa3b0u), this, 0);
    const unsigned index = fields->gaugeProbeIndex;
    volatile auto& loaded = CustomHudTexturePacks::Instance().loaded;
    loaded[index] = found != 0;
}
void CustomizeHudPartsScreen::ShowHud() {
    auto* const fields = static_cast<volatile CustomizeHudPartsScreen*>(this);
    const char* const package = fields->parts.menu.base.packageName;
    ::nfs::frontend::FEPackage::SelectCurrentObjectScript(package, 0xdee8632bu, 0x5079c8f8u, true);
    FEObject::ShowTree(
        FEPackage::FindCurrentObjectByHash(fields->parts.menu.base.packageName, 0xdee8632bu));
}
}  // namespace nfs::frontend
