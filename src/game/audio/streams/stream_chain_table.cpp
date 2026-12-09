#include "game/audio/voices/audio_voice_lane_storage.h"
#include "game/audio/mixer/mixer_lifecycle.h"
#include "game/audio/streams/stream_chain_table.h"
#include "game/audio/memory/audio_record_arena.h"
#include "game/audio/formats/packed_integer.h"
#include "core/original.h"
#include "game/audio/original_data/objects.h"
#include <bit>

namespace nfs::audio {
void ZeroFill_822050(void*, int);
namespace {
using Word = unsigned __attribute__((may_alias));
volatile Word& WordAt(unsigned address) {
    return *reinterpret_cast<volatile Word*>(address);
}
unsigned Address(const void* pointer) { return reinterpret_cast<unsigned>(pointer); }
volatile StreamChainNode& Node(unsigned address) {
    return *reinterpret_cast<volatile StreamChainNode*>(address);
}
unsigned SlotAddress(unsigned table, unsigned offset) {
    return WordAt(table) + offset;
}
int Signed(unsigned value) { return std::bit_cast<int>(value); }
}

void StreamChainTable::Open() {
    const unsigned bytes = WordAt(NFS_ADDR(AudioVoiceLaneState().channelCount)) * 12u;
    const unsigned rooms = Address(AudioRecordArena::Allocate(bytes));
    const unsigned stride = WordAt(NFS_ADDR(AudioVoiceLaneState().channelCount)) * 4u;
    WordAt(NFS_AT(bss_009C22F4)) = rooms;
    WordAt(NFS_AT(bss_009C2324)) = rooms + stride;
    WordAt(NFS_ADDR(MixerWorkingSetState().streamLevels)) = rooms + stride * 2u;
    ZeroFill_822050(reinterpret_cast<void*>(rooms), Signed(bytes));
    const unsigned headsBytes = WordAt(NFS_ADDR(AudioVoiceLaneState().channelCount)) * 4u;
    const unsigned heads = Address(AudioRecordArena::Allocate(headsBytes));
    const unsigned freshBytes = WordAt(NFS_ADDR(AudioVoiceLaneState().channelCount)) * 4u;
    WordAt(NFS_AT(bss_009C22FC)) = heads;
    ZeroFill_822050(reinterpret_cast<void*>(heads), Signed(freshBytes));
    WordAt(NFS_AT(bss_009C2308)) = 1;
}

void StreamChainTable::Release() {
    if (WordAt(NFS_AT(bss_009C2308)) == 0) return;
    AudioRecordArena::Release(WordAt(NFS_AT(bss_009C22F4)));
    unsigned index = 0;
    if (Signed(WordAt(NFS_ADDR(AudioVoiceLaneState().channelCount))) > 0) {
        do {
            unsigned cursor = WordAt(SlotAddress(NFS_AT(bss_009C22FC), index * 4u));
            while (cursor != 0) {
                const unsigned next = Node(cursor).next;
                AudioRecordArena::Release(cursor);
                cursor = next;
            }
            ++index;
        } while (Signed(index) < Signed(WordAt(NFS_ADDR(AudioVoiceLaneState().channelCount))));
    }
    AudioRecordArena::Release(WordAt(NFS_AT(bss_009C22FC)));
    WordAt(NFS_AT(bss_009C2308)) = 0;
}

__attribute__((noipa)) void StreamChainTable::ReleaseSlotIncoming(volatile unsigned* input) {
    const unsigned slotOffset = input[0] * 4u;
    if (WordAt(SlotAddress(NFS_AT(bss_009C2324), slotOffset)) == 0) return;
    const unsigned object = input[1];
    const unsigned tail = object + (Node(object).headerWords - 1u) * 4u + 12u;
    const int count = ReadSignedBigEndian(reinterpret_cast<const unsigned char*>(tail), 4);
    if (count != 0) {
        input[0] = 0;
        if (count > 0) {
            unsigned index = 0;
            do {
                const unsigned entryOffset = index * 4u;
                const unsigned entry = WordAt(Node(object).entries + entryOffset);
                auto finish = reinterpret_cast<volatile StreamChainEntry*>(entry)->finish;
                if (finish != nullptr) {
                    finish(reinterpret_cast<void*>(entry));
                    const unsigned freshEntry = WordAt(Node(object).entries + entryOffset);
                    reinterpret_cast<volatile StreamChainEntry*>(freshEntry)->finish = nullptr;
                }
                const unsigned held = WordAt(Node(object).entries + entryOffset);
                if (held != 0) {
                    AudioRecordArena::Release(held);
                    WordAt(Node(object).entries + entryOffset) = 0;
                }
                index = input[0] + 1u;
                input[0] = index;
            } while (Signed(index) < count);
        }
    }
    const unsigned entries = Node(object).entries;
    if (entries != 0) {
        AudioRecordArena::Release(entries);
        Node(object).entries = 0;
    }
    for (unsigned offset = 0; offset < 24u; offset += 4u) {
        const unsigned cell = Node(object).controls + offset;
        if (WordAt(cell) != 0) WordAt(cell) = 0;
    }
    const unsigned controls = Node(object).controls;
    if (controls != 0) {
        AudioRecordArena::Release(controls);
        Node(object).controls = 0;
    }
    ZeroFill_822050(reinterpret_cast<void*>(WordAt(SlotAddress(NFS_AT(bss_009C22F4), slotOffset))), 0x400);
}

int StreamChainTable::Unlink(int slot, void* pointer) {
    const unsigned node = Address(pointer);
    const unsigned slotOffset = static_cast<unsigned>(slot) * 4u;
    ReleaseSlot(slot, pointer);
    const unsigned headCell = SlotAddress(NFS_AT(bss_009C22FC), slotOffset);
    unsigned cursor = WordAt(headCell);
    unsigned next = Node(cursor).next;
    bool found = false;
    if (next == 0) {
        if (cursor == node) {
            WordAt(headCell) = WordAt(headCell) & next;
            found = true;
        }
    } else {
        do {
            if (found) break;
            if (cursor == node) {
                const unsigned freshHeadCell = SlotAddress(NFS_AT(bss_009C22FC), slotOffset);
                const unsigned head = WordAt(freshHeadCell);
                if (head != 0) WordAt(freshHeadCell) = Node(head).next;
                found = true;
            } else if (next == node) {
                Node(cursor).next = Node(next).next;
                found = true;
            } else {
                cursor = next;
                next = Node(next).next;
            }
        } while (next != 0);
    }
    if (found) AudioRecordArena::Release(node);
    if (WordAt(SlotAddress(NFS_AT(bss_009C22FC), slotOffset)) == 0) {
        WordAt(SlotAddress(NFS_AT(bss_009C2324), slotOffset)) = 0;
        const unsigned room = WordAt(SlotAddress(NFS_AT(bss_009C22F4), slotOffset));
        if (room != 0) {
            AudioRecordArena::Release(room);
            WordAt(SlotAddress(NFS_AT(bss_009C22F4), slotOffset)) = 0;
        }
    }
    return 0;
}
} // namespace nfs::audio
