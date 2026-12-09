#include "core/hook.h"
#include "core/original.h"

// Building a Huffman tree from symbol weights for the VP6 decoder (the tree
// of 12-byte nodes {left, right, -} that video/huffcoeffs.cpp walks). The
// builder's one caller is 0x00800478, reached from the frame decoder
// 0x00800ECC (video/decodeframe.cpp).
//
// The work list is a frame array of 12-byte entries: +0x0 the next entry
// of the list sorted by weight (-1 ends it), +0x4 the weight, +0x8 a word
// whose low byte is (label << 1) | leaf -- the upper three bytes are never
// written and carry whatever the frame held, as in the original.

namespace nfs::video {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x0080855B, 73 bytes. Links entry `index` into the list starting at
// *head, before the first entry whose weight is not smaller than its own
// (signed; ties go first). Answers the entry it was linked in front of
// (-1 at the end). Takes the entries in edx and the index in ecx, the head
// on the stack, which the caller removes: regparm(3) with eax unused.
int NFS_REGPARM3 Insert_80855b(int /*eax*/, unsigned char* entries,
                               int index, int* head) {
    int current = *head;
    int previous = current;
    if (current != -1) {
        const int weight = At<int>(entries, index * 12 + 4);
        do {
            if (weight <= At<int>(entries, current * 12 + 4)) {
                break;
            }
            previous = current;
            current = At<int>(entries, current * 12);
        } while (current != -1);
    }
    if (current == *head) {
        *head = index;
    } else {
        At<int>(entries, previous * 12) = index;
    }
    At<int>(entries, index * 12) = current;
    return current;
}

// 0x008085A4, 322 bytes. Builds the tree for `count` weights into `out`.
// Every weight of zero is raised to 1 in place (0x008085E7). Leaf entries
// get label i with the leaf bit (0x008085CA..0x008085D7, bits 1..7 only)
// and are sorted through 0x0080855B. Then the two lightest entries are
// joined, from the top record of `out` down: the record takes both words
// +0x8 as its left and right (integer copies) and the left share of the
// sum, (left << 8) / sum (signed `idiv`), as its byte +0x8; a new entry
// with the sum and the next lower label (no leaf bit) is sorted back in.
// Until one entry is left. cdecl, bare `ret`.
using Build8085a4InsertFn = int NFS_REGPARM3(int eax, unsigned char* entries,
                                             int index, int* head);

void Build_8085a4(unsigned char* out, int* weights, int count) {
    alignas(4) unsigned char entries[0x300];
    int head = 0;
    int label = count - 1;
    for (int i = 0; i < count; ++i) {
        unsigned char* const entry = entries + i * 12;
        const unsigned bits = At<unsigned>(entry, 8);
        At<unsigned>(entry, 8) =
            ((((static_cast<unsigned>(i) * 2u) ^ bits) & 0xfeu) ^ bits) | 1u;
        if (weights[i] == 0) {
            weights[i] = 1;
        }
        At<int>(entry, 0) = -1;
        At<int>(entry, 4) = weights[i];
    }
    int next = count;
    for (int i = 1; i < count; ++i) {
        ::nfs::Named<Build8085a4InsertFn>(&::nfs::video::Insert_80855b)(0, entries, i, &head);
    }

    int second = At<int>(entries, head * 12);
    if (second == -1) {
        return;
    }
    unsigned char* joined = entries + count * 12;
    unsigned char* record = out + (count - 1) * 12;
    do {
        const int first = head;
        const int left = At<int>(entries, first * 12 + 4);
        const int sum = At<int>(entries, second * 12 + 4) + left;
        record -= 12;
        At<unsigned>(record, 0) = At<unsigned>(entries, first * 12 + 8);
        At<unsigned>(record, 4) = At<unsigned>(entries, second * 12 + 8);
        const int share = static_cast<int>(static_cast<unsigned>(left) << 8) /
                          sum;
        --label;
        const unsigned kept = At<unsigned>(joined, 8) & 0xffffff00u;
        At<int>(joined, 0) = -1;
        At<int>(joined, 4) = sum;
        record[8] = static_cast<unsigned char>(share);
        At<unsigned>(joined, 8) =
            ((static_cast<unsigned>(label) & 0x7fu) << 1) | kept;
        head = At<int>(entries, second * 12);
        ::nfs::Named<Build8085a4InsertFn>(&::nfs::video::Insert_80855b)(0, entries, next,
                                                        &head);
        ++next;
        joined += 12;
        second = At<int>(entries, head * 12);
    } while (second != -1);
}

}  // namespace nfs::video

NFS_BIND_CODE(0x0080855b, nfs::video::Insert_80855b);
NFS_DIAGNOSTIC_CODE(0x0080855b, nfs::video::Insert_80855b);
NFS_BIND_CODE(0x008085a4, nfs::video::Build_8085a4);
NFS_DIAGNOSTIC_CODE(0x008085a4, nfs::video::Build_8085a4);
