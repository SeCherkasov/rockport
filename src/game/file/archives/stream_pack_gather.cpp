#include "game/file/archives/stream_pack_registry.h"
#include "game/file/legacy/streampack.h"

namespace nfs::file {

int StreamPackRegistry::AppendLoadedDataByKeys(
    void* self, const unsigned* keys, int count, unsigned* out, int written) {
    for (int index = 0; index < count; ++index) {
        // Keys may share storage with output pointers. Load the current word
        // after the preceding output store, regardless of the storage's type.
        unsigned key;
        __builtin_memcpy(&key, keys + index, sizeof(key));
        if (key == 0) continue;
        const StreamEntryPrefix* const record = FindEnabledRecordByKey(self, key);
        if (record == nullptr) continue;
        const auto data = reinterpret_cast<unsigned>(record->data);
        if (data == 0) continue;
        // Both consumers pass an array of 32-bit resource addresses.
        const unsigned destination = reinterpret_cast<unsigned>(out) +
                                     static_cast<unsigned>(written) * sizeof(*out);
        *reinterpret_cast<unsigned*>(destination) = data;
        written = static_cast<int>(static_cast<unsigned>(written) + 1u);
    }
    return written;
}
}  // namespace nfs::file
