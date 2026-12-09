#include "core/original_data/shared/online_mixed_operands.h"
#include "game/save/directory.h"
#include "game/string/string.h"
#include "game/frontend/save/realmciface_memcardinterface.h"
#include "core/log.h"
#include "core/paths.h"
#include "core/original.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include "platform/files.h"
#include <cstring>

namespace nfs::save {
namespace {
template<class T> T& Global(unsigned address) { return *reinterpret_cast<T*>(address); }
}
bool SaveDirectory::EnsureCreated() {
    char root[4096];
    PathNextToModule("saves", root, sizeof(root));
    if ((root[0] != '/' && root[1] != ':') ||
        std::strlen(root) >= sizeof(path_) - 4) {
        LogError("Save path is unavailable or too long: %s", root);
        return false;
    }
    std::strcpy(path_, root);
    if (!platform::files::CreateDirectory(path_, nullptr) &&
        platform::files::LastError() != 183u) {
        LogError("Cannot create save directory: %s", path_);
        return false;
    }
    LogInfo("Save directory: %s", path_);
    return true;
}

void SaveDirectory::FindProfiles(unsigned char& present) {
    // The path is already bounded with room for this suffix and terminator.
    str::Concat(path_, path_, reinterpret_cast<const char*>(NFS_AT(saveDirectorySearchSuffix)));
    unsigned char found[0x140];
    void* const search = platform::files::FindFirst(path_, found);
    if (search == reinterpret_cast<void*>(-1)) { present = 0; return; }
    auto const next = platform::files::CaptureFindNext();
    unsigned count = 0;
    do {
        const char* name = reinterpret_cast<const char*>(found + 44);
        if (std::strcmp(name, ".") != 0 && std::strcmp(name, "..") != 0 &&
            std::strcmp(name, "backups") != 0) ++count;
    } while (next(search, found) != 0);
    present = count != 0 ? 1u : 0u;
    platform::files::CloseSearch(search);
}

void SaveDirectory::PrepareAndFindProfiles(unsigned char& present) {
    SaveDirectory directory;
    if (!directory.EnsureCreated()) { present = 0; return; }
    auto* const frontendState = static_cast<unsigned char*>(NFS_OBJ(bss_0091CB20, .field_00));
    auto* const card = *reinterpret_cast<frontend::RealmcIface_MemcardInterface**>(frontendState + 0xc8);
    card->SetRootPath(directory.path_);
    directory.FindProfiles(present);
}
}  // namespace nfs::save
