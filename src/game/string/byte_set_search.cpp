#include "game/string/byte_string.h"
#include "core/hook.h"

namespace nfs::str::bytes {
namespace {
class ByteSet final {
public:
    explicit ByteSet(const char* set) {
        for (auto* cursor = reinterpret_cast<const unsigned char*>(set);
             *cursor != 0; ++cursor) {
            words[*cursor >> 5] |= 1u << (*cursor & 31u);
        }
    }
    bool Contains(unsigned char value) const {
        return (words[value >> 5] & (1u << (value & 31u))) != 0;
    }
private:
    unsigned words[8]{};
};
}

const char* FindAny(const char* text, const char* set) {
    const ByteSet members(set);
    for (auto* cursor = reinterpret_cast<const unsigned char*>(text);
         *cursor != 0; ++cursor) {
        if (members.Contains(*cursor))
            return reinterpret_cast<const char*>(cursor);
    }
    return nullptr;
}
} // namespace nfs::str::bytes
NFS_BIND_CODE(0x007e2460, nfs::str::bytes::FindAny);
NFS_DIAGNOSTIC_CODE(0x007e2460, nfs::str::bytes::FindAny);
