#include "game/file/filesystem/data_location.h"
#include "game/memory/runtime_memory.h"
#include "game/file/filesystem/file_driver.h"
#include "platform/files.h"
#include "core/fill.h"
#include "core/field.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/file/original_data/objects.h"
#include "core/original_data/shared/objects.h"
namespace nfs::world { void PublishSettings_6cb9d0(); }
namespace nfs::file {
int Exists(const char*);
namespace {
template<class T> T& Global(unsigned address) { return *reinterpret_cast<T*>(address); }
void WriteDriveRoot(char* root, char letter) {
    root[0] = letter;
    root[1] = ':';
    root[2] = '\\';
    root[3] = '\0';
}
}
char GameDataLocation::SelectedDrive() { return Global<char>(NFS_AT(data_008F945C)); }
void GameDataLocation::SetRoot(char letter) {
    volatile char* const root = Root();
    root[0] = letter;
    root[1] = ':';
    root[2] = '\\';
    root[3] = '\0';
}

// The probe temporarily suppresses the remembered drive. Restore it before
// releasing the path buffer; neither original probe nor selector has EH.
bool GameDataLocation::ProbeDrive(char drive) {
    char* const path =
        static_cast<char*>(memory::runtime::Allocate(0x400u));
    if (path == nullptr) {
        return false;
    }
    const unsigned char saved = Global<unsigned char>(NFS_AT(data_008F945C));
    Global<unsigned char>(NFS_AT(data_008F945C)) = 0u;
    WriteDriveRoot(path, drive);
    char* const end = path + ::nfs::TextLength(path);
    const unsigned* const name = ::nfs::OpaqueAt<const unsigned>(NFS_AT(rdata_008AEBB8));
    ::nfs::StoreWord(end, 0x0u, name[0]);
    ::nfs::StoreWord(end, 0x4u, name[1]);
    const bool exists =
        ::nfs::file::Exists(path) != 0;
    Global<unsigned char>(NFS_AT(data_008F945C)) = saved;
    memory::runtime::Release(path);
    return exists;
}

char GameDataLocation::SelectDrive() {
    char letter = 'A';
    unsigned bit = 1;
    const unsigned drives = ::nfs::platform::files::LogicalDrives();

    char* const root =
        static_cast<char*>(memory::runtime::Allocate(0x400));
    Global<unsigned char>(NFS_AT(data_008F945C)) = 0;
    if (root == nullptr) {
        return 0;
    }

    bool found = false;
    for (int i = 0; i < 0x20; ++i) {
        if ((drives & bit) != 0) {
            WriteDriveRoot(root, letter);
            const unsigned kind = ::nfs::platform::files::DriveType(root);
            if ((kind == 5 || NFS_OBJ(rdata_008A9260) != 0) &&
                kind != 4 &&
                ProbeDrive(letter) != 0) {
                found = true;
                break;
            }
        }
        letter += 1;
        bit <<= 1;
    }

    memory::runtime::Release(root);
    if (!found) {
        Global<unsigned char>(NFS_AT(data_008F945C)) = 0;
        return 0;
    }

    Global<unsigned char>(NFS_AT(data_008F945C)) = static_cast<unsigned char>(letter);
    SetRoot(letter);
    ::nfs::world::PublishSettings_6cb9d0();
    return letter;
}

bool GameDataLocation::Available() {
    bool found;
    if (NFS_OBJ(data_009018BC) != 0) {
        found = SelectDrive() != 0;
    } else {
        found = ProbeDrive(
                    Global<unsigned char>(NFS_AT(data_008F945C))) != 0;
    }
    NFS_OBJ(data_009018BC) = found ? 0u : 1u;
    if (NFS_OBJ(rdata_008A9260) != 0) {
        found = true;
    }
    return found;
}

int GameDataLocation::ListDrivers() {
    return StaticFileDrivers::SelectLogicalDrives(::nfs::platform::files::LogicalDrives());
}
}  // namespace nfs::file
