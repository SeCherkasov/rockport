#pragma once

#include "core/original.h"
#include "game/frontend/widgets/fe_scroll_bar.h"
#include "game/frontend/widgets/option_rows.h"
#include <cstddef>

namespace nfs::frontend {

// One physical owner for the 0089d34c slider-row list and its borrowed views.
struct __attribute__((may_alias)) SliderRowList {
    union { unsigned table; unsigned field_0; };
    const char* packageName;
    union { OptionRowLink rows; struct { void* field_8; unsigned char* field_c; }; };
    union { OptionRowLink data; struct { void* field_10; void* field_14; }; };
    unsigned displayRowCount;
    unsigned datumCount;
    unsigned viewPosition;
    void* selectedDatum;
    union { void* firstVisible; void* field_28; };
    OptionRow* selectedRow;
    union { void* region; void* field_30; };
    FEScrollBar scrollbar;
    union { float originX; float field_90; unsigned originXBits; };
    union { float originY; float field_94; unsigned originYBits; };
    union { float extentX; float field_98; unsigned extentXBits; };
    union { float extentY; float field_9c; unsigned extentYBits; };
    union { unsigned char hasRegion; unsigned char field_a0; };
    union { unsigned char selectionDirty; unsigned char field_a1; };
    union { unsigned char wrap; unsigned char field_a2; };
    union { unsigned char style; unsigned char field_a3; };
    union { unsigned char axis; unsigned char field_a4; };
    unsigned char unk_a5[3];
    union { unsigned inputMessage; unsigned field_a8; };
    union { unsigned char unk_ac; unsigned char field_ac; };
    unsigned char unk_ad[3];
    union { void* pending; void* field_b0; };

    void Initialize(const char* screen, const char* label, const char* sliderName,
                    unsigned char axis, unsigned char stretchHandle,
                    unsigned char wrap, unsigned char style);
    void Destroy();
    void AdoptRow(OptionRow* row);
    void* DatumForRow(const void* row);
    OptionRow* RowForDatum(const void* datum);
    void SelectRow(OptionRow* row);
    void SyncView();
    unsigned char Next();
    void Previous();
    void DropData();
    void ScriptSelected(unsigned key);
    void PublishDatum(void* datum, bool active);
    void* FindDatum(const char* name);
    int DatumIndex(void* datum);
    void SelectIndex(int index);
    void Relayout();
    void* AppendDatum(void* datum);
    unsigned IndexOfDatum(const void* datum);
    void EnableDatum(void* datum);
    void DisableDatum(void* datum);
    void SynchronizeRowFlags();
    void MeasureBounds();
    void RefreshLayout(unsigned char full);
    unsigned char Scroll(int direction);
    unsigned char ScrollWrapped(int direction);
    void AdvanceFromStart(unsigned count);
    unsigned char StepSelectedRow(int direction);
    void PrepareDatumRemoval(void* datum);
    unsigned char MoveWindow(int steps);
    unsigned char MoveSelectedDatum(int direction, unsigned char full);

private:
    struct Cursor {
        unsigned position;
        void* datum;
        void* first;
    };
    struct Lifetime;
    struct Table {
        void* deletingDestructor;
        void (NFS_THISCALL *refresh)(void*);
    };
    static_assert(offsetof(Table, refresh) == 4);
    static void Construct(void*);
    static void DestroyBody(void*);
    static void ReleaseStage(void*);
    static void Unwind(void*);
    void BindRegion(const char* label, const char* screen);
    bool ListsEmpty() const;
    unsigned char ScrollCursor(int direction, bool wrapping);
    bool AdvanceCursor(Cursor& cursor, bool wrapping);
    bool RetreatCursor(Cursor& cursor, bool wrapping);
    void PublishCursor(const Cursor& cursor, int direction, bool wrapping);
    void RefreshAfterScroll();
    void RetreatMarkedRow();
    bool MoveDatumForward();
    bool MoveDatumBackward();
    void ResolveWindowSelection();
    static void* NextNode(void* node) {
        return NodeOf(static_cast<volatile OptionRowLink*>(LinkOf(node))->next);
    }
    static void* PreviousNode(void* node) {
        return NodeOf(static_cast<volatile OptionRowLink*>(LinkOf(node))->previous);
    }
    static OptionRowLink* LinkOf(void* node) {
        return reinterpret_cast<OptionRowLink*>(reinterpret_cast<unsigned>(node) + 4u);
    }
    static void* NodeOf(OptionRowLink* link) {
        return link != nullptr ? reinterpret_cast<void*>(reinterpret_cast<unsigned>(link) - 4u) : nullptr;
    }
};

static_assert(sizeof(SliderRowList) == 0xb4);
static_assert(offsetof(SliderRowList, rows) == 8);
static_assert(offsetof(SliderRowList, data) == 0x10);
static_assert(offsetof(SliderRowList, displayRowCount) == 0x18);
static_assert(offsetof(SliderRowList, datumCount) == 0x1c);
static_assert(offsetof(SliderRowList, viewPosition) == 0x20);
static_assert(offsetof(SliderRowList, selectedDatum) == 0x24);
static_assert(offsetof(SliderRowList, firstVisible) == 0x28);
static_assert(offsetof(SliderRowList, selectedRow) == 0x2c);
static_assert(offsetof(SliderRowList, region) == 0x30);
static_assert(offsetof(SliderRowList, scrollbar) == 0x34);
static_assert(offsetof(SliderRowList, originX) == 0x90);
static_assert(offsetof(SliderRowList, hasRegion) == 0xa0);
static_assert(offsetof(SliderRowList, wrap) == 0xa2);
static_assert(offsetof(SliderRowList, axis) == 0xa4);
static_assert(offsetof(SliderRowList, inputMessage) == 0xa8);
static_assert(offsetof(SliderRowList, pending) == 0xb0);
}  // namespace nfs::frontend
