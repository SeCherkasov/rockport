#include "game/net/parameters/binary_parameter.h"
#include "game/string/parameter_byte_maps.h"
#include "game/net/parameters/parameter_slot.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/net/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::net {
namespace {

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// The separator the layer puts between two entries, and its width. A width of
// zero means "write nothing"; the character is only consulted when the width
// says there is room for it.
inline char SeparatorCharacter() { return NFS_OBJ(data_0090D2D0, .field_00[64]); }
inline int SeparatorWidth() { return Global<int>(NFS_AT(data_0090D314)); }

// A borrowed parameter publication with a private four-byte word spelling.
// Build the whole spelling before opening the possibly overlapping named slot.
class EscapedWordPublication {
public:
    EscapedWordPublication(char* text, int capacity, const char* name, unsigned value)
        : text(text), capacity(capacity), name(name), value(value) {}

    void EncodeWord() {
        const unsigned char* const classes = ::nfs::str::parameter_bytes::CharacterClasses();
        const char* const hex = ::nfs::str::parameter_bytes::HexDigits();

        out = scratch + 13;
        *out = '\0';

        for (int taken = 0; taken < 4; ++taken) {
            const unsigned byte = value & 0xffu;
            value >>= 8;
            if ((classes[byte] & 2u) != 0u) {
                *--out = hex[byte & 0xfu];
                *--out = hex[byte >> 4];
                *--out = '%';
            } else {
                *--out = static_cast<char>(byte);
            }
        }

    }

    int __attribute__((optimize("no-tree-loop-distribute-patterns"))) PublishValue() {
        char* written = ::nfs::net::ReserveParameterSlot(
            text, capacity, name, static_cast<int>(scratch + 13 - out));
        if (written == nullptr) {
            return -1;
        }
        while (*out != '\0') {
            *written = *out;
            ++written;
            ++out;
        }
        if (SeparatorWidth() != 0 && name != nullptr) {
            *written = SeparatorCharacter();
            ++written;
        }
        *written = '\0';
        return static_cast<int>(written - text);
    }

private:
    char* text;
    int capacity;
    const char* name;
    unsigned value;
    char scratch[16];
    char* out;
};

}  // namespace

// 0x0083AFB0: cdecl4, full signed length/-1 reply, plain RET.
int BinaryParameter::WriteEscapedWord(char* text, int capacity, const char* name,
                                      unsigned value) {
    EscapedWordPublication publication{text, capacity, name, value};
    publication.EncodeWord();
    return publication.PublishValue();
}

}  // namespace nfs::net

NFS_BIND_CODE(0x0083afb0, nfs::net::BinaryParameter::WriteEscapedWord);
NFS_DIAGNOSTIC_CODE(0x0083afb0, nfs::net::BinaryParameter::WriteEscapedWord);
