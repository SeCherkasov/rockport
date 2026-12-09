#include "game/frontend/garage/state_storage.h"
#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/frontend/packages/fepackage.h"
#include "game/frontend/screens/screen_event_post.h"
#include "game/frontend/widgets/array_scroller.h"
#include "game/frontend/garage/car_render_record_index.h"
#include "game/frontend/widgets/feobject.h"
#include "game/memory/runtime_memory.h"
#include "game/frontend/garage/customizepaint.h"
#include "game/frontend/garage/carcustomizemanager.h"

#include <bit>
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "platform/runtime_cleanup.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include "core/original_data/unreferenced/objects.h"

namespace nfs::frontend {
void MarkSubtree(void*);
void SetTagged_515bb0(void*, unsigned);
unsigned NFS_THISCALL BrandHash_7a6fd0(void*, void*);
void* NFS_THISCALL Link_5881f0(void*, void*);
void* NFS_THISCALL RecordAt_56f100(void*, unsigned char);
void* NFS_THISCALL ElementForIndex_56f250(void*, unsigned, unsigned);
}
namespace nfs::str {
unsigned Hash(const char*);
unsigned HashFormatted(const char*, ...);
}

namespace nfs::frontend {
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
using Plain = void NFS_THISCALL(void*);
using Part = void* NFS_THISCALL(void*);
using DeleteEntryFn = void* NFS_THISCALL(void*, unsigned);
using Position = unsigned NFS_THISCALL(const void*, const void*);

void* RecordForCode(unsigned code) {
    PaintLayerEntry key;
    key.Initialize(nullptr, code, 0);
    SelectedPartNode* const found = CarCustomizeManager::Instance()->FindPartBySlot(&key);
    static_cast<volatile PaintLayerEntry*>(&key)->table = NFS_AT(rdata_008B7518);
    if (found != nullptr) {
        return static_cast<volatile SelectablePartRecord*>(
            static_cast<volatile SelectedPartNode*>(found)->record)->record;
    }
    void* const garage = NFS_OBJ(carCustomizationStorage, .manager.field_4);
    void* const table = reinterpret_cast<void*>(
        reinterpret_cast<unsigned>(At<void*>(NFS_OBJ(bss_0091CF90, .field_00), 0x10)) + 0x414u);
    const unsigned char which = At<unsigned char>(garage, 0x10);
    void* const record = RecordAt_56f100(table, which);
    const unsigned resolved = FindCarRenderRecordIndex(
        NFS_OBJ(carCustomizationStorage, .manager.field_4));
    return ElementForIndex_56f250(record, resolved, code);
}

struct RowConstruction {
    CustomizePaint* screen;
    int index;
    void* volatile block = nullptr;
    void* result = nullptr;
    volatile bool armed = false;
};
void ReleaseRow(void* payload) {
    auto& state = *static_cast<RowConstruction*>(payload);
    if (state.armed) {
        state.armed = false;
        ::nfs::memory::runtime::Release(state.block);
    }
}
void ConstructRow(void* payload) {
    auto& state = *static_cast<RowConstruction*>(payload);
    state.block = ::nfs::memory::runtime::Allocate(0x14);
    void* const block = state.block;
    state.armed = true;
    if (block != nullptr) {
        const char* const package = static_cast<volatile CustomizePaint*>(state.screen)->menu.base.packageName;
        const unsigned hash = str::HashFormatted(
            reinterpret_cast<const char*>(NFS_AT(rdata_008B7D74)), state.index);
        void* const image = FEPackage::FindCurrentObjectByHash(package, hash, FEObjectKind::Image);
        state.result = CodeAt<void* NFS_THISCALL(void*, void*)>(0x00588100u)(block, image);
    }
    state.armed = false;
}

struct Replacement {
    CustomizePaint* screen;
    void* volatile block = nullptr;
    void* result = nullptr;
    unsigned index = 0;
    volatile bool armed = false;
};
void ReleaseReplacement(void* payload) {
    auto& state = *static_cast<Replacement*>(payload);
    if (state.armed) {
        state.armed = false;
        ::nfs::memory::runtime::Release(state.block);
    }
}
void ConstructReplacement(void* payload) {
    auto& state = *static_cast<Replacement*>(payload);
    state.block = ::nfs::memory::runtime::Allocate(0x2c);
    void* const block = state.block;
    state.armed = true;
    if (block != nullptr) {
        void* const selected = Slot<Part>(state.screen, 0x14)(state.screen);
        state.result = static_cast<SelectablePartRecord*>(block)->CopyFrom(
            static_cast<const SelectablePartRecord*>(selected));
    }
    state.index = static_cast<volatile CustomizePaint*>(state.screen)->brandOrLayerWord;
    state.armed = false;
}

PaintLayerEntry* volatile& LayerAt(CustomizePaint* self, unsigned index) {
    return At<PaintLayerEntry*>(self, 0x2d4u + index * 4u);
}
}


