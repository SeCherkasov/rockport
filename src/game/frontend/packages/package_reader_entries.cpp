#include "game/frontend/packages/package_reader.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/preserve.h"

namespace nfs::frontend {

bool NFS_THISCALL ReadHeaderChunk_5bc710(void* self) {
    return static_cast<PackageReader*>(self)->ReadHeader();
}

bool NFS_THISCALL BindTypeTableBody(void* self) {
    return static_cast<PackageReader*>(self)->ReadTypeTable();
}
NFS_KEEP_ECX_THISCALL_R(0, bool, BindTypeTable_5b2320, (void*), BindTypeTableBody)

char NFS_THISCALL FEPackageReader_ReadReferencedPackagesChunk(void* self) {
    return static_cast<PackageReader*>(self)->ReadReferencedPackages();
}

bool NFS_THISCALL ReadLibraryRefs_5b2380(void* self) {
    return static_cast<PackageReader*>(self)->ReadLibraryReferences();
}

bool NFS_THISCALL LoadResourceTable_5b2420(void* self) {
    return static_cast<PackageReader*>(self)->ReadResources();
}

bool NFS_THISCALL ReadPackageChunks_5c4a30(void* self) {
    return static_cast<PackageReader*>(self)->ReadObjectContainers();
}

bool NFS_THISCALL ReadResponseChunk_5c35b0(void* self) {
    return static_cast<PackageReader*>(self)->ReadResponses();
}

unsigned char NFS_THISCALL FEPackageReader_ReadMessageTargetListChunk(void* self) {
    return static_cast<PackageReader*>(self)->ReadMessageTargets();
}

void* NFS_THISCALL BuildPackage_5c4cb0(
    void* self, void* image, void* source, void* engine,
    char first, char second, char third) {
    return static_cast<PackageReader*>(self)->Build(
        image, source, engine, static_cast<unsigned char>(first),
        static_cast<unsigned char>(second), static_cast<unsigned char>(third));
}

bool NFS_THISCALL TakeObjectChunks_5c4670(
    void* self, const void* payload, unsigned length) {
    return static_cast<PackageReader*>(self)->ReadObjects(payload, length);
}

unsigned char NFS_THISCALL LoadRecordChunks_5c2c40(
    void* self, unsigned char* chunks, unsigned length, unsigned char separate) {
    return static_cast<PackageReader*>(self)->ReadMessages(chunks, length, separate);
}

bool NFS_THISCALL ReadScripts_5c3610(
    void* self, unsigned char* chunks, unsigned length) {
    return static_cast<PackageReader*>(self)->ReadScripts(chunks, length);
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x005bc710, nfs::frontend::ReadHeaderChunk_5bc710);
NFS_DIAGNOSTIC_CODE(0x005bc710, nfs::frontend::ReadHeaderChunk_5bc710);
NFS_BIND_CODE(0x005b2320, nfs::frontend::BindTypeTable_5b2320);
NFS_DIAGNOSTIC_CODE(0x005b2320, nfs::frontend::BindTypeTable_5b2320);
NFS_BIND_CODE(0x005c5180, nfs::frontend::FEPackageReader_ReadReferencedPackagesChunk);
NFS_DIAGNOSTIC_CODE(0x005c5180, nfs::frontend::FEPackageReader_ReadReferencedPackagesChunk);
NFS_BIND_CODE(0x005b2380, nfs::frontend::ReadLibraryRefs_5b2380);
NFS_DIAGNOSTIC_CODE(0x005b2380, nfs::frontend::ReadLibraryRefs_5b2380);
NFS_BIND_CODE(0x005b2420, nfs::frontend::LoadResourceTable_5b2420);
NFS_DIAGNOSTIC_CODE(0x005b2420, nfs::frontend::LoadResourceTable_5b2420);
NFS_BIND_CODE(0x005c4a30, nfs::frontend::ReadPackageChunks_5c4a30);
NFS_DIAGNOSTIC_CODE(0x005c4a30, nfs::frontend::ReadPackageChunks_5c4a30);
NFS_BIND_CODE(0x005c35b0, nfs::frontend::ReadResponseChunk_5c35b0);
NFS_DIAGNOSTIC_CODE(0x005c35b0, nfs::frontend::ReadResponseChunk_5c35b0);
NFS_BIND_CODE(0x005b8d40, nfs::frontend::FEPackageReader_ReadMessageTargetListChunk);
NFS_DIAGNOSTIC_CODE(0x005b8d40, nfs::frontend::FEPackageReader_ReadMessageTargetListChunk);
NFS_BIND_CODE(0x005c4cb0, nfs::frontend::BuildPackage_5c4cb0);
NFS_DIAGNOSTIC_CODE(0x005c4cb0, nfs::frontend::BuildPackage_5c4cb0);
NFS_BIND_CODE(0x005c4670, nfs::frontend::TakeObjectChunks_5c4670);
NFS_DIAGNOSTIC_CODE(0x005c4670, nfs::frontend::TakeObjectChunks_5c4670);
NFS_BIND_CODE(0x005c2c40, nfs::frontend::LoadRecordChunks_5c2c40);
NFS_DIAGNOSTIC_CODE(0x005c2c40, nfs::frontend::LoadRecordChunks_5c2c40);
NFS_BIND_CODE(0x005c3610, nfs::frontend::ReadScripts_5c3610);
NFS_DIAGNOSTIC_CODE(0x005c3610, nfs::frontend::ReadScripts_5c3610);
