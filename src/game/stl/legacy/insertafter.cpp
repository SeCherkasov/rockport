#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"

namespace nfs::sweep08 {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
const T& At(const void* base, unsigned offset) {
    return *reinterpret_cast<const T*>(static_cast<const unsigned char*>(base) + offset);
}

}  // namespace

// 0x00577D20 -- inserts `node` right after `anchor` in a doubly-linked list
// (prev at +0x00, next at +0x04) and returns node-4, the raw stored form.
void* NFS_STDCALL InsertAfter_577d20(void* anchor, unsigned char* node) {
    unsigned char* anc = static_cast<unsigned char*>(anchor);
    unsigned char* oldNext = At<unsigned char*>(anc, 4);
    At<unsigned char*>(oldNext, 0) = node;
    At<unsigned char*>(anc, 4) = node;
    At<unsigned char*>(node, 4) = oldNext;
    At<unsigned char*>(node, 0) = anc;
    return node - 4;
}
NFS_BIND_CODE(0x00577D20, nfs::sweep08::InsertAfter_577d20);
NFS_DIAGNOSTIC_CODE(0x00577D20, nfs::sweep08::InsertAfter_577d20);

// 0x00577D40 -- the mirror image: inserts `node` right before `anchor`.
void* NFS_STDCALL InsertBefore_577d40(void* anchor, unsigned char* node) {
    unsigned char* anc = static_cast<unsigned char*>(anchor);
    unsigned char* oldPrev = At<unsigned char*>(anc, 0);
    At<unsigned char*>(anc, 0) = node;
    At<unsigned char*>(oldPrev, 4) = node;
    At<unsigned char*>(node, 4) = anc;
    At<unsigned char*>(node, 0) = oldPrev;
    return node - 4;
}
NFS_BIND_CODE(0x00577D40, nfs::sweep08::InsertBefore_577d40);
NFS_DIAGNOSTIC_CODE(0x00577D40, nfs::sweep08::InsertBefore_577d40);

}  // namespace nfs::sweep08
