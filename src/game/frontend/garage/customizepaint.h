#pragma once

#include <cstddef>
#include "core/original.h"
#include "game/frontend/screens/icon_scroller_menu.h"
#include "game/frontend/widgets/array_scroller.h"
#include "game/frontend/widgets/icon_panel_item.h"
#include "game/frontend/garage/selectable_part_record.h"
#include "game/frontend/garage/customize_part_option.h"

namespace nfs::frontend {
void NFS_THISCALL HandleShowcaseSlots_7c0530(void*, unsigned, void*, void*, void*);
void NFS_THISCALL Step_7bdc60(void*, int);
void* NFS_THISCALL Select_7a6f70(void*, void*);

// The observed selectable-part prefix. Construction deliberately leaves the
// links and padding alone; its providers retain their own cleanup policies.
using PaintLayerEntry = SelectablePartRecord;
static_assert(sizeof(PaintLayerEntry) == 0x2c);

// Observed allocation; the lower palette builder is owned by this screen.
struct __attribute__((may_alias)) CustomizePaint {
    union {
        IconScrollerMenu menu;
        struct {
            unsigned char pad_0[0x10];
            char* field_10;
            unsigned char pad_14[0x134];
        };
    };
    union { unsigned category; int field_148; };
    union { unsigned subcategory; unsigned field_14c; };
    unsigned unk_150;
    union {
        unsigned char viewer[0x68];
        struct { unsigned char unk_154[8]; unsigned captionHash; };
    };
    union { int brandOrLayer; unsigned brandOrLayerWord; int field_1bc; };
    int rememberedPositions[3];
    CustomizePartOption option;
    ArrayScroller palette;
    PaintLayerEntry* layerEntries[3];
    union { int layerCount; unsigned layerCountWord; };

    static CustomizePaint* Create(void* const& setup);
    CustomizePaint* Initialize(void* setup);
    void Destroy();
    void Setup();
    void Refresh();
    void HandleMessage(unsigned message, void* second, void* third, void* fourth);
    void RebuildLayerEntries();
    void StepLayer(int direction);
    void ReleaseLayerEntries();
    static void* NFS_THISCALL SelectedEntry(CustomizePaint*);
    void* FindMarkedEntry();
    void* OptionForEntry(void* wanted);
    int FilterOption(int id);
    unsigned BrandHash(void* record);
    void SetupRimPaint();

    // Builds the palette rows and returns the physical provider's raw EAX.
    unsigned BuildPalette(unsigned category);

private:
    struct PaletteBuild;
    static void PopulatePalette(void* payload);
    static void ReleasePalettePart(void* payload);
    static void ReleasePalette(void* payload);
    unsigned BuildPaletteArgument(const unsigned& category);
    void HandleMessageArguments(const unsigned& message, void*& second, void*& third,
                                void* const& fourth);
    void StepLayerArgument(const int& direction);
    void* OptionForEntryArgument(void* const& wanted);
    volatile int& RememberedPalettePosition();
    void* PalettePartForCategory(unsigned category);
    void AppendPaletteRows(void* chosen, unsigned brand,
                           PaletteBuild& build);
    void RestorePalettePosition(int pending);
    friend void NFS_THISCALL HandleShowcaseSlots_7c0530(void*, unsigned, void*, void*, void*);
    friend void NFS_THISCALL Step_7bdc60(void*, int);
    friend void* NFS_THISCALL Select_7a6f70(void*, void*);
    friend unsigned NFS_THISCALL Fill_7b8040(void*, unsigned);
};
static_assert(sizeof(CustomizePaint) == 0x2e4);
static_assert(offsetof(CustomizePaint, category) == 0x148);
static_assert(offsetof(CustomizePaint, viewer) == 0x154);
static_assert(offsetof(CustomizePaint, captionHash) == 0x15c);
static_assert(offsetof(CustomizePaint, brandOrLayer) == 0x1bc);
static_assert(offsetof(CustomizePaint, option) == 0x1cc);
static_assert(offsetof(CustomizePaint, palette) == 0x220);
static_assert(offsetof(CustomizePaint, layerEntries) == 0x2d4);
static_assert(offsetof(CustomizePaint, layerCount) == 0x2e0);
}  // namespace nfs::frontend
