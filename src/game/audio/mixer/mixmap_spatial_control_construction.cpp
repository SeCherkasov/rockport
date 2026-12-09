#include "game/audio/mixer/nfsmixmapstate.h"
#include "core/hook.h"
#include "core/preserve.h"

namespace nfs::audio {
namespace {
constexpr unsigned kPools = 4;
constexpr unsigned kDirectory = 0x14;
constexpr unsigned kFormat = 0x1c;
constexpr unsigned kSpatialBlock = 0x24;
constexpr unsigned kLayer = 0x40;
constexpr unsigned kCreatedCount = 0x4c;
constexpr unsigned kParent = 0x5c;
constexpr unsigned kSlotUsed = 0x10c;
constexpr unsigned kControlUsed = 0x110;
constexpr unsigned kWideUsed = 0x114;
constexpr unsigned kSlots = 0x14c;
constexpr unsigned kControls = 0x150;
constexpr unsigned kWideRecords = 0x154;
constexpr unsigned kOneF32Bits = 0x3f800000u;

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

class SpatialControlConstruction {
public:
    explicit SpatialControlConstruction(unsigned owner) : owner_(owner) {}

    bool PublishDirectory() {
        const unsigned format = Field(owner_, kFormat);
        Field(owner_, kCreatedCount) = 0;
        const unsigned placement = Field(format, 8);
        if (Signed(placement) < 0) return false;
        block_ = format + placement;
        Field(owner_, kSpatialBlock) = block_;
        if (Signed(Field(block_)) <= 0) return false;
        const unsigned pools = Field(owner_, kPools);
        const unsigned used = Field(pools, kSlotUsed);
        const unsigned storage = Field(pools, kSlots);
        Field(owner_, kDirectory) = storage + used * 8u;
        cursor_ = block_ + 0x10u;
        return Signed(Field(block_)) > 0;
    }

    void BuildRecord() {
        const unsigned record = SelectControl();
        const unsigned slot = Claim(Field(owner_, kPools), kSlotUsed, kSlots, 8);
        const unsigned wide = Claim(Field(owner_, kPools), kWideUsed, kWideRecords, 32);
        Field(slot) = record;
        Field(record, 4) = cursor_ + 4u;
        Field(slot, 4) = wide;
        InitializeWideDefaults(slot, wide);
        PackLayerWords(slot);
    }

    bool AdvanceRecord() {
        const unsigned count = Field(owner_, kCreatedCount);
        Field(owner_, kCreatedCount) = count + 1u;
        const unsigned coded = Field<unsigned char>(cursor_, 3);
        cursor_ += (coded & 0x0fu) * 24u + 4u;
        const unsigned block = Field(owner_, kSpatialBlock);
        const unsigned bound = Field(block);
        ++index_;
        return Signed(index_) < Signed(bound);
    }

private:
    unsigned SelectControl() {
        if (Field(owner_, kLayer) != 0) {
            const unsigned parent = Field(owner_, kParent);
            const unsigned directory = Field(parent, kDirectory);
            return Field(directory + index_ * 8u);
        }
        const unsigned record = Claim(Field(owner_, kPools), kControlUsed, kControls, 20);
        Field(record) = cursor_;
        Field(record, 0x10) = 0;
        Field(record, 8) = 0;
        Field(record, 0x0c) = 0;
        return record;
    }

    void InitializeWideDefaults(unsigned slot, unsigned wide) {
        Field(wide, 8) = 0;
        // Each preceding publication may alias the slot's destination pointer.
        Field(Field(slot, 4), 0x0c) = 0;
        Field(Field(slot, 4), 0x10) = 0x7fffu;
        Field(Field(slot, 4), 0x14) = 0;
        Field(Field(slot, 4), 0x1c) = kOneF32Bits;
        Field(Field(slot, 4), 0x18) = kOneF32Bits;
    }

    void PackLayerWords(unsigned slot) {
        const unsigned record = Field(slot);
        const unsigned source = Field(record);
        const unsigned word = Field(source);
        const unsigned layer = Field(owner_, kLayer);
        const unsigned first = (word & 0xffff07ffu) | (layer << 11);
        const unsigned destination = Field(slot, 4);
        Field(destination) = first;
        // Reacquire both paths after the first packed-word publication.
        const unsigned freshRecord = Field(slot);
        const unsigned freshSource = Field(freshRecord);
        const unsigned freshLayer = Field(owner_, kLayer);
        const unsigned freshDestination = Field(slot, 4);
        const unsigned freshWord = Field(freshSource);
        Field(freshDestination, 4) =
            (((freshLayer & 0x3ffffu) | 0xc0000u) << 11) |
            (freshWord & 0x1fffffffu);
    }

    unsigned owner_;
    unsigned block_ = 0;
    unsigned cursor_ = 0;
    unsigned index_ = 0;
};
}  // namespace

void NFS_THISCALL NFSMixMapState::CreateSpatialMixControls(NFSMixMapState* self) {
    SpatialControlConstruction construction(reinterpret_cast<unsigned>(self));
    if (!construction.PublishDirectory()) return;
    do {
        construction.BuildRecord();
    } while (construction.AdvanceRecord());
}

// The original saves and restores ECX, independently of its thiscall signature.
NFS_KEEP_ECX_THISCALL_R(0, void, CreateSpatialControlsEntry, (NFSMixMapState*),
                      NFSMixMapState::CreateSpatialMixControls)
}  // namespace nfs::audio

NFS_BIND_CODE(0x004e3940, nfs::audio::CreateSpatialControlsEntry);
NFS_DIAGNOSTIC_CODE(0x004e3940, nfs::audio::CreateSpatialControlsEntry);
