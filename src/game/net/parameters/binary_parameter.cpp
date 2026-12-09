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

struct BinaryWriteState {
    char* text;
    const unsigned char* bytes;
    char* out;

    BinaryWriteState(char* destination, const unsigned char* source)
        : text(destination), bytes(source) {}

    bool Reserve(int capacity, const char* name, int valueLength) {
        out = ::nfs::net::ReserveParameterSlot(text, capacity, name, valueLength);
        return out != nullptr;
    }

    void EncodeHex(int count) {
        const char* const hex = ::nfs::str::parameter_bytes::HexDigits();
        *out = '$';
        ++out;
        for (int left = count; left != 0; --left) {
            *out = hex[*bytes >> 4];
            ++out;
            *out = hex[*bytes & 0xfu];
            ++out;
            ++bytes;
        }
    }

    void EncodeSevenBit(int count) {
        *out = '^';
        ++out;

        int bits = 0;
        unsigned queue = 0u;
        int left = count;
        if (left > 0) {
            do {
                queue |= static_cast<unsigned>(*bytes) << bits;
                bits += 8;
                ++bytes;
                if (bits >= 7) {
                    int whole = bits / 7;
                    bits -= whole * 7;
                    do {
                        *out = static_cast<char>(queue | 0x80u);
                        ++out;
                        queue >>= 7;
                    } while (--whole != 0);
                }
                --left;
            } while (left != 0);
        }
        if (bits > 0) {
            *out = static_cast<char>(queue | 0x80u);
            ++out;
        }
    }

    int Publish(const char* name) {
        if (SeparatorWidth() != 0 && name != nullptr) {
            *out = SeparatorCharacter();
            ++out;
        }
        *out = '\0';
        return static_cast<int>(out - text);
    }
};

struct BinaryMeasurement {
    const char* text;

    int Hex() const {
        const char* here = text + 1;
        if (static_cast<unsigned char>(*here) >= '0') {
            while (static_cast<unsigned char>(here[1]) >= '0') {
                here += 2;
                if (static_cast<unsigned char>(*here) < '0') {
                    break;
                }
            }
        }
        return static_cast<int>(here - text - 1) / 2;
    }

    int SevenBit() const {
        const char* here = text + 1;
        if (static_cast<unsigned char>(*here) >= 0x80u) {
            while (static_cast<unsigned char>(here[1]) >= 0x80u) {
                ++here;
            }
            ++here;
        }
        return (static_cast<int>(here - text - 1) * 7) / 8;
    }
};

struct BinaryDecodeState {
    const char* text;
    unsigned char* destination;
    unsigned char* out;
    unsigned char* end;

    BinaryDecodeState(const char* value, unsigned char* target, int capacity)
        : text(value), destination(target), out(target), end(target + capacity) {}

    int Hex() {
        const unsigned char* const values = ::nfs::str::parameter_bytes::HexValues();
        const char* here = text + 1;
        if (static_cast<unsigned char>(*here) >= '0') {
            while (static_cast<unsigned char>(here[1]) >= '0') {
                if (out >= end) {
                    break;
                }
                unsigned char byte = static_cast<unsigned char>(
                    values[static_cast<unsigned char>(here[0])] << 4);
                byte |= values[static_cast<unsigned char>(here[1])];
                here += 2;
                *out = byte;
                ++out;
                if (static_cast<unsigned char>(*here) < '0') {
                    break;
                }
            }
        }
        return static_cast<int>(out - destination);
    }

    int SevenBit() {
        const char* here = text + 1;
        unsigned queue = 0u;
        int bits = 0;
        while (static_cast<unsigned char>(*here) >= 0x80u) {
            if (out >= end) {
                break;
            }
            queue |= static_cast<unsigned>(static_cast<unsigned char>(*here) &
                                           0x7fu)
                     << bits;
            bits += 7;
            if (bits >= 8) {
                *out = static_cast<unsigned char>(queue);
                ++out;
                queue >>= 8;
                bits -= 8;
            }
            ++here;
        }
        return static_cast<int>(out - destination);
    }
};

}  // namespace

int BinaryParameter::WriteHex(char* text, int capacity, const char* name,
                              const unsigned char* bytes, int count) {
    if (count < 0) return -1;
    BinaryWriteState state{text, bytes};
    if (!state.Reserve(capacity, name, count * 2 + 1)) return -1;
    state.EncodeHex(count);
    return state.Publish(name);
}

int BinaryParameter::WriteSevenBit(char* text, int capacity, const char* name,
                                   const unsigned char* bytes, int count) {
    if (count < 0) return -1;
    BinaryWriteState state{text, bytes};
    if (!state.Reserve(capacity, name, (count * 8 + 6) / 7 + 1)) return -1;
    state.EncodeSevenBit(count);
    return state.Publish(name);
}

int BinaryParameter::Read(const char* text, unsigned char* destination,
                          int capacity) {
    if (text == nullptr) return -1;
    const char lead = *text;
    if (lead != '$' && lead != '^') return -1;
    if (destination == nullptr) {
        const BinaryMeasurement measurement{text};
        return lead == '$' ? measurement.Hex() : measurement.SevenBit();
    }
    if (capacity < 1) return -1;
    BinaryDecodeState state{text, destination, capacity};
    return lead == '$' ? state.Hex() : state.SevenBit();
}

}  // namespace nfs::net

NFS_BIND_CODE(0x0083b350, nfs::net::BinaryParameter::WriteHex);
NFS_DIAGNOSTIC_CODE(0x0083b350, nfs::net::BinaryParameter::WriteHex);
NFS_BIND_CODE(0x0083b3f0, nfs::net::BinaryParameter::WriteSevenBit);
NFS_DIAGNOSTIC_CODE(0x0083b3f0, nfs::net::BinaryParameter::WriteSevenBit);
NFS_BIND_CODE(0x0083b4d0, nfs::net::BinaryParameter::Read);
NFS_DIAGNOSTIC_CODE(0x0083b4d0, nfs::net::BinaryParameter::Read);
