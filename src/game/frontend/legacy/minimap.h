#pragma once

#include <cstddef>

namespace nfs::frontend {

// Minimap, as its methods read it. Offsets are from the bodies at 0x005675D0,
// 0x005678A0, 0x00579900, 0x00579E00, 0x0057A110, 0x0057A280, 0x00594EA0,
// 0x0059DB50, 0x00567550, 0x0057A300, and construction at 0x0059D500.
// The HUD factory allocates 0x338 bytes; only this observed prefix is declared.
struct Minimap {
    struct __attribute__((may_alias)) ItemLink {
        ItemLink* next;
        ItemLink* previous;
    };
    // Hide the whole dynamic-item ring before releasing any of its nodes.
    unsigned __attribute__((noipa, force_align_arg_pointer)) ClearItemElements();
    static unsigned __attribute__((thiscall, noipa, force_align_arg_pointer))
        ClearItemElementsStorage(Minimap*);
    // The original player word becomes the F32 speed cell after tile placement.
    void __attribute__((noipa, force_align_arg_pointer))
    UpdateFrame(volatile unsigned& playerAndSpeed);
    void __attribute__((noipa, force_align_arg_pointer)) UpdateCopElements(void* const volatile& source);
    void __attribute__((noipa, force_align_arg_pointer)) UpdateRacerElements();
    void __attribute__((noipa, force_align_arg_pointer)) UpdateItemElements();
    // Write two map-space F32 pairs; a missing facing interface leaves the second alone.
    static void __attribute__((naked, noipa))
    ProjectVehicleVectors(void* positionPair, void* facingPair, void* vehicle);
    void __attribute__((noipa, force_align_arg_pointer)) UpdateSecondaryPlayerElement();
    void __attribute__((noipa, force_align_arg_pointer))
    UpdateGameplayElements(void* const volatile& viewer);
    void __attribute__((noipa, force_align_arg_pointer))
    PlaceGameplayElement(void* const volatile& object, void* record);
    void __attribute__((noipa, force_align_arg_pointer)) UpdateTrackArt();
    void __attribute__((noipa, force_align_arg_pointer))
    PlaceSourceElement(void* const volatile& target, void* source);
    void Destroy();
    static void __attribute__((thiscall, noipa, force_align_arg_pointer))
    DestroyStorage(void* storage);

    // Construction consumes and later reuses its original writable screen word.
    Minimap* __attribute__((noipa, force_align_arg_pointer))
    InitializeArt(volatile unsigned& screen);
    static Minimap* InitializeArtAt(void* storage, const char* screen);

    // One frame of four-tile placement; player denotes the actual incoming cell.
    void __attribute__((noipa, force_align_arg_pointer))
    PlaceTilesForPlayer(void* const volatile& player);

    unsigned char pad_0[0x18];
    unsigned field_18;
    unsigned field_1c;
    unsigned field_20;
    unsigned field_24;
    unsigned char pad_28[0x8];
    ItemLink itemElements;
    void* field_38;
    void* field_3c;
    void* field_40;
    void* field_44;
    void* field_48;
    unsigned char pad_4c[0x40];
    void* field_8c;
    void* field_90;
    void* field_94;
    void* field_98;
    float field_9c;
    float field_a0;
    unsigned field_a4;
    float field_a8;
    float field_ac;
    float field_b0;
    float field_b4;
    float field_b8;
    unsigned char pad_bc[0x4];
    int field_c0;
    int field_c4;
    void* field_c8;
    void* field_cc;
    unsigned char pad_d0[0x20];
    void* field_f0;
    unsigned char pad_f4[0x20];
    void* field_114;

private:
    void PublishOpposedTrackArt(unsigned nodeOffset);
    struct SourceArt;
    void ReadSourceArt(SourceArt&, void* source);
    void* ProjectSourceArt(SourceArt&, void* const volatile& target);
    void PublishSourceArt(SourceArt&, void* target);
    struct GameplayElement;
    void PrepareGameplayElement(GameplayElement&, void* record);
    void GateGameplayElement(GameplayElement&);
    struct GameplayElements;
    int GatherGameplayElements(GameplayElements&, void* const volatile& viewer);
    void PlaceGameplayElements(GameplayElements&, int count);
    void ClearUnusedGameplayElements(GameplayElements&);
    static void __attribute__((noipa, force_align_arg_pointer))
    ProjectVehicleVectorsFromIncoming(const volatile void* packet);
    struct RacerElements;
    void ChooseRacerElements(RacerElements&);
    void PlaceRacerElements(RacerElements&);
    void ClearUnusedRacerElements(RacerElements&);
    void UpdateItemElement(void* item, unsigned* direction);

