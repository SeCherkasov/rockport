#include "game/frontend/garage/state_storage.h"
#include "game/frontend/packages/fepackage.h"
#include "game/frontend/language/language_services.h"
#include "game/frontend/garage/carcustomizemanager.h"
#include "game/frontend/widgets/heat_meter_panel.h"
#include "game/frontend/garage/customizepaint.h"

#include "core/original.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {
void MarkSubtree(void*);
namespace {
using Word __attribute__((may_alias)) = unsigned;
template <class T> volatile T& At(void* base, unsigned offset) {
    return *reinterpret_cast<volatile T*>(reinterpret_cast<unsigned>(base) + offset);
}
template <class T> volatile T& Global(unsigned address) {
    return *reinterpret_cast<volatile T*>(address);
}
template <class Fn> Fn* Slot(void* object, unsigned offset) {
    void* const table = At<void*>(object, 0);
    return At<Fn*>(table, offset);
}
using Count = int NFS_THISCALL(void*, const void*);
using Plain = void NFS_THISCALL(void*);
using Part = void* NFS_THISCALL(void*);
}

void* NFS_THISCALL CustomizePaint::SelectedEntry(CustomizePaint* self) {
    void* const selected = static_cast<volatile CustomizePaint*>(self)->palette.selected;
    return At<void*>(selected, 0x18);
}

void* CustomizePaint::FindMarkedEntry() {
    const int count = CodeAt<Count>(0x0045d3a0u)(&palette.data, nullptr);
    for (int index = 0; index < count; ++index) {
        void* const datum = palette.DatumAt(index);
        void* const entry = At<void*>(datum, 0x18);
        const unsigned flags = At<Word>(entry, 0x20);
        if ((flags & 0xf0u) == 0x20u) {
            return At<void*>(datum, 0x18);
        }
    }
    return nullptr;
}

void* CustomizePaint::OptionForEntry(void* wanted) {
    return OptionForEntryArgument(wanted);
}

void* CustomizePaint::OptionForEntryArgument(void* const& wantedArgument) {
    const int count = CodeAt<Count>(0x0045d3a0u)(&palette.data, nullptr);
    for (int index = 0; index < count; ++index) {
        void* const datum = palette.DatumAt(index);
        const unsigned key = At<Word>(At<void*>(datum, 0x18), 0xc);
        void* const wanted = static_cast<void* const volatile&>(wantedArgument);
        if (key == At<Word>(wanted, 0xc)) {
            static_cast<volatile CustomizePaint*>(this)->option.selectedRecord =
                At<void*>(datum, 0x18);
            return &option;
        }
    }
    return nullptr;
}

int CustomizePaint::FilterOption(int id) {
    using Attribute = unsigned NFS_THISCALL(void*, unsigned, int);
    if (id != 0x29 && id != 0x2a) {
        return id;
    }
    if (static_cast<volatile CustomizePaint*>(this)->category != 0x303u) {
        void* const holder = NFS_OBJ(carCustomizationStorage, .manager.field_1c0);
        if (holder == nullptr) {
            return id;
        }
        void* const part = At<void*>(holder, 0xc);
        if (part == nullptr ||
            CodeAt<Attribute>(0x00747ae0u)(part, 0x6212682bu, 0) > 1u) {
            return id;
        }
    }
    return -1;
}

unsigned CustomizePaint::BrandHash(void* record) {
    auto* const fields = static_cast<volatile CustomizePaint*>(this);
    const unsigned category = fields->category;
    if (category != 0x301u) {
        return category == 0x303u ? 0xda27u : 0x03e871f1u;
    }
    switch (fields->brandOrLayer) {
    case 0: return 0x02daab07u;
    case 1: return 0x03437a52u;
    case 2: return 0x03797533u;
    default:
        return CodeAt<unsigned NFS_THISCALL(void*, unsigned, unsigned)>(0x00747ae0u)(
            record, 0xebb03e66u, 0);
    }
}

