#include "core/original_data/shared/text_tokens.h"
#include "game/frontend/packages/fepackage.h"
#include "game/frontend/widgets/feobject.h"
#include "game/frontend/language/package_text.h"
#include "game/frontend/language/language_services.h"
#include "core/hook.h"
#include "game/text/game_language.h"
#include "game/frontend/widgets/heat_meter_panel.h"

#include "core/original.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {
namespace {
using Word __attribute__((may_alias)) = unsigned;
using Format = int(char*, int, const char*, ...);
using Print = int(const char*, unsigned, const char*, ...);
using SetField = void(void*, unsigned);
using FindTagged = void*(const char*, unsigned, unsigned);
using Give = void(const char*, unsigned, unsigned);

constexpr unsigned kStateGroup = 0xcffb7033u;

unsigned RecordState(void* record) {
    return *reinterpret_cast<const volatile Word*>(reinterpret_cast<unsigned>(record) + 0x20u);
}

void PointGroupAt(volatile HeatMeterPanel* panel, const char* package,
                  unsigned node, unsigned tag) {
    void* const group = FEPackage::FindCurrentObjectByHash(package, kStateGroup);
    FEObject::ShowTree(reinterpret_cast<FEObject*>(group));
    void* const selected = FEPackage::FindCurrentObjectByHash(
        panel->packageName, kStateGroup, FEObjectKind::Image);
    CodeAt<SetField>(0x00515b90u)(selected, node);
    if (CodeAt<FindTagged>(0x005249d0u)(panel->packageName, kStateGroup, tag) != nullptr) {
        ::nfs::frontend::FEPackage::SelectCurrentObjectScript(panel->packageName, kStateGroup, tag, 1u);
    }
}
}  // namespace

void HeatMeterPanel::RefreshLabel() {
    auto* const panel = static_cast<volatile HeatMeterPanel*>(this);
    const unsigned hash = panel->labelHash;
    char text[0x40];
    const char* const localized = ::nfs::frontend::language::LookupText(hash);
    const char* const format = reinterpret_cast<const char*>(NFS_AT(singleStringFormat));
    CodeAt<Format>(0x004647e0u)(text, 0x40, format, localized);
    const unsigned language = ::nfs::text::GameLanguage::Current();
    if (language != 2u && language != 0xdu && text[0] != 0) {
        signed char* at = reinterpret_cast<signed char*>(text);
        do {
            signed char letter = *at;
            if (letter >= 0x41 && letter <= 0x5a) {
                letter = static_cast<signed char>(letter | 0x20);
            }
            *at = letter;
            ++at;
        } while (*at != 0);
    }
    ::nfs::frontend::FormatPackageText(panel->packageName, 0xb71b576du, format, text);
}

void HeatMeterPanel::SelectRecordState(unsigned state) {
    auto* const panel = static_cast<volatile HeatMeterPanel*>(this);
    switch (state) {
        case 1u:
            ::nfs::frontend::FEPackage::SelectCurrentObjectScript(panel->packageName, kStateGroup, 0x0016a259u, 1u);
            return;
        case 2u:
            PointGroupAt(panel, panel->packageName, 0xf0574bb2u, 0x5079c8f8u);
            return;
        case 3u:
            PointGroupAt(panel, panel->packageName, kStateGroup, 0x0280164fu);
            return;
        default:
            return;
    }
}

int HeatMeterPanel::PublishRecordState(void* record, unsigned held,
                                      unsigned first, unsigned second) {
    return PublishRecordStateArguments(record, held, first, second);
}

