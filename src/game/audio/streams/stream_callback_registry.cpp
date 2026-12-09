#include "game/audio/device/audio_settings_page_storage.h"
#include "game/audio/device/audio_callback_registry_storage.h"
#include "game/audio/device/audio_library_mutex.h"
#include "game/audio/voices/voice_description_table.h"
#include "game/audio/streams/stream_callback_registry.h"
#include "game/audio/memory/audio_record_arena.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::audio {
constinit StreamCallbackSlotTable streamCallbackSlots{};

namespace {
using Word = unsigned __attribute__((may_alias));
using Half = unsigned short __attribute__((may_alias));
using Byte = unsigned char __attribute__((may_alias));
int Signed(unsigned value) { return __builtin_bit_cast(int, value); }
int SignedHalf(unsigned short value) { return __builtin_bit_cast(short, value); }
unsigned Address(const volatile void* value) { return reinterpret_cast<unsigned>(value); }
void* Pointer(unsigned value) { return reinterpret_cast<void*>(value); }
volatile Word& WordAt(unsigned address) { return *reinterpret_cast<volatile Word*>(address); }
volatile Half& HalfAt(unsigned address) { return *reinterpret_cast<volatile Half*>(address); }
volatile Byte& ByteAt(unsigned address) { return *reinterpret_cast<volatile Byte*>(address); }
bool Ready() { return ByteAt(NFS_ADDR(AudioCallbackState().library.ready)) != 0; }
volatile Word& Table(unsigned handle) { return StreamCallbackSlots()[handle]; }
volatile Word& EventCount() { return WordAt(NFS_AT(bss_009C1C40)); }
volatile StreamCallbackRecord& Record(unsigned address) {
    return *reinterpret_cast<volatile StreamCallbackRecord*>(address);
}
volatile StreamCallbackEntry& Entry(volatile StreamCallbackRecord& record, unsigned short index) {
    const unsigned offset = __builtin_bit_cast(unsigned, SignedHalf(index)) << 5;
    return *reinterpret_cast<volatile StreamCallbackEntry*>(Address(&record) + 0x7cu + offset);
}
// Counts and channel indices are native words, not C++ array bounds.
volatile Half& Pending(volatile StreamCallbackRecord& record, unsigned channel) {
    return HalfAt(Address(&record.pending) + (channel << 1));
}
volatile Half& Selector(volatile StreamCallbackRecord& record, unsigned channel) {
    return HalfAt(Address(&record.selectors) + (channel << 1));
}
volatile Word& Epoch(volatile StreamCallbackRecord& record, unsigned channel) {
    return WordAt(Address(&record.epochs) + (channel << 2));
}
volatile Word& OwnedBuffer(volatile StreamCallbackRecord& record, unsigned channel) {
    return WordAt(Address(&record.ownedBuffers) + (channel << 2));
}
volatile Word& Payload(volatile StreamCallbackEntry& entry, unsigned channel) {
    return WordAt(Address(&entry.payload) + (channel << 2));
}
volatile StreamCallbackEvent& Event(unsigned index) {
    return *reinterpret_cast<volatile StreamCallbackEvent*>(
        NFS_AT(bss_009C1C40, 4u) + (index << 3));
}
int Amount(unsigned flags) { return Signed(flags << 1) >> 1; }
}  // namespace

__attribute__((noipa)) unsigned StreamCallbackRegistry::StorageBytesIncoming(volatile unsigned* input) {
    const unsigned prefix = CodeAt<unsigned()>(0x008224d5u)();
    const unsigned extent = input[0];
    return prefix + (extent << 5) + 0x9cu;
}

__attribute__((noipa)) int StreamCallbackRegistry::RegisterIncoming(volatile unsigned* input) {
    if (!Ready()) return -10;
    ::nfs::audio::AudioLibraryMutex::Enter();
    const unsigned count = ByteAt(NFS_ADDR(AudioSettingsState().page.format.streamSlotLimit));
    unsigned slot = 0;
    while (slot < count && Table(slot) != 0) ++slot;
    if (slot >= count) {
        ::nfs::audio::AudioLibraryMutex::Leave();
        return -9;
    }
    const unsigned storage = input[3];
    if (CodeAt<int(int, void*)>(0x008224d8u)(Signed(slot), Pointer(storage)) < 0) {
        ::nfs::audio::AudioLibraryMutex::Leave();
        return -6;
    }
    const unsigned prefix = CodeAt<unsigned()>(0x008224d5u)();
    volatile StreamCallbackRecord& record = Record(storage + prefix);
    const unsigned tail = CodeAt<unsigned()>(0x008224d5u)();
    const unsigned bytes = input[4] - tail;
    const unsigned single = input[0];
    record.singleCallback = Pointer(single);
    const unsigned triple = input[1];
    record.tripleCallback = Pointer(triple);
    const unsigned context = input[2];
    record.ringLength = __builtin_bit_cast(short, static_cast<unsigned short>((bytes - 0x9cu) >> 5));
    record.storage = Pointer(storage);
    record.context = Signed(context);
    record.playbackGroup = -1;
    Table(slot) = Address(&record);
    ::nfs::audio::AudioLibraryMutex::Leave();
    return Signed(slot);
}

