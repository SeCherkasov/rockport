#include "game/net/parameters/parameter_text_editor.h"
#include "game/net/parameters/parameter_slot.h"
#include "game/net/parameters/quoted_parameter.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/net/original_data/objects.h"

namespace nfs::net {

namespace {

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// One in-place write owns its cursors, but never the caller's storage.
struct QuotedParameterWrite {
    char* text;
    char* out;
    const char* value;
    unsigned char threshold = 0x21u;

    bool CopyToken(int capacity) {
        if (static_cast<unsigned char>(*value) < threshold) return true;
        char* const limit = text + capacity - 2;
        for (;;) {
            if (out >= limit) return false;
            const unsigned char c = static_cast<unsigned char>(*value);
            threshold ^= (c == '"') ? 1u : 0u;
            *out = static_cast<char>(c);
            ++out;
            ++value;
            // Read after the store: value may point into the output buffer.
            if (static_cast<unsigned char>(*value) < threshold) return true;
        }
    }

    int DiscardIncompleteLine() {
        // Match the shared overflow ending at 83A500: retain a preceding
        // newline, but discard every byte at or above a blank, including spaces.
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
        // Read the current format only after copying; it is not a snapshot
        // captured before OpenNamedSlot or before writes to borrowed storage.
        const int separatorWidth =
            *reinterpret_cast<int*>(NFS_AT(data_0090D314));
        if (separatorWidth != 0 && name != nullptr) {
            *out = NFS_OBJ(data_0090D2D0, .field_00[64]);
            ++out;
        }
        *out = '\0';
        return static_cast<int>(out - text);
    }
};

}  // namespace

// 83C7E0: cdecl, four stack arguments, signed length/error result.
int PutQuotedParameter(char* text, int capacity, const char* name,
                       const char* value) {
    if (value == nullptr) {
        ParameterTextEditor::Remove(text, name);
        return 0;
    }

    char* const out = ::nfs::net::ReserveParameterSlot(text, capacity, name, 0);
    if (out == nullptr) return -1;

    QuotedParameterWrite write{text, out, value};
    if (!write.CopyToken(capacity)) return write.DiscardIncompleteLine();
    return write.Publish(name);
}

}  // namespace nfs::net

NFS_BIND_CODE(0x0083c7e0, nfs::net::PutQuotedParameter);
NFS_DIAGNOSTIC_CODE(0x0083c7e0, nfs::net::PutQuotedParameter);
