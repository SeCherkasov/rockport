#include "core/field.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"

// PackStringEntries, zFEng.obj.

namespace nfs::frontend {
namespace {

template <class T>
inline T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
inline const T& At(const void* base, unsigned offset) {
    return *reinterpret_cast<const T*>(
        static_cast<const unsigned char*>(base) + offset);
}

}  // namespace

// 0x005B1780. Walks a chain of blocks -- next at +0x4, a count at +0x10 and an
// array of twelve-byte entries at +0x14 -- and lays the entries that name a
// string out into one flat buffer: a table of eight-byte pairs from the head of
// the buffer, and the strings themselves from wherever the running offset has
// reached. Both counters are the caller's, so the buffer can be filled by more
// than one call.
//
// Which entries take part is asked twice over. The original tests the kind
// against 0x2C1 first and jumps into the middle of a range check that 0x2C1
// cannot pass, so the first test decides nothing; what is left is the range
// 0x200..0x204 with 0x203 taken out, and that is written here once.
//
// The two byte loops are written through volatile pointers on purpose. They are
// a string copy and a string length, and at -O3 GCC hands either to the
// runtime, where the original calls nothing.
void PackStringEntries_5b1780(void* head, int* count, int* offset,
                              unsigned char* buffer) {
    void* block = head;
    if (block == nullptr) { return; }

    do {
        unsigned index = 0;
        unsigned step = 0;
        if (At<unsigned>(block, 0x10) != 0) {
            do {
                unsigned char* const entry =
                    At<unsigned char*>(block, 0x14) + step;
                const unsigned kind = At<unsigned>(entry, 0x0);
                if (kind >= 0x200u && kind <= 0x204u && kind != 0x203u) {
                    unsigned char* const text = buffer + *offset;

                    const volatile char* source =
                        At<const volatile char*>(entry, 0x4);
                    volatile char* target =
                        reinterpret_cast<volatile char*>(text);
                    char letter;
                    do {
                        letter = *source++;
                        *target++ = letter;
                    } while (letter != 0);

                    At<unsigned>(buffer, static_cast<unsigned>(*count) * 8u +
                                             0x4u) =
                        reinterpret_cast<unsigned>(text);
                    At<unsigned>(buffer, static_cast<unsigned>(*count) * 8u +
                                             0x8u) =
                        At<unsigned>(At<unsigned char*>(block, 0x14) + step,
                                     0x0);

                    unsigned length = 0;
                    const volatile char* walk =
                        reinterpret_cast<const volatile char*>(text);
                    while (*walk++ != 0) { ++length; }

                    *offset += static_cast<int>(length + 1u);
                    *count += 1;
                }
                ++index;
                step += 12u;
            } while (index < At<unsigned>(block, 0x10));
        }
        block = At<void*>(block, 0x4);
    } while (block != nullptr);
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x005b1780, nfs::frontend::PackStringEntries_5b1780);
NFS_DIAGNOSTIC_CODE(0x005b1780, nfs::frontend::PackStringEntries_5b1780);
