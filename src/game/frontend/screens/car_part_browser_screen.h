#pragma once

#include <cstddef>
#include "game/frontend/screens/base_screen.h"

namespace nfs::frontend {

struct __attribute__((may_alias)) BrowserNode {
    BrowserNode* next;
    BrowserNode* previous;
    union { unsigned carHandle; void* part; };
};

struct __attribute__((may_alias)) BrowserRing {
    BrowserNode* first;
    BrowserNode* last;
};

struct __attribute__((may_alias)) BrowserLabelRow {
    BrowserNode* next;
    BrowserNode* previous;
    char text[0x40];
    unsigned id;
};

// The car/part browser owns its six ring heads. The pooled part-node cleanup
// and the other rings retain their distinct external cleanup policies.
struct __attribute__((may_alias)) CarPartBrowserScreen {
    union {
        BaseScreen base;
        struct {
            unsigned char unk_0[0x10];
            void* field_10;
            unsigned char unk_14[0x18];
        };
    };
    BrowserRing cars;
    union { BrowserNode* currentCar; void* field_34; };
    BrowserRing carOptions;
    union { BrowserNode* currentCarOption; void* field_40; };
    BrowserRing lookupOptions;
    union { BrowserNode* currentLookupOption; void* field_4c; };
    union {
        BrowserRing partOptions;
        struct { void* field_50; void* field_54; };
    };
    union { BrowserNode* currentPartOption; void* field_58; };
    BrowserRing unk_5c;
    unsigned unk_64;
    BrowserRing parts;
    union { BrowserNode* currentPart; void* field_70; };
    union { void* customizationRecord; void* field_74; };
    union { unsigned char hadCustomization; unsigned char field_78; };
    unsigned char unk_79[3];
    int scrollStep;

    static CarPartBrowserScreen* Create(void* const& setupArgument);
    CarPartBrowserScreen* Initialize(void* setup);
    void Destroy();
    void BuildFilterLists();
    void RebuildPartList();
    void RefreshPartInfo();
    void RefreshCar();
    void PreviewPart();
    void ApplyPart();
    void HandleMessage(unsigned message, void* data);
    static void NFS_THISCALL RouteMessage(CarPartBrowserScreen*, unsigned message, void* data, unsigned, unsigned);

private:
    void ApplySelectedPart(bool persist);
    void Scroll(unsigned key, bool forward);
    void Rotate(BrowserRing& ring, BrowserNode* volatile& cursor, bool forward);
};

static_assert(sizeof(BrowserNode) == 0xc);
static_assert(sizeof(BrowserRing) == 8);
static_assert(sizeof(BrowserLabelRow) == 0x4c);
static_assert(offsetof(BrowserLabelRow, text) == 8);
static_assert(offsetof(BrowserLabelRow, id) == 0x48);
static_assert(sizeof(CarPartBrowserScreen) == 0x80);
static_assert(offsetof(CarPartBrowserScreen, cars) == 0x2c);
static_assert(offsetof(CarPartBrowserScreen, currentCar) == 0x34);
static_assert(offsetof(CarPartBrowserScreen, carOptions) == 0x38);
static_assert(offsetof(CarPartBrowserScreen, currentCarOption) == 0x40);
static_assert(offsetof(CarPartBrowserScreen, lookupOptions) == 0x44);
static_assert(offsetof(CarPartBrowserScreen, currentLookupOption) == 0x4c);
static_assert(offsetof(CarPartBrowserScreen, partOptions) == 0x50);
static_assert(offsetof(CarPartBrowserScreen, field_54) == 0x54);
static_assert(offsetof(CarPartBrowserScreen, currentPartOption) == 0x58);
static_assert(offsetof(CarPartBrowserScreen, unk_5c) == 0x5c);
static_assert(offsetof(CarPartBrowserScreen, parts) == 0x68);
static_assert(offsetof(CarPartBrowserScreen, currentPart) == 0x70);
static_assert(offsetof(CarPartBrowserScreen, customizationRecord) == 0x74);
static_assert(offsetof(CarPartBrowserScreen, hadCustomization) == 0x78);
static_assert(offsetof(CarPartBrowserScreen, scrollStep) == 0x7c);

}  // namespace nfs::frontend
