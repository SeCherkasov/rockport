#include "game/frontend/save/realmciface_memcardinterface.h"
#include "game/save/storage.h"

namespace nfs::frontend {
void RealmcIface_MemcardInterface::Open(
    void* name, int first, int second, void* label, void* options) {
    void* selectedOptions = nullptr;
    if (options != nullptr) {
        const auto* const words = static_cast<const volatile int*>(options);
        if (words[3] == 1 || words[0] == 1) {
            selectedOptions = options;
        }
    }
    auto* const storage = static_cast<save::SaveStorageBackend*>(field_0);
    storage->PostLoad(reinterpret_cast<unsigned>(name), static_cast<unsigned>(first),
        static_cast<unsigned>(second), reinterpret_cast<unsigned>(label),
        reinterpret_cast<unsigned>(selectedOptions));
}

void RealmcIface_MemcardInterface::Save(
    const char* name, void* header, void* buffer, void* card, int flag) {
    auto* const storage = static_cast<save::SaveStorageBackend*>(field_0);
    storage->PostSave(reinterpret_cast<unsigned>(name), reinterpret_cast<unsigned>(header),
        reinterpret_cast<unsigned>(buffer), reinterpret_cast<unsigned>(card),
        static_cast<unsigned>(flag));
}
}  // namespace nfs::frontend
