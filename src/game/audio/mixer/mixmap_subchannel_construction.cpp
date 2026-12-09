#include "game/audio/mixer/nfsmixmapstate.h"
#include "core/hook.h"
#include "core/preserve.h"

namespace nfs::audio {
namespace {
constexpr unsigned kPools = 4;
constexpr unsigned kDirectory = 0x0c;
constexpr unsigned kFormat = 0x1c;
constexpr unsigned kSubBlock = 0x30;
constexpr unsigned kLayer = 0x40;
constexpr unsigned kCreatedCount = 0x54;
constexpr unsigned kParent = 0x5c;
constexpr unsigned kSlotUsed = 0xf4;
constexpr unsigned kControlUsed = 0xf8;
constexpr unsigned kTailUsed = 0xfc;
constexpr unsigned kControls = 0x158;
constexpr unsigned kTails = 0x15c;
constexpr unsigned kSlots = 0x160;

template <class T = unsigned>
volatile T& Field(unsigned address, unsigned offset = 0) {
    return *reinterpret_cast<volatile T*>(address + offset);
}
int Signed(unsigned bits) { return __builtin_bit_cast(int, bits); }

unsigned Claim(unsigned pools, unsigned usedOffset, unsigned storageOffset,
               unsigned stride) {
    const unsigned used = Field(pools, usedOffset);
    const unsigned storage = Field(pools, storageOffset);
    Field(pools, usedOffset) = used + 1u;
    return storage + used * stride;
}

class SubChannelConstruction {
public:
    explicit SubChannelConstruction(unsigned owner) : owner_(owner) {}

    bool PublishDirectory() {
        const unsigned format = Field(owner_, kFormat);
        const unsigned placement = Field(format, 0x0c);
        Field(owner_, kCreatedCount) = 0;
        if (Signed(placement) < 0) return false;
        block_ = format + placement;
        Field(owner_, kSubBlock) = block_;
        Field(owner_, kCreatedCount) = 0;
        if (Signed(Field(block_)) <= 0) return false;
        const unsigned pools = Field(owner_, kPools);
        const unsigned used = Field(pools, kSlotUsed);
        const unsigned storage = Field(pools, kSlots);
        Field(owner_, kDirectory) = storage + used * 8u;
        cursor_ = block_ + 0x10u;
        return Signed(Field(block_)) > 0;
    }

    void BuildRecord() {
        unsigned record;
        unsigned slot;
        unsigned tail;
        if (Field(owner_, kLayer) != 0) {
            const unsigned parent = Field(owner_, kParent);
            const unsigned directory = Field(parent, kDirectory);
            record = Field(directory + index_ * 8u);
            slot = Claim(Field(owner_, kPools), kSlotUsed, kSlots, 8);
            tail = Claim(Field(owner_, kPools), kTailUsed, kTails, 8);
        } else {
            record = Claim(Field(owner_, kPools), kControlUsed, kControls, 12);
            slot = Claim(Field(owner_, kPools), kSlotUsed, kSlots, 8);
            tail = Claim(Field(owner_, kPools), kTailUsed, kTails, 8);
            const unsigned word = Field(cursor_);
            const unsigned packed = (((word & 0xff00u) | 0x200000u) << 8) |
                                    (word & 0x10000000u) | index_;
            Field(record, 4) = packed;
            // Read the coded length before publishing the cursor: they may alias.
            const unsigned coded = Field<unsigned char>(cursor_, 2);
            Field(record) = cursor_;
            Field(record, 8) = coded;
        }
        Field(slot) = record;
        Field(tail, 4) = 0;
        Field(tail) = 0;
        Field(slot, 4) = tail;
    }

    bool AdvanceRecord() {
        const unsigned count = Field(owner_, kCreatedCount);
        const unsigned coded = Field<unsigned char>(cursor_, 2);
        Field(owner_, kCreatedCount) = count + 1u;
        const unsigned block = Field(owner_, kSubBlock);
        cursor_ += coded * 4u + 8u;
        const unsigned bound = Field(block);
        ++index_;
        return Signed(index_) < Signed(bound);
    }

private:
    unsigned owner_;
    unsigned block_ = 0;
    unsigned cursor_ = 0;
    unsigned index_ = 0;
};
}  // namespace

void NFS_THISCALL NFSMixMapState::CreateSubMixChannels(NFSMixMapState* self) {
    SubChannelConstruction construction(reinterpret_cast<unsigned>(self));
    if (!construction.PublishDirectory()) return;
    do {
        construction.BuildRecord();
    } while (construction.AdvanceRecord());
}

// Native callers can carry their subject through ECX into the next call.
// Typed consumers call the method above and express their subject explicitly.
NFS_KEEP_ECX_THISCALL_R(0, void, CreateSubChannelsEntry, (NFSMixMapState*),
                      NFSMixMapState::CreateSubMixChannels)
}  // namespace nfs::audio

NFS_BIND_CODE(0x004e33b0, nfs::audio::CreateSubChannelsEntry);
NFS_DIAGNOSTIC_CODE(0x004e33b0, nfs::audio::CreateSubChannelsEntry);