volatile int& CustomizePaint::RememberedPalettePosition() {
    auto* const fields = static_cast<volatile CustomizePaint*>(this);
    const int selectedBrand = fields->brandOrLayer;
    if (selectedBrand == -1) {
        return fields->brandOrLayer;
    }
    return fields->rememberedPositions[selectedBrand];
}

void* CustomizePaint::PalettePartForCategory(unsigned category) {
    auto* const fields = static_cast<volatile CustomizePaint*>(this);
    if (category >= 0x4fu && category <= 0x51u) {
        const unsigned index = category - 0x4fu;
        void* const record =
            ::nfs::OpaqueAt<void* const>(NFS_AT(bss_009B9E3C))[index];
        if (record != nullptr && fields->layerEntries[index] == nullptr) {
            void* const part = At<void*>(record, 0xc);
            if (part != nullptr) return part;
        }
    }
    return CarCustomizeManager::InstalledPart(category);
}

struct CustomizePaint::PaletteBuild {
    CustomizePaint* screen;
    unsigned category;
    void* chosen;
    unsigned brand;
    SelectablePartList list;
    void* volatile item = nullptr;
    volatile bool itemArmed = false;
    volatile bool listArmed = true;
    unsigned result = 0;
};

void CustomizePaint::ReleasePalettePart(void* payload) {
    auto& build = *static_cast<PaletteBuild*>(payload);
    if (build.itemArmed) {
        build.itemArmed = false;
        ::nfs::memory::runtime::Release(build.item);
    } else {
        build.listArmed = false;
        build.list.Clear();
    }
}

void CustomizePaint::ReleasePalette(void* payload) {
    auto& build = *static_cast<PaletteBuild*>(payload);
    if (build.itemArmed || build.listArmed)
        platform::RunWithRuntimeCleanup(ReleasePalettePart, ReleasePalette, payload);
}

