#include "core/hook.h"
#include "core/original.h"

// HintInsertShort, zGameplay.obj.

namespace nfs::race {
namespace {

template <class T>
inline T Read(const void* base, int offset) {
    T value;
    __builtin_memcpy(&value, static_cast<const unsigned char*>(base) + offset,
                     sizeof value);
    return value;
}

// Where the four helpers of one instantiation live. Every one of them is
// thiscall; the operands of their `ret` were read off the originals and are
// written beside the fields here.
struct Helpers {
    unsigned insert_at;        // _Insert(result, addleft, wherenode, value), ret 0x10
    unsigned decrement_at;     // --iterator on the word ecx points at,       ret 0
    unsigned increment_at;     // ++iterator, likewise,                        ret 0
    unsigned insert_value_at;  // insert(pair_out, value),                    ret 0x8
};

inline void CallInsert(const Helpers& helpers, void* self, void* result,
                       int add_left, void* where, const void* value) {
    ::nfs::CodeAt<void NFS_THISCALL(void*, void*, int, void*, const void*)>(
        helpers.insert_at)(self, result, add_left, where, value);
}

// 0x0072BD60's neighbours in this band walk the tree by handing the helper the
// *address* of the iterator: the node pointer is read out of ecx, stepped, and
// written back. Both directions have `ret 0`, so ecx is all they take.
inline unsigned char* Stepped(unsigned address, unsigned char* node) {
    unsigned char* walker = node;
    ::nfs::CodeAt<void NFS_THISCALL(unsigned char**)>(address)(&walker);
    return walker;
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
        unsigned char* const previous = Stepped(helpers.decrement_at, node);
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
        unsigned char* const next = Stepped(helpers.increment_at, node);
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

// 0x005F2DE0. Key is a signed 16-bit word; the head byte sits at +0xF.
void* NFS_THISCALL HintInsertShort_5f2de0(void* self, void* result, void* where,
                                          const void* value) {
    static const Helpers helpers = {CodeAddress(0x005ef860u),
        CodeAddress(0x005e6ec0u), CodeAddress(0x005e6320u),
                                    CodeAddress(0x005f2290u)};
    return HintInsert<short, 0xf>(helpers, self, result, where, value);
}

}  // namespace nfs::race

NFS_BIND_CODE(0x005f2de0, nfs::race::HintInsertShort_5f2de0);
NFS_DIAGNOSTIC_CODE(0x005f2de0, nfs::race::HintInsertShort_5f2de0);
