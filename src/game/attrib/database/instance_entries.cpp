#include "game/attrib/instances/attrib.h"
#include "core/hook.h"

namespace nfs::attrib {
Array* ArrayInit(Array* destination, unsigned typeKey, unsigned count,
                 unsigned capacity) {
    return Array::InitializeByType(destination, typeKey, count, capacity);
}
Array* ArrayCreate(unsigned typeKey, unsigned count) {
    return Array::Create(typeKey, count);
}
unsigned NFS_THISCALL EntryValueSize(const Entry* self, unsigned base) {
    return self->ValueSize(base);
}
unsigned NFS_THISCALL ClassAllocInstanceData(Class* self) {
    return self->AllocateInstanceData();
}
unsigned NFS_THISCALL ClassCopyInstanceData(Class* self, unsigned source) {
    return self->CopyInstanceData(source);
}
bool NFS_THISCALL HasAttribute(Collection* self, unsigned key) {
    return self->HasAttribute(key);
}
ClassFieldDesc* FieldLowerBound(ClassFieldDesc* first, ClassFieldDesc* last,
                                const unsigned* key, void*) {
    return ClassFieldDesc::LowerBound(first, last, key);
}
bool NFS_THISCALL AddAttribute(Collection* self, unsigned key, unsigned count) {
    return self->AddAttribute(key, count);
}
}  // namespace nfs::attrib

NFS_BIND_CODE(0x00458860, nfs::attrib::ArrayInit);
NFS_DIAGNOSTIC_CODE(0x00458860, nfs::attrib::ArrayInit);
NFS_BIND_CODE(0x004588f0, nfs::attrib::ArrayCreate);
NFS_DIAGNOSTIC_CODE(0x004588f0, nfs::attrib::ArrayCreate);
NFS_BIND_CODE(0x00458a60, nfs::attrib::EntryValueSize);
NFS_DIAGNOSTIC_CODE(0x00458a60, nfs::attrib::EntryValueSize);
NFS_BIND_CODE(0x00458ac0, nfs::attrib::ClassAllocInstanceData);
NFS_DIAGNOSTIC_CODE(0x00458ac0, nfs::attrib::ClassAllocInstanceData);
NFS_BIND_CODE(0x00458b80, nfs::attrib::ClassCopyInstanceData);
NFS_DIAGNOSTIC_CODE(0x00458b80, nfs::attrib::ClassCopyInstanceData);
NFS_BIND_CODE(0x00454210, nfs::attrib::HasAttribute);
NFS_DIAGNOSTIC_CODE(0x00454210, nfs::attrib::HasAttribute);
NFS_BIND_CODE(0x00456780, nfs::attrib::FieldLowerBound);
NFS_DIAGNOSTIC_CODE(0x00456780, nfs::attrib::FieldLowerBound);
NFS_BIND_CODE(0x00458d20, nfs::attrib::AddAttribute);
NFS_DIAGNOSTIC_CODE(0x00458d20, nfs::attrib::AddAttribute);
