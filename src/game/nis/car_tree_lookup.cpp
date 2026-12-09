#include "game/nis/nisactivity.h"

namespace nfs::nis {
namespace {
using Word = unsigned __attribute__((may_alias));
unsigned ReadKey(const volatile unsigned* address) {
    return *reinterpret_cast<const volatile Word*>(address);
}
}
static_assert(sizeof(NISCarFindArguments) == 8);
static_assert(offsetof(NISCarFindArguments, key) == 4);

volatile unsigned* NISCarTree::FindIncoming(
    volatile NISCarFindArguments* arguments) {
    NISCarNode* candidate = head;
    NISCarNode* node = candidate->parent;
    const bool initialNil = node->isNil != 0;
    const volatile unsigned* const keyAddress = arguments->key;
    if (!initialNil) {
        const unsigned wanted = ReadKey(keyAddress);
        do {
            if (node->key < wanted) {
                node = node->right;
            } else {
                candidate = node;
                node = node->left;
            }
        } while (node->isNil == 0);
    }
    NISCarNode* const currentHead = head;
    const bool missing = candidate == currentHead;
    // Native overwrites its incoming key-pointer cell before the final key read.
    arguments->key = reinterpret_cast<const volatile unsigned*>(candidate);
    NISCarNode* selected = candidate;
    if (missing) {
        selected = currentHead;
    } else {
        const unsigned wanted = ReadKey(keyAddress);
        if (wanted < candidate->key) selected = currentHead;
    }
    volatile unsigned* const result = arguments->result;
    *reinterpret_cast<volatile Word*>(result) = reinterpret_cast<unsigned>(selected);
    return result;
}

volatile unsigned* NISCarTree::Find(volatile unsigned* result,
                                  const volatile unsigned* key) {
    volatile NISCarFindArguments outgoing{result, key};
    return FindIncoming(&outgoing);
}
}  // namespace nfs::nis
