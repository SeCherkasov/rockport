#include "game/attrib/instances/attrib.h"

#include "core/hook.h"

namespace nfs::attrib {

void NFS_THISCALL EntryTableReserve(EntryTable* self, unsigned bucket_count) {
    self->Reserve(bucket_count);
}

void NFS_THISCALL EntryTableRehash(EntryTable* self, Entry* source) {
    self->Rehash(source);
}

unsigned NFS_THISCALL EntryTableFindFreeSlot(EntryTable* self, unsigned key,
                                             unsigned bucket, unsigned* probe) {
    return self->FindFreeSlot(key, bucket, probe);
}

Entry* NFS_THISCALL EntryConstruct(Entry* self, unsigned key, unsigned type_key,
                                   unsigned payload, bool rebase, unsigned char flags,
                                   unsigned base) {
    return self->Initialize(key, type_key, payload, rebase, flags, base);
}

bool NFS_THISCALL EntryTableInsert(EntryTable* self, unsigned key, unsigned type_key,
                                   unsigned payload, bool rebase, unsigned char flags,
                                   bool no_rehash, unsigned base) {
    return self->Insert(key, type_key, payload, rebase, flags, no_rehash, base);
}

}  // namespace nfs::attrib

NFS_BIND_CODE(0x004569d0, nfs::attrib::EntryTableReserve);
NFS_DIAGNOSTIC_CODE(0x004569d0, nfs::attrib::EntryTableReserve);
NFS_BIND_CODE(0x00455890, nfs::attrib::EntryTableRehash);
NFS_DIAGNOSTIC_CODE(0x00455890, nfs::attrib::EntryTableRehash);
NFS_BIND_CODE(0x00451490, nfs::attrib::EntryTableFindFreeSlot);
NFS_DIAGNOSTIC_CODE(0x00451490, nfs::attrib::EntryTableFindFreeSlot);
NFS_BIND_CODE(0x00457d40, nfs::attrib::EntryConstruct);
NFS_DIAGNOSTIC_CODE(0x00457d40, nfs::attrib::EntryConstruct);
NFS_BIND_CODE(0x00457db0, nfs::attrib::EntryTableInsert);
NFS_DIAGNOSTIC_CODE(0x00457db0, nfs::attrib::EntryTableInsert);