void CustomizePaint::Refresh() {
    auto* const fields = static_cast<volatile CustomizePaint*>(this);
    void* const garage = reinterpret_cast<void*>(NFS_AT(carCustomizationStorage));
    const auto hide = [fields](unsigned hash) {
        MarkSubtree(FEPackage::FindCurrentObjectByHash(fields->menu.base.packageName, hash));
    };
    const auto tell = [garage](void* part) {
        const unsigned record = At<Word>(part, 0xc);
        const unsigned code = At<Word>(part, 0x10);
        static_cast<CarCustomizeManager*>(garage)->PublishPart(code, reinterpret_cast<void*>(record));
    };
    const auto tellSelected = [this, garage](bool recordFirst) {
        void* const first = Slot<Part>(this, 0x14)(this);
        void* table;
        unsigned record;
        if (recordFirst) {
            record = At<Word>(first, 0xc);
            table = At<void*>(this, 0);
        } else {
            table = At<void*>(this, 0);
            record = At<Word>(first, 0xc);
        }
        void* const second = At<Part*>(table, 0x14)(this);
        const unsigned code = At<Word>(second, 0x10);
        static_cast<CarCustomizeManager*>(garage)->PublishPart(code, reinterpret_cast<void*>(record));
    };

    reinterpret_cast<HeatMeterPanel*>(viewer)->RefreshLabel();
    if (CodeAt<Count>(0x0045d3a0u)(&palette.data, nullptr) <= 0) {
        hide(0x8d1559a4u);
        hide(0x78008599u);
        hide(0xf2492598u);
        return;
    }
    Slot<Plain>(&palette, 8)(&palette);
    unsigned title = 0;
    switch (fields->brandOrLayer) {
    case 0:
        if (fields->category == 0x301u) {
            title = 0xb6763cdeu;
        } else {
            const int count = fields->layerCount;
            title = count == 2 ? 0x5198ba16u : count == 3 ? 0x5198ba17u : 0xd8ee1a80u;
        }
        break;
    case 1:
        if (fields->category == 0x301u) {
            title = 0x452b5481u;
        } else {
            const int count = fields->layerCount;
            title = count == 2 ? 0x5198be57u : count == 3 ? 0x5198be58u : 0u;
        }
        break;
    case 2:
        if (fields->category == 0x301u) {
            title = 0xb715070au;
        } else if (fields->layerCount == 3) {
            title = 0x5198c299u;
        }
        break;
    default:
        break;
    }
    ::nfs::frontend::language::SetObjectTextKey(const_cast<char*>(fields->menu.base.packageName), 0x78008599u, title);

    const unsigned category = fields->category;
    if (category == 0x301u) {
        tellSelected(false);
    } else if (category == 0x303u) {
        tellSelected(true);
        hide(0x2c526172u);
        ::nfs::frontend::language::SetObjectTextKey(const_cast<char*>(fields->menu.base.packageName),
                              0x78008599u, 0xb3100a3eu);
    } else {
        tell(NFS_OBJ(carCustomizationStorage, .manager.field_1c0));
        if (fields->layerCount == 1) {
            hide(0x2c526172u);
        }
        for (int layer = 0; layer < 3; ++layer) {
            if (layer < fields->layerCount) {
                PaintLayerEntry* const part = fields->layerEntries[layer];
                if (part != nullptr) {
                    tell(part);
                }
            }
        }
        tellSelected(false);
    }
    const unsigned shownCategory = fields->category;
    void* const shownPart = Slot<Part>(this, 0x14)(this);
    reinterpret_cast<HeatMeterPanel*>(viewer)->Update(
        shownPart, static_cast<int>(shownCategory), 0);
    void* const cursor = fields->palette.selected;
    const void* const node = cursor != nullptr
        ? reinterpret_cast<void*>(reinterpret_cast<unsigned>(cursor) + 4u) : nullptr;
    const int index = CodeAt<Count>(0x0045d3a0u)(&palette.data, node);
    const unsigned shown = At<Word>(fields->palette.selected, 0x1c);
    const int count = CodeAt<Count>(0x0045d3a0u)(&palette.data, nullptr);
    void* const part = Slot<Part>(this, 0x14)(this);
    reinterpret_cast<HeatMeterPanel*>(viewer)->PublishRecordState(
        part, shown, static_cast<unsigned>(index), static_cast<unsigned>(count));
}
}  // namespace nfs::frontend