int StreamCallbackRegistry::Append(int handle, void* source) {
    if (!Ready()) return -10;
    volatile StreamCallbackRecord& record = Record(Table(__builtin_bit_cast(unsigned, handle)));
    if (record.channels != 0) {
        unsigned channel = 0;
        do {
            const int length = record.ringLength;
            const int pending = SignedHalf(Pending(record, channel));
            if (pending >= length - 1) return -13;
            const unsigned channels = record.channels;
            ++channel;
            if (Signed(channel) >= static_cast<int>(channels)) break;
        } while (true);
    }
    volatile StreamCallbackEntry& entry = Entry(record, record.writeCursor);
    volatile StreamCallbackSubmission& incoming = *reinterpret_cast<volatile StreamCallbackSubmission*>(source);
    const unsigned oldFlags = entry.amountFlags;
    const unsigned incomingFlags = incoming.amountFlags;
    entry.amountFlags = entry.amountFlags ^ ((oldFlags ^ incomingFlags) & 0x7fffffffu);
    const unsigned low = entry.amountFlags & 0x7fffffffu;
    const unsigned sign = incoming.amountFlags >> 31;
    entry.amountFlags = (sign << 31) | low;
    entry.sequence = record.sequence;
    if (record.channels != 0) {
        unsigned channel = 0;
        do {
            const unsigned payload = WordAt(Address(&incoming.payload) + (channel << 2));
            Payload(entry, channel) = payload;
            Pending(record, channel) = static_cast<unsigned short>(Pending(record, channel) + 1u);
            const unsigned channels = record.channels;
            ++channel;
            if (Signed(channel) >= static_cast<int>(channels)) break;
        } while (true);
    }
    const unsigned magnitude = incoming.amountFlags & 0x7fffffffu;
    record.pendingBytes = record.pendingBytes + magnitude;
    const unsigned sequence = record.sequence;
    record.sequence = record.sequence + 1u;
    record.writeCursor = static_cast<unsigned short>(record.writeCursor + 1u);
    const short length = record.ringLength;
    if (SignedHalf(record.writeCursor) >= length) record.writeCursor = 0;
    return Signed(sequence);
}

int StreamCallbackRegistry::Headroom(int handle) {
    if (!Ready()) return -10;
    volatile StreamCallbackRecord& record = Record(Table(__builtin_bit_cast(unsigned, handle)));
    unsigned left = record.channels;
    unsigned channel = 0;
    int largest = 0;
    while (left != 0) {
        if (SignedHalf(Pending(record, channel)) >= largest) largest = SignedHalf(Pending(record, channel));
        ++channel;
        --left;
    }
    return record.ringLength - largest - 1;
}

int StreamCallbackRegistry::Total(int handle) {
    if (!Ready()) return -10;
    volatile StreamCallbackRecord& record = Record(Table(__builtin_bit_cast(unsigned, handle)));
    const unsigned completed = record.completedBytes;
    const unsigned pending = record.pendingBytes;
    return Signed(completed + pending);
}

__attribute__((noipa)) int StreamCallbackRegistry::DropIncoming(volatile unsigned* input) {
    if (!Ready()) return -10;
    ::nfs::audio::AudioLibraryMutex::Enter();
    const unsigned handle = input[0];
    CodeAt<void(int)>(0x008224dbu)(Signed(handle));
    Table(handle) = 0;
    ::nfs::audio::AudioLibraryMutex::Leave();
    return 0;
}

