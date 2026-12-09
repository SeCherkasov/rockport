#include "game/audio/banks/message_bank_entry_answers.h"
#include "game/audio/banks/message_bank_records.h"
#include "core/original.h"
#include "game/audio/original_data/objects.h"
namespace nfs::audio {
namespace {
using Reply = int(void*, int, int, unsigned);
typedef unsigned Word __attribute__((may_alias));
inline unsigned Bit(unsigned shift) { return 1u << (shift & 31u); }
inline Reply* CurrentHook() {
    return *reinterpret_cast<Reply* volatile*>(NFS_AT(bss_009C2BE4));
}
}
struct MessageBankEntryAnswers::Walk {
    volatile unsigned kind; // Native output home remains uninitialized on provider failure.
    unsigned count;
    unsigned entries;
    unsigned accepted = 0;
    unsigned refused = 0;
};
void MessageBankEntryAnswers::Indexed(volatile Word* input, Walk& walk) {
    unsigned cursor = walk.entries;
    unsigned shift = 31;
    for (unsigned left = walk.count; left != 0; --left, cursor += 3u, --shift) {
        const auto* entry = reinterpret_cast<volatile Entry*>(cursor);
        const unsigned index = entry->tableIndex;
        input[1] = 0; // Original record argument becomes the per-entry accepted scratch.
        const int tag = entry->tag;
        if (index == 0) continue;
        const int value = static_cast<int>(reinterpret_cast<volatile Word*>(input[2])[index]);
        const unsigned bit = Bit(shift);
        Reply* const hook = CurrentHook();
        int answer = -1;
        if (hook != nullptr) {
            const unsigned kind = walk.kind;
            void* const probe = reinterpret_cast<void*>(input[0]);
            answer = hook(probe, tag, value, kind);
        }
        if (answer == 0) input[1] = input[1] & 0u;
        else if (answer > 0) input[1] = bit;
        else walk.refused |= bit;
        walk.accepted |= input[1];
    }
}
void MessageBankEntryAnswers::Bare(volatile Word* input, Walk& walk) {
    if (walk.count == 0) return;
    input[1] = 31; // This same actual incoming home is now the shift count.
    unsigned cursor = walk.entries;
    for (unsigned left = walk.count; left != 0; --left, cursor += 3u) {
        const auto* entry = reinterpret_cast<volatile Entry*>(cursor);
        const unsigned index = entry->tableIndex;
        const int tag = entry->tag;
        if (index == 0) {
            const unsigned shift = input[1];
            Reply* const hook = CurrentHook();
            const unsigned bit = Bit(shift);
            int answer = -1;
            if (hook != nullptr) {
                const unsigned kind = walk.kind;
                void* const probe = reinterpret_cast<void*>(input[0]);
                answer = hook(probe, tag, 0, kind);
            }
            if (answer > 0) walk.accepted |= bit;
            else if (answer < 0) walk.refused |= bit;
        }
        input[1] = input[1] - 1u;
    }
}
__attribute__((noipa)) int MessageBankEntryAnswers::CollectIncoming(volatile Word* input) {
    Walk walk;
    MessageBankRecords::ReadKind(reinterpret_cast<void*>(input[0]),
                                const_cast<unsigned*>(&walk.kind));
    const unsigned record = input[1];
    const auto* header = reinterpret_cast<volatile RecordHeader*>(record);
    walk.count = header->entryCount;
    const unsigned words = header->wordCount;
    walk.entries = record + ((words * 2u + 3u) & ~3u) + 12u;
    Indexed(input, walk);
    Bare(input, walk);
    *reinterpret_cast<volatile Word*>(input[3]) = walk.refused;
    return static_cast<int>(walk.accepted);
}
} // namespace nfs::audio
