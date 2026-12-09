#include "game/file/archives/huffman_tree.h"
#include "game/file/archives/huffman_encoder.h"
#include <cstddef>
#include <cstdint>

namespace nfs::file {
struct __attribute__((may_alias)) HuffmanTreeArguments { void* context; };
// These two planes occupy native scratch, including names[0], which is not
// initialized before the zero-symbol path reads it.
struct __attribute__((may_alias)) HuffmanTreeWorkspace {
    unsigned char unk_00[0x20];
    unsigned counts[258];
    unsigned names[258];
};
static_assert(sizeof(HuffmanTreeArguments) == 4);
static_assert(offsetof(HuffmanTreeWorkspace, counts) == 0x20);
static_assert(offsetof(HuffmanTreeWorkspace, names) == 0x428);
static_assert(sizeof(HuffmanTreeWorkspace) == 0x830);
namespace {
using Address = std::uintptr_t;
static_assert(sizeof(Address) == 4);
typedef unsigned __attribute__((may_alias)) TreeWord;
volatile TreeWord& Word(void* context, unsigned offset, unsigned index) {
    const Address address = reinterpret_cast<Address>(context) + offset + index * 4u;
    return *reinterpret_cast<volatile TreeWord*>(address);
}
class TreeConstruction {
public:
    TreeConstruction(void* context, volatile HuffmanTreeWorkspace& scratch)
        : heldContext(context), state(*static_cast<volatile HuffmanEncoderState*>(context)),
          workspace(scratch) {}
    unsigned CollectSymbols() {
        workspace.counts[0] = 0;
        unsigned top = 1;
        for (unsigned symbol = 0; symbol != 256u; ++symbol) {
            const unsigned count = state.counts[symbol];
            state.widths[symbol] = 99u;
            if (count != 0) {
                workspace.counts[top] = count;
                workspace.names[top] = symbol;
                ++top;
            }
        }
        state.symbolCount = top - 1u;
        return top;
    }
    unsigned Merge(unsigned top) {
        unsigned node = 256u;
        do {
            MergePair(top, node);
            --top;
            ++node;
        } while (top > 2u);
        return node - 1u;
    }
private:
    void MergePair(unsigned top, unsigned node) {
        unsigned high = workspace.counts[top - 1u];
        unsigned low = workspace.counts[top - 2u];
        unsigned highAt = top - 1u;
        unsigned lowAt = top - 2u;
        if (high < low) {
            const unsigned oldHigh = high;
            high = low;
            low = oldHigh;
            highAt = top - 2u;
            lowAt = top - 1u;
        }
        unsigned step = top - 2u;
        while (step != 0) {
            unsigned taken;
            do {
                taken = workspace.counts[step - 1u];
                --step;
            } while (taken > high);
            if (step == 0) break;
            // Native reloads this selected count after testing the sentinel.
            taken = workspace.counts[step];
            if (taken > low) {
                high = taken;
                highAt = step;
            } else {
                high = low;
                highAt = lowAt;
                low = taken;
                lowAt = step;
            }
        }
        const unsigned sum = low + high;
        const unsigned first = workspace.names[highAt];
        Word(heldContext, offsetof(HuffmanEncoderState, leftChildren), node) = first;
        workspace.counts[highAt] = sum;
        const unsigned second = workspace.names[lowAt];
        workspace.names[highAt] = node;
        const unsigned moved = workspace.counts[top - 1u];
        Word(heldContext, offsetof(HuffmanEncoderState, rightChildren), node) = second;
        workspace.counts[lowAt] = moved;
        const unsigned last = workspace.names[top - 1u];
        workspace.names[lowAt] = last;
    }
    void* const heldContext;
    volatile HuffmanEncoderState& state;
    volatile HuffmanTreeWorkspace& workspace;
};
} // namespace

__attribute__((noipa)) void HuffmanTreeBuilder::BuildIncoming(
    volatile HuffmanTreeArguments& incoming, volatile HuffmanTreeWorkspace& workspace) {
    void* const context = incoming.context;
    TreeConstruction construction(context, workspace);
    const unsigned top = construction.CollectSymbols();
    if (top > 2u) {
        const unsigned root = construction.Merge(top);
        // Tree writes can alias the original incoming context cell.
        void* const freshContext = incoming.context;
        AssignWidths(freshContext, root, 0u);
    } else {
        const unsigned root = workspace.names[top - 1u];
        AssignWidths(context, root, 1u);
    }
}

__attribute__((noipa)) void HuffmanTreeBuilder::AssignWidths(
    void* context, unsigned node, unsigned depth) {
    // Hold this call's context across the left recursion; the right child is
    // deliberately read only after that recursive width publication.
    void* const volatile heldContext = context;
    if (node < 256u) {
        Word(heldContext, offsetof(HuffmanEncoderState, widths), node) = depth;
        return;
    }
    do {
        const unsigned left = Word(heldContext,
            offsetof(HuffmanEncoderState, leftChildren), node);
        ++depth;
        AssignWidths(heldContext, left, depth);
        node = Word(heldContext, offsetof(HuffmanEncoderState, rightChildren), node);
    } while (node >= 256u);
    Word(heldContext, offsetof(HuffmanEncoderState, widths), node) = depth;
}
} // namespace nfs::file
