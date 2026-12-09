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

// A byte goes into a field.
template <unsigned Field>
void NFS_THISCALL StoreByte(void* self, unsigned char value) {
    At<unsigned char>(self, Field) = value;
}

// Two fields cleared. The zero the original clears them with stays in eax.
template <unsigned First, unsigned Second>
unsigned NFS_THISCALL ClearTwoFields(void* self) {
    At<unsigned>(self, First) = 0u;
    At<unsigned>(self, Second) = 0u;
    return 0u;
}

// A constant into a field.
template <unsigned Field, unsigned Value>
void NFS_THISCALL StoreConstant(void* self) {
    At<unsigned>(self, Field) = Value;
}

// The field grows by the argument.
template <unsigned Field>
void NFS_THISCALL AddToField(void* self, unsigned amount) {
    At<unsigned>(self, Field) += amount;
}

}  // namespace nfs::shape5

namespace {

NFS_BIND_CODE(0x00431cb0, nfs::shape5::StoreConstant<0x80u, 0x0u>);
NFS_DIAGNOSTIC_CODE(0x00431cb0, nfs::shape5::StoreConstant<0x80u, 0x0u>);
NFS_BIND_CODE(0x004322e0, nfs::shape5::StoreByte<0x20u>);
NFS_DIAGNOSTIC_CODE(0x004322e0, nfs::shape5::StoreByte<0x20u>);
NFS_BIND_CODE(0x00432300, nfs::shape5::StoreByte<0x21u>);
NFS_DIAGNOSTIC_CODE(0x00432300, nfs::shape5::StoreByte<0x21u>);
NFS_BIND_CODE(0x004323c0, nfs::shape5::StoreByte<0xau>);
NFS_DIAGNOSTIC_CODE(0x004323c0, nfs::shape5::StoreByte<0xau>);
NFS_BIND_CODE(0x004323e0, nfs::shape5::StoreByte<0xbu>);
NFS_DIAGNOSTIC_CODE(0x004323e0, nfs::shape5::StoreByte<0xbu>);
NFS_BIND_CODE(0x00432420, nfs::shape5::StoreConstant<0x40u, 0x0u>);
NFS_DIAGNOSTIC_CODE(0x00432420, nfs::shape5::StoreConstant<0x40u, 0x0u>);
NFS_BIND_CODE(0x004333a0, nfs::shape5::ClearTwoFields<0x24u, 0x28u>);
NFS_DIAGNOSTIC_CODE(0x004333a0, nfs::shape5::ClearTwoFields<0x24u, 0x28u>);
NFS_BIND_CODE(0x00433a50, nfs::shape5::AddToField<0x16cu>);
NFS_DIAGNOSTIC_CODE(0x00433a50, nfs::shape5::AddToField<0x16cu>);
NFS_BIND_CODE(0x00433a80, nfs::shape5::AddToField<0x180u>);
NFS_DIAGNOSTIC_CODE(0x00433a80, nfs::shape5::AddToField<0x180u>);
NFS_BIND_CODE(0x00433c30, nfs::shape5::StoreConstant<0xdcu, 0x0u>);
NFS_DIAGNOSTIC_CODE(0x00433c30, nfs::shape5::StoreConstant<0xdcu, 0x0u>);

}  // namespace
