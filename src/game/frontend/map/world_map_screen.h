#pragma once
#include <cstddef>
#include "core/original.h"
#include "game/frontend/screens/uiwidgetmenu.h"

namespace nfs::frontend {
// Allocation570D80 proves the full 0x178-byte screen. Widgets/track info are
// borrowed; the icon ring and map streamer have separate native cleanup credits.
struct __attribute__((may_alias)) WorldMapScreen {
    UIWidgetMenu menu;
    void* legendMenu;
    float panInputX;
    float panInputY;
    unsigned unk_130;
    float cursorX;
    float cursorY;
    const void* trackInfo;
    void* mapWidget;
    float originX;
    float originY;
    float width;
    float height;
    unsigned char* iconHead;
    unsigned char* iconTail;
    void* selectedIcon;
    unsigned char* streamer;
    int category;
    int zoomLevel;
    int raceType;
    unsigned char placing;
    unsigned char gpsWasDisabled;
    unsigned char dragging;
    unsigned char unk_173;
    float selectionRadius;

    WorldMapScreen* Initialize(void* setup);
    void Destroy();
    WorldMapScreen* Delete(const volatile unsigned& flags);
    static WorldMapScreen* Create(void* const volatile& setup);
    void Setup();
    void AddIcons(unsigned kind);
    void AddIconsBorrowed(const volatile unsigned& kind);
    void ShowLocations();
    void ShowEvents();
    void ShowPursuit();
    void __attribute__((noipa, force_align_arg_pointer)) AddRoadBlocks();
    void __attribute__((noipa, force_align_arg_pointer)) PanToPlayer();
    void __attribute__((noipa, force_align_arg_pointer)) RecentreTrackMap();
    // Scalar packet views retain the original mutable incoming homes.
    void __attribute__((noipa, force_align_arg_pointer)) DragMarker(volatile float* steps);
    unsigned char __attribute__((noipa, force_align_arg_pointer)) FindNearestMarker();
    void __attribute__((noipa, force_align_arg_pointer)) PanToCursor(volatile float& zoom);
    void __attribute__((noipa, force_align_arg_pointer)) UpdateMarkerPlacement(volatile unsigned& quietOrScale);
    void PublishPrompts();
    static void NFS_THISCALL ReleaseChildren(WorldMapScreen* self);
    void HandleMessage(unsigned key, void* second, void* third, void* fourth);
private:
    void PlaceMarkerFromMap(unsigned char* source, volatile unsigned& scaleCell);
    void UpdateHeldMarker();
    void ChangeMarkerNote(void* owner, unsigned key);
    static void PublishAndSnapPan(unsigned char* cubic, const float* desired);
    struct RoadBlockMarker;
    static void ProjectRoadBlock(WorldMapScreen*, const unsigned*, const unsigned*, RoadBlockMarker&);
    static void* FindRoadBlockObject(const char*, unsigned);
    static void ConstructRoadBlock(void*);
    static void __attribute__((noipa, force_align_arg_pointer,
                              optimize("no-omit-frame-pointer"))) ReleaseRoadBlock(void*);
    void LinkRoadBlock(void*);
    void NotifyChildrenForRelease();
    void DestroyReleasedChildren();
    void MarkMenuChildrenForReset();
    void BindMapWidgets();
    void* ConstructMapStreamer();
    void FillInitialCategory(void* race);
    void ApplyInitialZoom();
    enum class Credit { None, Menu, Icons };
    struct Lifetime;
    struct Allocation;
    static void ConstructBody(void*);
    static void DestroyBody(void*);
    static void ReleaseStage(void*);
    static void AllocateBody(void*);
    static void ReleaseAllocation(void*);
};
static_assert(sizeof(WorldMapScreen)==0x178);
static_assert(offsetof(WorldMapScreen,legendMenu)==0x124);
static_assert(offsetof(WorldMapScreen,mapWidget)==0x140);
static_assert(offsetof(WorldMapScreen,iconHead)==0x154);
static_assert(offsetof(WorldMapScreen,streamer)==0x160);
static_assert(offsetof(WorldMapScreen,placing)==0x170);
static_assert(offsetof(WorldMapScreen,selectionRadius)==0x174);
} // namespace nfs::frontend
