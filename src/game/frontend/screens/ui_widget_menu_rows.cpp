#include "core/original_data/shared/text_tokens.h"
#include "game/frontend/screens/uiwidgetmenu.h"

#include <bit>

#include "core/original.h"
#include "core/original_data/shared/objects.h"

namespace nfs::str {
int FormatIgnoringSize(char* destination, int size, const char* format, ...);
}

namespace nfs::frontend {
void ElementOrigin_514fd0(void* element, float* across, float* down);
void ElementExtent_515520(void* element, float* across, float* down);

namespace {
using RawWord __attribute__((may_alias)) = unsigned;
using RawFloat __attribute__((may_alias)) = float;
using ResolveFn = void* NFS_THISCALL(void* menu, const char* prefix);
using RowSlotFn = void NFS_THISCALL(void* row);
using SetNameFn = void NFS_THISCALL(void* control, void* package, const char* name);

template <class T>
volatile T& At(void* base, unsigned offset) {
    return *reinterpret_cast<volatile T*>(static_cast<unsigned char*>(base) + offset);
}

unsigned ReadWord(const void* field) {
    return *static_cast<const volatile RawWord*>(field);
}

void* Slot(void* object, unsigned index) {
    void* const table = At<void*>(object, 0);
    return At<void*>(table, index * 4u);
}

void CopyRowLayout(UIWidgetMenu* menu, void* row) {
    At<RawWord>(row, 0x0c) = ReadWord(&menu->nextX);
    At<RawWord>(row, 0x10) = ReadWord(&menu->nextY);
    At<RawWord>(row, 0x34) = ReadWord(&menu->nameWidth);
    At<RawWord>(row, 0x38) = ReadWord(&menu->nameHeight);
    At<RawWord>(row, 0x3c) = ReadWord(&menu->dataWidth);
    At<RawWord>(row, 0x40) = ReadWord(&menu->dataHeight);
    At<RawWord>(row, 0x44) = ReadWord(&menu->dataOriginX);
    At<RawWord>(row, 0x48) = ReadWord(&menu->dataOriginY);
}

void ResolveArrows(UIWidgetMenu* menu, void* row) {
    auto* const fields = static_cast<volatile UIWidgetMenu*>(menu);
    At<void*>(row, 0x4c) = CodeAt<ResolveFn>(0x00573d10u)(
        menu, fields->leftArrowPrefix);
    At<void*>(row, 0x50) = CodeAt<ResolveFn>(0x00573d10u)(
        menu, fields->rightArrowPrefix);
}

void LinkAndAdvance(UIWidgetMenu* menu, void* row) {
    auto* const fields = static_cast<volatile UIWidgetMenu*>(menu);
    void* const tail = fields->itemTail;
    void* const head = &menu->itemHead;
    void* const link = static_cast<unsigned char*>(row) + 4;
    At<void*>(tail, 0) = link;
    At<void*>(head, 4) = link;
    At<void*>(link, 0) = head;
    At<void*>(link, 4) = tail;

    // Keep the first sum wide across the integer publication. Both final
    // stores round the same live x87 value, without a float temporary.
    long double advanced;
    asm volatile("flds %1\n\tfadds %2"
                 : "=t"(advanced)
                 : "m"(At<RawFloat>(menu, 0x100)), "m"(fields->rowStep)
                 : "memory");
    const unsigned count = fields->nextRowIndex;
    fields->nextRowIndex = count + 1u;
    asm volatile("fadds %2\n\tfsts %0\n\tfstps %1"
                 : "=m"(fields->nextY), "=m"(fields->dataOriginY)
                 : "m"(fields->nextY), "t"(advanced)
                 : "st", "memory");
}

void UpdateRow(void* row) {
    if (At<unsigned char>(row, 0x28) == 0) {
        reinterpret_cast<RowSlotFn*>(Slot(row, 8))(row);
    }
    reinterpret_cast<RowSlotFn*>(Slot(row, 5))(row);
    reinterpret_cast<RowSlotFn*>(Slot(row, 3))(row);
    reinterpret_cast<RowSlotFn*>(Slot(row, 4))(row);
}

void MeasureRow(void* row, unsigned lastElementOffset) {
    // Retain the existing port's initialized scratch outputs when a lower
    // measurement provider refuses to write them.
    float originAcross = 0.0f;
    float originDown = 0.0f;
    void* const originElement = At<void*>(row, 0x50);
    ElementOrigin_514fd0(originElement, &originAcross, &originDown);

    float extentAcross = 0.0f;
    float extentDown = 0.0f;
    void* const extentElement = At<void*>(row, 0x50);
    ElementExtent_515520(extentElement, &extentAcross, &extentDown);

    long double extent;
    asm volatile("flds %1" : "=t"(extent) : "m"(extentAcross) : "memory");
    void* const lastElement = At<void*>(row, lastElementOffset);
    asm volatile("fabs\n\tfadds %1\n\tfsubrs %2\n\tfabs\n\tfstps %0"
                 : "=m"(At<RawFloat>(row, 0x14))
                 : "m"(originAcross), "m"(At<RawFloat>(row, 0x0c)), "t"(extent)
                 : "st", "memory");

    float lastAcross = 0.0f;
    float lastDown = 0.0f;
    ElementExtent_515520(lastElement, &lastAcross, &lastDown);
    asm volatile("flds %1\n\tfabs\n\tfstps %0"
                 : "=m"(At<RawFloat>(row, 0x18))
                 : "m"(lastDown)
                 : "st", "memory");
}

int RowIndex(UIWidgetMenu* menu) {
    const unsigned count = static_cast<volatile UIWidgetMenu*>(menu)->nextRowIndex;
    return std::bit_cast<int>(count - 1u);
}
}  // namespace

int UIWidgetMenu::AppendEntry(void* row) {
    auto* const fields = static_cast<volatile UIWidgetMenu*>(this);
    At<void*>(row, 0x2c) = FindCurrentString(fields->namePrefix);
    At<void*>(row, 0x30) = FindCurrentString(fields->dataPrefix);
    At<void*>(row, 0x24) = FindCurrentObject(fields->backingPrefix);
    CopyRowLayout(this, row);
    ResolveArrows(this, row);
    LinkAndAdvance(this, row);
    UpdateRow(row);
    MeasureRow(row, 0x50);
    return RowIndex(this);
}

int UIWidgetMenu::AppendEntryWithImage(void* row) {
    auto* const fields = static_cast<volatile UIWidgetMenu*>(this);
    At<void*>(row, 0x2c) = FindCurrentString(fields->namePrefix);
    At<void*>(row, 0x30) = FindCurrentString(fields->dataPrefix);
    At<void*>(row, 0x24) = FindCurrentObject(fields->backingPrefix);
    CopyRowLayout(this, row);
    At<void*>(row, 0x5c) = CodeAt<ResolveFn>(0x00573d10u)(
        this, fields->imagePrefix);
    ResolveArrows(this, row);
    LinkAndAdvance(this, row);
    UpdateRow(row);
    MeasureRow(row, 0x50);
    return RowIndex(this);
}

int UIWidgetMenu::AppendNumberedRow(void* row) {
    auto* const fields = static_cast<volatile UIWidgetMenu*>(this);
    char name[0x40];
    const unsigned index = fields->nextRowIndex;
    const char* const prefix = fields->sliderPrefix;
    str::FormatIgnoringSize(name, sizeof(name),
                           reinterpret_cast<const char*>(NFS_AT(numberedNameFormat)),
                           prefix, index);

    void* const label = FindCurrentString(fields->namePrefix);
    void* const control = static_cast<unsigned char*>(row) + 0x5c;
    void* const controlTable = At<void*>(control, 0);
    At<void*>(row, 0x2c) = label;
    void* const package = fields->package;
    reinterpret_cast<SetNameFn*>(At<void*>(controlTable, 3u * 4u))(
        control, package, name);
    reinterpret_cast<RowSlotFn*>(Slot(row, 15))(row);

    CopyRowLayout(this, row);
    ResolveArrows(this, row);
    LinkAndAdvance(this, row);
    UpdateRow(row);
    MeasureRow(row, 0x2c);
    return RowIndex(this);
}
}  // namespace nfs::frontend
