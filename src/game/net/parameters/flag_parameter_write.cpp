#include "game/net/parameters/binary_parameter.h"
#include "game/string/parameter_byte_maps.h"
#include "game/net/parameters/parameter_slot.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/net/original_data/objects.h"

namespace nfs::net {
namespace {

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

inline char SeparatorCharacter() { return NFS_OBJ(data_0090D2D0, .field_00[64]); }
inline int SeparatorWidth() { return Global<int>(NFS_AT(data_0090D314)); }

// Width and limit belong to the operation before reservation. The line, key
// and letter table remain borrowed; letter bytes are read as output advances.
struct FlagParameterWrite {
    char* text;
    const char* name;
    int flags;
    int width;
    char* limit;
    char* out;

    FlagParameterWrite(char* destination, int capacity, const char* key, int bits)
        : text(destination), name(key), flags(bits) {
        width = SeparatorWidth();
        limit = text + capacity - width - 1;
    }

    bool ReserveValue(int capacity) {
        out = ::nfs::net::ReserveParameterSlot(text, capacity, name, 0);
        return out != nullptr;
    }

    bool EncodeLetters() {
        if (flags != 0) {
            const char* letter = ::nfs::str::parameter_bytes::FlagLetters();
            for (;;) {
                if (*letter == '\0') {
                    break;
                }
                if ((flags & 1) != 0) {
                    if (out >= limit) {
                        return false;
                    }
                    *out = *letter;
                    ++out;
                }
                flags >>= 1;
                ++letter;
                if (flags == 0) {
                    break;
                }
            }
        }
        return true;
    }

    int DiscardIncompleteLine() {
        if (out != text) {
            for (;;) {
                const unsigned char taken = static_cast<unsigned char>(out[-1]);
                --out;
                if (taken < 0x20u) {
                    if (*out == '\n') {
                        ++out;
                    }
                    break;
                }
                if (out == text) {
                    break;
                }
            }
        }
        *out = '\0';
        return -1;
    }

    int Publish() {
        if (width != 0 && name != nullptr) {
            *out = SeparatorCharacter();
            ++out;
        }
        *out = '\0';
        return static_cast<int>(out - text);
    }
};

}  // namespace

// 0x0083ACD0: cdecl4, full signed length/error reply. Unlike other writers,
// this holds separator width before reservation and reserves zero value bytes.
int BinaryParameter::WriteFlagLetters(char* text, int capacity, const char* name,
                                      int flags) {
    FlagParameterWrite write{text, capacity, name, flags};
    if (!write.ReserveValue(capacity)) {
        return -1;
    }
    if (!write.EncodeLetters()) {
        return write.DiscardIncompleteLine();
    }
    return write.Publish();
}

}  // namespace nfs::net

NFS_BIND_CODE(0x0083acd0, nfs::net::BinaryParameter::WriteFlagLetters);
NFS_DIAGNOSTIC_CODE(0x0083acd0, nfs::net::BinaryParameter::WriteFlagLetters);
