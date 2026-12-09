#include "game/net/parameters/parameter_text_editor.h"
#include "game/string/parameter_byte_maps.h"
#include "game/net/parameters/parameter_slot.h"
#include "game/net/parameters/escaped_parameter.h"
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

struct EscapedParameterWrite {
    char* text;
    char* out;
    const char* value;
    const char* scan;
    int room;

    void OpenQuotedToken() {
        if (*scan != '\0') {
            while (*scan != ' ' && *scan != ',') {
                ++scan;
                if (*scan == '\0') {
                    break;
                }
            }
            if (*scan == ' ' || *scan == ',') {
                *out = '"';
                ++out;
                room -= 2;
            }
        }
    }

    void CopyEscapedValue() {
        const unsigned char* const classes =
            ::nfs::str::parameter_bytes::CharacterClasses();
        const char* const hex =
            ::nfs::str::parameter_bytes::HexDigits();
        while (*value != '\0' && room > 0) {
            const unsigned char c = static_cast<unsigned char>(*value);
            if ((classes[c] & 1u) != 0u) {
                if (room >= 3) {
                    *out = '%';
                    out[1] = hex[c >> 4];
                    out += 2;
                    *out = hex[c & 0xfu];
                    ++out;
                }
                // Rejected escapes still consume room and advance input.
                room -= 3;
            } else {
                *out = static_cast<char>(c);
                ++out;
                --room;
            }
            ++value;
        }
    }

    void CloseQuotedToken() {
        // Re-read the original scan location after output writes: the source
        // may overlap the destination, so an earlier boolean is insufficient.
        if (*scan == ' ' || *scan == ',') {
            *out = '"';
            ++out;
        }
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

    int Publish(const char* name) {
        const int width = *reinterpret_cast<int*>(NFS_AT(data_0090D314));
        if (room < width) {
            return DiscardIncompleteLine();
        }
        if (width != 0 && name != nullptr) {
            *out = NFS_OBJ(data_0090D2D0, .field_00[64]);
            ++out;
        }
        *out = '\0';
        return static_cast<int>(out - text);
    }
};

}  // namespace

// 83C880: cdecl with four stack words; a signed length/error in EAX.
int PutEscapedParameter(char* text, int capacity, const char* name,
                        const char* value) {
    if (value == nullptr) {
        ParameterTextEditor::Remove(text, name);
        return 0;
    }

    char* const out = ::nfs::net::ReserveParameterSlot(text, capacity, name, 2);
    if (out == nullptr) return -1;

    EscapedParameterWrite write{
        text, out, value, value, capacity - static_cast<int>(out - text) - 1};
    write.OpenQuotedToken();
    write.CopyEscapedValue();
    write.CloseQuotedToken();
    return write.Publish(name);
}

}  // namespace nfs::net

NFS_BIND_CODE(0x0083c880, nfs::net::PutEscapedParameter);
NFS_DIAGNOSTIC_CODE(0x0083c880, nfs::net::PutEscapedParameter);
