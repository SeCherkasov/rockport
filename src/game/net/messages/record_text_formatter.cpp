#include "game/net/messages/record_text_formatter.h"
#include "game/string/parameter_byte_maps.h"
#include "game/net/parameters/parameter_slot.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/net/original_data/objects.h"

namespace nfs::net {
namespace {

template <class T>
T& Global(unsigned address) {
    T* place = reinterpret_cast<T*>(address);
    __asm__("" : "+r"(place));
    return *place;
}

inline const unsigned char* Table(const unsigned char* place) {
    __asm__("" : "+r"(place));
    return place;
}

// Only directive scalars are cached. Record and spelling bytes remain borrowed.
struct RecordDirective {
    int count;
    signed char kind;
    int width;
    unsigned value;
};

struct RecordFormatState {
    const unsigned char* digits;
    const unsigned char* escaped;
    char* text;
    const unsigned char* source;
    const unsigned char* end;
    char* limit;
    const char* fmt;
    char* out;

    RecordFormatState(char* destination, int room, const unsigned char* record,
                      int length, const char* format)
        : digits(Table(reinterpret_cast<const unsigned char*>(::nfs::str::parameter_bytes::HexDigits()))),
          escaped(Table(::nfs::str::parameter_bytes::CharacterClasses())), text(destination), source(record),
          end((length < 0) ? record + 0x10000 : record + length),
          limit(destination + room - 2), fmt(format) {}

    bool OpenSlot(int room, int stamped) {
        out = ::nfs::net::ReserveParameterSlot(
            text, room, reinterpret_cast<const char*>(static_cast<unsigned>(stamped)), 0);
        return out != nullptr;
    }

    void ParseDirective(RecordDirective& directive) {
        int& count = directive.count;
        if (*fmt == '#') {
            ++fmt;
            for (;;) {
                const char c = *fmt;
                if (c == 0) {
                    break;
                }
                ++fmt;
                if (c == '=') {
                    break;
                }
            }
        }

        count = 0;
        while (static_cast<signed char>(*fmt) >= '0' &&
               static_cast<signed char>(*fmt) <= '9') {
            count = count * 10 + (*fmt & 0xf);
            ++fmt;
        }

        directive.kind = static_cast<signed char>(*fmt);
    }

    void ReadNumber(RecordDirective& directive) {
        const signed char kind = directive.kind;
        const int count = directive.count;
        if (kind == 'a') {
            source += (count != 0) ? count : 1;
        }

        int& width = directive.width;
        width = 0;
        unsigned& value = directive.value;
        value = 0;
        if (kind == 'b') {
            value = source[0];
            source += 1;
            width = 2;
        }
        if (kind == 'w') {
            value = *reinterpret_cast<const unsigned short*>(source);
            source += 2;
            width = 4;
        }
        if (kind == 'l') {
            value = *reinterpret_cast<const unsigned*>(source);
            source += 4;
            width = 8;
        }
    }

    bool WriteNumber(RecordDirective& directive) {
        const int width = directive.width;
        unsigned& value = directive.value;
        if (width > 0) {
            if (out + width > limit) {
                return false;
            }
            char* const opened = out;
            if (value > 0xffff0000u) {
                value = static_cast<unsigned>(-static_cast<int>(value));
                *out++ = '-';
            }
            int shift = 0x1c;
            for (;;) {
                if (((value >> shift) & 0xf) != 0) {
                    break;
                }
                shift -= 4;
                if (shift < 0) {
                    break;
                }
            }
            while (shift >= 0) {
                *out++ = static_cast<char>(digits[(value >> shift) & 0xf]);
                shift -= 4;
            }
            if (out < opened + width) {
                *out++ = ',';
            }
        }

        return true;
    }

    bool WriteText(const RecordDirective& directive) {
        const int count = directive.count;
        if (*fmt == 's' && count > 0) {
            int written = 0;
            char* probe = out + 3;
            do {
                const unsigned char c = *source;
                if (c == 0) {
                    break;
                }
                if (probe > limit) {
                    return false;
                }
                char low;
                if ((escaped[c] & 4) != 0) {
                    *out++ = '%';
                    *out++ = static_cast<char>(digits[*source >> 4]);
                    probe += 2;
                    low = static_cast<char>(digits[*source & 0xf]);
                } else {
                    low = static_cast<char>(c);
                }
                *out++ = low;
                ++probe;
                ++written;
                ++source;
            } while (written < count);

            const int rest = count - written;
            char* const after = out + 1;
            source += rest;
            if (after > limit) {
                return false;
            }
            *out = ',';
            out = after;
        }

        return true;
    }

    bool AdvanceDirective() {
        if (fmt[1] != '*') {
            ++fmt;
        }
        return *fmt != 0;
    }

    int TruncateLine() {
        char* cursor = out;

        if (cursor != text) {
            for (;;) {
                const unsigned char last = static_cast<unsigned char>(cursor[-1]);
                --cursor;
                if (last < 0x20) {
                    if (*cursor == '\n') {
                        ++cursor;
                    }
                    break;
                }
                if (cursor == text) {
                    break;
                }
            }
        }
        *cursor = 0;
        return -1;
    }

    void TrimTrailingCommas() {
        if (out[-1] == ',') {
            char c;
            do {
                c = out[-2];
                --out;
            } while (c == ',');
        }
    }

    int Publish(int stamped) {
        TrimTrailingCommas();
        if (Global<int>(NFS_AT(data_0090D314)) != 0 && stamped != 0) {
            *out++ = Global<char>(NFS_AT(data_0090D2D0, 0x40));
        }

        *out = 0;
        return static_cast<int>(out - text);
    }
};

}  // namespace

int RecordTextFormatter::Format(char* text, int room, int stamped,
                                 const unsigned char* record, int length,
                                 const char* format) {
    RecordFormatState state{text, room, record, length, format};
    if (!state.OpenSlot(room, stamped)) return -1;
    if (*state.fmt != 0) {
        while (state.source < state.end) {
            RecordDirective directive;
            state.ParseDirective(directive);
            state.ReadNumber(directive);
            if (!state.WriteNumber(directive)) return state.TruncateLine();
            if (!state.WriteText(directive)) return state.TruncateLine();
            if (!state.AdvanceDirective()) break;
        }
    }
    return state.Publish(stamped);
}

}  // namespace nfs::net

NFS_BIND_CODE(0x0083b5f0, nfs::net::RecordTextFormatter::Format);
NFS_DIAGNOSTIC_CODE(0x0083b5f0, nfs::net::RecordTextFormatter::Format);
