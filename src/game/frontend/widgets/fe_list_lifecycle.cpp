#include "core/hook.h"
#include "game/memory/runtime_memory.h"
#include "game/frontend/widgets/fe_list.h"
#include "core/original.h"
#include "platform/runtime_cleanup.h"
#include "game/frontend/original_data/objects.h"

namespace nfs::frontend {
namespace {
using Free = void(void*);

void* Offset(const void* base, unsigned bytes) {
    return reinterpret_cast<void*>(reinterpret_cast<unsigned>(base) + bytes);
}
}  // namespace

struct FEList::CopyContext {
    FEList* list;
    const FEList* source;
    const FEList* const& sourceArgument;
    volatile bool armed = false;
};

void FEList::Initialize() {
    object.Initialize();
    auto* const fields = static_cast<volatile FEList*>(this);
    fields->columnCount = 0;
    fields->rowCount = 0;
    fields->object.table = NFS_AT(rdata_008A2DEC, 0x40);
    fields->flags = 4;
    fields->viewportWidthWord = 0;
    fields->viewportHeightWord = 0;
    fields->scrollXWord = 0;
    fields->scrollYWord = 0;
    fields->columns = nullptr;
    fields->rows = nullptr;
    fields->scaleXWord = 0x3f800000u;
    fields->scaleYWord = 0x3f800000u;
    fields->currentColumn = 0;
    fields->currentRow = 0;
    fields->cells = nullptr;
    fields->unk_94 = 0;
    fields->unk_98 = 0;
    fields->unk_9c = 0;
    fields->unk_a0 = 0;
    fields->unk_a4 = 0x3f800000u;
    fields->unk_a8 = 0xbab60b61u;
    fields->object.kind = 4;
}

void FEList::UnwindCopy(void* payload) {
    auto& context = *static_cast<CopyContext*>(payload);
    if (context.armed) {
        context.armed = false;
        context.list->object.Destroy();
    }
}

void FEList::CopyBody(void* payload) {
    auto& context = *static_cast<CopyContext*>(payload);
    auto* const fields = static_cast<volatile FEList*>(context.list);
    auto* source = static_cast<const volatile FEList*>(context.source);
    context.list->object.CopyInitialize(context.source, 0);
    fields->object.table = NFS_AT(rdata_008A2DEC, 0x40);
    const unsigned sourceFlags = source->flags;
    fields->columnCount = 0;
    fields->rowCount = 0;
    fields->flags = sourceFlags & 4u;
    fields->viewportWidthWord = 0;
    fields->viewportHeightWord = 0;
    fields->scrollXWord = 0;
    fields->scrollYWord = 0;
    fields->columns = nullptr;
    fields->rows = nullptr;
    fields->scaleXWord = 0x3f800000u;
    fields->scaleYWord = 0x3f800000u;
    fields->currentColumn = 0;
    fields->currentRow = 0;
    // The native copy constructor leaves +0x90 untouched until SetSize.
    fields->unk_94 = 0;
    fields->unk_98 = 0;
    fields->unk_9c = 0;
    fields->unk_a0 = 0;
    fields->unk_a4 = 0x3f800000u;
    fields->unk_a8 = 0xbab60b61u;
    const unsigned rows = source->rowCount;
    const unsigned columns = source->columnCount;
    context.armed = true;
    context.list->SetSize(columns, rows);
    fields->viewportWidthWord = source->viewportWidthWord;
    fields->viewportHeightWord = source->viewportHeightWord;
    fields->scaleXWord = source->scaleXWord;
    fields->scaleYWord = source->scaleYWord;

    if (fields->rowCount != 0) {
        unsigned offset = 0;
        unsigned index = 0;
        do {
            {
                auto* const from = static_cast<const volatile AxisEntry*>(
                    Offset(source->rows, offset));
                const unsigned value = from->positionWord;
                auto* const into = static_cast<volatile AxisEntry*>(
                    Offset(fields->rows, offset));
                into->positionWord = value;
            }
            {
                auto* const from = static_cast<const volatile AxisEntry*>(
                    Offset(source->rows, offset));
                const unsigned value = from->sizeWord;
                auto* const into = static_cast<volatile AxisEntry*>(
                    Offset(fields->rows, offset));
                into->sizeWord = value;
            }
            {
                auto* const from = static_cast<const volatile AxisEntry*>(
                    Offset(source->rows, offset));
                const unsigned value = from->flags;
                auto* const into = static_cast<volatile AxisEntry*>(
                    Offset(fields->rows, offset));
                into->flags = value;
            }
            ++index;
            offset += 0xcu;
        } while (index < fields->rowCount);
    }
    if (fields->columnCount != 0) {
        unsigned offset = 0;
        unsigned index = 0;
        do {
            {
                auto* const from = static_cast<const volatile AxisEntry*>(
                    Offset(source->columns, offset));
                const unsigned value = from->positionWord;
                auto* const into = static_cast<volatile AxisEntry*>(
                    Offset(fields->columns, offset));
                into->positionWord = value;
            }
            {
                auto* const from = static_cast<const volatile AxisEntry*>(
                    Offset(source->columns, offset));
                const unsigned value = from->sizeWord;
                auto* const into = static_cast<volatile AxisEntry*>(
                    Offset(fields->columns, offset));
                into->sizeWord = value;
            }
            {
                auto* const from = static_cast<const volatile AxisEntry*>(
                    Offset(source->columns, offset));
                const unsigned value = from->flags;
                auto* const into = static_cast<volatile AxisEntry*>(
                    Offset(fields->columns, offset));
                into->flags = value;
            }
            ++index;
            offset += 0xcu;
        } while (index < fields->columnCount);
    }
    const unsigned columnsNow = fields->columnCount;
    const unsigned total = columnsNow * fields->rowCount;
    unsigned offset = 0;
    for (unsigned done = 0; done < total; ++done) {
        auto sourceCell = [&]() {
            return static_cast<const volatile Cell*>(Offset(source->cells, offset));
        };
        auto destinationCell = [&]() {
            return static_cast<volatile Cell*>(Offset(fields->cells, offset));
        };
        const unsigned packed = sourceCell()->packedWord;
        destinationCell()->packedWord = packed;
        const unsigned kind = sourceCell()->kind;
        destinationCell()->kind = kind;
        const volatile Cell* const pairSource = sourceCell();
        const unsigned firstWord = pairSource->word4;
        volatile Cell* const pairDestination = destinationCell();
        pairDestination->word4 = firstWord;
        pairDestination->word8 = pairSource->word8;
        volatile Cell* const tripleDestination = destinationCell();
        const unsigned thirdWord = sourceCell()->unk_c;
        tripleDestination->unk_c = thirdWord;
        const unsigned fifthWord = sourceCell()->unk_14;
        destinationCell()->unk_14 = fifthWord;
        const unsigned fourthWord = sourceCell()->unk_10;
        destinationCell()->unk_10 = fourthWord;
        if (destinationCell()->kind == 2) {
            const unsigned short* const text = sourceCell()->text;
            if (text == nullptr) {
                context.armed = false;
                return;
            }
            unsigned length = 0;
            while (text[length] != 0) {
                ++length;
            }
            const unsigned bytes = length * 2u + 2u;
            void* const buffer = memory::runtime::Allocate(bytes);
            destinationCell()->payload = buffer;
            void* const published = destinationCell()->payload;
            CopyBytes(published, text, bytes);
            // REP MOVS consumes native ESI; the next source comes from original S4.
            source = static_cast<const FEList* const volatile&>(context.sourceArgument);
        }
        volatile Cell* const tailDestination = destinationCell();
        if (tailDestination->kind == 1) {
            const volatile Cell* const tailSource = sourceCell();
            tailDestination->payloadWord = tailSource->payloadWord;
            tailDestination->unk_24 = tailSource->unk_24;
            tailDestination->unk_28 = tailSource->unk_28;
            tailDestination->unk_2c = tailSource->unk_2c;
        }
        offset += 0x30u;
    }
    context.armed = false;
}

void FEList::CopyInitialize(const FEList* source) {
    CopyInitializeBorrowed(source);
}

void FEList::CopyInitializeBorrowed(const FEList* const& sourceArgument) {
    const FEList* const source =
        static_cast<const FEList* const volatile&>(sourceArgument);
    CopyContext context{this, source, sourceArgument};
    platform::RunWithRuntimeCleanup(CopyBody, UnwindCopy, &context);
}

void FEList::Destroy() {
    static_cast<volatile FEList*>(this)->object.table =
        NFS_AT(rdata_008A2DEC, 0x40);
    ReleaseGrid();
    object.Destroy();
}

FEList* FEList::Delete(unsigned flags) {
    return DeleteBorrowed(reinterpret_cast<const volatile unsigned char*>(&flags));
}

FEList* FEList::DeleteBorrowed(const volatile unsigned char* flags) {
    Destroy();
    if ((*flags & 1u) != 0) {
        CodeAt<Free>(0x00652b00u)(this);
    }
    return this;
}

FEList* NFS_THISCALL FEList::InitializeStorage(FEList* list) {
    list->Initialize();
    return list;
}

FEList* NFS_THISCALL FEList::CopyInitializeStorage(FEList* list, const FEList* source) {
    list->CopyInitializeBorrowed(source);
    return list;
}

void NFS_THISCALL FEList::DestroyStorage(FEList* list) {
    list->Destroy();
}

FEList* NFS_THISCALL FEList::DeleteStorage(FEList* list, unsigned flags) {
    return list->DeleteBorrowed(reinterpret_cast<const volatile unsigned char*>(&flags));
}
}  // namespace nfs::frontend

NFS_BIND_CODE(0x005be1c0, nfs::frontend::FEList::InitializeStorage);
NFS_DIAGNOSTIC_CODE(0x005be1c0, nfs::frontend::FEList::InitializeStorage);

NFS_BIND_CODE(0x005c41f0, nfs::frontend::FEList::CopyInitializeStorage);
NFS_DIAGNOSTIC_CODE(0x005c41f0, nfs::frontend::FEList::CopyInitializeStorage);

NFS_BIND_CODE(0x005be250, nfs::frontend::FEList::DestroyStorage);
NFS_DIAGNOSTIC_CODE(0x005be250, nfs::frontend::FEList::DestroyStorage);

NFS_BIND_CODE(0x005c0c50, nfs::frontend::FEList::DeleteStorage);
NFS_DIAGNOSTIC_CODE(0x005c0c50, nfs::frontend::FEList::DeleteStorage);
