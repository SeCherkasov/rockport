#include "game/file/filesystem/data_location.h"
#include "game/file/filesystem/search_paths.h"
#include "game/file/filesystem/disculatordriver.h"
#include "game/file/filesystem/system.h"
#include "core/original.h"
#include "game/file/original_data/objects.h"
namespace nfs::file {
int Exists(const char*);
void GameDataLocation::StartArchives() {
    const char* const table = reinterpret_cast<const char*>(NFS_AT(rdata_008A8F9C));
    if (Exists(table) == 0) return;
    auto* const driver = DisculatorDriver::Create(
        table, reinterpret_cast<const char*>(NFS_AT(rdata_008A8F90)));
    if (driver == nullptr) return;
    FileSystem::MountDevice(reinterpret_cast<unsigned>(driver));
    SearchPaths::Add(reinterpret_cast<const char*>(NFS_AT(rdata_008A8A5C)), 1);
}
bool GameDataLocation::StartArchives(const char* table, const char* stem) {
    auto* const driver = DisculatorDriver::Create(table, stem);
    if (driver == nullptr) return false;
    FileSystem::MountDevice(reinterpret_cast<unsigned>(driver));
    SearchPaths::Add(reinterpret_cast<const char*>(NFS_AT(rdata_008A8A5C)), 1);
    return true;
}
}  // namespace nfs::file
