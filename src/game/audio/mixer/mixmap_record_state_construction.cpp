#include "game/audio/mixer/nfsmixmapstate.h"
#include "game/audio/mixer/nfsmixmap.h"
#include "core/hook.h"

namespace nfs::audio {
namespace {
constexpr unsigned kPools = 4;
constexpr unsigned kPairDirectory = 0x18;
constexpr unsigned kFormat = 0x1c;
constexpr unsigned kRecordBlock = 0x28;
constexpr unsigned kLayer = 0x40;
constexpr unsigned kCreatedCount = 0x50;
constexpr unsigned kParent = 0x5c;
constexpr unsigned kPairsUsed = 0x118;
constexpr unsigned kCellsUsed = 0x11c;
constexpr unsigned kStatesUsed = 0x120;
constexpr unsigned kPairs = 0x140;
constexpr unsigned kCells = 0x144;
constexpr unsigned kStates = 0x148;
constexpr unsigned kClaimMask = 0xfff;
constexpr unsigned kUnsetLevel = 0x7fff;
constexpr unsigned kInitialLevel = 0xffffd8f0u;

template <class T = unsigned>
volatile T& Field(unsigned address, unsigned offset = 0) {
    return *reinterpret_cast<volatile T*>(address + offset);
}
int Signed(unsigned bits) { return __builtin_bit_cast(int, bits); }
void* Pointer(unsigned address) { return reinterpret_cast<void*>(address); }

unsigned Claim(unsigned pools, unsigned usedOffset, unsigned storageOffset,
               unsigned stride) {
    const unsigned used = Field(pools, usedOffset);
    const unsigned storage = Field(pools, storageOffset);
    Field(pools, usedOffset) = used + 1u;
    return storage + used * stride;
}


class RecordStateConstruction {
public:
    explicit RecordStateConstruction(unsigned owner) : owner_(owner) {}

    bool PublishDirectory() {
        const unsigned format = Field(owner_, kFormat);
        const unsigned placement = Field(format, 0x18);
        Field(owner_, kCreatedCount) = 0;
        if (Signed(placement) < 0) return false;
        block_ = format + placement;
        Field(owner_, kRecordBlock) = block_;
        if (Signed(Field(block_)) <= 0) return false;
        cursor_ = block_ + 0x10u;
        const unsigned pools = Field(owner_, kPools);
        const unsigned used = Field(pools, kPairsUsed);
        const unsigned storage = Field(pools, kPairs);
        Field(owner_, kPairDirectory) = storage + used * 8u;
        return Signed(Field(block_)) > 0;
    }

    void BuildRecord() {
        cell_ = SelectRecordCell();
        const unsigned pair = Claim(Field(owner_, kPools), kPairsUsed, kPairs, 8);
        const unsigned state = ClaimState();
        Field(pair) = cell_;
        MarkClaimedFields(pair);
        PublishState(pair, state);
        ResolveHandle(state);
    }

    bool AdvanceRecord() {
        const unsigned count = Field(owner_, kCreatedCount);
        Field(owner_, kCreatedCount) = count + 1u;
        const unsigned header = Field(cell_);
        const unsigned coded = Field<unsigned char>(header, 6);
        const unsigned next = cursor_ + (coded & 0x0fu) * 4u + 0x18u;
        const unsigned block = Field(owner_, kRecordBlock);
        const unsigned bound = Field(block);
        cursor_ = next;
        ++index_;
        return Signed(index_) < Signed(bound);
    }

private:
    unsigned SelectRecordCell() {
        if (Field(owner_, kLayer) != 0) {
            const unsigned parent = Field(owner_, kParent);
            const unsigned directory = Field(parent, kPairDirectory);
            return Field(directory + index_ * 8u);
        }
        const unsigned cell = Claim(Field(owner_, kPools), kCellsUsed, kCells, 4);
        Field(cell) = cursor_;
        return cell;
    }

    unsigned ClaimState() {
        const unsigned pools = Field(owner_, kPools);
        const unsigned used = Field(pools, kStatesUsed);
        const unsigned storage = Field(pools, kStates);
        const unsigned state = storage + (used << 5);
        Field(state, 0x18) = 0;
        Field(state, 8) = 0;
        Field(state, 0x1c) = kUnsetLevel;
        Field(state, 0x0c) = kInitialLevel;
        // Those stores can alias the pool counter: INC reads it again.
        Field(pools, kStatesUsed) = Field(pools, kStatesUsed) + 1u;
        return state;
    }

    void MarkClaimedFields(unsigned pair) {
        const unsigned header = Field(cell_);
        const unsigned kind = Field<unsigned char>(header, 3) & 0x0fu;
        if (kind != 0 && kind != 1 && kind != 2) return;
        if ((Field(header, 0x0c) & kClaimMask) == 0) {
            const unsigned freshHeader = Field(cell_);
            Field(freshHeader, 0x0c) = Field(freshHeader, 0x0c) | 1u;
        }
        if (kind == 1) {
            const unsigned freshCell = Field(pair);
            const unsigned middle = Field(freshCell);
            if ((Field(middle, 0x10) & kClaimMask) == 0) {
                Field(middle, 0x10) = Field(middle, 0x10) | 1u;
            }
        }
        const unsigned freshCell = Field(pair);
        const unsigned last = Field(freshCell);
        if ((Field(last, 0x14) & kClaimMask) == 0) {
            Field(last, 0x14) = Field(last, 0x14) | 1u;
        }
    }

    void PublishState(unsigned pair, unsigned state) {
        Field(pair, 4) = state;
        Field(state, 4) = 0;
        Field(state) = 0;
        Field(state, 0x18) = 0;
        Field(state, 0x1c) = kUnsetLevel;
        const unsigned layer = Field(owner_, kLayer);
        const unsigned header = Field(cell_);
        const unsigned counts = Field(header, 8);
        Field(state, 0x10) = (layer << 11) | counts;
    }

    void ResolveHandle(unsigned state) {
        const int layer = Signed(Field(owner_, kLayer));
        const unsigned header = Field(cell_);
        const unsigned pools = Field(owner_, kPools);
        void* const reply = NFSMixMap::EmitRecordInputWords(
            static_cast<NFSMixMap*>(Pointer(pools)), Pointer(header),
            static_cast<unsigned>(layer));
        Field(state, 0x14) = reinterpret_cast<unsigned>(reply);
    }

    unsigned owner_;
    unsigned block_ = 0;
    unsigned cursor_ = 0;
    unsigned index_ = 0;
    unsigned cell_ = 0;
};
}  // namespace

void NFS_THISCALL NFSMixMapState::CreateRecordMixStates(NFSMixMapState* self) {
    RecordStateConstruction construction(reinterpret_cast<unsigned>(self));
    if (!construction.PublishDirectory()) return;
    do {
        construction.BuildRecord();
    } while (construction.AdvanceRecord());
}
}  // namespace nfs::audio

NFS_BIND_CODE(0x004e3780, nfs::audio::NFSMixMapState::CreateRecordMixStates);
NFS_DIAGNOSTIC_CODE(0x004e3780, nfs::audio::NFSMixMapState::CreateRecordMixStates);
