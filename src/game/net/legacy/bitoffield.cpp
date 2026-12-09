#include "core/hook.h"
#include "core/original.h"
#include "game/memory/legacy/memory.h"

namespace nfs::shape5 {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// Three arguments, the third is the object and the second is what it gets.
// Both originals are cdecl wrappers ending on a bare `ret` right after the
// call, so the answer is whatever the far end left in eax; one of the two far
// ends (0x00790F90) is ours, which is why this is CodeAt and not OriginalAt.
template <unsigned Target>
unsigned CallOnThirdOfThree(void*, void* arg, void* self) {
    return CodeAt<unsigned NFS_THISCALL(void*, void*)>(Target)(self, arg);
}

// One bit out of a word in the object the argument points at.
template <unsigned Shift>
unsigned BitOfField(void** holder) {
    return (At<unsigned>(*holder, 0xf8) >> Shift) & 1u;
}

}  // namespace nfs::shape5

namespace {

NFS_BIND_CODE(0x0078f4f0, nfs::shape5::CallOnThirdOfThree<0x78c7c0u>);
NFS_DIAGNOSTIC_CODE(0x0078f4f0, nfs::shape5::CallOnThirdOfThree<0x78c7c0u>);
NFS_BIND_CODE(0x00792680, nfs::shape5::CallOnThirdOfThree<0x790f90u>);
NFS_DIAGNOSTIC_CODE(0x00792680, nfs::shape5::CallOnThirdOfThree<0x790f90u>);
NFS_BIND_CODE(0x008371e0, nfs::shape5::BitOfField<0x13u>);
NFS_DIAGNOSTIC_CODE(0x008371e0, nfs::shape5::BitOfField<0x13u>);
NFS_BIND_CODE(0x00837360, nfs::shape5::BitOfField<0x19u>);
NFS_DIAGNOSTIC_CODE(0x00837360, nfs::shape5::BitOfField<0x19u>);
NFS_BIND_CODE(0x00837380, nfs::shape5::BitOfField<0xcu>);
NFS_DIAGNOSTIC_CODE(0x00837380, nfs::shape5::BitOfField<0xcu>);

}  // namespace
