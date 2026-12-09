#include "game/input/replay/print_stream.h"
#include "game/input/replay/joylog_buffer.h"
#include "game/input/replay/replay_runtime_slots.h"
#include "game/file/bfile_system.h"
#include "game/memory/heap/general_heap.h"
#include "core/original.h"
#include "game/file/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include <bit>
#include <cstddef>
#include <cstdint>

namespace nfs::replay {
struct __attribute__((may_alias)) ReplayPrintArguments {
    unsigned char* output;
    int limit;
    int channel;
};
static_assert(sizeof(ReplayPrintArguments) == 12);
static_assert(offsetof(ReplayPrintArguments, output) == 0);
static_assert(offsetof(ReplayPrintArguments, limit) == 4);
static_assert(offsetof(ReplayPrintArguments, channel) == 8);
namespace {
using Address = std::uintptr_t;
static_assert(sizeof(Address) == 4);
int Signed(unsigned value) { return std::bit_cast<int>(value); }
unsigned Bits(int value) { return std::bit_cast<unsigned>(value); }
int volatile& End() {
    return PrintEnd();
}
int volatile& Position() {
    return *reinterpret_cast<volatile int*>(NFS_AT(bss_009258E8));
}
unsigned char* volatile& Base() {
    return PrintBuffer();
}
unsigned char ReadByte(Address address) {
    return *reinterpret_cast<const volatile unsigned char*>(address);
}
void WriteByte(Address address, unsigned char value) {
    *reinterpret_cast<volatile unsigned char*>(address) = value;
}
struct PrintRecord {
    unsigned channel;
    unsigned width;
    unsigned value;
};
PrintRecord Decode(Address cursor) {
    const unsigned header = ReadByte(cursor);
    PrintRecord record{header & 15u, header >> 4, 0u};
    Address payload = cursor + record.width;
    for (unsigned left = record.width; left != 0; --left) {
        const unsigned byte = ReadByte(payload);
        record.value = (record.value << 8) | byte;
        --payload;
    }
    return record;
}
unsigned Emit(Address output, unsigned written, const PrintRecord& record) {
    unsigned shift = 0;
    for (unsigned left = record.width; left != 0; --left) {
        const unsigned byte = record.value >> (shift & 31u);
        ++written;
        shift += 8u;
        WriteByte(output + written - 1u, static_cast<unsigned char>(byte));
    }
    return written;
}
} // namespace

__attribute__((noipa)) int ReplayPrintStream::ReadIncoming(
    volatile ReplayPrintArguments& incoming) {
    const int firstLimit = incoming.limit;
    if (firstLimit <= 0) return 0;
    Address output = reinterpret_cast<Address>(incoming.output);
    unsigned position = Bits(Position());
    unsigned written = 0;
    while (Signed(position) < End()) {
        unsigned char* const base = Base();
        const PrintRecord record = Decode(reinterpret_cast<Address>(base) + position);
        // Native reloads the actual destination after a nonempty decode,
        // even when this record's channel is subsequently rejected.
        if (record.width != 0) output = reinterpret_cast<Address>(incoming.output);
        const int wanted = incoming.channel;
        position += record.width + 1u;
        Position() = Signed(position);
        if (Signed(record.channel) == wanted && record.width != 0) {
            written = Emit(output, written, record);
            position = Bits(Position());
        }
        const int limit = incoming.limit;
        if (Signed(written) >= limit) break;
    }
    return Signed(written);
}

void ReplayPrintStream::DrainFile() {
    // Native leaves this scratch uninitialized; only the returned records
    // and the last-byte clamp write it before the byte walk.
    unsigned char scratch[0x200];
    JoylogBuffer* volatile& playback = PlaybackBuffer();
    auto* const input = playback;
    const char* const name = reinterpret_cast<const char*>(
        reinterpret_cast<Address>(input) + offsetof(JoylogBuffer, path));
    void* const block = file::ReadWhole(name,
        &PrintEnd(), 0x40u);
    Base() = static_cast<unsigned char*>(block);
    const Address buffer = reinterpret_cast<Address>(scratch);
    unsigned cursor = 0;
    if (Read(scratch, 1, 11) != 0) {
        do {
            if (cursor == 0x1feu) {
                cursor = 0x1ffu;
                WriteByte(buffer + 0x1ffu, 0);
            }
            if (ReadByte(buffer + cursor) == 0) cursor = 0;
            else ++cursor;
        } while (Read(reinterpret_cast<unsigned char*>(buffer + cursor), 1, 11) != 0);
    }
    // Release the held allocation, then clear only the two native cells.
    memory::GeneralHeap::Free(block);
    Base() = nullptr;
    End() = 0;
}
} // namespace nfs::replay
