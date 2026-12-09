#include "game/attrib/database/database.h"

#include "core/hook.h"

namespace nfs::attrib {

Database* NFS_THISCALL DatabaseConstruct(Database* database, const DatabaseHeader* header) {
    return database->Initialize(header);
}

void NFS_THISCALL Destroy_45bd70(void* database) {
    static_cast<Database*>(database)->Destroy();
}

void* NFS_THISCALL DeletingDtor_45bd20(void* database, unsigned flags) {
    return static_cast<Database*>(database)->Delete(flags);
}

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
NFS_COPY_RDATA(0x00893CE8)
constinit const DatabaseDispatch NFS_COPY_NAME(databaseDispatch) = {&DeletingDtor_45bd20};
#endif

ListNode* ListBuynodeHead() {
    return List::CreateSentinel();
}

List* NFS_THISCALL ListConstruct(List* list) {
    return list->Initialize();
}

void NFS_THISCALL Clear_45b2b0(void* table) {
    static_cast<IndexTable*>(table)->ReleaseEntries();
}

}  // namespace nfs::attrib

NFS_BIND_CODE(0x0045ae40, nfs::attrib::DatabaseConstruct);
NFS_DIAGNOSTIC_CODE(0x0045ae40, nfs::attrib::DatabaseConstruct);
NFS_BIND_CODE(0x0045bd70, nfs::attrib::Destroy_45bd70);
NFS_DIAGNOSTIC_CODE(0x0045bd70, nfs::attrib::Destroy_45bd70);
NFS_BIND_CODE(0x0045bd20, nfs::attrib::DeletingDtor_45bd20);
NFS_DIAGNOSTIC_CODE(0x0045bd20, nfs::attrib::DeletingDtor_45bd20);
NFS_BIND_CODE(0x0045b080, nfs::attrib::ListConstruct);
NFS_DIAGNOSTIC_CODE(0x0045b080, nfs::attrib::ListConstruct);
NFS_BIND_CODE(0x0045b0d0, nfs::attrib::ListConstruct);
NFS_DIAGNOSTIC_CODE(0x0045b0d0, nfs::attrib::ListConstruct);
NFS_BIND_CODE(0x0045b0a0, nfs::attrib::ListBuynodeHead);
NFS_DIAGNOSTIC_CODE(0x0045b0a0, nfs::attrib::ListBuynodeHead);
NFS_BIND_CODE(0x0045b0f0, nfs::attrib::ListBuynodeHead);
NFS_DIAGNOSTIC_CODE(0x0045b0f0, nfs::attrib::ListBuynodeHead);

NFS_BIND_CODE(0x0045b2b0, nfs::attrib::Clear_45b2b0);
NFS_DIAGNOSTIC_CODE(0x0045b2b0, nfs::attrib::Clear_45b2b0);
NFS_BIND_CODE(0x0045b2a0, nfs::attrib::Clear_45b2b0);
NFS_DIAGNOSTIC_CODE(0x0045b2a0, nfs::attrib::Clear_45b2b0);