__attribute__((noipa)) int StreamCallbackRegistry::TakeIncoming(volatile unsigned* input) {
    const unsigned handle = input[0];
    volatile StreamCallbackRecord& record = Record(Table(handle));
    bool advance = true;
    if (record.channels != 0) {
        unsigned left = record.channels;
        unsigned channel = 0;
        do {
            const unsigned epoch = Epoch(record, channel);
            if (epoch <= record.writeWatermark) advance = false;
            ++channel;
        } while (--left != 0);
    }
    if (advance) {
        volatile StreamCallbackEntry& entry = Entry(record, record.readCursor);
        if (record.singleCallback != nullptr) {
            volatile StreamCallbackEvent& event = Event(EventCount());
            event.kind = 1;
            event.handle = static_cast<unsigned short>(handle);
            event.value = Payload(entry, 0);
            EventCount() = EventCount() + 1u;
        }
        record.readCursor = static_cast<unsigned short>(record.readCursor + 1u);
        record.writeWatermark = record.writeWatermark + 1u;
        const short length = record.ringLength;
        if (SignedHalf(record.readCursor) >= length) record.readCursor = 0;
    }
    const unsigned channel = input[1];
    volatile Half& pending = Pending(record, channel);
    if (pending == 0) return 0;
    const unsigned lengthOutput = input[2];
    volatile Half& selector = Selector(record, channel);
    volatile StreamCallbackEntry& entry = Entry(record, selector);
    const unsigned flags = entry.amountFlags;
    WordAt(lengthOutput) = __builtin_bit_cast(unsigned, Amount(flags));
    const unsigned signFlags = entry.amountFlags;
    const unsigned flagOutput = input[3];
    WordAt(flagOutput) = __builtin_bit_cast(unsigned, Signed(signFlags) >> 31);
    selector = static_cast<unsigned short>(selector + 1u);
    Epoch(record, channel) = Epoch(record, channel) + 1u;
    // The original handle and channel formals become the scan's writable scratch.
    input[0] = 0;
    unsigned cursor = Address(&record.epochs);
    bool consumed = true;
    for (;;) {
        const unsigned epoch = WordAt(cursor);
        if (epoch <= record.readWatermark) consumed = false;
        input[0] = input[0] + 1u;
        cursor += 4u;
        input[1] = cursor;
        if (!consumed) break;
        const unsigned channels = record.channels;
        if (Signed(input[0]) >= static_cast<int>(channels)) break;
        cursor = input[1];
    }
    if (consumed) {
        record.readWatermark = record.readWatermark + 1u;
        const int pendingAmount = Amount(entry.amountFlags);
        record.pendingBytes = record.pendingBytes - __builtin_bit_cast(unsigned, pendingAmount);
        const int completedAmount = Amount(entry.amountFlags);
        const unsigned completed = record.completedBytes;
        record.completedBytes = __builtin_bit_cast(unsigned, completedAmount) + completed;
    }
    const short length = record.ringLength;
    if (SignedHalf(selector) >= length) selector = 0;
    pending = static_cast<unsigned short>(pending - 1u);
    const unsigned payload = Payload(entry, channel);
    return payload != 0 ? Signed(payload) : -1;
}

void StreamCallbackRegistry::Refund(int handle, int channel, int amount) {
    volatile StreamCallbackRecord& record = Record(Table(__builtin_bit_cast(unsigned, handle)));
    if (channel != record.refundChannel) return;
    const unsigned heldAmount = __builtin_bit_cast(unsigned, amount);
    record.completedBytes = record.completedBytes - heldAmount;
    if (record.tripleCallback == nullptr) return;
    volatile StreamCallbackEvent& event = Event(EventCount());
    event.kind = 0;
    event.handle = static_cast<unsigned short>(handle);
    event.value = heldAmount;
    EventCount() = EventCount() + 1u;
}

void StreamCallbackRegistry::DispatchPending() {
    unsigned index = 0;
    while (Signed(index) < Signed(EventCount())) {
        volatile StreamCallbackEvent& event = Event(index);
        const unsigned short kind = event.kind;
        const unsigned handle = event.handle;
        volatile StreamCallbackRecord& record = Record(Table(handle));
        const int context = record.context;
        const unsigned value = event.value;
        if (kind == 0) {
            void* const target = record.tripleCallback;
            reinterpret_cast<void(*)(int,int,int)>(target)(Signed(handle), Signed(value), context);
        } else {
            void* const target = record.singleCallback;
            reinterpret_cast<void(*)(int,int)>(target)(Signed(value), context);
        }
        ++index;
    }
    EventCount() = 0;
}

int StreamCallbackRegistry::Reset(int handle) {
    if (!Ready()) return -10;
    volatile StreamCallbackRecord& record = Record(Table(__builtin_bit_cast(unsigned, handle)));
    VoiceDescriptionTable::StopGroup(record.playbackGroup);
    DispatchPending();
    const unsigned channels = record.channels;
    record.playbackGroup = -1;
    if (channels != 0) {
        unsigned channel = 0;
        do {
            const unsigned held = OwnedBuffer(record, channel);
            if (held != 0) AudioRecordArena::Release(held);
            const unsigned freshCount = record.channels;
            ++channel;
            if (Signed(channel) >= static_cast<int>(freshCount)) break;
        } while (true);
    }
    return 0;
}
}  // namespace nfs::audio
