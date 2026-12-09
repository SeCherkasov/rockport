#include "game/save/storage.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::net {
void NFS_THISCALL FindAlternate_7f4768(void* self, const char* name,
                                       void* info) {
    static_cast<save::SaveStorageBackend*>(self)->FindAlternate(name, static_cast<const save::StorageRequestInfo*>(info));
}
}
NFS_BIND_CODE(0x007f4768, nfs::net::FindAlternate_7f4768);
NFS_DIAGNOSTIC_CODE(0x007f4768, nfs::net::FindAlternate_7f4768);

namespace nfs::net {
void NFS_THISCALL Measure_7f48a4(void* self, unsigned /*unused*/) {
    static_cast<save::SaveStorageBackend*>(self)->Measure(0);
}
}
NFS_BIND_CODE(0x007f48a4, nfs::net::Measure_7f48a4);
NFS_DIAGNOSTIC_CODE(0x007f48a4, nfs::net::Measure_7f48a4);

namespace nfs::sweep53 {
int NFS_THISCALL Open_7f45fe(void* self, const char* name, int token) {
    return static_cast<save::SaveStorageBackend*>(self)->BeginDelete(name, token);
}
}
NFS_BIND_CODE(0x007f45fe, nfs::sweep53::Open_7f45fe);
NFS_DIAGNOSTIC_CODE(0x007f45fe, nfs::sweep53::Open_7f45fe);

namespace nfs::sweep53 {
int NFS_THISCALL Open_7f4667(void* self, int count, const char* const* names, int token) {
    return static_cast<save::SaveStorageBackend*>(self)->BeginDelete(count, names, token);
}
}
NFS_BIND_CODE(0x007f4667, nfs::sweep53::Open_7f4667);
NFS_DIAGNOSTIC_CODE(0x007f4667, nfs::sweep53::Open_7f4667);

namespace nfs::sweep53 {
void NFS_THISCALL RealmcIface_MemcardInterfaceImpl_FindEntries(void* self, const char* name) {
    static_cast<save::SaveStorageBackend*>(self)->BeginFind(name);
}
}
NFS_BIND_CODE(0x007f46e4, nfs::sweep53::RealmcIface_MemcardInterfaceImpl_FindEntries);
NFS_DIAGNOSTIC_CODE(0x007f46e4, nfs::sweep53::RealmcIface_MemcardInterfaceImpl_FindEntries);

namespace nfs::net {
void NFS_THISCALL Step_7f4f11(void* self, int) {
    static_cast<save::SaveStorageBackend*>(self)->ProcessSave();
}
}
NFS_BIND_CODE(0x007f4f11, nfs::net::Step_7f4f11);
NFS_DIAGNOSTIC_CODE(0x007f4f11, nfs::net::Step_7f4f11);

namespace nfs::net {
void NFS_THISCALL RealmcIface_MemcardInterfaceImpl__ProcessLoad(void* self, void*) {
    static_cast<save::SaveStorageBackend*>(self)->ProcessLoad();
}
}
NFS_BIND_CODE(0x007f5255, nfs::net::RealmcIface_MemcardInterfaceImpl__ProcessLoad);
NFS_DIAGNOSTIC_CODE(0x007f5255, nfs::net::RealmcIface_MemcardInterfaceImpl__ProcessLoad);

namespace nfs::net {
void NFS_THISCALL RealmcIface_MemcardInterfaceImpl__ProcessDelete(void* self, void*) {
    static_cast<save::SaveStorageBackend*>(self)->ProcessDelete();
}
}
NFS_BIND_CODE(0x007f56bc, nfs::net::RealmcIface_MemcardInterfaceImpl__ProcessDelete);
NFS_DIAGNOSTIC_CODE(0x007f56bc, nfs::net::RealmcIface_MemcardInterfaceImpl__ProcessDelete);

namespace nfs::net {
void NFS_THISCALL ProcessFindEntries_7f492d(void* self, unsigned) {
    static_cast<save::SaveStorageBackend*>(self)->ProcessFind();
}
}
NFS_BIND_CODE(0x007f492d, nfs::net::ProcessFindEntries_7f492d);
NFS_DIAGNOSTIC_CODE(0x007f492d, nfs::net::ProcessFindEntries_7f492d);

namespace nfs::net {
void NFS_THISCALL ProcessSetAutosave_7f4b65(void* self, unsigned /*unused*/) {
    static_cast<save::SaveStorageBackend*>(self)->ProcessAutosave();
}
}
NFS_BIND_CODE(0x007f4b65, nfs::net::ProcessSetAutosave_7f4b65);
NFS_DIAGNOSTIC_CODE(0x007f4b65, nfs::net::ProcessSetAutosave_7f4b65);

namespace nfs::net {
int NFS_THISCALL Crc_7f4c98(void*, const void* data, int length) {
    return save::SaveStorageBackend::Checksum(data, length);
}
}
NFS_BIND_CODE(0x007f4c98, nfs::net::Crc_7f4c98);
NFS_DIAGNOSTIC_CODE(0x007f4c98, nfs::net::Crc_7f4c98);

namespace nfs::sweep53 {
void* NFS_THISCALL MakeReader_7f4cb7(void* self, const void* descriptor,
                                     void* source, const void* settings) {
    return save::SaveStorageBackend::Construct(self, descriptor, source, settings);
}
}
NFS_BIND_CODE(0x007f4cb7, nfs::sweep53::MakeReader_7f4cb7);
NFS_DIAGNOSTIC_CODE(0x007f4cb7, nfs::sweep53::MakeReader_7f4cb7);

namespace nfs::net {
void NFS_THISCALL Reset_7f4e25(void* self) {
    static_cast<save::SaveStorageBackend*>(self)->Destroy();
}
}
NFS_BIND_CODE(0x007f4e25, nfs::net::Reset_7f4e25);
NFS_DIAGNOSTIC_CODE(0x007f4e25, nfs::net::Reset_7f4e25);
