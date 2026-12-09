#include "core/hook.h"
#include "core/original.h"
#include "game/attrib/database/database.h"

namespace nfs::attrib {

unsigned NFS_THISCALL IndexTable::EraseKey(IndexTable* table, unsigned key) {
    const unsigned index = table->FindIndex(key);
    return table->Erase(index);
}

void* NFS_THISCALL GetValuePtr(void* owner, unsigned key, int index);
void* DefaultValuePtr(unsigned);

}  // namespace nfs::attrib

namespace nfs::shape20 {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

template <unsigned Key>
float NFS_THISCALL AttribFloatByKey(void* owner) {
    const void* value = ::nfs::attrib::GetValuePtr(owner, Key, 0);
    if (value == nullptr) {
        value = ::nfs::attrib::DefaultValuePtr(4u);
    }
    return *static_cast<const float*>(value);
}

// A thing is made from a field of the source and then bound to the object. The
// maker hands back what the binder takes, which is why neither call keeps it.
template <unsigned Make, unsigned Bind>
void* NFS_THISCALL MakeThenBind(void* self, void* source, void* extra) {
    void* const made =
        CodeAt<void* NFS_THISCALL(void*, void*, void*)>(Make)(
            self, At<void*>(source, 0x34), extra);
    CodeAt<void NFS_THISCALL(void*, void*)>(Bind)(self, made);
    return self;
}

}  // namespace nfs::shape20

namespace {

NFS_BIND_CODE(0x005dcee0, nfs::shape20::AttribFloatByKey<0x8f186ac4u>);
NFS_DIAGNOSTIC_CODE(0x005dcee0, nfs::shape20::AttribFloatByKey<0x8f186ac4u>);
NFS_BIND_CODE(0x005dcf00, nfs::shape20::AttribFloatByKey<0xe8c24416u>);
NFS_DIAGNOSTIC_CODE(0x005dcf00, nfs::shape20::AttribFloatByKey<0xe8c24416u>);
NFS_BIND_CODE(0x005dcf20, nfs::shape20::AttribFloatByKey<0x1823b89eu>);
NFS_DIAGNOSTIC_CODE(0x005dcf20, nfs::shape20::AttribFloatByKey<0x1823b89eu>);

NFS_BIND_CODE(0x00456e10, nfs::attrib::IndexTable::EraseKey);
NFS_DIAGNOSTIC_CODE(0x00456e10, nfs::attrib::IndexTable::EraseKey);
NFS_BIND_CODE(0x00456f20, nfs::attrib::IndexTable::EraseKey);
NFS_DIAGNOSTIC_CODE(0x00456f20, nfs::attrib::IndexTable::EraseKey);

NFS_BIND_CODE(0x006b0ce0, nfs::shape20::MakeThenBind<0x6a5800u, 0x6a5440u>);
NFS_DIAGNOSTIC_CODE(0x006b0ce0, nfs::shape20::MakeThenBind<0x6a5800u, 0x6a5440u>);
NFS_BIND_CODE(0x006b0d10, nfs::shape20::MakeThenBind<0x6a58e0u, 0x6a53d0u>);
NFS_DIAGNOSTIC_CODE(0x006b0d10, nfs::shape20::MakeThenBind<0x6a58e0u, 0x6a53d0u>);
NFS_BIND_CODE(0x006b0d40, nfs::shape20::MakeThenBind<0x6a59c0u, 0x6a54b0u>);
NFS_DIAGNOSTIC_CODE(0x006b0d40, nfs::shape20::MakeThenBind<0x6a59c0u, 0x6a54b0u>);
NFS_BIND_CODE(0x006b0d70, nfs::shape20::MakeThenBind<0x6a5aa0u, 0x6a5590u>);
NFS_DIAGNOSTIC_CODE(0x006b0d70, nfs::shape20::MakeThenBind<0x6a5aa0u, 0x6a5590u>);
NFS_BIND_CODE(0x006b0da0, nfs::shape20::MakeThenBind<0x6a5b80u, 0x6a5670u>);
NFS_DIAGNOSTIC_CODE(0x006b0da0, nfs::shape20::MakeThenBind<0x6a5b80u, 0x6a5670u>);
NFS_BIND_CODE(0x006b0dd0, nfs::shape20::MakeThenBind<0x6a5c60u, 0x6a5600u>);
NFS_DIAGNOSTIC_CODE(0x006b0dd0, nfs::shape20::MakeThenBind<0x6a5c60u, 0x6a5600u>);
NFS_BIND_CODE(0x006b0e00, nfs::shape20::MakeThenBind<0x6a5d40u, 0x6a5520u>);
NFS_DIAGNOSTIC_CODE(0x006b0e00, nfs::shape20::MakeThenBind<0x6a5d40u, 0x6a5520u>);
NFS_BIND_CODE(0x006b0e30, nfs::shape20::MakeThenBind<0x6a5e20u, 0x6a52f0u>);
NFS_DIAGNOSTIC_CODE(0x006b0e30, nfs::shape20::MakeThenBind<0x6a5e20u, 0x6a52f0u>);
NFS_BIND_CODE(0x006b0e60, nfs::shape20::MakeThenBind<0x6a5f00u, 0x6a5280u>);
NFS_DIAGNOSTIC_CODE(0x006b0e60, nfs::shape20::MakeThenBind<0x6a5f00u, 0x6a5280u>);
NFS_BIND_CODE(0x00679870, nfs::shape20::MakeThenBind<0x674c40u, 0x674d20u>);
NFS_DIAGNOSTIC_CODE(0x00679870, nfs::shape20::MakeThenBind<0x674c40u, 0x674d20u>);
NFS_BIND_CODE(0x006b0cb0, nfs::shape20::MakeThenBind<0x6a5700u, 0x6a5360u>);
NFS_DIAGNOSTIC_CODE(0x006b0cb0, nfs::shape20::MakeThenBind<0x6a5700u, 0x6a5360u>);

}  // namespace
