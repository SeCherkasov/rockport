#include "game/frontend/save/memory_card_dialog_screen.h"
#include "game/memory/runtime_memory.h"
#include "game/string/string.h"

namespace nfs::frontend {
bool MemoryCardDialogScreen::AppendSaveRowBorrowed(volatile MemoryCardRowRequest& request) {
    auto* const row = static_cast<CardSaveRow*>(memory::runtime::Allocate(0x50));
    const char* const name = request.name;
    str::CopyN(row->name, name, 0x1f);
    // Native 5438DD borrows the caption after the first copy, before its
    // terminating BYTE store. The last two words remain late until Copy returns.
    const char* const caption = request.caption;
    static_cast<volatile CardSaveRow&>(*row).name[0x1f] = 0;
    str::Copy(row->caption, caption);
    const unsigned tag = request.tag;
    const unsigned flags = request.flags;
    volatile CardSaveRow& published = *row;
    published.tag = tag;
    published.flags = flags;

    CardPaneRecord* const head = &paneRecords;
    CardPaneRecord* const tail = static_cast<volatile CardPaneRecord&>(*head).previous;
    static_cast<volatile CardPaneRecord&>(*tail).next = &row->links;
    static_cast<volatile CardPaneRecord&>(*head).previous = &row->links;
    published.links.next = head;
    published.links.previous = tail;
    return true;
}

bool MemoryCardDialogScreen::AppendSaveRow(MemoryCardRowRequest request) {
    return AppendSaveRowBorrowed(request);
}
}  // namespace nfs::frontend
