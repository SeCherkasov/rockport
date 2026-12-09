#include "game/net/parameters/parameter_slot.h"
#include "game/string/parameter_byte_maps.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/net/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::net {
namespace {

struct ParameterSlotReservation {
    unsigned char* start;
    unsigned char* here;
    const unsigned char* key;
    const unsigned char* upper;
    bool wantEquals;
    unsigned nameLength = 0;
    char separator = 0;
    int addSeparator = 0;

    __attribute__((optimize("no-tree-loop-distribute-patterns", "no-optimize-strlen")))
    void MeasureName() {
        if (key[0] != 0) {
            // Advance the text cursor alongside the key measurement, stopping
            // it at NUL while the key continues. These are not two strlen calls.
            unsigned taken = 0;
            for (;;) {
                if (*here != 0) {
                    ++here;
                }
                const unsigned char next = key[taken + 1];
                ++taken;
                if (next == 0) {
                    break;
                }
            }
            nameLength = taken;
        }
    }

    __attribute__((optimize("no-tree-loop-distribute-patterns", "no-optimize-strlen")))
    void EraseEntry(unsigned char* candidate) {
        unsigned char* tail = here;
        unsigned char* blank = nullptr;
        unsigned char one = *tail;
        if (one >= 0x20u) {
            for (;;) {
                if (one == 0x20u) {
                    blank = tail;
                } else if (one == '=' && blank != nullptr) {
                    tail = blank;
                    break;
                }
                one = tail[1];
                ++tail;
                if (one < 0x20u) {
                    break;
                }
            }
        }
        if (*tail < 0x20u) {
            unsigned char run = *tail;
            while (run != 0) {
                run = tail[1];
                ++tail;
                if (run >= 0x20u) {
                    break;
                }
            }
        }
        here = candidate;
        for (;;) {
            const unsigned char moved = *tail;
            *here = moved;
            if (moved == 0) {
                break;
            }
            ++tail;
            ++here;
        }
    }

    __attribute__((optimize("no-tree-loop-distribute-patterns", "no-optimize-strlen")))
    bool FindAppendPosition() {
        if (*here != 0) {
            for (;;) {
                if (*here == '=') {
                    if (here[-1] <= 0x20u) {
                        return false;
                    }
                    unsigned char* const candidate = here - nameLength;
                    if (candidate == start || candidate[-1] <= 0x20u) {
                        unsigned walked = 0;
                        while (upper[candidate[walked]] == upper[key[walked]]) {
                            ++walked;
                        }
                        if (key[walked] == 0) {
                            EraseEntry(candidate);
                            break;
                        }
                    }
                }
                const unsigned char next = here[1];
                ++here;
                if (next == 0) {
                    break;
                }
            }
        }
        return true;
    }

    __attribute__((optimize("no-tree-loop-distribute-patterns", "no-optimize-strlen")))
    bool HasRoom(int capacity, int valueLength) {
        // Snapshot only after removal/compaction, in byte-then-width order.
        separator = *reinterpret_cast<const char*>(NFS_AT(data_0090D2D0, 0x40));
        const int separatorWidth = *reinterpret_cast<const int*>(NFS_AT(data_0090D314));

        // here[-1] is zero-extended, separator is sign-extended. Bytes above
        // 7F therefore never compare equal and still require a separator.
        addSeparator = 1;
        if (here == start || here[-1] < 0x20u ||
            static_cast<int>(here[-1]) == static_cast<int>(separator)) {
            addSeparator = 0;
        }

        const int needed = separatorWidth + addSeparator +
                           static_cast<int>(nameLength) + valueLength + 2;
        const int room = capacity - static_cast<int>(here - start);
        return room >= needed;
    }

    __attribute__((optimize("no-tree-loop-distribute-patterns", "no-optimize-strlen")))
    char* AppendName() {
        if (addSeparator != 0) {
            *here++ = static_cast<unsigned char>(separator);
        }
        // Read the borrowed key as bytes are written, even after compaction.
        for (unsigned taken = 0; key[taken] != 0; ++taken) {
            *here++ = key[taken];
        }
        if (wantEquals) {
            *here++ = '=';
        }
        *here = 0;
        return reinterpret_cast<char*>(here);
    }
};

}  // namespace

// 83A330: ordinary cdecl, four stack words, insertion pointer/null in EAX.
char* ReserveParameterSlot(char* text, int capacity, const char* name,
                            int valueLength) {
    if (text == nullptr || *text == '=') {
        return nullptr;
    }

    bool wantEquals = true;
    if (name == nullptr) {
        *text = '\0';
        name = reinterpret_cast<const char*>(NFS_AT(sharedZeroSentinel));
        wantEquals = false;
    }

    ParameterSlotReservation reservation{
        reinterpret_cast<unsigned char*>(text),
        reinterpret_cast<unsigned char*>(text),
        reinterpret_cast<const unsigned char*>(name),
        ::nfs::str::parameter_bytes::UppercaseValues(),
        wantEquals};
    reservation.MeasureName();
    if (!reservation.FindAppendPosition()) return nullptr;
    if (!reservation.HasRoom(capacity, valueLength)) return nullptr;
    return reservation.AppendName();
}

}  // namespace nfs::net

NFS_BIND_CODE(0x0083a330, nfs::net::ReserveParameterSlot);
NFS_DIAGNOSTIC_CODE(0x0083a330, nfs::net::ReserveParameterSlot);
