#pragma once

#include <cstddef>
#include "core/original.h"

namespace nfs::frontend {

struct FEScrollBar;

// Screen-owned line storage. Initialize deliberately leaves configuration and
// arena counters untouched; Destroy releases the arena without clearing it.
struct __attribute__((may_alias)) TextScroller {
    union { void* owner; void* field_0; };
    union { void* font; void* field_4; };
    union { FEScrollBar* scrollBar; void* field_8; };
    char namePattern[0x20];
    union { int width; int field_2c; };
    union { int visibleRows; int field_30; };
    union { int lineCount; int field_34; };
    unsigned short** lines;
    void* arena;
    unsigned capacityBytes;
    unsigned usedBytes;
    union { int firstRow; int field_48; };
    union { unsigned nextMessage; unsigned field_4c; };
    union { unsigned previousMessage; unsigned field_50; };

    void Initialize();
    void Destroy();
    bool AcquireArena(unsigned bytes);
    char* Configure(void* screen, int lineWidth, int rows, const char* pattern,
                    void* lineFont);
    void AppendLine(const void* source, unsigned count);
    void Publish(const unsigned short* text);
    void ShowByHash(unsigned hash);
    void FillLines(int first);
    int WrapLines(const unsigned short* start, const unsigned short* end,
                  char measureOnly, int* consumed);
    int MeasureLines(const unsigned short* start, const unsigned short* end,
                     int* consumed);
    int MeasureLinesInto(const unsigned short* start, const unsigned short* end,
                         int* result, int* consumed);
    void Scroll(int step);
    void UpdateScrollBar();
    bool HandleMessage(unsigned message);

    // Native ingress belongs to the line-storage owner. Borrowed arguments
    // below retain the caller's cells across callbacks and overlapping stores.
#define NFS_TEXT_SCROLLER_INGRESS \
    __attribute__((noipa, force_align_arg_pointer, \
                   optimize("no-optimize-sibling-calls")))
    static TextScroller* NFS_THISCALL NFS_TEXT_SCROLLER_INGRESS
        InitializeStorage(TextScroller* text);
    static void NFS_THISCALL NFS_TEXT_SCROLLER_INGRESS
        DestroyStorage(TextScroller* text);
    static bool NFS_THISCALL NFS_TEXT_SCROLLER_INGRESS
        AcquireArenaStorage(TextScroller* text, unsigned bytes);
    static char* NFS_THISCALL NFS_TEXT_SCROLLER_INGRESS
        ConfigureStorage(TextScroller* text, void* screen, int lineWidth,
                         int rows, const char* pattern, void* lineFont);
    static void NFS_THISCALL NFS_TEXT_SCROLLER_INGRESS
        FillLinesStorage(TextScroller* text, int first);
    static TextScroller* NFS_THISCALL NFS_TEXT_SCROLLER_INGRESS
        AppendLineStorage(TextScroller* text, const void* source, unsigned count);
    static void NFS_THISCALL NFS_TEXT_SCROLLER_INGRESS
        ScrollStorage(TextScroller* text, int step);
    static int NFS_THISCALL NFS_TEXT_SCROLLER_INGRESS
        WrapLinesStorage(TextScroller* text, const unsigned short* start,
                         const unsigned short* end, unsigned measureWord,
                         int* consumed);
    static void NFS_THISCALL NFS_TEXT_SCROLLER_INGRESS
        UpdateScrollBarStorage(TextScroller* text);
    static bool NFS_THISCALL NFS_TEXT_SCROLLER_INGRESS
        HandleMessageStorage(TextScroller* text, unsigned message);
    static void NFS_THISCALL NFS_TEXT_SCROLLER_INGRESS
        PublishStorage(TextScroller* text, const unsigned short* value);
    static void NFS_THISCALL NFS_TEXT_SCROLLER_INGRESS
        ShowByHashStorage(TextScroller* text, unsigned hash);
    static int NFS_THISCALL NFS_TEXT_SCROLLER_INGRESS
        MeasureLinesStorage(TextScroller* text, const unsigned short* start,
                            const unsigned short* end, int* result,
                            int* consumed);
#undef NFS_TEXT_SCROLLER_INGRESS

private:
    char* ConfigureBorrowed(void* const volatile* screenCell,
                            const volatile int* widthCell,
                            const volatile int* rowsCell,
                            const char* const volatile* patternCell,
                            void* const volatile* fontCell);
    void AppendLineBorrowed(const void* const volatile* sourceCell,
                            const volatile unsigned* countCell);
    void FillLinesBorrowed(const volatile int* firstCell);
    int WrapLinesBorrowed(const unsigned short* volatile* startCell,
                          const unsigned short* const volatile* endCell,
                          const volatile char* measureCell,
                          int* const volatile* consumedCell);
    void PublishBorrowed(const unsigned short* const volatile* textCell);
    int MeasureLinesIntoBorrowed(const unsigned short* start,
                                 const unsigned short* end,
                                 int* const volatile* resultCell,
                                 int* consumed);
};

static_assert(sizeof(TextScroller) == 0x54);
static_assert(offsetof(TextScroller, owner) == 0x00);
static_assert(offsetof(TextScroller, font) == 0x04);
static_assert(offsetof(TextScroller, scrollBar) == 0x08);
static_assert(offsetof(TextScroller, namePattern) == 0x0c);
static_assert(offsetof(TextScroller, width) == 0x2c);
static_assert(offsetof(TextScroller, visibleRows) == 0x30);
static_assert(offsetof(TextScroller, lineCount) == 0x34);
static_assert(offsetof(TextScroller, lines) == 0x38);
static_assert(offsetof(TextScroller, arena) == 0x3c);
static_assert(offsetof(TextScroller, capacityBytes) == 0x40);
static_assert(offsetof(TextScroller, usedBytes) == 0x44);
static_assert(offsetof(TextScroller, firstRow) == 0x48);
static_assert(offsetof(TextScroller, nextMessage) == 0x4c);
static_assert(offsetof(TextScroller, previousMessage) == 0x50);

using CTextScroller = TextScroller;

}  // namespace nfs::frontend