    struct CopElements;
    bool BeginCopElements(void* const volatile& source);
    void SelectCopPair(void* entry, bool wide);
    void PlaceCopElement(CopElements&, void* entry, bool pair, bool wide);
    void ColorCopElement(CopElements&, void* entry);
    void WalkCopElements(CopElements&);
    void ClearUnusedCopElements(CopElements&);

    struct Frame;
    bool HasFrameWork();
    void ChooseFrameRotation();
    void ReadFrameMotion(Frame&);
    void PublishFrameTransform(Frame&);
    void UpdateFrameArt(Frame&);
    struct Destruction;
    static void ReleaseDestructionStage(void*);
    static void UnwindDestruction(void*);
    static void DestroyArtBody(void*);

    struct Construction;
    void InitializeArtPrefix(Construction&);
    void BindInitialTiles(Construction&);
    void* ResolveInitialArt(unsigned name, bool typed);
    void BindFixedArt();
    void BindPlayerArt(Construction&);
    void BindFinalArtAndOrigin(Construction&);
    static void ConstructArt(void*);
    static void ReleaseArtStage(void*);
    static void UnwindArt(void*);

    struct TilePlacement;
    void ChooseTileCells(TilePlacement&);
    void BindTileTextures(TilePlacement&);
    void WriteTileVectors(TilePlacement&);
    void WriteTileCorners(TilePlacement&);
    void PositionTileArt(TilePlacement&);
};

static_assert(offsetof(Minimap, field_18) == 0x18);
static_assert(offsetof(Minimap, field_1c) == 0x1c);
static_assert(offsetof(Minimap, field_20) == 0x20);
static_assert(offsetof(Minimap, field_24) == 0x24);
static_assert(sizeof(Minimap::ItemLink) == 8);
static_assert(offsetof(Minimap::ItemLink, next) == 0);
static_assert(offsetof(Minimap::ItemLink, previous) == 4);
static_assert(offsetof(Minimap, itemElements) == 0x30);
static_assert(offsetof(Minimap, field_38) == 0x38);
static_assert(offsetof(Minimap, field_3c) == 0x3c);
static_assert(offsetof(Minimap, field_40) == 0x40);
static_assert(offsetof(Minimap, field_44) == 0x44);
static_assert(offsetof(Minimap, field_48) == 0x48);
static_assert(offsetof(Minimap, field_8c) == 0x8c);
static_assert(offsetof(Minimap, field_90) == 0x90);
static_assert(offsetof(Minimap, field_94) == 0x94);
static_assert(offsetof(Minimap, field_98) == 0x98);
static_assert(offsetof(Minimap, field_9c) == 0x9c);
static_assert(offsetof(Minimap, field_a0) == 0xa0);
static_assert(offsetof(Minimap, field_a4) == 0xa4);
static_assert(offsetof(Minimap, field_a8) == 0xa8);
static_assert(offsetof(Minimap, field_ac) == 0xac);
static_assert(offsetof(Minimap, field_b0) == 0xb0);
static_assert(offsetof(Minimap, field_b4) == 0xb4);
static_assert(offsetof(Minimap, field_b8) == 0xb8);
static_assert(offsetof(Minimap, field_c0) == 0xc0);
static_assert(offsetof(Minimap, field_c4) == 0xc4);
static_assert(offsetof(Minimap, field_c8) == 0xc8);
static_assert(offsetof(Minimap, field_cc) == 0xcc);
static_assert(offsetof(Minimap, field_f0) == 0xf0);
static_assert(offsetof(Minimap, field_114) == 0x114);

}  // namespace nfs::frontend
