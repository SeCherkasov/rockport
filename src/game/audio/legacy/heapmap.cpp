#include "core/original_data/shared/text_tokens.h"
#include "game/audio/device/audio_library_mutex.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::audio {
}  // namespace nfs::audio

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::audio {
}  // namespace nfs::audio



// 0x0081F9FB -- "SND library main RAM heap map", the text dump of the audio
// heap. cdecl, two stack arguments, bare `ret`, and it answers 0 when the
// finisher at 0x0081EF5E answered 0 and -6 on every other path.
//
// The buffer is carried in a local slot whose ADDRESS goes to the appender at
// 0x0081F9C2, so the appender moves it along and gives back the number of bytes
// it wrote; the room left over is what the body counts down. That is why the
// argument itself is never stepped here.
//
// The null buffer is not a special case of the same walk, it is a different
// walk. With a buffer the lock is taken once around the whole table and the
// room is checked before every line; without one the lock is taken and dropped
// around each entry on its own and the room is not checked at all. Both are
// written out below in the order the original tests them.
//
// The table itself grows DOWNWARD: the count at +0x14 is negative, the index
// starts at zero and is decremented, and the entry sits at base + index*8. The
// two words of an entry are the address and the size, which is what the
// "addr: %-6i size: %i" line prints; the sizes are summed into the total.
//
// The database glues this body to its neighbour at 0x0081FB16, a thirteen-byte
// float-to-int helper. That one is not restored here.

namespace nfs::audio {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

using AppendFn = int(char** cursor, const char* format, ...);
using LockFn = int ();
using FinishFn = int(char* text, int room);

inline const char* Text(unsigned address) {
    return reinterpret_cast<const char*>(address);
}

inline void TakeLock() { ::nfs::audio::AudioLibraryMutex::Enter(); }
inline void DropLock() { ::nfs::audio::AudioLibraryMutex::Leave(); }

}  // namespace

int DumpHeapMap_81f9fb(char* buffer, int room) {
    char* cursor = buffer;
    bool held = false;

    if (buffer != nullptr && room < 0x40) return -6;

    AppendFn* const append = ::nfs::CodeAt<AppendFn>(0x0081f9c2u);
    room -= append(&cursor, Text(NFS_AT(lineFeedToken)));
    room -= append(&cursor, Text(NFS_AT(rdata_008C5C74)));
    room -= append(&cursor, Text(NFS_AT(rdata_008C5C54)));

    int total = 0;
    if (buffer != nullptr) {
        TakeLock();
        held = true;
    }

    bool aborted = false;
    if (At<int>(NFS_OBJ(bss_009C21FC, .field_00), 0x14) < 0) {
        int index = 0;
        do {
            if (buffer == nullptr) {
                TakeLock();
                held = true;
            }

            unsigned char* const base =
                At<unsigned char*>(NFS_OBJ(bss_009C21FC, .field_00), 0x04);
            unsigned char* const entry = base + index * 8;
            total += At<int>(entry, 0x04);

            if (buffer == nullptr) {
                DropLock();
                held = false;
            } else if (room < 0x1e) {
                aborted = true;
                break;
            }

            room -= append(&cursor, Text(NFS_AT(rdata_008C5C3C)), At<int>(entry, 0x00),
                           At<int>(entry, 0x04));
            --index;
        } while (index > At<int>(NFS_OBJ(bss_009C21FC, .field_00), 0x14));
    }

    if (!aborted) {
        if (buffer != nullptr) {
            DropLock();
            held = false;
            if (room < 0x20) return -6;
        }

        room -= append(&cursor, Text(NFS_AT(rdata_008C5C1C)), total);

        const int result = ::nfs::CodeAt<FinishFn>(0x0081ef5eu)(cursor, room);
        if (result == 0) return 0;
    }

    if (held) DropLock();
    return -6;
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x0081f9fb, nfs::audio::DumpHeapMap_81f9fb);
NFS_DIAGNOSTIC_CODE(0x0081f9fb, nfs::audio::DumpHeapMap_81f9fb);
