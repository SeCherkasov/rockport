#include "game/memory/runtime_memory.h"
#include "game/frontend/widgets/fe_list.h"
#include "game/frontend/types/fe_color_channels.h"
#include "core/original.h"
#include "core/hook.h"
#include "core/original_data/shared/objects.h"

#include <bit>

namespace nfs::frontend {
namespace {
using Word __attribute__((may_alias)) = unsigned;

volatile FEList::AxisEntry* Entry(FEList::AxisEntry* base, unsigned index) {
    return reinterpret_cast<volatile FEList::AxisEntry*>(
        reinterpret_cast<unsigned>(base) + index * 12u);
}

float ReadFloat(const volatile unsigned& word) {
    const unsigned bits = word;
    return std::bit_cast<float>(bits);
}

unsigned char LowFlags(const volatile FEList* fields) {
    return *reinterpret_cast<const volatile unsigned char*>(&fields->flags);
}

float Zero() {
    return *reinterpret_cast<const volatile float*>(NFS_AT(sharedFloatZero));
}
}  // namespace

void FEList::SetCellKind(unsigned kind) {
    SetCellKindBorrowed(kind);
}

void FEList::SetCellKindBorrowed(const volatile unsigned& kindArgument) {
    auto* const cell = static_cast<volatile Cell*>(CurrentCell());
    const unsigned held = cell->kind;
    const unsigned kind = kindArgument;
    if (held == kind) {
        return;
    }
    if (held == 2) {
        void* const payload = cell->payload;
        if (payload != nullptr) {
            ::nfs::memory::runtime::Release(payload);
            cell->payload = nullptr;
        }
    }
    cell->kind = kind;
}

void FEList::SetCellText(const unsigned short* text) {
    SetCellTextBorrowed(text);
}

void FEList::SetCellTextBorrowed(
    const unsigned short* const volatile& textArgument) {
    auto* const fields = static_cast<volatile FEList*>(this);
    const unsigned row = fields->currentRow;
    const unsigned columns = fields->columnCount;
    Cell* const base = fields->cells;
    const unsigned column = fields->currentColumn;
    auto* const cell = reinterpret_cast<volatile Cell*>(
        reinterpret_cast<unsigned>(base) + (row * columns + column) * 0x30u);
    void* const payload = cell->payload;
    if (payload != nullptr) {
        ::nfs::memory::runtime::Release(payload);
        cell->payload = nullptr;
    }
    // Native captures S4 only after the old payload has been released.
    const unsigned short* const text = textArgument;
    if (text == nullptr) {
        return;
    }
    unsigned length = 0;
    while (text[length] != 0) {
        ++length;
    }
    const unsigned bytes = length * 2u + 2u;
    void* const block = memory::runtime::Allocate(bytes);
    cell->payload = block;
    CopyBytes(block, text, bytes);
}

void FEList::SetCellPackedWord(const void* source) {
    const unsigned packed =
        static_cast<const FEColorChannels*>(source)->PackClamped();
    auto* const cell = static_cast<volatile Cell*>(CurrentCell());
    cell->packedWord = packed;
}

void FEList::SetCellPair(const unsigned* source) {
    SetCellPairBorrowed(source);
}

void FEList::SetCellPairBorrowed(const unsigned* const volatile& sourceArgument) {
    auto* const cell = static_cast<volatile Cell*>(CurrentCell());
    const unsigned* const source = sourceArgument;
    auto* const words = reinterpret_cast<const volatile Word*>(source);
    cell->word4 = words[0];
    cell->word8 = words[1];
}

void FEList::SetCellTriple(unsigned first, unsigned second, unsigned third) {
    SetCellTripleBorrowed(first, second, third);
}

void FEList::SetCellTripleBorrowed(const volatile unsigned& firstArgument,
                                  const volatile unsigned& secondArgument,
                                  const volatile unsigned& thirdArgument) {
    auto* const cell = static_cast<volatile Cell*>(CurrentCell());
    const unsigned first = firstArgument;
    const unsigned second = secondArgument;
    cell->unk_c = first;
    const unsigned third = thirdArgument;
    cell->unk_10 = second;
    cell->unk_14 = third;
}

void FEList::SetCellQuad(const unsigned* source) {
    SetCellQuadBorrowed(source);
}

void FEList::SetCellQuadBorrowed(const unsigned* const volatile& sourceArgument) {
    auto* const cell = static_cast<volatile Cell*>(CurrentCell());
    const unsigned* const source = sourceArgument;
    auto* const words = reinterpret_cast<const volatile Word*>(source);
    cell->payloadWord = words[0];
    cell->unk_24 = words[1];
    cell->unk_28 = words[2];
    cell->unk_2c = words[3];
}

bool FEList::MeasureCell(int column, int row, float* box, float* clipped,
                         void* cell, unsigned* flags) {
    return MeasureCellBorrowed(column, row, box, clipped, cell, flags);
}

bool FEList::MeasureCellBorrowed(
    const volatile int& column, const volatile int& row,
    float* volatile& boxArgument, float* const volatile& clippedArgument,
    void* const volatile& cellArgument, unsigned* const volatile& flagsArgument) {
    auto* const fields = static_cast<volatile FEList*>(this);
    volatile float* bounds;
    volatile unsigned* outFlags = flagsArgument;
    *outFlags = 0;

    volatile AxisEntry* firstRecord;
    long double firstCarried;
    if ((LowFlags(fields) & 8u) == 0) {
        const unsigned heldColumn = static_cast<unsigned>(column);
        AxisEntry* const table = fields->columns;
        bounds = boxArgument;
        firstRecord = Entry(table, heldColumn);
        firstCarried =
            static_cast<long double>(ReadFloat(firstRecord->positionWord)) -
            ReadFloat(fields->scrollXWord);
        bounds[0] = static_cast<float>(firstCarried);
    } else {
        unsigned index = static_cast<unsigned>(LocateColumn());
        firstRecord = Entry(fields->columns, index);
        const long double firstPosition =
            static_cast<long double>(ReadFloat(firstRecord->positionWord)) -
            ReadFloat(fields->scrollXWord);
        bounds = boxArgument;
        const unsigned firstColumn = static_cast<unsigned>(column);
        bounds[0] = static_cast<float>(firstPosition);
        unsigned counter = index;
        unsigned trips = 0;
        if (index != firstColumn) {
            for (;;) {
                const long double next = static_cast<long double>(bounds[0]) +
                                         ReadFloat(firstRecord->sizeWord);
                ++index;
                ++counter;
                // Native S12 is reused as the column traversal counter.
                *reinterpret_cast<volatile Word*>(&boxArgument) = counter;
                bounds[0] = static_cast<float>(next);
                const unsigned length = fields->columnCount;
                if (index >= length) {
                    index = 0;
                }
                ++trips;
                firstRecord = Entry(fields->columns, index);
                if (trips >= length) {
                    break;
                }
                // The bounds store can alias S12; native reloads its counter.
                counter = *reinterpret_cast<const volatile Word*>(&boxArgument);
                if (counter == static_cast<unsigned>(column)) {
                    break;
                }
            }
            outFlags = flagsArgument;
        }
        firstCarried = bounds[0];
    }
    bounds[2] = firstCarried + ReadFloat(firstRecord->sizeWord);
    const unsigned firstFlags = firstRecord->flags;
    *outFlags = *outFlags | firstFlags;

    volatile AxisEntry* secondRecord;
    long double secondCarried;
    unsigned carriedRow;
    if ((LowFlags(fields) & 0x10u) == 0) {
        carriedRow = static_cast<unsigned>(row);
        secondRecord = Entry(fields->rows, carriedRow);
        secondCarried =
            static_cast<long double>(ReadFloat(secondRecord->positionWord)) -
            ReadFloat(fields->scrollYWord);
        bounds[1] = static_cast<float>(secondCarried);
    } else {
        unsigned index = static_cast<unsigned>(LocateRow());
        AxisEntry* const table = fields->rows;
        const unsigned firstRow = static_cast<unsigned>(row);
        secondRecord = Entry(table, index);
        bounds[1] = static_cast<float>(
            static_cast<long double>(ReadFloat(secondRecord->positionWord)) -
            ReadFloat(fields->scrollYWord));
        unsigned counter = index;
        unsigned trips = 0;
        if (index != firstRow) {
            for (;;) {
                bounds[1] = static_cast<long double>(bounds[1]) +
                            ReadFloat(secondRecord->sizeWord);
                ++index;
                ++counter;
                // Native wraps this index with columns, but counts row trips.
                if (index >= fields->columnCount) {
                    index = 0;
                }
                secondRecord = Entry(fields->rows, index);
                const unsigned rounds = fields->rowCount;
                ++trips;
                if (trips >= rounds) {
                    break;
                }
                if (counter == static_cast<unsigned>(row)) {
                    break;
                }
            }
        }
        secondCarried = bounds[1];
        outFlags = flagsArgument;
        carriedRow = static_cast<unsigned>(row);
    }
    bounds[3] = secondCarried + ReadFloat(secondRecord->sizeWord);
    const unsigned secondFlags = secondRecord->flags;
    *outFlags = *outFlags | secondFlags;

    volatile float* const clip = clippedArgument;
    clip[0] = 0.0f;
    clip[1] = 0.0f;
    clip[2] = 0.0f;
    clip[3] = 0.0f;
    const float leftBound = bounds[0];
    if (leftBound >= ReadFloat(fields->viewportWidthWord)) {
        return false;
    }
    const float topBound = bounds[1];
    if (topBound >= ReadFloat(fields->viewportHeightWord)) {
        return false;
    }
    const float rightBound = bounds[2];
    if (rightBound <= Zero()) {
        return false;
    }
    const float bottomBound = bounds[3];
    if (bottomBound <= Zero()) {
        return false;
    }
    const float left = bounds[0];
    clip[0] = left < Zero() ? Zero() : bounds[0];
    const float top = bounds[1];
    clip[1] = top < Zero() ? Zero() : bounds[1];
    const float right = bounds[2];
    clip[2] = right > ReadFloat(fields->viewportWidthWord)
                  ? ReadFloat(fields->viewportWidthWord) : bounds[2];
    const float bottom = bounds[3];
    clip[3] = bottom > ReadFloat(fields->viewportHeightWord)
                  ? ReadFloat(fields->viewportHeightWord) : bounds[3];

    const unsigned cellRow = carriedRow % fields->rowCount;
    const unsigned columns = fields->columnCount;
    const unsigned cellColumn = static_cast<unsigned>(column) % columns;
    const unsigned offset = (cellRow * columns + cellColumn) * 0x30u;
    const void* const source = reinterpret_cast<const void*>(
        reinterpret_cast<unsigned>(fields->cells) + offset);
    void* const destination = cellArgument;
    CopyBytes(destination, source, 0x30u);
    return true;
}

void NFS_THISCALL FEList::SetCellKindStorage(FEList* list, unsigned kind) {
    list->SetCellKindBorrowed(kind);
}

void NFS_THISCALL FEList::SetCellTextStorage(FEList* list, const unsigned short* text) {
    list->SetCellTextBorrowed(text);
}

bool NFS_THISCALL FEList::MeasureCellStorage(
    FEList* list, int column, int row, float* box, float* clipped, void* cell,
    unsigned* flags) {
    return list->MeasureCellBorrowed(column, row, box, clipped, cell, flags);
}

void NFS_THISCALL FEList::SetCellPackedWordStorage(FEList* list, const void* source) {
    list->SetCellPackedWord(source);
}

void NFS_THISCALL FEList::SetCellPairStorage(FEList* list, const unsigned* source) {
    list->SetCellPairBorrowed(source);
}

void NFS_THISCALL FEList::SetCellTripleStorage(
    FEList* list, unsigned first, unsigned second, unsigned third) {
    list->SetCellTripleBorrowed(first, second, third);
}

void NFS_THISCALL FEList::SetCellQuadStorage(FEList* list, const unsigned* source) {
    list->SetCellQuadBorrowed(source);
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x005af460, nfs::frontend::FEList::SetCellKindStorage);
NFS_DIAGNOSTIC_CODE(0x005af460, nfs::frontend::FEList::SetCellKindStorage);
NFS_BIND_CODE(0x005b5f10, nfs::frontend::FEList::SetCellTextStorage);
NFS_DIAGNOSTIC_CODE(0x005b5f10, nfs::frontend::FEList::SetCellTextStorage);
NFS_BIND_CODE(0x005b5f90, nfs::frontend::FEList::MeasureCellStorage);
NFS_DIAGNOSTIC_CODE(0x005b5f90, nfs::frontend::FEList::MeasureCellStorage);
NFS_BIND_CODE(0x005b3f30, nfs::frontend::FEList::SetCellPackedWordStorage);
NFS_DIAGNOSTIC_CODE(0x005b3f30, nfs::frontend::FEList::SetCellPackedWordStorage);
NFS_BIND_CODE(0x005b3f60, nfs::frontend::FEList::SetCellPairStorage);
NFS_DIAGNOSTIC_CODE(0x005b3f60, nfs::frontend::FEList::SetCellPairStorage);
NFS_BIND_CODE(0x005b3fa0, nfs::frontend::FEList::SetCellTripleStorage);
NFS_DIAGNOSTIC_CODE(0x005b3fa0, nfs::frontend::FEList::SetCellTripleStorage);
NFS_BIND_CODE(0x005b3fe0, nfs::frontend::FEList::SetCellQuadStorage);
NFS_DIAGNOSTIC_CODE(0x005b3fe0, nfs::frontend::FEList::SetCellQuadStorage);
