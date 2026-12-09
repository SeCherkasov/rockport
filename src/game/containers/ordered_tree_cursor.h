#pragma once

#include <cstddef>
#include "game/containers/ordered_tree_extrema.h"

namespace nfs::containers {
using OrderedTreeAdvance = void NFS_THISCALL(void** cursor);
template <unsigned Identity, OrderedTreeAdvance* Advance>
struct OrderedTreePostfixEntries;
template <unsigned Identity, OrderedTreeNilByte Nil>
struct OrderedTreeIncrementEntries;
template <unsigned Identity, OrderedTreeNilByte Nil>
struct OrderedTreeDecrementEntries;

// Borrowed iterator word only; node layout belongs to its advance operation.
struct __attribute__((may_alias)) OrderedTreeCursor {
    void* volatile current;

    bool At(const void* node) const volatile { return current == node; }

    void Next(OrderedTreeNilByte nil) volatile;
    void Previous(OrderedTreeNilByte nil) volatile;

    // Borrow the value address following the established three-link tree prefix.
    void* CurrentValue() const volatile
        __attribute__((force_align_arg_pointer));

    template <OrderedTreeNilByte Nil>
    static void NFS_THISCALL Advance(void** cursor) {
        reinterpret_cast<OrderedTreeCursor*>(cursor)->Next(Nil);
    }

    void** PostAdvance(void** out, OrderedTreeAdvance* advance);

private:
    template <unsigned Identity, OrderedTreeNilByte Nil>
    friend struct OrderedTreeDecrementEntries;
    template <unsigned Identity, OrderedTreeNilByte Nil>
    friend struct OrderedTreeIncrementEntries;
    struct NativeAdvanceReply {
        void* eax;
        unsigned edx;
    };
    static_assert(sizeof(NativeAdvanceReply) == 8);
    static_assert(offsetof(NativeAdvanceReply, edx) == 4);
    NativeAdvanceReply NextWithReplies(OrderedTreeNilByte nil,
                                       unsigned incomingEdx) volatile;

    NativeAdvanceReply PreviousWithReplies(OrderedTreeNilByte nil,
                                           unsigned incomingEdx) volatile;

    template <unsigned Identity, OrderedTreeAdvance* Advance>
    friend struct OrderedTreePostfixEntries;
    void** PostAdvanceFromArgument(void** volatile* outCell,
                                   OrderedTreeAdvance* advance);
};
static_assert(sizeof(OrderedTreeCursor) == 4);
static_assert(offsetof(OrderedTreeCursor, current) == 0);
}  // namespace nfs::containers
