#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"
#include "platform/win32/collidewatch.h"

namespace nfs::shape8 {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// The question is put to whatever the field holds, and an empty field answers
// no on its own.
template <unsigned Field, unsigned Target>
unsigned char NFS_THISCALL AskFieldOrFalse(void* self, void* a) {
    void* field = At<void*>(self, Field);
    if (field == nullptr) {
        return 0;
    }
    return CodeAt<unsigned char NFS_THISCALL(void*, void*)>(Target)(field,
                                                                        a);
}

// What the field holds is let go through its own table, and the field is
// emptied afterwards.
template <unsigned Field, unsigned Slot>
void NFS_THISCALL ReleaseFieldVirtual(void* self) {
    void* field = At<void*>(self, Field);
    if (field == nullptr) {
        return;
    }
    void** vtable = *reinterpret_cast<void***>(field);
    reinterpret_cast<void (NFS_THISCALL *)(void*)>(vtable[Slot / 4])(field);
    At<unsigned>(self, Field) = 0u;
}

}  // namespace nfs::shape8

namespace {

NFS_BIND_CODE(0x006e9f60, nfs::shape8::ReleaseFieldVirtual<0x6cu, 0x4u>);
NFS_DIAGNOSTIC_CODE(0x006e9f60, nfs::shape8::ReleaseFieldVirtual<0x6cu, 0x4u>);
NFS_BIND_CODE(0x006f2630, nfs::shape8::AskFieldOrFalse<0x34u, 0x6f25e0u>);
NFS_DIAGNOSTIC_CODE(0x006f2630, nfs::shape8::AskFieldOrFalse<0x34u, 0x6f25e0u>);
NFS_BIND_CODE(0x006fc1f0, nfs::shape8::AskFieldOrFalse<0x34u, 0x6fc060u>);
NFS_DIAGNOSTIC_CODE(0x006fc1f0, nfs::shape8::AskFieldOrFalse<0x34u, 0x6fc060u>);

}  // namespace
