#include "game/attrib/instances/attrib.h"

#include "core/hook.h"

namespace nfs::attrib {

template <unsigned kProbeLimit>
bool NFS_THISCALL TableInsert(IndexTable* self, unsigned key, unsigned payload) {
    return self->Insert(key, payload, kProbeLimit);
}
template <unsigned kProbeLimit>
void NFS_THISCALL TableRebuild(IndexTable* self, IndexEntry* old_entries,
                              unsigned old_bucket_count, bool free_old) {
    self->Rebuild(old_entries, old_bucket_count, free_old, kProbeLimit);
}
template <unsigned kProbeLimit>
void NFS_THISCALL TableReserve(IndexTable* self, unsigned bucket_count) {
    self->Reserve(bucket_count, kProbeLimit);
}
template <unsigned kProbeLimit>
bool NFS_THISCALL TableAdd(IndexTable* self, unsigned key, unsigned payload) {
    return self->Add(key, payload, kProbeLimit);
}
void NFS_THISCALL Attrib_TableAdopt_Dead(IndexTable* self, IndexEntry* borrowed,
                                       unsigned size_in_bytes) {
    self->Adopt(borrowed, size_in_bytes);
}
unsigned NFS_THISCALL TableRepair(IndexTable* self, unsigned home, unsigned hole) {
    return self->Repair(home, hole);
}
template <unsigned Repair>
unsigned NFS_THISCALL TableErase(IndexTable* self, unsigned index) {
    return self->Erase(index);
}
template <unsigned kProbeLimit>
IndexTable* NFS_THISCALL TableConstruct(IndexTable* self, unsigned bucket_count) {
    return self->Initialize(bucket_count, kProbeLimit);
}
bool NFS_THISCALL Attrib_DatabaseAddClass_Dead(void* self, void* class_object) {
    IndexTable* const table = database::ClassTableOf(self);
    return table->Add(*static_cast<unsigned*>(class_object),
                      reinterpret_cast<unsigned>(class_object), kClassProbeLimit);
}

template bool NFS_THISCALL TableInsert<kClassProbeLimit>(IndexTable*, unsigned, unsigned);
template bool NFS_THISCALL TableInsert<kCollectionProbeLimit>(IndexTable*, unsigned,
                                                              unsigned);
template void NFS_THISCALL TableReserve<kClassProbeLimit>(IndexTable*, unsigned);
template void NFS_THISCALL TableReserve<kCollectionProbeLimit>(IndexTable*, unsigned);
template IndexTable* NFS_THISCALL TableConstruct<kClassProbeLimit>(IndexTable*,
                                                                   unsigned);
template IndexTable* NFS_THISCALL TableConstruct<kCollectionProbeLimit>(IndexTable*,
                                                                        unsigned);

}  // namespace nfs::attrib

NFS_BIND_CODE(0x00456480, nfs::attrib::TableInsert<16>);
NFS_DIAGNOSTIC_CODE(0x00456480, nfs::attrib::TableInsert<16>);
NFS_BIND_CODE(0x004565c0, nfs::attrib::TableRebuild<16>);
NFS_DIAGNOSTIC_CODE(0x004565c0, nfs::attrib::TableRebuild<16>);
NFS_BIND_CODE(0x00454e70, nfs::attrib::TableReserve<16>);
NFS_DIAGNOSTIC_CODE(0x00454e70, nfs::attrib::TableReserve<16>);
NFS_BIND_CODE(0x00456ed0, nfs::attrib::TableAdd<16>);
NFS_DIAGNOSTIC_CODE(0x00456ed0, nfs::attrib::TableAdd<16>);
NFS_BIND_CODE(0x0045b000, nfs::attrib::TableConstruct<16>);
NFS_DIAGNOSTIC_CODE(0x0045b000, nfs::attrib::TableConstruct<16>);
NFS_BIND_CODE(0x00457550, nfs::attrib::Attrib_DatabaseAddClass_Dead);
NFS_DIAGNOSTIC_CODE(0x00457550, nfs::attrib::Attrib_DatabaseAddClass_Dead);
NFS_BIND_CODE(0x00456220, nfs::attrib::TableInsert<40>);
NFS_DIAGNOSTIC_CODE(0x00456220, nfs::attrib::TableInsert<40>);
NFS_BIND_CODE(0x00456300, nfs::attrib::TableRebuild<40>);
NFS_DIAGNOSTIC_CODE(0x00456300, nfs::attrib::TableRebuild<40>);
NFS_BIND_CODE(0x00456390, nfs::attrib::TableReserve<40>);
NFS_DIAGNOSTIC_CODE(0x00456390, nfs::attrib::TableReserve<40>);
NFS_BIND_CODE(0x00456dc0, nfs::attrib::TableAdd<40>);
NFS_DIAGNOSTIC_CODE(0x00456dc0, nfs::attrib::TableAdd<40>);
NFS_BIND_CODE(0x00456e40, nfs::attrib::Attrib_TableAdopt_Dead);
NFS_DIAGNOSTIC_CODE(0x00456e40, nfs::attrib::Attrib_TableAdopt_Dead);
NFS_BIND_CODE(0x0045c350, nfs::attrib::TableConstruct<40>);
NFS_DIAGNOSTIC_CODE(0x0045c350, nfs::attrib::TableConstruct<40>);
NFS_BIND_CODE(0x004561a0, nfs::attrib::TableErase<0x00454f50u>);
NFS_DIAGNOSTIC_CODE(0x004561a0, nfs::attrib::TableErase<0x00454f50u>);
NFS_BIND_CODE(0x00456400, nfs::attrib::TableErase<0x004550e0u>);
NFS_DIAGNOSTIC_CODE(0x00456400, nfs::attrib::TableErase<0x004550e0u>);
NFS_BIND_CODE(0x00454f50, nfs::attrib::TableRepair);
NFS_DIAGNOSTIC_CODE(0x00454f50, nfs::attrib::TableRepair);
NFS_BIND_CODE(0x004550e0, nfs::attrib::TableRepair);
NFS_DIAGNOSTIC_CODE(0x004550e0, nfs::attrib::TableRepair);
NFS_BIND_CODE(0x00456e30, nfs::attrib::TableReserve<40>);
NFS_DIAGNOSTIC_CODE(0x00456e30, nfs::attrib::TableReserve<40>);
