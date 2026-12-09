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

// The question is passed to whatever the field holds, through that object's own
// table, and an empty field answers nothing.
template <unsigned Field, unsigned Slot>
unsigned NFS_THISCALL AskFieldVirtual(void* self) {
    void* field = At<void*>(self, Field);
    if (field == nullptr) {
        return 0u;
    }
    void** vtable = *reinterpret_cast<void***>(field);
    return reinterpret_cast<unsigned (NFS_THISCALL *)(void*)>(
        vtable[Slot / 4])(field);
}

}  // namespace nfs::shape8

namespace {

NFS_BIND_CODE(0x006882b0, nfs::shape8::AskFieldVirtual<0xdcu, 0x10u>);
NFS_DIAGNOSTIC_CODE(0x006882b0, nfs::shape8::AskFieldVirtual<0xdcu, 0x10u>);
NFS_BIND_CODE(0x006882d0, nfs::shape8::AskFieldVirtual<0xdcu, 0x10u>);
NFS_DIAGNOSTIC_CODE(0x006882d0, nfs::shape8::AskFieldVirtual<0xdcu, 0x10u>);

}  // namespace
