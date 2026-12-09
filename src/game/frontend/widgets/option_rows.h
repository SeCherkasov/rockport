#pragma once

#include "core/original.h"
#include "game/frontend/screens/base_screen.h"

#include <cstddef>

namespace nfs::frontend {

void* CurrentOptionScreenStack();

// Borrowed intrusive links: records are owned and destroyed by their native lists.
struct __attribute__((may_alias)) OptionRowLink {
    OptionRowLink* next;
    OptionRowLink* previous;
};

struct __attribute__((may_alias)) OptionWidgetHolder {
    unsigned table;
    OptionRowLink link;
    void* widget;
};

// 00558b20/005379d0 construct this row; the list adopts it through 005922b0.
struct __attribute__((may_alias)) OptionRow {
    unsigned table;
    OptionRowLink listLink;
    OptionRowLink widgets;
    void* mouseWidget;
    union { unsigned unk_18; float originX; };
    union { unsigned unk_1c; float originY; };
    union { unsigned unk_20; float extentX; };
    union { unsigned unk_24; float extentY; };
    unsigned char enabled;
    unsigned char unk_29[3];

    static OptionRow* Allocate();
    static void AppendWidget(OptionRow* row, void* widget, bool previousFirst);
    void SelectScript(unsigned key);
};

// Only the observed package-element and animation-entry prefixes are named.
struct __attribute__((may_alias)) OptionWidget {
    unsigned char unk_00[0x18];
    unsigned kind;
};
struct __attribute__((may_alias)) OptionWidgetEntry {
    unsigned char unk_00[0x10];
    unsigned elapsed;
};

// 00513bc0 produces 0x9f words; 0053ede0/0053f1a0 consume them by value.
struct OptionSessionSummary { unsigned words[0x9f]; };

struct __attribute__((may_alias)) OptionDeviceRow {
    unsigned char unk_00[0x14];
    unsigned char isDevice;
    unsigned char unk_15[3];
    unsigned char deviceKey[0x24];
    unsigned char alternateName;
};
struct __attribute__((may_alias)) OptionDisplayRow {
    unsigned char unk_00[0x2c];
    void* display;
};

// A view of a screen and its borrowed lists, without a second physical owner.
class OptionRows {
public:
    explicit OptionRows(void* screen) : screen_(static_cast<BaseScreen*>(screen)) {}
    void BuildRacerRows();
    void BuildTextRows();
    void BuildScrollEntries();
    void BuildMenuRows();
    void BuildNamedRows();
    void BuildLabelledRows();
    void* FindInlineWidget(unsigned key);
    void* FindInlineNumberedWidget(const char* format, unsigned number, unsigned bufferSize);
    void* FindCalledWidget(unsigned key);
    void SettleDeviceRows();
    void ScrollAndApplyDevice(int direction);

private:
    BaseScreen* screen_;
    const char* PackageName() const;
    void* FindNumberedWidget(const char* format, int number, unsigned bufferSize);
    void SelectWidget(const char* format, unsigned row, unsigned key);
    void SelectAndClear(unsigned widgetKey);
    void* OwnerOfName(const char* name);
    void PublishTextFooter();
    void* MatchInlineWidget(const char* package, unsigned key);
    void BuildNumberedRow(void* list, const char* label, const char* mouse,
                          unsigned number);
    void AddLabelledDatum(void* list, unsigned hash, const char* label, bool formatText);
};

static_assert(sizeof(OptionRowLink) == 8);
static_assert(sizeof(OptionWidgetHolder) == 0x10);
static_assert(offsetof(OptionWidgetHolder, link) == 4);
static_assert(offsetof(OptionWidgetHolder, widget) == 0xc);
static_assert(sizeof(OptionRow) == 0x2c);
static_assert(offsetof(OptionRow, listLink) == 4);
static_assert(offsetof(OptionRow, widgets) == 0xc);
static_assert(offsetof(OptionRow, mouseWidget) == 0x14);
static_assert(offsetof(OptionRow, originX) == 0x18);
static_assert(offsetof(OptionRow, originY) == 0x1c);
static_assert(offsetof(OptionRow, extentX) == 0x20);
static_assert(offsetof(OptionRow, extentY) == 0x24);
static_assert(offsetof(OptionRow, enabled) == 0x28);
static_assert(offsetof(OptionWidget, kind) == 0x18);
static_assert(offsetof(OptionWidgetEntry, elapsed) == 0x10);
static_assert(sizeof(OptionSessionSummary) == 0x27c);
static_assert(offsetof(OptionDeviceRow, isDevice) == 0x14);
static_assert(offsetof(OptionDeviceRow, deviceKey) == 0x18);
static_assert(offsetof(OptionDeviceRow, alternateName) == 0x3c);
static_assert(offsetof(OptionDisplayRow, display) == 0x2c);

}  // namespace nfs::frontend
