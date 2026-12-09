#include "game/memory/runtime_memory.h"
#include "game/frontend/widgets/fe_code_list_box.h"
#include "core/original.h"
#include "core/hook.h"
#include "platform/runtime_cleanup.h"
#include "game/frontend/original_data/objects.h"

namespace nfs::frontend {
namespace {
using Free = void(void*);

using Cell = FECodeListBox::Cell;

volatile Cell* CellAt(Cell* cells, unsigned offset) {
    return reinterpret_cast<volatile Cell*>(
        reinterpret_cast<unsigned>(cells) + offset);
}

struct CopyLifetime {
    FECodeListBox* box;
    const FECodeListBox* source;
    unsigned fieldwise;
    volatile bool armed = false;
};

void ReleaseBase(void* payload) {
    auto& lifetime = *static_cast<CopyLifetime*>(payload);
    if (lifetime.armed) {
        lifetime.armed = false;
        lifetime.box->object.Destroy();
    }
}

void CopyBox(void* payload) {
    auto& lifetime = *static_cast<CopyLifetime*>(payload);
    auto* const fields = static_cast<volatile FECodeListBox*>(lifetime.box);
    auto* const source =
        static_cast<const volatile FECodeListBox*>(lifetime.source);
    lifetime.box->object.CopyInitialize(lifetime.source, lifetime.fieldwise);
    fields->object.table = NFS_AT(rdata_008A2DEC, 0x30);
    fields->field_5c = source->field_5c;
    fields->columns = 0;
    fields->rows = 0;
    fields->field_68 = 0;
    fields->field_6c = source->field_6c;
    fields->field_70 = source->field_70;
    fields->field_74 = 0;
    fields->field_78 = 0;
    fields->field_7c = nullptr;
    fields->field_80 = 0;
    fields->field_84 = source->field_84;
    const unsigned held = source->field_88;
    fields->cells = nullptr;
    fields->textSlotCount = 0;
    fields->textWidth = 0;
    fields->usedTextSlots = 0;
    fields->textSlots = nullptr;
    fields->textStorage = nullptr;
    fields->field_88 = held;
    fields->field_a4 = 0x3f800000u;
    fields->field_a8 = 0xbab60b61u;
    lifetime.armed = true;
    fields->field_b8 = 0xffu;
    fields->field_b4 = 0xffu;
    fields->field_b0 = 0xffu;
    fields->field_ac = 0xffu;
    fields->field_bc = source->field_bc;
    fields->field_c0 = source->field_c0;
    fields->field_c4 = source->field_c4;
    lifetime.box->CopyProperties(lifetime.source);
    lifetime.armed = false;
}

struct CloneAllocation {
    FECodeListBox* source;
    const volatile unsigned* fieldwise;
    FECodeListBox* block = nullptr;
    volatile bool armed = false;
};

void ReleaseFailedClone(void* payload) {
    auto& allocation = *static_cast<CloneAllocation*>(payload);
    if (allocation.armed) {
        allocation.armed = false;
        CodeAt<Free>(0x00652b00u)(allocation.block);
    }
}

void CloneBox(void* payload) {
    auto& allocation = *static_cast<CloneAllocation*>(payload);
    auto* const box = static_cast<FECodeListBox*>(
        ::nfs::memory::runtime::Allocate(sizeof(FECodeListBox)));
    allocation.block = box;
    allocation.armed = true;
    if (box != nullptr) {
        box->CopyInitialize(allocation.source, *allocation.fieldwise);
    }
    allocation.armed = false;
}
}  // namespace

void FECodeListBox::Initialize() {
    object.Initialize();
    auto* const fields = static_cast<volatile FECodeListBox*>(this);
    fields->field_5c = 0;
    fields->columns = 0;
    fields->rows = 0;
    fields->field_6c = 0;
    fields->field_70 = 0;
    fields->field_74 = 0;
    fields->field_78 = 0;
    fields->field_7c = nullptr;
    fields->field_80 = 0;
    fields->object.table = NFS_AT(rdata_008A2DEC, 0x30);
    fields->field_68 = 2;
    fields->field_84 = 0;
    fields->field_88 = 0;
    fields->cells = nullptr;
    fields->textSlotCount = 0;
    fields->textWidth = 0;
    fields->usedTextSlots = 0;
    fields->textSlots = nullptr;
    fields->textStorage = nullptr;
    fields->field_a4 = 0x3f800000u;
    fields->field_a8 = 0xbab60b61u;
    fields->field_b8 = 0xffu;
    fields->field_b4 = 0xffu;
    fields->field_b0 = 0xffu;
    fields->field_ac = 0xffu;
    const unsigned serial =
        *reinterpret_cast<const volatile unsigned*>(NFS_AT(data_008F56A4));
    fields->field_c0 = 0;
    fields->field_c4 = 0;
    fields->field_bc = serial;
    fields->object.kind = 6;
}

void FECodeListBox::CopyInitialize(const FECodeListBox* source,
                                  unsigned fieldwise) {
    CopyLifetime lifetime{this, source, fieldwise};
    platform::RunWithRuntimeCleanup(CopyBox, ReleaseBase, &lifetime);
}

void FECodeListBox::CopyProperties(const FECodeListBox* source) {
    CopyPropertiesBorrowed(reinterpret_cast<volatile ArgumentWord*>(&source));
}

void FECodeListBox::CopyPropertiesBorrowed(
    volatile ArgumentWord* sourceCell) {
    auto* const fields = static_cast<volatile FECodeListBox*>(this);
    const unsigned flags = fields->field_68;
    auto* const incoming =
        reinterpret_cast<const volatile FECodeListBox*>(*sourceCell);
    fields->field_68 = flags | (incoming->field_68 & 0x0eu);
    fields->field_84 = incoming->field_84;
    fields->field_88 = incoming->field_88;
    fields->field_6c = incoming->field_6c;
    fields->field_70 = incoming->field_70;
    const int rows = incoming->rows;
    const int columns = incoming->columns;
    Resize(static_cast<unsigned>(columns), static_cast<unsigned>(rows));

    if (unsigned short* const storage = fields->textStorage) {
        ::nfs::memory::runtime::Release(storage);
        fields->textStorage = nullptr;
    }
    if (unsigned short** const slots = fields->textSlots) {
        ::nfs::memory::runtime::Release(slots);
        fields->textSlots = nullptr;
    }
    fields->textSlotCount = 0;
    fields->usedTextSlots = 0;
    fields->textWidth = 0;
    const unsigned width = incoming->textWidth;
    const unsigned count = incoming->textSlotCount;
    SetTextPool(count, width);

    const unsigned rowCount = static_cast<unsigned>(fields->rows);
    const unsigned cellCount = rowCount * static_cast<unsigned>(fields->columns);
    *sourceCell = 0;
    if (cellCount == 0) {
        return;
    }
    unsigned offset = 0;
    do {
        const unsigned first = CellAt(incoming->cells, offset)->unk_0;
        CellAt(fields->cells, offset)->unk_0 = first;
        const unsigned kind = CellAt(incoming->cells, offset)->kind;
        CellAt(fields->cells, offset)->kind = kind;

        // The next two words share captured bases; the other copies reload them.
        volatile Cell* const sourcePair = CellAt(incoming->cells, offset);
        const unsigned fourth = sourcePair->unk_4;
        volatile Cell* const destinationPair = CellAt(fields->cells, offset);
        destinationPair->unk_4 = fourth;
        destinationPair->unk_8 = sourcePair->unk_8;
        volatile Cell* const destinationC = CellAt(fields->cells, offset);
        const unsigned wordC = CellAt(incoming->cells, offset)->unk_c;
        destinationC->unk_c = wordC;
        const unsigned word14 = CellAt(incoming->cells, offset)->unk_14;
        CellAt(fields->cells, offset)->unk_14 = word14;
        const unsigned word10 = CellAt(incoming->cells, offset)->unk_10;
        CellAt(fields->cells, offset)->unk_10 = word10;
        volatile Cell* const source1c = CellAt(incoming->cells, offset);
        volatile Cell* const destination1c = CellAt(fields->cells, offset);
        destination1c->unk_1c = source1c->unk_1c;

        if (CellAt(fields->cells, offset)->kind == 2) {
            auto* text = reinterpret_cast<const volatile unsigned short*>(
                CellAt(incoming->cells, offset)->word_20);
            if (text == nullptr) {
                break;
            }
            const unsigned slot = fields->usedTextSlots;
            unsigned short** const slots = fields->textSlots;
            unsigned short* const destination =
                *reinterpret_cast<unsigned short* const volatile*>(
                    reinterpret_cast<unsigned>(slots) + slot * 4u);
            fields->usedTextSlots = slot + 1u;
            *static_cast<volatile unsigned short*>(destination) = 0;
            CellAt(fields->cells, offset)->word_20 =
                reinterpret_cast<unsigned>(destination);
            auto* place = reinterpret_cast<volatile unsigned short*>(
                CellAt(fields->cells, offset)->word_20);
            if (place != nullptr) {
                unsigned short character = *text;
                while (character != 0) {
                    *place = character;
                    ++text;
                    character = *text;
                    ++place;
                }
                *place = 0;
            }
        }
        volatile Cell* const destination = CellAt(fields->cells, offset);
        if (destination->kind == 1) {
            volatile Cell* const source = CellAt(incoming->cells, offset);
            const unsigned firstWord = source->word_20;
            destination->word_20 = firstWord;
            destination->word_24 = source->word_24;
            destination->word_28 = source->word_28;
            destination->word_2c = source->word_2c;
        }
        const unsigned index = *sourceCell;
        const unsigned next = index + 1u;
        offset += 0x30u;
        const bool again = next < cellCount;
        *sourceCell = next;
        if (!again) {
            break;
        }
    } while (true);
}

FECodeListBox* FECodeListBox::Clone(unsigned fieldwise) {
    return CloneBorrowed(&fieldwise);
}

FECodeListBox* FECodeListBox::CloneBorrowed(const volatile unsigned* fieldwise) {
    CloneAllocation allocation{this, fieldwise};
    platform::RunWithRuntimeCleanup(CloneBox, ReleaseFailedClone, &allocation);
    return allocation.block;
}

void FECodeListBox::Destroy() {
    auto* const fields = static_cast<volatile FECodeListBox*>(this);
    Cell* const cells = fields->cells;
    fields->object.table = NFS_AT(rdata_008A2DEC, 0x30);
    if (cells != nullptr) {
        ::nfs::memory::runtime::Release(cells);
    }
    if (unsigned short* const storage = fields->textStorage) {
        ::nfs::memory::runtime::Release(storage);
    }
    if (unsigned short** const slots = fields->textSlots) {
        ::nfs::memory::runtime::Release(slots);
    }
    object.Destroy();
}

FECodeListBox* FECodeListBox::Delete(unsigned flags) {
    return DeleteBorrowed(&flags);
}

FECodeListBox* FECodeListBox::DeleteBorrowed(const volatile unsigned* flags) {
    Destroy();
    if ((*reinterpret_cast<const volatile unsigned char*>(flags) & 1u) != 0) {
        CodeAt<Free>(0x00652b00u)(this);
    }
    return this;
}
FECodeListBox* NFS_THISCALL FECodeListBox::InitializeStorage(FECodeListBox* box) {
    box->Initialize();
    return box;
}

void NFS_THISCALL FECodeListBox::CopyPropertiesStorage(
    FECodeListBox* box, const FECodeListBox* source) {
    box->CopyPropertiesBorrowed(
        reinterpret_cast<volatile ArgumentWord*>(&source));
}

FECodeListBox* NFS_THISCALL FECodeListBox::CopyInitializeStorage(
    FECodeListBox* box, const FECodeListBox* source, unsigned fieldwise) {
    const unsigned heldFieldwise = *static_cast<const volatile unsigned*>(&fieldwise);
    const FECodeListBox* const heldSource =
        *static_cast<const FECodeListBox* const volatile*>(&source);
    box->CopyInitialize(heldSource, heldFieldwise);
    return box;
}

FECodeListBox* NFS_THISCALL FECodeListBox::CloneStorage(
    FECodeListBox* box, unsigned fieldwise) {
    return box->CloneBorrowed(&fieldwise);
}

void NFS_THISCALL FECodeListBox::DestroyStorage(FECodeListBox* box) {
    box->Destroy();
}

FECodeListBox* NFS_THISCALL FECodeListBox::DeleteStorage(
    FECodeListBox* box, unsigned flags) {
    return box->DeleteBorrowed(&flags);
}
}  // namespace nfs::frontend

#define BIND_CODE_LIST_BOX(Address, Operation) \
    NFS_BIND_CODE(Address, nfs::frontend::FECodeListBox::Operation); \
    NFS_DIAGNOSTIC_CODE(Address, nfs::frontend::FECodeListBox::Operation)
BIND_CODE_LIST_BOX(0x005bda40, InitializeStorage);
BIND_CODE_LIST_BOX(0x005bdb00, CopyPropertiesStorage);
BIND_CODE_LIST_BOX(0x005c3f90, CopyInitializeStorage);
BIND_CODE_LIST_BOX(0x005c40b0, CloneStorage);
BIND_CODE_LIST_BOX(0x005bdd20, DestroyStorage);
BIND_CODE_LIST_BOX(0x005c0710, DeleteStorage);
#undef BIND_CODE_LIST_BOX
