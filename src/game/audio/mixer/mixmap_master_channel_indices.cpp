#include "game/audio/mixer/nfsmixmapstate.h"
#include "core/hook.h"

namespace nfs::audio {
namespace {
constexpr unsigned kOwnerPools = 4;
constexpr unsigned kRecordDirectory = 0x10;
constexpr unsigned kFormatBlock = 0x1c;
constexpr unsigned kSelectedSlot = 0x38;
constexpr unsigned kLayer = 0x40;
constexpr unsigned kRecordCount = 0x58;
constexpr unsigned kBlockIndexOffset = 0x14;
constexpr unsigned kDirectoryStride = 8;
constexpr unsigned kRecordWords = 0x0c;
constexpr unsigned kRecordCounts = 8;
constexpr unsigned kRecordCursor = 0x0c;
constexpr unsigned kExpandedOutput = 4;
constexpr unsigned kLiteralOutput = 0x0c;
constexpr unsigned kPoolIndices = 0x1b0;
constexpr unsigned kPoolUsed = 0x1cc;
constexpr unsigned kLiteralKindMask = 0xe0000000u;
constexpr unsigned kLiteralKind = 0x80000000u;
constexpr unsigned kIndexBitsCleared = 0xffff07ffu;

template <class T = unsigned>
volatile T& Field(unsigned address, unsigned offset = 0) {
    return *reinterpret_cast<volatile T*>(address + offset);
}
int Signed(unsigned word) { return __builtin_bit_cast(int, word); }
unsigned SlotOf(unsigned word) { return (word >> 16) & 0xffu; }

// One directory entry owns a record header and its two output runs.
// Addresses/counts are 32-bit words so every native LEA/ADD wraps unchanged.
class MasterChannelRecord {
public:
    MasterChannelRecord(unsigned owner, unsigned slot) : owner_(owner), slot_(slot) {}

    unsigned AttachFormatCursor(unsigned cursor) {
        const unsigned cell = Field(slot_);
        const unsigned header = Field(cell);
        wordCount_ = Field<unsigned char>(header, 2);
        source_ = Field(cell) + kRecordWords;
        Field(cell, kRecordCursor) = cursor;
        return Field(cursor) & 0x1fu;
    }

    void CountOutputWords() {
        unsigned source = source_;
        unsigned left = wordCount_;
        if (Signed(left) <= 0) return;
        do {
            const unsigned word = Field(source);
            source += 4;
            if ((word & kLiteralKindMask) == kLiteralKind) {
                ++literals_;
            } else {
                const unsigned named = SlotOf(word);
                if (named == Field(owner_, kSelectedSlot)) {
                    ++expanded_;
                } else {
                    const unsigned pools = Field(owner_, kOwnerPools);
                    expanded_ += Field(pools, named * 4u + 4u);
                }
            }
            --left;
        } while (left != 0);
    }

    void ReserveAndPublishRuns() {
        const unsigned pools = Field(owner_, kOwnerPools);
        const unsigned used = Field(pools, kPoolUsed);
        const unsigned indices = Field(pools, kPoolIndices);
        const unsigned run = indices + used * 4u;
        Field(pools, kPoolUsed) = used + literals_ + expanded_;
        unsigned state = Field(slot_, 4);
        Field(state, kExpandedOutput) = run;
        // The first store can alias the directory: reacquire its state pointer.
        state = Field(slot_, 4);
        if (Signed(literals_) > 0) {
            const unsigned head = Field(state, kExpandedOutput);
            Field(state, kLiteralOutput) = head + expanded_ * 4u;
        } else {
            Field(state, kLiteralOutput) = 0;
        }
        const unsigned cell = Field(slot_);
        Field(cell, kRecordCounts) = (literals_ << 16) | expanded_;
    }

    void EmitLiteralWords() {
        const unsigned cell = Field(slot_);
        source_ = Field(cell) + kRecordWords;
        const unsigned state = Field(slot_, 4);
        unsigned out = Field(state, kLiteralOutput);
        unsigned left = literals_;
        if (Signed(left) <= 0) return;
        do {
            const unsigned word = Field(source_);
            const unsigned layer = Field(owner_, kLayer);
            Field(out) = (word & kIndexBitsCleared) | (layer << 11);
            source_ += 4;
            out += 4;
            --left;
        } while (left != 0);
    }

    void EmitExpandedWords() {
        const unsigned state = Field(slot_, 4);
        unsigned out = Field(state, kExpandedOutput);
        unsigned placed = 0;
        if (Signed(expanded_) <= 0) return;
        do {
            const unsigned word = Field(source_);
            const unsigned selected = Field(owner_, kSelectedSlot);
            const unsigned named = SlotOf(word);
            const unsigned masked = word & kIndexBitsCleared;
            source_ += 4;
            if (named == selected) {
                const unsigned layer = Field(owner_, kLayer);
                Field(out) = masked | (layer << 11);
                out += 4;
            } else {
                const unsigned pools = Field(owner_, kOwnerPools);
                const unsigned count = Field(pools, named * 4u + 4u);
                --placed;
                if (Signed(count) > 0) {
                    placed += count;
                    unsigned ordinal = 0;
                    do {
                        Field(out) = masked | (ordinal << 11);
                        out += 4;
                        ++ordinal;
                    } while (Signed(ordinal) < Signed(count));
                }
            }
            // Native DEC/ADD/INC advances by expanded output, not input words.
            ++placed;
        } while (Signed(placed) < Signed(expanded_));
    }

private:
    unsigned owner_;
    unsigned slot_;
    unsigned wordCount_ = 0;
    unsigned source_ = 0;
    unsigned expanded_ = 0;
    unsigned literals_ = 0;
};
}  // namespace

void NFS_THISCALL NFSMixMapState::InitializeMasterChannels(NFSMixMapState* self) {
    const unsigned owner = reinterpret_cast<unsigned>(self);
    const unsigned block = Field(owner, kFormatBlock);
    unsigned cursor = block + Field(block, kBlockIndexOffset);
    if (Signed(Field(owner, kRecordCount)) <= 0) return;
    unsigned index = 0;
    do {
        const unsigned directory = Field(owner, kRecordDirectory);
        MasterChannelRecord record(owner, directory + index * kDirectoryStride);
        const unsigned stride = record.AttachFormatCursor(cursor);
        record.CountOutputWords();
        record.ReserveAndPublishRuns();
        record.EmitLiteralWords();
        record.EmitExpandedWords();
        cursor += stride * 4u + 4u;
        const unsigned count = Field(owner, kRecordCount);
        ++index;
        if (Signed(index) >= Signed(count)) return;
    } while (true);
}
}  // namespace nfs::audio

NFS_BIND_CODE(0x004e3be0, nfs::audio::NFSMixMapState::InitializeMasterChannels);
NFS_DIAGNOSTIC_CODE(0x004e3be0, nfs::audio::NFSMixMapState::InitializeMasterChannels);
