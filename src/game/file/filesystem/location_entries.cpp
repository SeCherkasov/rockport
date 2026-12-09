#include "game/file/filesystem/search_paths.h"
#include "game/file/filesystem/data_location.h"
#include "core/hook.h"
#include "core/preserve.h"

namespace nfs::sweep53 {
void SetSearchPath_7ed17b(const char* text) { file::SearchPaths::Set(text); }
}
namespace nfs::file {
void Compose_7ed243(const char* text, unsigned char prepend) { SearchPaths::Add(text, prepend); }
unsigned char RemoveSearchPath_7ed344(const char* name) { return SearchPaths::Remove(name); }
void SetDriveRoot_6cba30(char letter) { GameDataLocation::SetRoot(letter); }
bool DriveHasBinDat_6c25a0(char letter) { return GameDataLocation::ProbeDrive(letter); }
char PickDataDrive_6c2620() { return GameDataLocation::SelectDrive(); }
bool HaveDataDrive_6c2700() { return GameDataLocation::Available(); }
int ListDrives_7f014d() { return GameDataLocation::ListDrivers(); }
void ResolvePath_4af200(char* name) { GameDataLocation::ResolveInstalledFile(name); }
NFS_TAKE_EBX_CDECL_R(3, void, MoviePath_516130,
    ([[maybe_unused]] char* path, [[maybe_unused]] int size,
     [[maybe_unused]] const char* name, [[maybe_unused]] int language),
    GameDataLocation::BuildMoviePath)
NFS_TAKE_EAX_CDECL_R(0, void, MakeFolders_7eed65,
    ([[maybe_unused]] const char* path), GameDataLocation::CreateParentDirectories)
void StartDisculator_663c40() { GameDataLocation::StartArchives(); }
// The existing entry normalizes EAX to 0/1. Original 662ca0 defines only AL;
// no full-word original return contract is inferred from this compatibility API.
int StartDisculator_662ca0(const char* table, const char* stem) {
    return GameDataLocation::StartArchives(table, stem) ? 1 : 0;
}
}
NFS_BIND_CODE(0x007ed17b, nfs::sweep53::SetSearchPath_7ed17b);
NFS_DIAGNOSTIC_CODE(0x007ed17b, nfs::sweep53::SetSearchPath_7ed17b);
NFS_BIND_CODE(0x007ed243, nfs::file::Compose_7ed243);
NFS_DIAGNOSTIC_CODE(0x007ed243, nfs::file::Compose_7ed243);
NFS_BIND_CODE(0x007ed344, nfs::file::RemoveSearchPath_7ed344);
NFS_DIAGNOSTIC_CODE(0x007ed344, nfs::file::RemoveSearchPath_7ed344);
NFS_BIND_CODE(0x006cba30, nfs::file::SetDriveRoot_6cba30);
NFS_DIAGNOSTIC_CODE(0x006cba30, nfs::file::SetDriveRoot_6cba30);
NFS_BIND_CODE(0x006c25a0, nfs::file::DriveHasBinDat_6c25a0);
NFS_DIAGNOSTIC_CODE(0x006c25a0, nfs::file::DriveHasBinDat_6c25a0);
NFS_BIND_CODE(0x006c2620, nfs::file::PickDataDrive_6c2620);
NFS_DIAGNOSTIC_CODE(0x006c2620, nfs::file::PickDataDrive_6c2620);
NFS_BIND_CODE(0x006c2700, nfs::file::HaveDataDrive_6c2700);
NFS_DIAGNOSTIC_CODE(0x006c2700, nfs::file::HaveDataDrive_6c2700);
NFS_BIND_CODE(0x007f014d, nfs::file::ListDrives_7f014d);
NFS_DIAGNOSTIC_CODE(0x007f014d, nfs::file::ListDrives_7f014d);
NFS_BIND_CODE(0x004af200, nfs::file::ResolvePath_4af200);
NFS_DIAGNOSTIC_CODE(0x004af200, nfs::file::ResolvePath_4af200);
NFS_BIND_CODE(0x00516130, nfs::file::MoviePath_516130);
NFS_DIAGNOSTIC_CODE(0x00516130, nfs::file::MoviePath_516130);
NFS_BIND_CODE(0x007eed65, nfs::file::MakeFolders_7eed65);
NFS_DIAGNOSTIC_CODE(0x007eed65, nfs::file::MakeFolders_7eed65);
NFS_BIND_CODE(0x00663c40, nfs::file::StartDisculator_663c40);
NFS_DIAGNOSTIC_CODE(0x00663c40, nfs::file::StartDisculator_663c40);
NFS_BIND_CODE(0x00662ca0, nfs::file::StartDisculator_662ca0);
NFS_DIAGNOSTIC_CODE(0x00662ca0, nfs::file::StartDisculator_662ca0);
