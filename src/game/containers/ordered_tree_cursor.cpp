#include "game/containers/ordered_tree_cursor.h"
#include "game/containers/ordered_tree_navigation.h"
#include "core/hook.h"


namespace nfs::containers {
void** OrderedTreeCursor::PostAdvance(void** out, OrderedTreeAdvance* advance) {
    void* const previous = current;
    advance(reinterpret_cast<void**>(this));
    *out = previous;
    return out;
}

void** OrderedTreeCursor::PostAdvanceFromArgument(
    void** volatile* outCell, OrderedTreeAdvance* advance) {
    void* const previous = current;
    advance(reinterpret_cast<void**>(this));
    // Native postfix loads its original S4 cell after advancing the cursor.
    void** const out = *outCell;
    *out = previous;
    return out;
}

namespace {
void NFS_THISCALL Advance16(void** cursor) {
    reinterpret_cast<OrderedTreeCursor16*>(cursor)->Next();
}
}  // namespace

template <unsigned Identity, OrderedTreeAdvance* Advance>
struct OrderedTreePostfixEntries {
    __attribute__((force_align_arg_pointer, noipa))
    static void** NFS_FASTCALL Complete(OrderedTreeCursor* cursor,
                                      void** volatile* outCell, void**, int) {
        return cursor->PostAdvanceFromArgument(outCell, Advance);
    }

    __attribute__((naked, noipa, no_icf))
    static void** NFS_THISCALL Post(OrderedTreeCursor*, void**, int) {
        // Tail route keeps the real S4/S8 words and their RET8 cleanup.
        // LEA and JMP do not alter the entry CFA (ESP+4).
        asm volatile(".cfi_def_cfa %%esp,4\n\t"
                     "lea 4(%%esp),%%edx\n\tjmp %P0"
                     : : "i"(&Complete) : "edx", "memory");
    }
};
}  // namespace nfs::containers

