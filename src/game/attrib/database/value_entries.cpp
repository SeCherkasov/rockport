#include "game/attrib/instances/attrib.h"
#include "game/attrib/collections/value_lifecycle.h"
#include "core/hook.h"

namespace nfs::attrib {

void NFS_THISCALL ArraySetElement(Array* array, unsigned index, const void* value) {
    array->SetElement(index, value);
}

Array* NFS_THISCALL ArrayConstruct(Array* array, unsigned elementSize,
        unsigned count, unsigned capacity, unsigned flags, bool shiftData) {
    return array->Construct(elementSize, count, capacity, flags, shiftData);
}

void NFS_THISCALL ArrayDestroyElements(Array* array) {
    array->DestroyElements();
}

void* NFS_THISCALL ArrayDelete(Array* array, unsigned flags) {
    return Array::Delete(array, flags);
}

Array* NFS_THISCALL ArrayAssign(Array* array, const Array* source) {
    return array->AssignFrom(source);
}

bool NFS_THISCALL ArrayResize(Array* array, unsigned count) {
    return array->Resize(count);
}

void ArrayFreeStorage(Array* array) {
    Array::ReleaseStorage(array);
}

void NFS_STDCALL DestroyValue(bool isArray, void* value, bool ownsStorage,
                              const void* type) {
    ValueLifecycle::Destroy(isArray, value, ownsStorage,
                           static_cast<const ValueType*>(type));
}

void NFS_THISCALL DestroyValues(Collection* collection) {
    collection->DestroyValues();
}

}  // namespace nfs::attrib

NFS_BIND_CODE(0x00457aa0, nfs::attrib::ArraySetElement);
NFS_DIAGNOSTIC_CODE(0x00457aa0, nfs::attrib::ArraySetElement);
NFS_BIND_CODE(0x00457c50, nfs::attrib::ArrayConstruct);
NFS_DIAGNOSTIC_CODE(0x00457c50, nfs::attrib::ArrayConstruct);
NFS_BIND_CODE(0x00457cb0, nfs::attrib::ArrayDestroyElements);
NFS_DIAGNOSTIC_CODE(0x00457cb0, nfs::attrib::ArrayDestroyElements);
NFS_BIND_CODE(0x00457d20, nfs::attrib::ArrayDelete);
NFS_DIAGNOSTIC_CODE(0x00457d20, nfs::attrib::ArrayDelete);
NFS_BIND_CODE(0x00458760, nfs::attrib::ArrayAssign);
NFS_DIAGNOSTIC_CODE(0x00458760, nfs::attrib::ArrayAssign);
NFS_BIND_CODE(0x00458810, nfs::attrib::ArrayResize);
NFS_DIAGNOSTIC_CODE(0x00458810, nfs::attrib::ArrayResize);
NFS_BIND_CODE(0x004589f0, nfs::attrib::ArrayFreeStorage);
NFS_DIAGNOSTIC_CODE(0x004589f0, nfs::attrib::ArrayFreeStorage);
NFS_BIND_CODE(0x00458f80, nfs::attrib::DestroyValue);
NFS_DIAGNOSTIC_CODE(0x00458f80, nfs::attrib::DestroyValue);
NFS_BIND_CODE(0x004595c0, nfs::attrib::DestroyValues);
NFS_DIAGNOSTIC_CODE(0x004595c0, nfs::attrib::DestroyValues);