void CustomizePaint::AppendPaletteRows(void* chosen,
                                       unsigned brand,
                                       PaletteBuild& build) {
    using UintFn = unsigned NFS_THISCALL(void*, unsigned, int);
    using RowFn = void* NFS_THISCALL(void*, int);
    using HashFn = unsigned(const char*);
    using ColorFn = void(void*, unsigned);
    using DeleteFn = void NFS_THISCALL(void*, int);
    using ItemFn = void NFS_THISCALL(void*, unsigned, int);
    auto& list = build.list;
    auto* const head = static_cast<volatile SelectablePartLink*>(&list.head);
    auto* const scroller = &palette;
    auto* const fields = static_cast<volatile CustomizePaint*>(this);
    const auto channel = [](void* part, unsigned name) {
        return static_cast<unsigned char>(::nfs::CodeAt<UintFn>(0x00747ac0u)(
            part, ::nfs::Named<HashFn>(&::nfs::str::Hash)(
                      reinterpret_cast<const char*>(name)),
            0));
    };
    int row = 0;
    SelectablePartLink* link = head->next;
    while (link != &list.head) {
        SelectablePartRecord* const candidate = SelectablePartLink::Record(link);
        const unsigned candidateBrand = ::nfs::CodeAt<UintFn>(0x00747ae0u)(
            At<void*>(candidate, 0xc), 0xebb03e66u, 0);
        SelectablePartLink* const again = head->next;
        if (candidateBrand != brand) {
            again->Unlink();
            void* const dead =
                ::nfs::Opaque(reinterpret_cast<void*>(reinterpret_cast<unsigned>(again) - 4u));
            if (dead != nullptr) {
                Slot<DeleteFn>(dead, 0x0)(dead, 1);
            }
            link = head->next;
            continue;
        }
        void* const part = static_cast<volatile SelectablePartRecord*>(
            SelectablePartLink::Record(again))->record;
        const int kind =
            static_cast<signed char>(At<unsigned char>(part, 0x5) >> 5);
        const unsigned swatch = CarCustomizeManager::Instance()->PartCaptionHash(
            fields->category, kind);
        unsigned char* item = static_cast<unsigned char*>(
            ::nfs::memory::runtime::Allocate(0x20u));
        build.item = item;
        build.itemArmed = true;
        if (item != nullptr) {
            SelectablePartLink* const taken = head->next;
            taken->Unlink();
            ::nfs::CodeAt<ItemFn>(0x005881c0u)(item, 0xc6afdd7eu, 0);
            At<unsigned>(item, 0x0) = NFS_AT(rdata_008B7518, 0x68);
            At<void*>(item, 0x18) = reinterpret_cast<unsigned char*>(taken) - 4;
            At<unsigned>(item, 0x1c) = swatch;
        }
        item = ::nfs::Opaque(item);
        volatile int& remembered = RememberedPalettePosition();
        const int previousPosition = remembered;
        build.itemArmed = false;
        if (previousPosition == -1 &&
            chosen == At<void*>(At<void*>(item, 0x18), 0xc)) {
            remembered = row;
        }
        scroller->AppendDatum(item);
        void* const shown = ::nfs::CodeAt<RowFn>(0x00588220u)(scroller, row);
        if (shown != nullptr) {
            const unsigned char red = channel(
                At<void*>(At<void*>(item, 0x18), 0xc), NFS_AT(rdata_008A15D0));
            const unsigned char green = channel(
                At<void*>(At<void*>(item, 0x18), 0xc), NFS_AT(rdata_008A15C8));
            const unsigned char blue = channel(
                At<void*>(At<void*>(item, 0x18), 0xc), NFS_AT(rdata_008A15C0));
            ::nfs::frontend::FEObject::PublishPackedColor(
                reinterpret_cast<::nfs::frontend::FEObject*>(At<void*>(shown, 0xc)),
                0xff000000u | unsigned{red} << 16 | unsigned{green} << 8 |
                    blue);
        }
        ++row;
        link = head->next;
    }
}

void CustomizePaint::RestorePalettePosition(int pending) {
    auto* const scroller = &palette;
    volatile int& remembered = RememberedPalettePosition();
    if (pending != 0) {
        remembered = pending - 1;
        scroller->ScrollToIndex(Global<int>(NFS_AT(bss_009B9E84)) - 1);
        Global<int>(NFS_AT(bss_009B9E84)) = 0;
    } else {
        if (remembered == -1) {
            remembered = 0;
        }
        scroller->ScrollToIndex(remembered);
    }
}

void CustomizePaint::PopulatePalette(void* payload) {
    auto& build = *static_cast<PaletteBuild*>(payload);
    SelectablePartList* candidates = &build.list;
    CarCustomizeManager::Instance()->CollectSelectableParts(build.category, candidates, 0);
    build.screen->AppendPaletteRows(build.chosen, build.brand, build);
    build.screen->RestorePalettePosition(Global<int>(NFS_AT(bss_009B9E84)));
    Slot<Plain>(build.screen, 0xc)(build.screen);
    build.listArmed = false;
    build.result = reinterpret_cast<unsigned>(build.list.Clear());
}

unsigned CustomizePaint::BuildPalette(unsigned category) {
    return BuildPaletteArgument(category);
}

unsigned CustomizePaint::BuildPaletteArgument(const unsigned& categoryArgument) {
    using BrandFn = unsigned NFS_THISCALL(void*, void*);
    auto* const scroller = &palette;
    auto* const fields = static_cast<volatile CustomizePaint*>(this);
    scroller->ClearData();
    const unsigned category = static_cast<const volatile unsigned&>(categoryArgument);
    void* const chosen = PalettePartForCategory(category);
    const unsigned brand = ::nfs::Named<BrandFn>(
        &::nfs::frontend::BrandHash_7a6fd0)(this, chosen);
    if (fields->brandOrLayer == -1) {
        fields->brandOrLayer = brand == 0x03437a52u   ? 1
                               : brand == 0x03797533u ? 2
                                                      : 0;
    }

    PaletteBuild build{this, category, chosen, brand};
    build.list.Initialize();
    platform::RunWithRuntimeCleanup(PopulatePalette, ReleasePalette, &build);
    return build.result;
}

unsigned NFS_THISCALL Fill_7b8040(void* self, unsigned category) {
    return static_cast<CustomizePaint*>(self)->BuildPaletteArgument(category);
}