NFS_BIND_CODE(0x00506800, nfs::containers::OrderedTreePostfixEntries<0x00506800u, nfs::containers::OrderedTreeCursor::Advance<nfs::containers::OrderedTreeNilByte::Byte15>>::Post);
NFS_DIAGNOSTIC_CODE(0x00506800, nfs::containers::OrderedTreePostfixEntries<0x00506800u, nfs::containers::OrderedTreeCursor::Advance<nfs::containers::OrderedTreeNilByte::Byte15>>::Post);
NFS_BIND_CODE(0x00509340, nfs::containers::OrderedTreePostfixEntries<0x00509340u, nfs::containers::OrderedTreeCursor::Advance<nfs::containers::OrderedTreeNilByte::Byte15>>::Post);
NFS_DIAGNOSTIC_CODE(0x00509340, nfs::containers::OrderedTreePostfixEntries<0x00509340u, nfs::containers::OrderedTreeCursor::Advance<nfs::containers::OrderedTreeNilByte::Byte15>>::Post);
NFS_BIND_CODE(0x0059c680, nfs::containers::OrderedTreePostfixEntries<0x0059c680u, nfs::containers::OrderedTreeCursor::Advance<nfs::containers::OrderedTreeNilByte::Byte11>>::Post);
NFS_DIAGNOSTIC_CODE(0x0059c680, nfs::containers::OrderedTreePostfixEntries<0x0059c680u, nfs::containers::OrderedTreeCursor::Advance<nfs::containers::OrderedTreeNilByte::Byte11>>::Post);
NFS_BIND_CODE(0x0059c6a0, nfs::containers::OrderedTreePostfixEntries<0x0059c6a0u, nfs::containers::OrderedTreeCursor::Advance<nfs::containers::OrderedTreeNilByte::Byte15>>::Post);
NFS_DIAGNOSTIC_CODE(0x0059c6a0, nfs::containers::OrderedTreePostfixEntries<0x0059c6a0u, nfs::containers::OrderedTreeCursor::Advance<nfs::containers::OrderedTreeNilByte::Byte15>>::Post);
NFS_BIND_CODE(0x0059c6c0, nfs::containers::OrderedTreePostfixEntries<0x0059c6c0u, nfs::containers::OrderedTreeCursor::Advance<nfs::containers::OrderedTreeNilByte::Byte15>>::Post);
NFS_DIAGNOSTIC_CODE(0x0059c6c0, nfs::containers::OrderedTreePostfixEntries<0x0059c6c0u, nfs::containers::OrderedTreeCursor::Advance<nfs::containers::OrderedTreeNilByte::Byte15>>::Post);
NFS_BIND_CODE(0x005eab20, nfs::containers::OrderedTreePostfixEntries<0x005eab20u, nfs::containers::OrderedTreeCursor::Advance<nfs::containers::OrderedTreeNilByte::Byte15>>::Post);
NFS_DIAGNOSTIC_CODE(0x005eab20, nfs::containers::OrderedTreePostfixEntries<0x005eab20u, nfs::containers::OrderedTreeCursor::Advance<nfs::containers::OrderedTreeNilByte::Byte15>>::Post);
NFS_BIND_CODE(0x005eab40, nfs::containers::OrderedTreePostfixEntries<0x005eab40u, nfs::containers::OrderedTreeCursor::Advance<nfs::containers::OrderedTreeNilByte::Byte15>>::Post);
NFS_DIAGNOSTIC_CODE(0x005eab40, nfs::containers::OrderedTreePostfixEntries<0x005eab40u, nfs::containers::OrderedTreeCursor::Advance<nfs::containers::OrderedTreeNilByte::Byte15>>::Post);
NFS_BIND_CODE(0x005ec8f0, nfs::containers::OrderedTreePostfixEntries<0x005ec8f0u, nfs::containers::OrderedTreeCursor::Advance<nfs::containers::OrderedTreeNilByte::Byte21>>::Post);
NFS_DIAGNOSTIC_CODE(0x005ec8f0, nfs::containers::OrderedTreePostfixEntries<0x005ec8f0u, nfs::containers::OrderedTreeCursor::Advance<nfs::containers::OrderedTreeNilByte::Byte21>>::Post);
NFS_BIND_CODE(0x005ec910, nfs::containers::OrderedTreePostfixEntries<0x005ec910u, nfs::containers::Advance16>::Post);
NFS_DIAGNOSTIC_CODE(0x005ec910, nfs::containers::OrderedTreePostfixEntries<0x005ec910u, nfs::containers::Advance16>::Post);
NFS_BIND_CODE(0x005ec930, nfs::containers::OrderedTreePostfixEntries<0x005ec930u, nfs::containers::OrderedTreeCursor::Advance<nfs::containers::OrderedTreeNilByte::Byte1D>>::Post);
NFS_DIAGNOSTIC_CODE(0x005ec930, nfs::containers::OrderedTreePostfixEntries<0x005ec930u, nfs::containers::OrderedTreeCursor::Advance<nfs::containers::OrderedTreeNilByte::Byte1D>>::Post);
NFS_BIND_CODE(0x005ec950, nfs::containers::OrderedTreePostfixEntries<0x005ec950u, nfs::containers::OrderedTreeCursor::Advance<nfs::containers::OrderedTreeNilByte::Byte21>>::Post);
NFS_DIAGNOSTIC_CODE(0x005ec950, nfs::containers::OrderedTreePostfixEntries<0x005ec950u, nfs::containers::OrderedTreeCursor::Advance<nfs::containers::OrderedTreeNilByte::Byte21>>::Post);
NFS_BIND_CODE(0x00610130, nfs::containers::OrderedTreePostfixEntries<0x00610130u, nfs::containers::OrderedTreeCursor::Advance<nfs::containers::OrderedTreeNilByte::Byte15>>::Post);
NFS_DIAGNOSTIC_CODE(0x00610130, nfs::containers::OrderedTreePostfixEntries<0x00610130u, nfs::containers::OrderedTreeCursor::Advance<nfs::containers::OrderedTreeNilByte::Byte15>>::Post);
NFS_BIND_CODE(0x006101a0, nfs::containers::OrderedTreePostfixEntries<0x006101a0u, nfs::containers::OrderedTreeCursor::Advance<nfs::containers::OrderedTreeNilByte::Byte19>>::Post);
NFS_DIAGNOSTIC_CODE(0x006101a0, nfs::containers::OrderedTreePostfixEntries<0x006101a0u, nfs::containers::OrderedTreeCursor::Advance<nfs::containers::OrderedTreeNilByte::Byte19>>::Post);
NFS_BIND_CODE(0x006101c0, nfs::containers::OrderedTreePostfixEntries<0x006101c0u, nfs::containers::OrderedTreeCursor::Advance<nfs::containers::OrderedTreeNilByte::Byte21>>::Post);
NFS_DIAGNOSTIC_CODE(0x006101c0, nfs::containers::OrderedTreePostfixEntries<0x006101c0u, nfs::containers::OrderedTreeCursor::Advance<nfs::containers::OrderedTreeNilByte::Byte21>>::Post);
NFS_BIND_CODE(0x0063fdf0, nfs::containers::OrderedTreePostfixEntries<0x0063fdf0u, nfs::containers::OrderedTreeCursor::Advance<nfs::containers::OrderedTreeNilByte::Byte15>>::Post);
NFS_DIAGNOSTIC_CODE(0x0063fdf0, nfs::containers::OrderedTreePostfixEntries<0x0063fdf0u, nfs::containers::OrderedTreeCursor::Advance<nfs::containers::OrderedTreeNilByte::Byte15>>::Post);
NFS_BIND_CODE(0x0065e2a0, nfs::containers::OrderedTreePostfixEntries<0x0065e2a0u, nfs::containers::OrderedTreeCursor::Advance<nfs::containers::OrderedTreeNilByte::Byte29>>::Post);
NFS_DIAGNOSTIC_CODE(0x0065e2a0, nfs::containers::OrderedTreePostfixEntries<0x0065e2a0u, nfs::containers::OrderedTreeCursor::Advance<nfs::containers::OrderedTreeNilByte::Byte29>>::Post);
NFS_BIND_CODE(0x0067abe0, nfs::containers::OrderedTreePostfixEntries<0x0067abe0u, nfs::containers::OrderedTreeCursor::Advance<nfs::containers::OrderedTreeNilByte::Byte15>>::Post);
NFS_DIAGNOSTIC_CODE(0x0067abe0, nfs::containers::OrderedTreePostfixEntries<0x0067abe0u, nfs::containers::OrderedTreeCursor::Advance<nfs::containers::OrderedTreeNilByte::Byte15>>::Post);
NFS_BIND_CODE(0x0067ac00, nfs::containers::OrderedTreePostfixEntries<0x0067ac00u, nfs::containers::OrderedTreeCursor::Advance<nfs::containers::OrderedTreeNilByte::Byte15>>::Post);
NFS_DIAGNOSTIC_CODE(0x0067ac00, nfs::containers::OrderedTreePostfixEntries<0x0067ac00u, nfs::containers::OrderedTreeCursor::Advance<nfs::containers::OrderedTreeNilByte::Byte15>>::Post);
NFS_BIND_CODE(0x006800a0, nfs::containers::OrderedTreePostfixEntries<0x006800a0u, nfs::containers::OrderedTreeCursor::Advance<nfs::containers::OrderedTreeNilByte::Byte15>>::Post);
NFS_DIAGNOSTIC_CODE(0x006800a0, nfs::containers::OrderedTreePostfixEntries<0x006800a0u, nfs::containers::OrderedTreeCursor::Advance<nfs::containers::OrderedTreeNilByte::Byte15>>::Post);
NFS_BIND_CODE(0x006b4ed0, nfs::containers::OrderedTreePostfixEntries<0x006b4ed0u, nfs::containers::OrderedTreeCursor::Advance<nfs::containers::OrderedTreeNilByte::Byte15>>::Post);
NFS_DIAGNOSTIC_CODE(0x006b4ed0, nfs::containers::OrderedTreePostfixEntries<0x006b4ed0u, nfs::containers::OrderedTreeCursor::Advance<nfs::containers::OrderedTreeNilByte::Byte15>>::Post);
NFS_BIND_CODE(0x006e1af0, nfs::containers::OrderedTreePostfixEntries<0x006e1af0u, nfs::containers::OrderedTreeCursor::Advance<nfs::containers::OrderedTreeNilByte::Byte25>>::Post);
NFS_DIAGNOSTIC_CODE(0x006e1af0, nfs::containers::OrderedTreePostfixEntries<0x006e1af0u, nfs::containers::OrderedTreeCursor::Advance<nfs::containers::OrderedTreeNilByte::Byte25>>::Post);
NFS_BIND_CODE(0x006f37c0, nfs::containers::OrderedTreePostfixEntries<0x006f37c0u, nfs::containers::OrderedTreeCursor::Advance<nfs::containers::OrderedTreeNilByte::Byte15>>::Post);
NFS_DIAGNOSTIC_CODE(0x006f37c0, nfs::containers::OrderedTreePostfixEntries<0x006f37c0u, nfs::containers::OrderedTreeCursor::Advance<nfs::containers::OrderedTreeNilByte::Byte15>>::Post);
NFS_BIND_CODE(0x006f6240, nfs::containers::OrderedTreePostfixEntries<0x006f6240u, nfs::containers::OrderedTreeCursor::Advance<nfs::containers::OrderedTreeNilByte::Byte15>>::Post);
NFS_DIAGNOSTIC_CODE(0x006f6240, nfs::containers::OrderedTreePostfixEntries<0x006f6240u, nfs::containers::OrderedTreeCursor::Advance<nfs::containers::OrderedTreeNilByte::Byte15>>::Post);
NFS_BIND_CODE(0x0072d290, nfs::containers::OrderedTreePostfixEntries<0x0072d290u, nfs::containers::OrderedTreeCursor::Advance<nfs::containers::OrderedTreeNilByte::Byte15>>::Post);
NFS_DIAGNOSTIC_CODE(0x0072d290, nfs::containers::OrderedTreePostfixEntries<0x0072d290u, nfs::containers::OrderedTreeCursor::Advance<nfs::containers::OrderedTreeNilByte::Byte15>>::Post);
NFS_BIND_CODE(0x007544e0, nfs::containers::OrderedTreePostfixEntries<0x007544e0u, nfs::containers::OrderedTreeCursor::Advance<nfs::containers::OrderedTreeNilByte::Byte15>>::Post);
NFS_DIAGNOSTIC_CODE(0x007544e0, nfs::containers::OrderedTreePostfixEntries<0x007544e0u, nfs::containers::OrderedTreeCursor::Advance<nfs::containers::OrderedTreeNilByte::Byte15>>::Post);
NFS_BIND_CODE(0x0077a150, nfs::containers::OrderedTreePostfixEntries<0x0077a150u, nfs::containers::OrderedTreeCursor::Advance<nfs::containers::OrderedTreeNilByte::Byte15>>::Post);
NFS_DIAGNOSTIC_CODE(0x0077a150, nfs::containers::OrderedTreePostfixEntries<0x0077a150u, nfs::containers::OrderedTreeCursor::Advance<nfs::containers::OrderedTreeNilByte::Byte15>>::Post);
NFS_BIND_CODE(0x0077a280, nfs::containers::OrderedTreePostfixEntries<0x0077a280u, nfs::containers::OrderedTreeCursor::Advance<nfs::containers::OrderedTreeNilByte::Byte15>>::Post);
NFS_DIAGNOSTIC_CODE(0x0077a280, nfs::containers::OrderedTreePostfixEntries<0x0077a280u, nfs::containers::OrderedTreeCursor::Advance<nfs::containers::OrderedTreeNilByte::Byte15>>::Post);
NFS_BIND_CODE(0x0077a2b0, nfs::containers::OrderedTreePostfixEntries<0x0077a2b0u, nfs::containers::OrderedTreeCursor::Advance<nfs::containers::OrderedTreeNilByte::Byte15>>::Post);
NFS_DIAGNOSTIC_CODE(0x0077a2b0, nfs::containers::OrderedTreePostfixEntries<0x0077a2b0u, nfs::containers::OrderedTreeCursor::Advance<nfs::containers::OrderedTreeNilByte::Byte15>>::Post);
NFS_BIND_CODE(0x0077c900, nfs::containers::OrderedTreePostfixEntries<0x0077c900u, nfs::containers::OrderedTreeCursor::Advance<nfs::containers::OrderedTreeNilByte::Byte15>>::Post);
NFS_DIAGNOSTIC_CODE(0x0077c900, nfs::containers::OrderedTreePostfixEntries<0x0077c900u, nfs::containers::OrderedTreeCursor::Advance<nfs::containers::OrderedTreeNilByte::Byte15>>::Post);
NFS_BIND_CODE(0x0077c920, nfs::containers::OrderedTreePostfixEntries<0x0077c920u, nfs::containers::Advance16>::Post);
NFS_DIAGNOSTIC_CODE(0x0077c920, nfs::containers::OrderedTreePostfixEntries<0x0077c920u, nfs::containers::Advance16>::Post);
NFS_BIND_CODE(0x0077c940, nfs::containers::OrderedTreePostfixEntries<0x0077c940u, nfs::containers::OrderedTreeCursor::Advance<nfs::containers::OrderedTreeNilByte::Byte15>>::Post);
NFS_DIAGNOSTIC_CODE(0x0077c940, nfs::containers::OrderedTreePostfixEntries<0x0077c940u, nfs::containers::OrderedTreeCursor::Advance<nfs::containers::OrderedTreeNilByte::Byte15>>::Post);
NFS_BIND_CODE(0x00794f60, nfs::containers::OrderedTreePostfixEntries<0x00794f60u, nfs::containers::OrderedTreeCursor::Advance<nfs::containers::OrderedTreeNilByte::Byte15>>::Post);
NFS_DIAGNOSTIC_CODE(0x00794f60, nfs::containers::OrderedTreePostfixEntries<0x00794f60u, nfs::containers::OrderedTreeCursor::Advance<nfs::containers::OrderedTreeNilByte::Byte15>>::Post);
