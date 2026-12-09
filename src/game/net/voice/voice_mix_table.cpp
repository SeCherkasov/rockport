#include "game/net/voice/voice_mix_table.h"
#include "game/memory/allocation/network_heap.h"
#include "game/audio/device/audio_decoder_registry.h"
#include "core/fill.h"
#include <bit>

namespace nfs::net {
namespace {
typedef unsigned Word __attribute__((may_alias));
VoiceMixSlot* FirstSlot(VoiceMixTableState* table) {
    return reinterpret_cast<VoiceMixSlot*>(reinterpret_cast<unsigned>(table) + 8u);
}
VoiceMixSlot* NextSlot(VoiceMixSlot* slot) {
    return reinterpret_cast<VoiceMixSlot*>(reinterpret_cast<unsigned>(slot) + 0x1cu);
}
// Native strcmp reads the slot byte before its corresponding name byte.
bool MatchesText(const VoiceMixSlot* slot, const char* text) {
    auto* left = reinterpret_cast<const volatile unsigned char*>(slot);
    auto* right = reinterpret_cast<const volatile unsigned char*>(text);
    for (;;) {
        const unsigned char a = *left;
        const unsigned char b = *right;
        if (a != b) return false;
        if (a == 0) return true;
        ++left;
        ++right;
    }
}
bool MatchesFixedName(const VoiceMixSlot* slot, const char* text) {
    auto* right = reinterpret_cast<const volatile Word*>(text);
    for (unsigned i = 0; i != 5; ++i) {
        const unsigned a = slot->name.words[i];
        const unsigned b = right[i];
        if (a != b) return false;
    }
    return true;
}
void ClearName(VoiceMixSlot* slot) {
    for (unsigned i = 0; i != 5; ++i) slot->name.words[i] = 0;
}
}

VoiceMixTableState* VoiceMixTable::CreateIncoming(const volatile ArgumentWord* input) {
    const unsigned slots = input[0];
    const unsigned bytes = slots * 0x1cu + 8u;
    auto* const table = static_cast<VoiceMixTableState*>(::nfs::memory::AllocateNetworkBlock(bytes));
    if (!table) return nullptr;
    FillBlock(table, 0, bytes);
    void* const channels = reinterpret_cast<void*>(input[1]);
    table->channels = channels;
    table->slotCount = std::bit_cast<int>(slots);
    return table;
}

void VoiceMixTable::RouteIncoming(const volatile ArgumentWord* input) {
    auto* const initial = reinterpret_cast<VoiceMixTableState*>(input[0]);
    const int count = initial->slotCount;
    if (count <= 0) return;
    auto* slot = FirstSlot(initial);
    for (unsigned index = 0; index < static_cast<unsigned>(count); ++index) {
        const char* const name = reinterpret_cast<const char*>(input[1]);
        if (MatchesText(slot, name)) {
            const unsigned packet = input[2];
            auto* const header = reinterpret_cast<const VoiceMixPacketHeader*>(packet);
            const unsigned flag = header->flag;
            slot->packetFlag = flag;
            const unsigned mask = 1u << (index & 31u);
            const int position = slot->decoderPosition;
            const unsigned payload = packet + 9u;
            const unsigned length = header->byteCount;
            auto* const owner = reinterpret_cast<VoiceMixTableState*>(input[0]);
            void* const channels = owner->channels;
            const int answer = audio::AudioDecoderRegistry::Feed(channels, payload, length, position, mask);
            if (answer >= 0) slot->decoderPosition = answer;
            return;
        }
        slot = NextSlot(slot);
    }
}

unsigned long long VoiceMixTable::EditIncoming(volatile ArgumentWord* input) {
    auto* const table = reinterpret_cast<VoiceMixTableState*>(input[0]);
    const int count = table->slotCount;
    if (count <= 0) return reinterpret_cast<unsigned>(table);
    auto* slot = FirstSlot(table);
    for (unsigned index = 0; index < static_cast<unsigned>(count); ++index) {
        if (input[2] != 0) {
            const unsigned b3 = slot->name.bytes[3];
            const unsigned b1 = slot->name.bytes[1];
            const unsigned b2 = slot->name.bytes[2];
            const unsigned b0 = slot->name.bytes[0];
            if (b1 + b3 + b2 + b0 == 0) {
                ClearName(slot);
                // Native tail call rewrites these original words in this order.
                input[2] = 0x13;
                input[0] = reinterpret_cast<unsigned>(slot);
                // High word asks the native front to tail-forward the same record.
                return (1ull << 32) | reinterpret_cast<unsigned>(slot);
            }
        } else {
            const char* const name = reinterpret_cast<const char*>(input[1]);
            if (MatchesFixedName(slot, name)) {
                ClearName(slot);
                return reinterpret_cast<unsigned>(slot);
            }
        }
        slot = NextSlot(slot);
    }
    return reinterpret_cast<unsigned>(slot);
}
} // namespace nfs::net
