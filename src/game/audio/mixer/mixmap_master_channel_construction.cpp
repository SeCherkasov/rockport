#include "game/audio/mixer/nfsmixmapstate.h"
#include "game/audio/mixer/mixmap_callbacks.h"
#include "core/hook.h"

namespace nfs::audio {
namespace {
constexpr unsigned kPools = 4;
constexpr unsigned kDirectory = 0x10;
constexpr unsigned kFormat = 0x1c;
constexpr unsigned kMasterBlock = 0x2c;
constexpr unsigned kWorkArea = 0x34;
constexpr unsigned kLayer = 0x40;
constexpr unsigned kCreatedCount = 0x58;
constexpr unsigned kParent = 0x5c;
constexpr unsigned kSlotUsed = 0x100;
constexpr unsigned kControlUsed = 0x104;
constexpr unsigned kProcUsed = 0x108;
constexpr unsigned kWorkStorage = 0x124;
constexpr unsigned kControls = 0x164;
constexpr unsigned kProcs = 0x168;
constexpr unsigned kSlots = 0x16c;
constexpr unsigned kWorkUsed = 0x1d4;
constexpr unsigned kWorkStride = 0x40;

template <class T = unsigned>
volatile T& Field(unsigned address, unsigned offset = 0) {
    return *reinterpret_cast<volatile T*>(address + offset);
}
int Signed(unsigned bits) { return __builtin_bit_cast(int, bits); }

unsigned Claim(unsigned pools, unsigned countOffset, unsigned storageOffset,
               unsigned stride) {
    const unsigned used = Field(pools, countOffset);
    const unsigned storage = Field(pools, storageOffset);
    Field(pools, countOffset) = used + 1u;
    return storage + used * stride;
}

class MasterChannelConstruction {
public:
    explicit MasterChannelConstruction(unsigned owner) : owner_(owner) {}

    bool ReserveWorkArea() {
        const unsigned format = Field(owner_, kFormat);
        const unsigned placement = Field(format, 0x10);
        Field(owner_, kCreatedCount) = 0;
        if (Signed(placement) < 0) return false;
        const unsigned block = format + placement;
        const unsigned pools = Field(owner_, kPools);
        Field(owner_, kMasterBlock) = block;
        const unsigned areas = Field(block, 4);
        const unsigned used = Field(pools, kWorkUsed);
        const unsigned storage = Field(pools, kWorkStorage);
        Field(pools, kWorkUsed) = used + (areas << 4);
        // The pool publication can alias the state's block pointer.
        block_ = Field(owner_, kMasterBlock);
        Field(owner_, kWorkArea) = storage + used * 4u;
        Field(owner_, kCreatedCount) = 0;
        if (Signed(Field(block_)) <= 0) return false;
        const unsigned freshPools = Field(owner_, kPools);
        const unsigned slotsUsed = Field(freshPools, kSlotUsed);
        const unsigned slots = Field(freshPools, kSlots);
        Field(owner_, kDirectory) = slots + slotsUsed * 8u;
        cursor_ = block_ + 0x10u;
        return Signed(Field(block_)) > 0;
    }

    void BuildRecord() {
        unsigned record;
        unsigned slot;
        unsigned proc;
        if (Field(owner_, kLayer) != 0) {
            const unsigned parent = Field(owner_, kParent);
            const unsigned directory = Field(parent, kDirectory);
            const unsigned pools = Field(owner_, kPools);
            record = Field(directory + index_ * 8u);
            slot = Claim(pools, kSlotUsed, kSlots, 8);
            proc = Claim(Field(owner_, kPools), kProcUsed, kProcs, 20);
        } else {
            record = Claim(Field(owner_, kPools), kControlUsed, kControls, 16);
            slot = Claim(Field(owner_, kPools), kSlotUsed, kSlots, 8);
            proc = Claim(Field(owner_, kPools), kProcUsed, kProcs, 20);
            Field(record) = cursor_;
            const unsigned word = Field(cursor_);
            const unsigned packed = (((word & 0xff00u) | 0x200000u) << 8) |
                                    (word & 0x10000000u) | index_;
            Field(record, 4) = packed;
            Field(record, 0x0c) = 0;
            const unsigned coded = Field<unsigned char>(cursor_, 2);
            Field(record, 8) = coded;
        }
        Field(slot) = record;
        Field(proc, 0x0c) = 0;
        Field(proc, 4) = 0;
        Field(proc, 8) = 0xffffd8f0u;
        const unsigned header = Field(record);
        const unsigned layer = Field(owner_, kLayer);
        const unsigned soundKey = Field(header, 8);
        const unsigned key = (layer << 11) | soundKey;
        Field(proc) = key;
        const unsigned freshHeader = Field(record);
        const unsigned comparisonKey = Field(freshHeader, 8);
        InitializeWorkArea(proc, key, comparisonKey);
        Field(slot, 4) = proc;
        FinishRecord(record);
    }

    bool AdvanceRecord() {
        const unsigned block = Field(owner_, kMasterBlock);
        const unsigned count = Field(block);
        ++index_;
        return Signed(index_) < Signed(count);
    }

private:
    void InitializeWorkArea(unsigned proc, unsigned key, unsigned comparisonKey) {
        unsigned area;
        unsigned answer;
        if (previousKey_ != comparisonKey) {
            area = Field(owner_, kWorkArea) + areaOffset_;
            const volatile auto& callbacks = MixMapCallbacks::Slots();
            answer = callbacks.emitInput(key, reinterpret_cast<void*>(area));
            areaOffset_ += kWorkStride;
        } else {
            area = Field(owner_, kWorkArea) + areaOffset_ - kWorkStride;
            const volatile auto& callbacks = MixMapCallbacks::Slots();
            answer = callbacks.emitInput(key, reinterpret_cast<void*>(area));
        }
        Field(proc, 0x10) = area;
        for (unsigned offset = 0; offset != 0x3cu; offset += 4u)
            Field(area, offset) = 0;
        Field(area, 0x3c) = (answer & 0xffu) != 0 ? 1u : 0u;
    }

    void FinishRecord(unsigned record) {
        const unsigned header = Field(record);
        previousKey_ = Field(header, 8);
        const unsigned count = Field(owner_, kCreatedCount);
        const unsigned coded = Field<unsigned char>(cursor_, 2);
        Field(owner_, kCreatedCount) = count + 1u;
        cursor_ += coded * 4u + 0x0cu;
    }

    unsigned owner_;
    unsigned block_ = 0;
    unsigned cursor_ = 0;
    unsigned index_ = 0;
    unsigned areaOffset_ = 0;
    unsigned previousKey_ = 0;
};
}  // namespace

void NFS_THISCALL NFSMixMapState::CreateMasterMixChannels(NFSMixMapState* self) {
    MasterChannelConstruction construction(reinterpret_cast<unsigned>(self));
    if (!construction.ReserveWorkArea()) return;
    do {
        construction.BuildRecord();
    } while (construction.AdvanceRecord());
}
}  // namespace nfs::audio

NFS_BIND_CODE(0x004e3520, nfs::audio::NFSMixMapState::CreateMasterMixChannels);
NFS_DIAGNOSTIC_CODE(0x004e3520, nfs::audio::NFSMixMapState::CreateMasterMixChannels);
