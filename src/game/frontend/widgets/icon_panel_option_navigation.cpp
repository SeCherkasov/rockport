#include "game/frontend/widgets/icon_panel.h"
#include "core/hook.h"

namespace nfs::stl {
unsigned NFS_THISCALL RingPositionOf(const void*, const void*);
}

namespace nfs::frontend {
namespace {
using RawWord = unsigned __attribute__((may_alias, aligned(1)));

unsigned Word(const void* object, unsigned offset) {
    return *reinterpret_cast<const volatile RawWord*>(
        reinterpret_cast<unsigned>(object) + offset);
}
IconPanelItem* Item(void* link) {
    return link == nullptr ? nullptr : reinterpret_cast<IconPanelItem*>(
        reinterpret_cast<unsigned>(link) - 4u);
}
unsigned char Disabled(IconPanelItem* item) {
    return static_cast<volatile IconPanelItem*>(item)->disabled;
}
}  // namespace

unsigned IconPanel::ScrollWithinBoundsIncoming(IconPanel* self,
                                               const volatile int& stepCell) {
    void* const ring = reinterpret_cast<void*>(reinterpret_cast<unsigned>(self) + 4u);
    if (stl::RingPositionOf(ring, nullptr) == 0) {
        return 0;
    }
    // The count call precedes the actual input-home and selection reads.
    const int step = stepCell;
    auto* const fields = static_cast<volatile IconPanel*>(self);
    auto* const current = static_cast<IconPanelItem*>(fields->selected);
    IconPanelItem* cursor = current;
    bool enabledInWalk = false;

    if (step == -1) {
        void* const first = fields->firstLink;
        if (current != Item(first)) {
            do {
                cursor = Item(reinterpret_cast<void*>(Word(cursor, 8)));
                if (Disabled(cursor) == 0) {
                    enabledInWalk = true;
                    break;
                }
            } while (cursor != Item(first));
        }
    } else if (step == 1) {
        void* const last = fields->lastLink;
        if (current != Item(last)) {
            do {
                cursor = Item(reinterpret_cast<void*>(Word(cursor, 4)));
                if (Disabled(cursor) == 0) {
                    enabledInWalk = true;
                    break;
                }
            } while (cursor != Item(last));
        }
    }

    // Native skips this second BYTE read on an enabled walking exit.
    if (!enabledInWalk && Disabled(cursor) != 0) {
        return reinterpret_cast<unsigned>(cursor);
    }
    if (cursor == current) {
        return reinterpret_cast<unsigned>(cursor);
    }
    const unsigned table = Word(self, 0);
    const unsigned reply = InvokeSelectionReply(self, cursor, table);
    fields->selectionDirty = 1;
    return reply;
}

unsigned IconPanel::ScrollWrappedIncoming(IconPanel* self,
                                          const volatile int& stepCell) {
    void* const ring = reinterpret_cast<void*>(reinterpret_cast<unsigned>(self) + 4u);
    if (stl::RingPositionOf(ring, nullptr) == 0) {
        return 0;
    }
    const int step = stepCell;
    auto* const fields = static_cast<volatile IconPanel*>(self);
    auto* const current = static_cast<IconPanelItem*>(fields->selected);
    IconPanelItem* cursor = current;

    if (step == -1) {
        void* const first = fields->firstLink;
        do {
            void* const previous = cursor == Item(first)
                ? fields->lastLink : reinterpret_cast<void*>(Word(cursor, 8));
            cursor = Item(previous);
        } while (Disabled(cursor) != 0);
    } else if (step == 1) {
        void* const last = fields->lastLink;
        do {
            void* const next = cursor == Item(last)
                ? fields->firstLink : reinterpret_cast<void*>(Word(cursor, 4));
            cursor = Item(next);
        } while (Disabled(cursor) != 0);
    }

    // Wrapped native retains this read even after the loop tested the BYTE.
    if (Disabled(cursor) != 0 || cursor == current) {
        return reinterpret_cast<unsigned>(cursor);
    }
    const unsigned table = Word(self, 0);
    const unsigned reply = InvokeSelectionReply(self, cursor, table);
    fields->selectionDirty = 1;
    return reply;
}

unsigned IconPanel::ScrollWithinBounds(int step) {
    const volatile int stepCell = step;
    return ScrollWithinBoundsIncoming(this, stepCell);
}
unsigned IconPanel::ScrollWrapped(int step) {
    const volatile int stepCell = step;
    return ScrollWrappedIncoming(this, stepCell);
}

// The selected item's address seeds EAX; the virtual callback's complete EAX
// is the native reply. Its declared bool/void API is not widened here.
unsigned IconPanel::InvokeSelectionReply(IconPanel*, IconPanelItem*, unsigned) {
    asm volatile(
        "push %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 5,-8\n\t"
        "mov %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\t"
        "and $-16,%%esp\n\tsub $12,%%esp\n\t"
        "mov 12(%%ebp),%%eax\n\tmov 16(%%ebp),%%edx\n\t"
        "push %%eax\n\tmov 8(%%ebp),%%ecx\n\tcall *40(%%edx)\n\t"
        "mov %%ebp,%%esp\n\tpop %%ebp\n\t"
        ".cfi_def_cfa 4,4\n\t.cfi_restore 5\n\tret\n\t"
        : : : "memory");
}

unsigned NFS_THISCALL IconPanel::ScrollWithinBoundsEntry(IconPanel*, int) {
    asm volatile(
        "push %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 5,-8\n\t"
        "mov %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\t"
        "lea 8(%%ebp),%%eax\n\tand $-16,%%esp\n\tsub $8,%%esp\n\t"
        "push %%eax\n\tpush %%ecx\n\tcall %c[target]\n\t"
        "mov %%ebp,%%esp\n\tpop %%ebp\n\t"
        ".cfi_def_cfa 4,4\n\t.cfi_restore 5\n\tret $4\n\t"
        : : [target] "i"(&IconPanel::ScrollWithinBoundsIncoming) : "memory");
}
unsigned NFS_THISCALL IconPanel::ScrollWrappedEntry(IconPanel*, int) {
    asm volatile(
        "push %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 5,-8\n\t"
        "mov %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\t"
        "lea 8(%%ebp),%%eax\n\tand $-16,%%esp\n\tsub $8,%%esp\n\t"
        "push %%eax\n\tpush %%ecx\n\tcall %c[target]\n\t"
        "mov %%ebp,%%esp\n\tpop %%ebp\n\t"
        ".cfi_def_cfa 4,4\n\t.cfi_restore 5\n\tret $4\n\t"
        : : [target] "i"(&IconPanel::ScrollWrappedIncoming) : "memory");
}
}  // namespace nfs::frontend

NFS_BIND_CODE(0x00587390, nfs::frontend::IconPanel::ScrollWithinBoundsEntry);
NFS_DIAGNOSTIC_CODE(0x00587390, nfs::frontend::IconPanel::ScrollWithinBoundsEntry);
NFS_BIND_CODE(0x00587450, nfs::frontend::IconPanel::ScrollWrappedEntry);
NFS_DIAGNOSTIC_CODE(0x00587450, nfs::frontend::IconPanel::ScrollWrappedEntry);