NFS_BIND_CODE(0x007b8040, nfs::frontend::Fill_7b8040);
NFS_DIAGNOSTIC_CODE(0x007b8040, nfs::frontend::Fill_7b8040);

void CustomizePaint::SetupRimPaint() {
    auto* const fields = static_cast<volatile CustomizePaint*>(this);
    MarkSubtree(FEPackage::FindCurrentObjectByHash(fields->menu.base.packageName, 0x2c3cc2d3u));
    MarkSubtree(FEPackage::FindCurrentObjectByHash(fields->menu.base.packageName, 0x53639a10u));
    BuildPalette(0x4e);
}

void CustomizePaint::Setup() {
    auto* const fields = static_cast<volatile CustomizePaint*>(this);
    SetTagged_515bb0(FEPackage::FindCurrentObjectByHash(
        fields->menu.base.packageName, 0x091c4a50u, FEObjectKind::Image), 0x5bc);
    SetTagged_515bb0(FEPackage::FindCurrentObjectByHash(
        fields->menu.base.packageName, 0x2d145be3u, FEObjectKind::Image), 0x682);
    for (int index = 1; index <= 0x50; ++index) {
        RowConstruction state{this, index};
        platform::RunWithRuntimeCleanup(ConstructRow, ReleaseRow, &state);
        Link_5881f0(&palette, state.result);
    }
    fields->rememberedPositions[0] = -1;
    fields->rememberedPositions[1] = -1;
    fields->rememberedPositions[2] = -1;
    const int remembered = Global<int>(NFS_AT(data_00905E38));
    if (remembered != -1) {
        fields->brandOrLayer = remembered;
    }
    const unsigned category = fields->category;
    if (category == 0x301u) {
        ScreenEventQueue::QueueWithDefaultCommand(
            reinterpret_cast<const ScreenPackageStack*>(NFS_OBJ(publishedFrontendController)), 0x1a7240f3u,
            fields->menu.base.packageName, 0);
        fields->captionHash = 0x055da70cu;
        BuildPalette(0x4c);
    } else if (category == 0x303u) {
        fields->captionHash = 0xe126ff53u;
        MarkSubtree(FEPackage::FindCurrentObjectByHash(fields->menu.base.packageName, 0x2c3cc2d3u));
        MarkSubtree(FEPackage::FindCurrentObjectByHash(fields->menu.base.packageName, 0x53639a10u));
        BuildPalette(0x4e);
    } else if (category >= 0x402u && category <= 0x409u) {
        fields->captionHash = 0xd8ee1a80u;
        RebuildLayerEntries();
    }
    Global<int>(NFS_AT(data_00905E38)) = -1;
    void* const table = At<void*>(this, 0);
    fields->menu.scroller.rebuilt = 1;
    At<Plain*>(table, 0xc)(this);
}

void CustomizePaint::RebuildLayerEntries() {
    using Attribute = int NFS_THISCALL(void*, unsigned, int);
    auto* const fields = static_cast<volatile CustomizePaint*>(this);
    unsigned code = 0x4f;
    const int pending = Global<int>(NFS_AT(data_00905E38));
    if (pending != -1) {
        if (pending == 0) code = 0x4f;
        else if (pending == 1) code = 0x50;
        else if (pending == 2) code = 0x51;
        Global<int>(NFS_AT(data_00905E38)) = -1;
    }
    BuildPalette(code);
    void* const owner = At<void*>(NFS_OBJ(carCustomizationStorage, .manager.field_1c0), 0xc);
    const int count = CodeAt<Attribute>(0x00747ae0u)(owner, 0x6212682bu, 0);
    fields->layerCount = count;
    if (count > 1) {
        ScreenEventQueue::QueueWithDefaultCommand(
            reinterpret_cast<const ScreenPackageStack*>(NFS_OBJ(publishedFrontendController)), 0x1a7240f3u,
            fields->menu.base.packageName, 0);
    } else {
        MarkSubtree(FEPackage::FindCurrentObjectByHash(fields->menu.base.packageName, 0x2c3cc2d3u));
        MarkSubtree(FEPackage::FindCurrentObjectByHash(fields->menu.base.packageName, 0x53639a10u));
    }
    for (unsigned index = 0; index < 3; ++index) {
        auto& staged = Global<PaintLayerEntry*>(NFS_AT(bss_009B9E3C) + index * 4u);
        if (staged != nullptr) {
            fields->layerEntries[index] = staged;
            staged = nullptr;
            continue;
        }
        const unsigned slotCode = 0x4fu + index;
        void* const record = RecordForCode(slotCode);
        if (record == nullptr) {
            fields->layerEntries[index] = nullptr;
            continue;
        }
        auto* const entry = static_cast<PaintLayerEntry*>(::nfs::memory::runtime::Allocate(0x2c));
        if (entry == nullptr) {
            fields->layerEntries[index] = nullptr;
            continue;
        }
        const unsigned kind = At<unsigned char>(record, 5) >> 5;
        entry->Initialize(record, slotCode, kind);
        fields->layerEntries[index] = entry;
    }
}

