#include "game/audio/banks/sound_load_record.h"
#include "game/memory/pools/fast_memory.h"
#include "game/memory/byte_memory.h"
#include "game/containers/word_range.h"

namespace nfs::audio {
namespace {
unsigned WordSpan(const unsigned char* begin, const unsigned char* end) {
    const unsigned bytes = reinterpret_cast<unsigned>(end) -
                           reinterpret_cast<unsigned>(begin);
    return static_cast<unsigned>(__builtin_bit_cast(int, bytes) >> 2);
}

unsigned char* AdvanceWords(unsigned char* begin, unsigned count) {
    return reinterpret_cast<unsigned char*>(
        reinterpret_cast<unsigned>(begin) + count * 4u);
}
}  // namespace

void SoundLoadWords::Initialize() {
    auto* const fields = static_cast<volatile SoundLoadWords*>(this);
    fields->begin = nullptr;
    fields->end = nullptr;
    fields->capacity = nullptr;
}

void SoundLoadWords::Clear() {
    ClearCaptured(static_cast<volatile SoundLoadWords*>(this)->begin);
}

void SoundLoadWords::ClearCaptured(unsigned char* buffer) {
    auto* const fields = static_cast<volatile SoundLoadWords*>(this);
    if (buffer != nullptr) {
        const unsigned bytes = WordSpan(buffer, fields->capacity) * 4u;
        memory::FastMem::Global().Free(buffer, bytes, nullptr);
    }
    fields->begin = nullptr;
    fields->end = nullptr;
    fields->capacity = nullptr;
}

void SoundLoadWords::Append(const unsigned* value) {
    auto* const fields = static_cast<volatile SoundLoadWords*>(this);
    unsigned char* const begin = fields->begin;
    const unsigned size = begin != nullptr ? WordSpan(begin, fields->end) : 0u;
    if (begin != nullptr && size < WordSpan(begin, fields->capacity)) {
        unsigned char* const end = fields->end;
        containers::FillWords(reinterpret_cast<unsigned*>(end), 1, value);
        fields->end = AdvanceWords(end, 1);
        return;
    }
    unsigned char* const end = fields->end;
    InsertResidentBlocks(end, 1, value);
}

void SoundLoadWords::ResizeFill(unsigned wanted, unsigned valueWord) {
    auto* const fields = static_cast<volatile SoundLoadWords*>(this);
    unsigned char* const begin = fields->begin;
    const unsigned size = begin != nullptr ? WordSpan(begin, fields->end) : 0u;
    if (size < wanted) {
        const unsigned freshSize = begin != nullptr ? WordSpan(begin, fields->end) : 0u;
        unsigned char* const end = fields->end;
        InsertRepeated(end, wanted - freshSize, &valueWord);
        return;
    }
    if (begin == nullptr) {
        return;
    }
    unsigned char* const end = fields->end;
    if (wanted >= WordSpan(begin, end)) {
        return;
    }
    unsigned char* const where = AdvanceWords(begin, wanted);
    if (where == end) {
        return;
    }
    // Native retains this zero-byte copy and publishes its returned address.
    fields->end = static_cast<unsigned char*>(memory::Copy(where, end, 0));
}

void AemsLoadTable::Clear() {
    auto* const fields = static_cast<volatile AemsLoadTable*>(this);
    while (fields->size != 0) {
        const unsigned size = fields->size;
        if (size != 0) {
            fields->size = size - 1u;
            if (size - 1u == 0) {
                fields->cursor = 0;
            }
        }
    }
    for (unsigned count = fields->count; count > 0;) {
        void* const entry = reinterpret_cast<void**>(fields->entries)[count - 1u];
        --count;
        if (entry != nullptr) {
            memory::FastMem::Global().Free(entry, 0x10, nullptr);
        }
    }
    void* const entries = fields->entries;
    if (entries != nullptr) {
        const unsigned bytes = fields->count << 2;
        memory::FastMem::Global().Free(entries, bytes, nullptr);
    }
    fields->count = 0;
    fields->entries = nullptr;
}

}  // namespace nfs::audio
