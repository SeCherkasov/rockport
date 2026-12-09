#include "game/memory/runtime_memory.h"
#include "game/frontend/widgets/text_scroller.h"

#include "core/original.h"
#include "core/hook.h"
#include "game/string/string.h"

namespace nfs::frontend {
namespace {
using Word __attribute__((may_alias)) = unsigned;
using Half __attribute__((may_alias)) = unsigned short;

// Preserve forward DWORD transfers before the byte tail, including overlaps.
void CopyForward(void* destination, const void* source, unsigned bytes) {
    auto* into = static_cast<unsigned char*>(destination);
    auto* from = static_cast<const unsigned char*>(source);
    unsigned words = bytes >> 2;
    while (words-- != 0u) {
        const unsigned value = *reinterpret_cast<const volatile Word*>(from);
        *reinterpret_cast<volatile Word*>(into) = value;
        from += 4;
        into += 4;
    }
    unsigned tail = bytes & 3u;
    while (tail-- != 0u) {
        const unsigned char value = *static_cast<const volatile unsigned char*>(from);
        *static_cast<volatile unsigned char*>(into) = value;
        ++from;
        ++into;
    }
}

unsigned short* ReadLine(unsigned short** table, unsigned slot) {
    const unsigned address = reinterpret_cast<unsigned>(table) + slot * 4u;
    return reinterpret_cast<unsigned short*>(
        *reinterpret_cast<const volatile Word*>(address));
}
}  // namespace

void TextScroller::Initialize() {
    volatile TextScroller* const fields = this;
    fields->owner = nullptr;
    fields->font = nullptr;
    fields->scrollBar = nullptr;
    fields->lineCount = 0;
    fields->lines = nullptr;
    fields->arena = nullptr;
    fields->firstRow = 0;
    fields->nextMessage = 0x911c0a4bu;
    fields->previousMessage = 0x72619778u;
}

void TextScroller::Destroy() {
    void* const block = static_cast<volatile TextScroller*>(this)->arena;
    if (block != nullptr) {
        ::nfs::memory::runtime::Release(block);
    }
}

bool TextScroller::AcquireArena(unsigned bytes) {
    volatile TextScroller* const fields = this;
    if (fields->arena != nullptr) {
        return false;
    }
    fields->capacityBytes = bytes;
    void* const block = memory::runtime::Allocate(bytes);
    fields->arena = block;
    return block != nullptr;
}

char* TextScroller::Configure(void* screen, int lineWidth, int rows,
                              const char* pattern, void* lineFont) {
    return ConfigureBorrowed(&screen, &lineWidth, &rows, &pattern, &lineFont);
}

char* TextScroller::ConfigureBorrowed(
    void* const volatile* screenCell, const volatile int* widthCell,
    const volatile int* rowsCell, const char* const volatile* patternCell,
    void* const volatile* fontCell) {
    volatile TextScroller* const fields = this;
    void* const screen = *screenCell;
    const int lineWidth = *widthCell;
    const int rows = *rowsCell;
    fields->owner = screen;
    const char* const pattern = *patternCell;
    fields->visibleRows = rows;
    fields->width = lineWidth;
    char* const answer = ::nfs::str::CopyN(namePattern, pattern, 0x1fu);
    fields->font = *fontCell;
    return answer;
}

void TextScroller::AppendLine(const void* source, unsigned count) {
    AppendLineBorrowed(&source, &count);
}

void TextScroller::AppendLineBorrowed(
    const void* const volatile* sourceCell, const volatile unsigned* countCell) {
    const unsigned count = *countCell;
    volatile TextScroller* const fields = this;
    const unsigned used = fields->usedBytes;
    const unsigned capacity = fields->capacityBytes;
    if (used > capacity + (0x7fffffffu - count) * 2u) {
        return;
    }

    void* const block = fields->arena;
    unsigned short** const table = fields->lines;
    const unsigned slot = static_cast<unsigned>(fields->lineCount);
    *reinterpret_cast<volatile Word*>(reinterpret_cast<unsigned>(table) + slot * 4u) =
        reinterpret_cast<unsigned>(block) + used;

    const unsigned copySlot = static_cast<unsigned>(fields->lineCount);
    const void* const source = *sourceCell;
    const unsigned bytes = count * 2u;
    unsigned short** const copyTable = fields->lines;
    CopyForward(ReadLine(copyTable, copySlot), source, bytes);

    const unsigned endSlot = static_cast<unsigned>(fields->lineCount);
    unsigned short** const endTable = fields->lines;
    const unsigned end = reinterpret_cast<unsigned>(ReadLine(endTable, endSlot));
    *reinterpret_cast<volatile Half*>(end + bytes) = 0;

    // Copying into the arena can alias both the table and the owner itself.
    const unsigned next = static_cast<unsigned>(fields->lineCount) + 1u;
    const unsigned newUsed = fields->usedBytes + bytes + 2u;
    fields->lineCount = __builtin_bit_cast(int, next);
    fields->usedBytes = newUsed;
}

TextScroller* NFS_THISCALL TextScroller::InitializeStorage(TextScroller* text) {
    text->Initialize();
    return text;
}

void NFS_THISCALL TextScroller::DestroyStorage(TextScroller* text) {
    text->Destroy();
}

bool NFS_THISCALL TextScroller::AcquireArenaStorage(TextScroller* text,
                                                  unsigned bytes) {
    return text->AcquireArena(bytes);
}

char* NFS_THISCALL TextScroller::ConfigureStorage(
    TextScroller* text, void* screen, int lineWidth, int rows,
    const char* pattern, void* lineFont) {
    return text->ConfigureBorrowed(&screen, &lineWidth, &rows, &pattern, &lineFont);
}

void NFS_THISCALL TextScroller::FillLinesStorage(TextScroller* text, int first) {
    text->FillLinesBorrowed(&first);
}

TextScroller* NFS_THISCALL TextScroller::AppendLineStorage(
    TextScroller* text, const void* source, unsigned count) {
    text->AppendLineBorrowed(&source, &count);
    return text;
}

void NFS_THISCALL TextScroller::ScrollStorage(TextScroller* text, int step) {
    text->Scroll(step);
}

int NFS_THISCALL TextScroller::WrapLinesStorage(
    TextScroller* text, const unsigned short* start, const unsigned short* end,
    unsigned measureWord, int* consumed) {
    // The native BYTE test addresses the low byte of the original DWORD S12.
    return text->WrapLinesBorrowed(
        &start, &end, reinterpret_cast<const volatile char*>(&measureWord),
        &consumed);
}

void NFS_THISCALL TextScroller::UpdateScrollBarStorage(TextScroller* text) {
    text->UpdateScrollBar();
}

bool NFS_THISCALL TextScroller::HandleMessageStorage(TextScroller* text,
                                                   unsigned message) {
    return text->HandleMessage(message);
}

void NFS_THISCALL TextScroller::PublishStorage(TextScroller* text,
                                             const unsigned short* value) {
    text->PublishBorrowed(&value);
}

void NFS_THISCALL TextScroller::ShowByHashStorage(TextScroller* text,
                                                unsigned hash) {
    text->ShowByHash(hash);
}

int NFS_THISCALL TextScroller::MeasureLinesStorage(
    TextScroller* text, const unsigned short* start, const unsigned short* end,
    int* result, int* consumed) {
    return text->MeasureLinesIntoBorrowed(start, end, &result, consumed);
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x005758b0, nfs::frontend::TextScroller::InitializeStorage);
NFS_DIAGNOSTIC_CODE(0x005758b0, nfs::frontend::TextScroller::InitializeStorage);
NFS_BIND_CODE(0x005758e0, nfs::frontend::TextScroller::DestroyStorage);
NFS_DIAGNOSTIC_CODE(0x005758e0, nfs::frontend::TextScroller::DestroyStorage);
NFS_BIND_CODE(0x005758f0, nfs::frontend::TextScroller::AcquireArenaStorage);
NFS_DIAGNOSTIC_CODE(0x005758f0, nfs::frontend::TextScroller::AcquireArenaStorage);
NFS_BIND_CODE(0x00575920, nfs::frontend::TextScroller::ConfigureStorage);
NFS_DIAGNOSTIC_CODE(0x00575920, nfs::frontend::TextScroller::ConfigureStorage);
NFS_BIND_CODE(0x00575960, nfs::frontend::TextScroller::FillLinesStorage);
NFS_DIAGNOSTIC_CODE(0x00575960, nfs::frontend::TextScroller::FillLinesStorage);
NFS_BIND_CODE(0x00575a20, nfs::frontend::TextScroller::AppendLineStorage);
NFS_DIAGNOSTIC_CODE(0x00575a20, nfs::frontend::TextScroller::AppendLineStorage);
NFS_BIND_CODE(0x00589ab0, nfs::frontend::TextScroller::ScrollStorage);
NFS_DIAGNOSTIC_CODE(0x00589ab0, nfs::frontend::TextScroller::ScrollStorage);
NFS_BIND_CODE(0x00589b00, nfs::frontend::TextScroller::WrapLinesStorage);
NFS_DIAGNOSTIC_CODE(0x00589b00, nfs::frontend::TextScroller::WrapLinesStorage);
NFS_BIND_CODE(0x00589d40, nfs::frontend::TextScroller::UpdateScrollBarStorage);
NFS_DIAGNOSTIC_CODE(0x00589d40, nfs::frontend::TextScroller::UpdateScrollBarStorage);
NFS_BIND_CODE(0x00593d50, nfs::frontend::TextScroller::HandleMessageStorage);
NFS_DIAGNOSTIC_CODE(0x00593d50, nfs::frontend::TextScroller::HandleMessageStorage);
NFS_BIND_CODE(0x0059c1a0, nfs::frontend::TextScroller::PublishStorage);
NFS_DIAGNOSTIC_CODE(0x0059c1a0, nfs::frontend::TextScroller::PublishStorage);
NFS_BIND_CODE(0x005a5fe0, nfs::frontend::TextScroller::ShowByHashStorage);
NFS_DIAGNOSTIC_CODE(0x005a5fe0, nfs::frontend::TextScroller::ShowByHashStorage);
NFS_BIND_CODE(0x00593eb0, nfs::frontend::TextScroller::MeasureLinesStorage);
NFS_DIAGNOSTIC_CODE(0x00593eb0, nfs::frontend::TextScroller::MeasureLinesStorage);
