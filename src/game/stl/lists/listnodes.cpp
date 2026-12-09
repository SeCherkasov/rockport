#include "core/hook.h"
#include "core/original.h"
#include <cstddef>

// The row of small list leaves next to the word vector at 0x41ae50. Four
// distinct bodies, two of them with byte-for-byte twins further down the row.
// Names carry the address because the containers they serve are not known
// yet; each comment states only what the bytes do.

namespace nfs::stl {
namespace listdetail {

// The second word is the pointer to the linked record. The first word
// of that record is copied into the caller's output cell.
struct ListHeadLink {
    void* previous;
    const unsigned* next;
};

__attribute__((naked, noipa))
unsigned* NFS_THISCALL ReadNextRecordWord(const ListHeadLink*, unsigned*) {
    asm volatile("mov %c0(%%ecx),%%eax\n\tmov (%%eax),%%ecx\n\t"
                 "mov 4(%%esp),%%eax\n\tmov %%ecx,(%%eax)\n\tret $4"
                 :: "i"(offsetof(ListHeadLink, next)) : "memory");
}

template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}

}  // namespace listdetail

// 0x0041AD70 -- true when the pointer at +0x04 does not point at the
// object's own embedded node at +0x18: "the list is not empty". The answer
// travels in al.
bool NFS_THISCALL NotEmpty_41ad70(void* self) {
    return listdetail::At<void*>(self, 0x04) !=
           static_cast<unsigned char*>(self) + 0x18;
}

// 0x0041AD90 -- unhook a node from a doubly linked list. The node keeps its
// neighbours at +0x00 and +0x04 and a pointer to the list head slot at
// +0x14; if the head slot points here it is moved to the +0x04 neighbour,
// the neighbours are stitched to each other, and both of this node's links
// are zeroed.
void NFS_THISCALL Unlink_41ad90(void* self) {
    using listdetail::At;
    void** const head = At<void**>(self, 0x14);
    if (*head == self) {
        *head = At<void*>(self, 0x04);
    }
    void* const back  = At<void*>(self, 0x00);
    void* const ahead = At<void*>(self, 0x04);
    if (back != nullptr) {
        At<void*>(back, 0x04) = ahead;
    }
    if (ahead != nullptr) {
        At<void*>(ahead, 0x00) = back;
    }
    At<void*>(self, 0x04) = nullptr;
    At<void*>(self, 0x00) = nullptr;
}

}  // namespace nfs::stl

NFS_BIND_CODE(0x0041ad70, nfs::stl::NotEmpty_41ad70);
NFS_DIAGNOSTIC_CODE(0x0041ad70, nfs::stl::NotEmpty_41ad70);
NFS_BIND_CODE(0x0041ad90, nfs::stl::Unlink_41ad90);
NFS_DIAGNOSTIC_CODE(0x0041ad90, nfs::stl::Unlink_41ad90);
NFS_BIND_CODE(0x006a5010, nfs::stl::Unlink_41ad90);
NFS_DIAGNOSTIC_CODE(0x006a5010, nfs::stl::Unlink_41ad90);
NFS_BIND_CODE(0x0041adc0, nfs::stl::listdetail::ReadNextRecordWord);
NFS_DIAGNOSTIC_CODE(0x0041adc0, nfs::stl::listdetail::ReadNextRecordWord);
NFS_BIND_CODE(0x0041add0, nfs::stl::listdetail::ReadNextRecordWord);
NFS_DIAGNOSTIC_CODE(0x0041add0, nfs::stl::listdetail::ReadNextRecordWord);  // byte-for-byte twin
NFS_BIND_CODE(0x0041af50, nfs::stl::listdetail::ReadNextRecordWord);
NFS_DIAGNOSTIC_CODE(0x0041af50, nfs::stl::listdetail::ReadNextRecordWord);  // byte-for-byte twin
NFS_BIND_CODE(0x00456560, nfs::stl::listdetail::ReadNextRecordWord);
NFS_DIAGNOSTIC_CODE(0x00456560, nfs::stl::listdetail::ReadNextRecordWord);
