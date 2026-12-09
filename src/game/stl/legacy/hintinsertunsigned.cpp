#include "game/containers/ordered_tree_cursor.h"
#include "core/hook.h"
#include "core/original.h"

// HintInsertUnsigned, zGameplay.obj.

namespace nfs::stl {
namespace {

template <class T>
inline T Read(const void* base, int offset) {
    T value;
    __builtin_memcpy(&value, static_cast<const unsigned char*>(base) + offset,
                     sizeof value);
    return value;
}

// Remaining native helpers; cursor navigation belongs to OrderedTreeCursor.
struct Helpers {
    unsigned insert_at;        // _Insert(result, addleft, wherenode, value), ret 0x10
    unsigned insert_value_at;  // insert(pair_out, value),                    ret 0x8
};

inline void CallInsert(const Helpers& helpers, void* self, void* result,
                       int add_left, void* where, const void* value) {
    ::nfs::CodeAt<void NFS_THISCALL(void*, void*, int, void*, const void*)>(
        helpers.insert_at)(self, result, add_left, where, value);
}

// The shared body. `Key` is the type the original compares with -- its width
// decides whether the compare is a word or a byte pair, and its signedness
// decides `jae`/`jge`. `Nil` is where the node keeps the byte that marks the
// head; the four instantiations put it at 0xF, 0x15 and 0x21 because the value
// that follows the key is a different size in each.
//
// Node layout, the same in all four: +0 left, +4 parent, +8 right, +0xC the
// key. The tree itself keeps its head node at +4 and its size at +8.
//
// The iterator is one word -- the node -- and the answer of the function is a
// class type, so MSVC returns it through a hidden pointer handed in as the
// first stack argument. That pointer is what comes back in eax, and every one
// of the seven exits answers with it.
template <class Key, int Nil>
inline void* HintInsert(const Helpers& helpers, void* self, void* result,
                        void* where, const void* value) {
    unsigned char* const tree = static_cast<unsigned char*>(self);

    // An empty tree has one place to put anything: left of the head.
    if (Read<int>(tree, 8) == 0) {
        CallInsert(helpers, self, result, 1, Read<unsigned char*>(tree, 4),
                   value);
        return result;
    }

    unsigned char* const head = Read<unsigned char*>(tree, 4);
    unsigned char* const node = static_cast<unsigned char*>(where);
    const Key key = Read<Key>(value, 0);

    if (node == Read<unsigned char*>(head, 0)) {
        // The hint is begin(). It holds when the new key sorts before it.
        if (key < Read<Key>(node, 0xc)) {
            CallInsert(helpers, self, result, 1, node, value);
            return result;
        }
    } else if (node == head) {
        // The hint is end(). It holds when the new key sorts after the last.
        unsigned char* const last = Read<unsigned char*>(head, 8);
        if (Read<Key>(last, 0xc) < key) {
            CallInsert(helpers, self, result, 0, last, value);
            return result;
        }
    } else if (key < Read<Key>(node, 0xc)) {
        // The new key sorts before the hint: it belongs after the hint's
        // predecessor, provided that predecessor really is smaller.
        unsigned char* previous = node;
        reinterpret_cast<::nfs::containers::OrderedTreeCursor*>(&previous)->Previous(
            static_cast<::nfs::containers::OrderedTreeNilByte>(Nil));
        if (Read<Key>(previous, 0xc) < key) {
            unsigned char* const right = Read<unsigned char*>(previous, 8);
            if (Read<unsigned char>(right, Nil) != 0) {
                CallInsert(helpers, self, result, 0, previous, value);
            } else {
                CallInsert(helpers, self, result, 1, node, value);
            }
            return result;
        }
    } else if (Read<Key>(node, 0xc) < key) {
        // The new key sorts after the hint: it belongs before the hint's
        // successor. end() counts as a successor that is always big enough --
        // the original spells that as a compare against the head node, and the
        // compare with the successor's key is skipped when it matches.
        unsigned char* next = node;
        reinterpret_cast<::nfs::containers::OrderedTreeCursor*>(&next)->Next(
            static_cast<::nfs::containers::OrderedTreeNilByte>(Nil));
        if (next == Read<unsigned char*>(tree, 4) ||
            key < Read<Key>(next, 0xc)) {
            unsigned char* const right = Read<unsigned char*>(node, 8);
            if (Read<unsigned char>(right, Nil) != 0) {
                CallInsert(helpers, self, result, 0, node, value);
            } else {
                CallInsert(helpers, self, result, 1, next, value);
            }
            return result;
        }
    }
    // The remaining case -- the hint's key equals the new one -- reaches the
    // generic insert with no compare of its own: the original jumps straight to
    // the `jae` on the flags of the compare it already did.

    // Nothing above fit, so the plain insert does the search itself. It answers
    // a pair<iterator,bool> through its own hidden pointer, and only the
    // iterator half is passed on.
    unsigned char* pair[2];
    unsigned char* const* const answer =
        ::nfs::CodeAt<unsigned char* const* NFS_THISCALL(void*, void*,
                                                          const void*)>(
            helpers.insert_value_at)(self, pair, value);
    unsigned char* const inserted = answer[0];
    __builtin_memcpy(result, &inserted, sizeof inserted);
    return result;
}

}  // namespace

// 0x005F8AC0. Key is an unsigned 32-bit word; the head byte sits at +0x21.
void* NFS_THISCALL HintInsertUnsigned_5f8ac0(void* self, void* result,
                                             void* where, const void* value) {
    static const Helpers helpers = {CodeAddress(0x005f79d0u),
        CodeAddress(0x005f84a0u)};
    return HintInsert<unsigned, 0x21>(helpers, self, result, where, value);
}

}  // namespace nfs::stl

namespace nfs::stl {
// 0x0061F9D0. The same key and layout as 0x005F8AC0, with separate native helpers.
void* NFS_THISCALL HintInsertUnsigned_61f9d0(void* self, void* result,
                                             void* where, const void* value) {
    static const Helpers helpers = {CodeAddress(0x0061f200u),
        CodeAddress(0x0061f7e0u)};
    return HintInsert<unsigned, 0x21>(helpers, self, result, where, value);
}

}  // namespace nfs::stl

NFS_BIND_CODE(0x005f8ac0, nfs::stl::HintInsertUnsigned_5f8ac0);
NFS_DIAGNOSTIC_CODE(0x005f8ac0, nfs::stl::HintInsertUnsigned_5f8ac0);
NFS_BIND_CODE(0x0061f9d0, nfs::stl::HintInsertUnsigned_61f9d0);
NFS_DIAGNOSTIC_CODE(0x0061f9d0, nfs::stl::HintInsertUnsigned_61f9d0);
