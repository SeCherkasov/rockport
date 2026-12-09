#include "game/net/parameters/parameter_text_editor.h"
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

// Only the decimal scratch belongs to this write. Text and name stay borrowed
// through reservation and the late separator reads.
struct IntegerParameterWrite {
    char* text;
    const char* name;
    char digits[16];
    char* const end;
    char* start;
    char* out;

    IntegerParameterWrite(char* destination, const char* key)
        : text(destination), name(key), end(digits + 12) {
        *end = '\0';
    }

    void RenderDecimal(int value) {
        unsigned magnitude = value < 0 ? 0u - static_cast<unsigned>(value)
                                       : static_cast<unsigned>(value);
        start = end;
        do {
            *--start = static_cast<char>('0' + magnitude % 10u);
            magnitude /= 10u;
        } while (magnitude != 0u);
        if (value < 0) {
            *--start = '-';
        }
    }

    bool ReserveValue(int capacity, int length) {
        out = ::nfs::net::ReserveParameterSlot(text, capacity, name, length);
        return out != nullptr;
    }

    __attribute__((optimize("no-tree-loop-distribute-patterns")))
    void CopyDigits() {
        while (*start != '\0') {
            *out = *start;
            ++out;
            ++start;
        }
    }

    void WriteSingleDigit(int value) {
        *out = static_cast<char>('0' + value);
        ++out;
    }

    int Publish() {
        if (SeparatorWidth() != 0 && name != nullptr) {
            *out = SeparatorCharacter();
            ++out;
        }
        *out = '\0';
        return static_cast<int>(out - text);
    }
};

}  // namespace

// 0x0083A980: cdecl4, full signed length/error reply. One nonnegative digit
// reserves one byte directly; other values render before mutating the line.
int ParameterTextEditor::PutInteger(char* text, int capacity, const char* name,
                                    int value) {
    IntegerParameterWrite write{text, name};
    if (value >= 10 || value < 0) {
        write.RenderDecimal(value);
        if (!write.ReserveValue(capacity, static_cast<int>(write.end - write.start))) {
            return -1;
        }
        write.CopyDigits();
    } else {
        if (!write.ReserveValue(capacity, 1)) {
            return -1;
        }
        write.WriteSingleDigit(value);
    }
    return write.Publish();
}

}  // namespace nfs::net

NFS_BIND_CODE(0x0083a980, nfs::net::ParameterTextEditor::PutInteger);
NFS_DIAGNOSTIC_CODE(0x0083a980, nfs::net::ParameterTextEditor::PutInteger);
