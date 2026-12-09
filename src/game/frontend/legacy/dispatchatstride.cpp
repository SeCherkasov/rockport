#include "core/hook.h"
#include "core/original.h"
#include "game/memory/legacy/memory.h"
#include "core/original_data/location.h"
#include "game/frontend/original_data/objects.h"

namespace nfs::shape5 {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// Two arguments, and the first of them is the object the call is made on.
template <unsigned Target>
unsigned CallOnFirstOfTwo(void* self, void* arg) {
    return CodeAt<unsigned NFS_THISCALL(void*, void*)>(Target)(self, arg);
}

// Two arguments, and the second of them is the object.
template <unsigned Target>
unsigned CallOnSecondOfTwo(void* arg, void* self) {
    return CodeAt<unsigned NFS_THISCALL(void*, void*)>(Target)(self, arg);
}

// The index picks a record out of the array the object keeps, and the call is
// made on the record with the first and third arguments.
template <unsigned Target>
void NFS_THISCALL DispatchAtStride(void* self, void* a, unsigned index,
                                   void* b) {
    unsigned char* item = At<unsigned char*>(self, 0x20) + index * 0x38u;
    CodeAt<void NFS_THISCALL(void*, void*, void*)>(Target)(item, a, b);
}

// Two floats are asked for through pointers to the caller's own stack and only
// the first of them is the answer. Same shape as ComputePair, with the two
// pointers the other way round.
template <unsigned Target>
float ComputePairSwapped(void* arg) {
    float out[2];
    // `CodeAt`, not `OriginalAt`: the original makes a plain `call Target`
    // here, and some of the targets are addresses we have since replaced.
    CodeAt<void(void*, float*, float*)>(Target)(arg, &out[0], &out[1]);
    return out[0];
}

// One reference is let go. The count is written back before the test, and the
// answer is the count itself while it is still positive.
template <unsigned Field, unsigned Slot>
unsigned NFS_THISCALL ReleaseRef(void* self) {
    int left = At<int>(self, Field) - 1;
    At<int>(self, Field) = left;
    if (left > 0) {
        return static_cast<unsigned>(left);
    }
    void** vtable = *reinterpret_cast<void***>(self);
    reinterpret_cast<void (NFS_THISCALL *)(void*, unsigned)>(
        vtable[Slot / 4])(self, 1u);
    return 0u;
}

// The list is walked a given number of steps, and the walk stops early at its
// end. A count of zero answers with the first node.
template <unsigned Field>
void* NFS_THISCALL StepList(void* self, unsigned count) {
    void* node = At<void*>(self, Field);
    if (node == nullptr) {
        return nullptr;
    }
    for (unsigned i = 0; i != count; ++i) {
        node = At<void*>(node, 4);
        if (node == nullptr) {
            return nullptr;
        }
    }
    return node;
}

// The node in the slot, or the object's own first word when the slot names the
// object itself, stepped back to the record in front of it.
inline void* NFS_THISCALL NodeBeforeUnless(void* self, void** slot) {
    void* node = *slot;
    if (node == self) {
        node = *reinterpret_cast<void**>(self);
    }
    if (node == nullptr) {
        return nullptr;
    }
    return static_cast<unsigned char*>(node) - 4;
}

// A constructor that fills two fields with a word meant to be recognised in a
// dump rather than read as a number, and then writes the table.
template <unsigned A, unsigned B, auto Vtable>
void* NFS_THISCALL ConstructWithPoison(void* self) {
    At<unsigned>(self, A) = 0xabadcafeu;
    At<unsigned>(self, B) = 0xabadcafeu;
    At<unsigned>(self, 0) = Vtable.Address();
    return self;
}

}  // namespace nfs::shape5

namespace {

NFS_BIND_CODE(0x00517450, nfs::shape5::ReleaseRef<0x4u, 0x10u>);
NFS_DIAGNOSTIC_CODE(0x00517450, nfs::shape5::ReleaseRef<0x4u, 0x10u>);
NFS_BIND_CODE(0x00519bd0, nfs::shape5::CallOnSecondOfTwo<0x512ef0u>);
NFS_DIAGNOSTIC_CODE(0x00519bd0, nfs::shape5::CallOnSecondOfTwo<0x512ef0u>);
NFS_BIND_CODE(0x00519cf0, nfs::shape5::CallOnSecondOfTwo<0x5135e0u>);
NFS_DIAGNOSTIC_CODE(0x00519cf0, nfs::shape5::CallOnSecondOfTwo<0x5135e0u>);
NFS_BIND_CODE(0x00519d30, nfs::shape5::NodeBeforeUnless);
NFS_DIAGNOSTIC_CODE(0x00519d30, nfs::shape5::NodeBeforeUnless);
NFS_BIND_CODE(0x0051a0f0, nfs::shape5::ComputePairSwapped<0x514fd0u>);
NFS_DIAGNOSTIC_CODE(0x0051a0f0, nfs::shape5::ComputePairSwapped<0x514fd0u>);
NFS_BIND_CODE(0x00522f50, nfs::shape5::CallOnFirstOfTwo<0x522f00u>);
NFS_DIAGNOSTIC_CODE(0x00522f50, nfs::shape5::CallOnFirstOfTwo<0x522f00u>);
NFS_BIND_CODE(0x005264b0, nfs::shape5::ReleaseRef<0x4u, 0x20u>);
NFS_DIAGNOSTIC_CODE(0x005264b0, nfs::shape5::ReleaseRef<0x4u, 0x20u>);
NFS_BIND_CODE(0x00527e60, nfs::shape5::ComputePairSwapped<0x524ee0u>);
NFS_DIAGNOSTIC_CODE(0x00527e60, nfs::shape5::ComputePairSwapped<0x524ee0u>);
NFS_BIND_CODE(0x005b0680, nfs::shape5::StepList<0x1cu>);
NFS_DIAGNOSTIC_CODE(0x005b0680, nfs::shape5::StepList<0x1cu>);
NFS_BIND_CODE(0x005b0b90, nfs::shape5::ConstructWithPoison<0x4u, 0x8u, NFS_COPY_LOCATION(rdata_008A2C68, 0x28)>);
NFS_DIAGNOSTIC_CODE(0x005b0b90, nfs::shape5::ConstructWithPoison<0x4u, 0x8u, NFS_COPY_LOCATION(rdata_008A2C68, 0x28)>);
NFS_BIND_CODE(0x005c1bc0, nfs::shape5::DispatchAtStride<0x5c0a70u>);
NFS_DIAGNOSTIC_CODE(0x005c1bc0, nfs::shape5::DispatchAtStride<0x5c0a70u>);
NFS_BIND_CODE(0x005c1be0, nfs::shape5::DispatchAtStride<0x5c09e0u>);
NFS_DIAGNOSTIC_CODE(0x005c1be0, nfs::shape5::DispatchAtStride<0x5c09e0u>);
NFS_BIND_CODE(0x005c1c00, nfs::shape5::DispatchAtStride<0x5c0b70u>);
NFS_DIAGNOSTIC_CODE(0x005c1c00, nfs::shape5::DispatchAtStride<0x5c0b70u>);
NFS_BIND_CODE(0x005c1c20, nfs::shape5::DispatchAtStride<0x5c0ae0u>);
NFS_DIAGNOSTIC_CODE(0x005c1c20, nfs::shape5::DispatchAtStride<0x5c0ae0u>);

}  // namespace