void CustomizePaint::ReleaseLayerEntries() {
    auto* const fields = static_cast<volatile CustomizePaint*>(this);
    void* const garage = reinterpret_cast<void*>(NFS_AT(carCustomizationStorage));
    void* const current = NFS_OBJ(carCustomizationStorage, .manager.field_1c0);
    static_cast<CarCustomizeManager*>(garage)->ReplacePendingPart(
        reinterpret_cast<SelectablePartRecord*>(current));
    for (int index = 0; index < 3; ++index) {
        if (index < fields->layerCount) {
            PaintLayerEntry* const child = fields->layerEntries[index];
            if (child != nullptr) {
                static_cast<CarCustomizeManager*>(garage)->ReplacePendingPart(
                    reinterpret_cast<SelectablePartRecord*>(child));
            }
        }
        PaintLayerEntry* const owned = fields->layerEntries[index];
        if (owned != nullptr) {
            Slot<DeleteEntryFn>(owned, 0)(owned, 1);
        }
        fields->layerEntries[index] = nullptr;
        Global<void*>(NFS_AT(bss_009B9E3C) + static_cast<unsigned>(index) * 4u) = nullptr;
    }
}

void CustomizePaint::StepLayer(int direction) {
    StepLayerArgument(direction);
}

void CustomizePaint::StepLayerArgument(const int& directionArgument) {
    auto* const fields = static_cast<volatile CustomizePaint*>(this);
    const unsigned category = fields->category;
    int last;
    if (category == 0x301u) {
        last = 2;
    } else if (category == 0x303u) {
        return;
    } else {
        last = std::bit_cast<int>(fields->layerCountWord - 1u);
        if (last != 0) {
            const unsigned oldIndex = fields->brandOrLayerWord;
            void* const table = At<void*>(this, 0);
            void* const old = LayerAt(this, oldIndex);
            if (At<Part*>(table, 0x14)(this) != old) {
                if (old != nullptr) {
                    Slot<DeleteEntryFn>(old, 0)(old, 1);
                }
                Replacement state{this};
                platform::RunWithRuntimeCleanup(ConstructReplacement, ReleaseReplacement, &state);
                LayerAt(this, state.index) = static_cast<PaintLayerEntry*>(state.result);
            }
        }
    }
    const int direction = static_cast<const volatile int&>(directionArgument);
    int index = fields->brandOrLayer;
    if (direction == -1) {
        index = std::bit_cast<int>(static_cast<unsigned>(index) - 1u);
        if (index < 0) index = last;
    } else if (direction == 1) {
        index = std::bit_cast<int>(static_cast<unsigned>(index) + 1u);
        if (index > last) index = 0;
    }
    if (index == fields->brandOrLayer) {
        return;
    }
    void* const head = fields->palette.selected;
    const void* const node = head != nullptr
        ? reinterpret_cast<void*>(reinterpret_cast<unsigned>(head) + 4u) : nullptr;
    const unsigned position = CodeAt<Position>(0x0045d3a0u)(&palette.data, node);
    At<Word>(this, 0x1c0u + fields->brandOrLayerWord * 4u) = position - 1u;
    const unsigned now = fields->category;
    fields->brandOrLayer = index;
    unsigned code;
    if (now == 0x301u || now == 0x303u) {
        void* const answer = Slot<Part>(this, 0x14)(this);
        code = At<Word>(answer, 0x10);
    } else {
        code = static_cast<unsigned>(index) + 0x4fu;
    }
    BuildPalette(code);
    Slot<Plain>(this, 0xc)(this);
}
}  // namespace nfs::frontend
