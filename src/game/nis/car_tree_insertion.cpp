#include "game/containers/ordered_tree_cursor.h"
#include "game/nis/nisactivity.h"

#include "core/original.h"

namespace nfs::nis {
namespace {
using Word = unsigned __attribute__((may_alias));
using InsertNode = volatile unsigned* NFS_THISCALL(
    NISCarTree*, volatile unsigned*, bool, NISCarNode*, const volatile NISCarValue*);
struct __attribute__((may_alias)) InsertResult {
    unsigned volatile node;
    unsigned char inserted;
    unsigned char unknown05[3];
};
using InsertUnique = InsertResult* NFS_THISCALL(
    NISCarTree*, InsertResult*, const volatile NISCarValue*);

unsigned ReadKey(const volatile unsigned* key) {
    return *reinterpret_cast<const volatile Word*>(key);
}
volatile unsigned* InsertAt(NISCarTree* tree, volatile unsigned* result,
                           bool left, NISCarNode* where,
                           const volatile NISCarValue* value) {
    CodeAt<InsertNode>(0x006fa770u)(tree, result, left, where, value);
    // Native returns the captured caller output, independently of Insert's EAX.
    return result;
}
volatile unsigned* InsertWithoutHint(NISCarTree* tree,
                                    volatile NISCarInsertArguments* arguments,
                                    const volatile NISCarValue* value) {
    InsertResult local;
    auto* const inserted = CodeAt<InsertUnique>(0x006fb730u)(tree, &local, value);
    const unsigned node = inserted->node;
    volatile unsigned* const result = arguments->result;
    *reinterpret_cast<volatile Word*>(result) = node;
    return result;
}
}  // namespace

NISCarCell* volatile* NISCarTree::IndexIncoming(
    volatile NISCarIndexArguments* arguments) {
    NISCarNode* candidate = head;
    NISCarNode* node = candidate->parent;
    const bool initialNil = node->isNil != 0;
    const volatile unsigned* const key = arguments->key;
    if (!initialNil) {
        const unsigned wanted = ReadKey(key);
        do {
            if (node->key < wanted) {
                node = node->right;
            } else {
                candidate = node;
                node = node->left;
            }
        } while (node->isNil == 0);
    }
    if (candidate != head) {
        const unsigned wanted = ReadKey(key);
        if (wanted >= candidate->key) return &candidate->cell;
    }
    volatile NISCarValue value;
    value.key = ReadKey(key);
    value.cell = nullptr;
    // The native local iterator is the original incoming key-pointer word.
    auto* const output = reinterpret_cast<volatile unsigned*>(&arguments->key);
    volatile unsigned* const inserted = InsertWithHint(output, candidate, &value);
    auto* const selected = reinterpret_cast<NISCarNode*>(
        *reinterpret_cast<const volatile Word*>(inserted));
    return &selected->cell;
}

NISCarCell* volatile* NISCarTree::Index(const volatile unsigned* key) {
    volatile NISCarIndexArguments outgoing{key};
    return IndexIncoming(&outgoing);
}

volatile unsigned* NISCarTree::InsertWithHintIncoming(
    volatile NISCarInsertArguments* arguments) {
    if (count == 0) {
        const volatile NISCarValue* const value = arguments->value;
        NISCarNode* const sentinel = head;
        volatile unsigned* const result = arguments->result;
        return InsertAt(this, result, true, sentinel, value);
    }
    NISCarNode* const sentinel = head;
    NISCarNode* const first = sentinel->left;
    const volatile NISCarValue* const value = arguments->value;
    NISCarNode* const hint = arguments->hint;
    if (hint == first) {
        const unsigned wanted = value->key;
        if (wanted < hint->key) {
            volatile unsigned* const result = arguments->result;
            return InsertAt(this, result, true, hint, value);
        }
    } else if (hint == sentinel) {
        NISCarNode* const largest = sentinel->right;
        const unsigned lastKey = largest->key;
        if (lastKey < value->key) {
            volatile unsigned* const result = arguments->result;
            return InsertAt(this, result, false, largest, value);
        }
    } else {
        const unsigned wanted = value->key;
        if (hint->key > wanted) {
            // Prev and Next overwrite the incoming S12 value-pointer cell.
            arguments->value = reinterpret_cast<const volatile NISCarValue*>(hint);
            reinterpret_cast<volatile ::nfs::containers::OrderedTreeCursor*>(
                reinterpret_cast<volatile unsigned*>(&arguments->value))->Previous(
                    ::nfs::containers::OrderedTreeNilByte::Byte15);
            NISCarNode* const previous = reinterpret_cast<NISCarNode*>(
                const_cast<NISCarValue*>(arguments->value));
            if (previous->key < wanted) {
                NISCarNode* const right = previous->right;
                const bool rightNil = right->isNil != 0;
                volatile unsigned* const result = arguments->result;
                return InsertAt(this, result, !rightNil,
                                rightNil ? previous : hint, value);
            }
        }
        if (hint->key < wanted) {
            arguments->value = reinterpret_cast<const volatile NISCarValue*>(hint);
            reinterpret_cast<volatile ::nfs::containers::OrderedTreeCursor*>(reinterpret_cast<volatile unsigned*>(&arguments->value))->Next(
                ::nfs::containers::OrderedTreeNilByte::Byte15);
            NISCarNode* const next = reinterpret_cast<NISCarNode*>(
                const_cast<NISCarValue*>(arguments->value));
            if (next == head || wanted < next->key) {
                NISCarNode* const right = hint->right;
                const bool rightNil = right->isNil != 0;
                volatile unsigned* const result = arguments->result;
                return InsertAt(this, result, !rightNil,
                                rightNil ? hint : next, value);
            }
        }
    }
    return InsertWithoutHint(this, arguments, value);
}

volatile unsigned* NISCarTree::InsertWithHint(volatile unsigned* result,
                                             NISCarNode* hint,
                                             const volatile NISCarValue* value) {
    volatile NISCarInsertArguments outgoing{result, hint, value};
    return InsertWithHintIncoming(&outgoing);
}
}  // namespace nfs::nis
