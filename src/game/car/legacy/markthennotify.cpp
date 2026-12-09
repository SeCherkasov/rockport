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

NFS_BIND_CODE(0x00686b00, nfs::shape8::AskFieldOrFalse<0x68u, 0x6f25e0u>);
NFS_DIAGNOSTIC_CODE(0x00686b00, nfs::shape8::AskFieldOrFalse<0x68u, 0x6f25e0u>);
NFS_BIND_CODE(0x00687010, nfs::shape8::AskFieldVirtual<0xd8u, 0x1cu>);
NFS_DIAGNOSTIC_CODE(0x00687010, nfs::shape8::AskFieldVirtual<0xd8u, 0x1cu>);

}  // namespace