int HeatMeterPanel::PublishRecordStateArguments(void* record, const unsigned& heldArgument,
                                               const unsigned& firstArgument,
                                               const unsigned& secondArgument) {
    auto* const panel = static_cast<volatile HeatMeterPanel*>(this);
    if (record != nullptr) {
        const unsigned high = RecordState(record) & 0xf0u;
        if (high == 0x10u || high == 0x20u) {
            void* const icon = FEPackage::FindCurrentObjectByHash(panel->packageName, 0xd0582febu);
            FEObject::ShowTree(reinterpret_cast<FEObject*>(icon));
            void* const selected = FEPackage::FindCurrentObjectByHash(
                panel->packageName, 0xd0582febu, FEObjectKind::Image);
            CodeAt<SetField>(0x00515b90u)(selected,
                                        high == 0x10u ? 0x696ae039u : 0x1a777e25u);
        } else {
            void* const icon = FEPackage::FindCurrentObjectByHash(panel->packageName, 0xd0582febu);
            FEObject::HideTree(reinterpret_cast<FEObject*>(icon));
        }

        const unsigned low = RecordState(record) & 0xfu;
        unsigned held = 0;
        if (low == 2u) {
            held = static_cast<const volatile unsigned&>(heldArgument);
        }
        if (low == 2u && held != 0u) {
            if (panel->heldStateEnabled != 0u) {
                const char* const package = panel->packageName;
                panel->heldStatePublished = 1u;
                CodeAt<Give>(0x00525220u)(package, 0xa6298e25u, held);
                ::nfs::frontend::FEPackage::SelectCurrentObjectScript(
                    panel->packageName, 0xebc3e6b7u, 0x5079c8f8u, 1u);
            }
            SelectRecordState(2u);
        } else {
            if (panel->heldStatePublished != 0u) {
                const char* const package = panel->packageName;
                panel->heldStatePublished = 0u;
                ::nfs::frontend::FEPackage::SelectCurrentObjectScript(package, 0xebc3e6b7u, 0x033113acu, 1u);
            }
            const unsigned current = RecordState(record);
            const char* const package = panel->packageName;
            if ((current & 0xfu) == 3u) {
                PointGroupAt(panel, package, kStateGroup, 0x0280164fu);
            } else {
                ::nfs::frontend::FEPackage::SelectCurrentObjectScript(package, kStateGroup, 0x0016a259u, 1u);
            }
        }
    }

    const unsigned first = static_cast<const volatile unsigned&>(firstArgument);
    const char* const firstPackage = panel->packageName;
    const char* const format = reinterpret_cast<const char*>(NFS_AT(rdata_0089C2BC, 0x14));
    ::nfs::frontend::FormatPackageText(firstPackage, 0x6f25a248u, format, first);
    const unsigned second = static_cast<const volatile unsigned&>(secondArgument);
    const char* const secondPackage = panel->packageName;
    return ::nfs::frontend::FormatPackageText(secondPackage, 0xb2037bdcu, format, second);
}
void NFS_THISCALL HeatMeterPanel::RefreshLabelStorage(HeatMeterPanel* panel) {
    panel->RefreshLabel();
}
void NFS_THISCALL HeatMeterPanel::SelectRecordStateStorage(HeatMeterPanel* panel, unsigned state) {
    const unsigned heldState = *static_cast<const volatile unsigned*>(&state);
    panel->SelectRecordState(heldState);
}
int NFS_THISCALL HeatMeterPanel::PublishRecordStateStorage(
    HeatMeterPanel* panel, void* record, unsigned held, unsigned first, unsigned second) {
    void* const heldRecord = *static_cast<void* const volatile*>(&record);
    return panel->PublishRecordStateArguments(heldRecord, held, first, second);
}
}  // namespace nfs::frontend

NFS_BIND_CODE(0x007a6770, nfs::frontend::HeatMeterPanel::RefreshLabelStorage);
NFS_DIAGNOSTIC_CODE(0x007a6770, nfs::frontend::HeatMeterPanel::RefreshLabelStorage);
NFS_BIND_CODE(0x007a67f0, nfs::frontend::HeatMeterPanel::SelectRecordStateStorage);
NFS_DIAGNOSTIC_CODE(0x007a67f0, nfs::frontend::HeatMeterPanel::SelectRecordStateStorage);
NFS_BIND_CODE(0x007a6a40, nfs::frontend::HeatMeterPanel::PublishRecordStateStorage);
NFS_DIAGNOSTIC_CODE(0x007a6a40, nfs::frontend::HeatMeterPanel::PublishRecordStateStorage);
