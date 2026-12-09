#include "game/save/storage.h"
#include "game/save/requests.h"

namespace nfs::save {
SavePayloadSizes SaveFileEntry::ReadPayloadSizes() const {
    const volatile unsigned* const words = metadata;
    const unsigned second = words[1];
    const unsigned first = words[0];
    return {first, second};
}

unsigned SaveFileEntry::ReadFirstPayloadBytes() const {
    const volatile unsigned* const words = metadata;
    return words[0];
}

int SaveStorageBackend::Checksum(const void* data, int count) {
    return SaveFileChecksum(data, count);
}
}  // namespace nfs::save
