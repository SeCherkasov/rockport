#include "game/render/resources/keyed_render_records.h"

namespace nfs::render {
namespace {

constexpr unsigned ChunkTag = 0x0003bd00u;

struct RecordTableView {
    KeyedRenderRecord* first;
    int count;

    KeyedRenderRecord* FindOrFirst(const void* key) const {
        unsigned address = reinterpret_cast<unsigned>(first);
        for (int index = 0; index < count; ++index) {
            auto* const record = reinterpret_cast<KeyedRenderRecord*>(address);
            if (record->key == key) return record;
            address += sizeof(KeyedRenderRecord);
        }
        return first;
    }
};

RecordTableView DecodeTable(const KeyedRenderRecordChunk* chunk) {
    const unsigned base = reinterpret_cast<unsigned>(chunk);
    // 0x00504302 holds the size before either publication can alias the header.
    const unsigned payloadBytes = chunk->payloadBytes;
    const unsigned aligned = (base + 0x17u) & 0xfffffff0u;
    const unsigned count = (payloadBytes - aligned + base + 8u) >> 5;
    return {reinterpret_cast<KeyedRenderRecord*>(aligned), static_cast<int>(count)};
}

void PublishTable(const RecordTableView& table) {
    KeyedRenderRecordsFirstSlot() = table.first;
    KeyedRenderRecordsCountSlot() = table.count;
}

void RetireTable() {
    KeyedRenderRecordsCountSlot() = 0;
    KeyedRenderRecordsFirstSlot() = nullptr;
}

RecordTableView BorrowPublishedTable() {
    // 0x004FDF90 reads count before base and holds both throughout the search.
    const int count = KeyedRenderRecordsCountSlot();
    KeyedRenderRecord* const first = KeyedRenderRecordsFirstSlot();
    return {first, count};
}

}  // namespace

int KeyedRenderRecords::LoadChunk(const KeyedRenderRecordChunk* chunk) {
    if (chunk->tag != ChunkTag) return 0;
    const RecordTableView table = DecodeTable(chunk);
    PublishTable(table);
    return 1;
}

int KeyedRenderRecords::UnloadChunk(const KeyedRenderRecordChunk* chunk) {
    if (chunk->tag != ChunkTag) return 0;
    RetireTable();
    return 1;
}

KeyedRenderRecord* KeyedRenderRecords::FindOrFirst(const void* key) {
    return BorrowPublishedTable().FindOrFirst(key);
}

}  // namespace nfs::render
