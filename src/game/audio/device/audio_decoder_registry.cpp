#include "game/audio/device/audio_decoder_registry.h"

#include "game/audio/codecs/three_bit_adpcm_block_codec.h"

namespace nfs::audio {
namespace {
using Word = unsigned __attribute__((may_alias));
int Signed(unsigned word) { return __builtin_bit_cast(int, word); }

constexpr unsigned kCapacity = 8;
struct RegistryStorage {
    AudioDecoderRecord entries[kCapacity];
    volatile Word count;
};
static_assert(offsetof(RegistryStorage, count) == 0x60);
constinit RegistryStorage gRegistry{};
constinit volatile Word gSelected = static_cast<Word>(-1);

volatile Word& Count() {
    return gRegistry.count;
}
volatile Word& Selected() {
    return gSelected;
}
unsigned EndAddress() { return reinterpret_cast<unsigned>(&Count()); }
AudioDecoderRecord* Record(unsigned index) {
    const auto base = reinterpret_cast<unsigned>(gRegistry.entries);
    return reinterpret_cast<AudioDecoderRecord*>(base + index * sizeof(AudioDecoderRecord));
}
volatile AudioDecoderRecord& View(AudioDecoderRecord* entry) { return *entry; }
volatile const AudioDecoderFunctions& Functions(const AudioDecoderFunctions* table) {
    return *table;
}

struct DecodeResult {
    int samples;
    bool rejectedBlock;
};

DecodeResult DecodeSelected(unsigned first, unsigned second, unsigned third) {
    AudioDecoderRecord* const entry = AudioDecoderRegistry::Current();
    if (entry == nullptr) return {0, false};
    const auto* const table = View(entry).functions;
    void* const instance = View(entry).instance;
    const auto decode = Functions(table).decode;
    const int samples = decode(instance, first, second, third);
    // Rejection is specific to this decoder. A valid empty block still
    // returns zero and follows the original publication path.
    using EntryAddress = void (*)();
    if (samples == ThreeBitAdpcmBlockCodec::kRejectedBlock &&
        reinterpret_cast<EntryAddress>(decode) ==
            reinterpret_cast<EntryAddress>(&ThreeBitAdpcmBlockCodec::DecodeIntoMix))
        return {0, true};
    return {samples, false};
}

// Feed holds the channel address through decode, then reads both mutable
// fields before either publication. Unsigned additions reproduce DWORD wrap.
struct __attribute__((may_alias)) ChannelView {
    unsigned unk_00[2];
    unsigned source;
    unsigned unk_0c;
    unsigned completed;
    unsigned unk_14;
    unsigned busy;
};
static_assert(offsetof(ChannelView, source) == 8);
static_assert(offsetof(ChannelView, completed) == 0x10);
static_assert(offsetof(ChannelView, busy) == 0x18);
}

AudioDecoderRecord* AudioDecoderRegistry::Current() {
    const int index = Signed(Selected());
    if (index < 0 || index >= Signed(Count())) return nullptr;
    return Record(static_cast<unsigned>(index));
}

__attribute__((noipa)) void AudioDecoderRegistry::RegisterIncoming(
        const volatile unsigned* input) {
    const unsigned count = Count();
    if (Signed(count) >= static_cast<int>(kCapacity)) return;
    unsigned index = count;
    AudioDecoderRecord* entry = Record(index);
    while (View(entry).key != 0) {
        ++index;
        entry = Record(index);
        if (Signed(reinterpret_cast<unsigned>(entry)) >= Signed(EndAddress())) return;
    }
    const unsigned key = input[0];
    View(entry).key = key;
    // Native866852 publishes the key before866858 reads the second formal.
    const unsigned table = input[1];
    View(entry).functions = reinterpret_cast<const AudioDecoderFunctions*>(table);
    Count() = count + 1u;
}

int AudioDecoderRegistry::Select(unsigned key, int parameter) {
    unsigned index = 0;
    AudioDecoderRecord* entry = Record(index);
    while (View(entry).key != key) {
        entry = Record(++index);
        if (Signed(reinterpret_cast<unsigned>(entry)) >= Signed(EndAddress())) return -1;
    }
    if (entry == nullptr) return -1;
    const auto* const table = View(entry).functions;
    const auto create = Functions(table).create;
    void* const made = create(parameter);
    View(entry).instance = made;
    if (made == nullptr) return -1;
    Selected() = index;
    return 0;
}

int AudioDecoderRegistry::Prepare(void* output, void* input, unsigned samples) {
    AudioDecoderRecord* const entry = Current();
    if (entry == nullptr) return 0;
    const auto* const table = View(entry).functions;
    void* const instance = View(entry).instance;
    const auto prepare = Functions(table).prepare;
    return prepare(instance, output, input, samples);
}

int AudioDecoderRegistry::Decode(unsigned first, unsigned second, unsigned third) {
    return DecodeSelected(first, second, third).samples;
}

int AudioDecoderRegistry::Flush() {
    const int index = Signed(Selected());
    if (index < 0 || index >= Signed(Count())) return index;
    AudioDecoderRecord* const entry = Record(static_cast<unsigned>(index));
    if (entry == nullptr) return 0;
    void* const instance = View(entry).instance;
    const auto* const table = View(entry).functions;
    const auto flush = Functions(table).flush;
    return flush(instance);
}

int AudioDecoderRegistry::Control(unsigned key, unsigned value) {
    const int index = Signed(Selected());
    if (index < 0 || index >= Signed(Count())) return index;
    AudioDecoderRecord* const entry = Record(static_cast<unsigned>(index));
    if (entry == nullptr) return 0;
    const auto* const table = View(entry).functions;
    void* const instance = View(entry).instance;
    const auto control = Functions(table).control;
    return control(instance, key, value);
}

int AudioDecoderRegistry::Feed(void* channels, unsigned second, unsigned third,
                               int channel, unsigned mask) {
    auto& slot = *reinterpret_cast<volatile ChannelView*>(
        reinterpret_cast<unsigned>(channels) + static_cast<unsigned>(channel) * 4u);
    if ((slot.busy & mask) != 0) return -1;
    const unsigned source = slot.source;
    if (DecodeSelected(source, second, third).rejectedBlock) return -1;
    const unsigned completed = slot.completed;
    const unsigned busy = slot.busy;
    slot.completed = completed + 1u;
    slot.busy = busy | mask;
    return channel == 0 ? 1 : 0;
}
} // namespace nfs::audio
