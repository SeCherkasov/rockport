#include "game/attrib/database/attribute_entries.h"
#include "game/attrib/database/database.h"

#include "core/hook.h"
#include "game/containers/word_range.h"
#include "game/stl/legacy/xlen.h"

namespace nfs::attrib {

ValueType** UninitializedCopy(ValueType** first, ValueType** last, ValueType** destination) {
    return reinterpret_cast<ValueType**>(containers::CopyWords(
        reinterpret_cast<unsigned*>(first), reinterpret_cast<unsigned*>(last),
        reinterpret_cast<unsigned*>(destination)));
}

ValueType** UninitializedCopyBlock(ValueType** first, ValueType** last,
                                    ValueType** destination) {
    return Vector::CopyBlockRange(first, last, destination);
}

bool NFS_THISCALL VectorBuy(Vector* self, unsigned count) {
    return self->Buy(count);
}

void NFS_THISCALL VectorReserve(Vector* self, unsigned count) {
    // The overflow branch precedes any receiver access in 45b300.
    if (count > 0x3fffffffu) {
        stl::ThrowVectorTooLong();
        __builtin_unreachable();
    }
    self->Reserve(count);
}

void NFS_THISCALL VectorInsertN(Vector* self, ValueType** where, unsigned count,
                               ValueType* const* value) {
    self->InsertCopies(where, count, value);
}

ValueType*** NFS_THISCALL VectorInsert(Vector* self, ValueType*** result,
                                      ValueType** where, ValueType* const* value) {
    return self->Insert(result, where, value);
}

void NFS_THISCALL VectorPushBack(Vector* self, ValueType* const* value) {
    self->PushBack(value);
}

}  // namespace nfs::attrib

NFS_BIND_CODE(0x0045b420, ::nfs::containers::CopyWords);
NFS_DIAGNOSTIC_CODE(0x0045b420, ::nfs::containers::CopyWords);
NFS_BIND_CODE(0x0045b880, nfs::attrib::UninitializedCopyBlock);
NFS_DIAGNOSTIC_CODE(0x0045b880, nfs::attrib::UninitializedCopyBlock);
NFS_BIND_CODE(0x0045b5c0, nfs::attrib::VectorInsertN);
NFS_DIAGNOSTIC_CODE(0x0045b5c0, nfs::attrib::VectorInsertN);
NFS_BIND_CODE(0x0045b4c0, nfs::attrib::VectorBuy);
NFS_DIAGNOSTIC_CODE(0x0045b4c0, nfs::attrib::VectorBuy);
NFS_BIND_CODE(0x0045b300, nfs::attrib::VectorReserve);
NFS_DIAGNOSTIC_CODE(0x0045b300, nfs::attrib::VectorReserve);
NFS_BIND_CODE(0x0045b570, nfs::attrib::VectorInsert);
NFS_DIAGNOSTIC_CODE(0x0045b570, nfs::attrib::VectorInsert);
NFS_BIND_CODE(0x0045b520, nfs::attrib::VectorPushBack);
NFS_DIAGNOSTIC_CODE(0x0045b520, nfs::attrib::VectorPushBack);
NFS_BIND_CODE(0x0040ee40, nfs::attrib::UninitializedCopyBlock);
NFS_DIAGNOSTIC_CODE(0x0040ee40, nfs::attrib::UninitializedCopyBlock);
NFS_BIND_CODE(0x0041d360, nfs::attrib::UninitializedCopyBlock);
NFS_DIAGNOSTIC_CODE(0x0041d360, nfs::attrib::UninitializedCopyBlock);
