#include "game/audio/legacy/class_00898bbc.h"
#include "game/memory/release_transport.h"
#include "game/memory/scalar_deleting_entry.h"
#include "game/audio/mixer/nfsmixmap.h"
#include "game/audio/legacy/audiomem.h"
#include "core/hook.h"
#include "game/audio/original_data/objects.h"

namespace nfs::audio {
namespace {
template<class T> volatile T& Field(unsigned base, unsigned offset = 0) {
    return *reinterpret_cast<volatile T*>(base + offset);
}
int Signed(unsigned value) { return __builtin_bit_cast(int, value); }
const char* Text(unsigned address) { return reinterpret_cast<const char*>(address); }
constexpr auto kMapStateVtable = NFS_DATA_LOCATION(rdata_00898BBC);

// This session owns the map's existing working-array allocation protocol.
// Counts are read at the allocation they size; callbacks can change later ones.
class WorkingBufferAllocation final {
public:
    explicit WorkingBufferAllocation(NFSMixMap* map)
        : map_(reinterpret_cast<unsigned>(map)) {}

    void PrepareDynamicTable() const {
        if (Field<unsigned>(map_, 0x5c) == 0) {
            const unsigned count = Field<unsigned>(Field<unsigned>(map_, 0x38), 4);
            void* const block = Alloc(count * 4u, Text(NFS_AT(rdata_00899034)), 0);
            Field<void*>(map_, 0x5c) = block;
        }
        unsigned index = 0;
        while (Signed(index) < Signed(Field<unsigned>(Field<unsigned>(map_, 0x38), 4))) {
            Field<unsigned>(Field<unsigned>(map_, 0x5c), index * 4u) = 0;
            ++index;
        }
    }

    void AllocateChannelInputsAndOutput() const {
        Allocate(0x1b0, 0x194, 4, NFS_AT(rdata_00899010));
        Allocate(0x1b4, 0x19c, 4, NFS_AT(rdata_00898FF0));
        Allocate(0x124, 0x1a4, 0x40, NFS_AT(rdata_00898FCC));
    }

    void ConstructStateArena() const {
        const unsigned count = Field<unsigned>(map_, 0x64);
        void* const block = Alloc(count * 0x60u, Text(NFS_AT(rdata_00898FAC)), 0);
        // The first count is held before publishing the returned arena. That
        // store can alias the count; subsequent iterations read it afresh.
        const int initialCount = Signed(Field<unsigned>(map_, 0x64));
        Field<void*>(map_, 0x60) = block;
        if (initialCount <= 0) return;
        unsigned index = 0;
        unsigned offset = 0;
        int followingCount;
        do {
            Field<unsigned>(Field<unsigned>(map_, 0x60), offset) = NFS_LOCATION_ADDRESS(kMapStateVtable);
            followingCount = Signed(Field<unsigned>(map_, 0x64));
            ++index;
            offset += 0x60u;
        } while (Signed(index) < followingCount);
    }

    void AllocateInputAndCurveData() const {
        Allocate(0x12c, 0x80, 4, NFS_AT(rdata_00898F90));
        Allocate(0x130, 0x7c, 0x10, NFS_AT(rdata_00898F78));
    }
    void AllocateMixControls() const {
        Allocate(0x134, 0x70, 0x10, NFS_AT(rdata_00898F5C));
        Allocate(0x138, 0x17c, 12, NFS_AT(rdata_00898F40));
        Allocate(0x13c, 0x17c, 8, NFS_AT(rdata_00898F20));
    }
    void AllocateSubmixData() const {
        Allocate(0x158, 0xd8, 12, NFS_AT(rdata_00898F04));
        Allocate(0x15c, 0x184, 8, NFS_AT(rdata_00898EE8));
        Allocate(0x160, 0x184, 8, NFS_AT(rdata_00898ED0));
    }
    void AllocateMasterMixData() const {
        Allocate(0x164, 0xdc, 0x10, NFS_AT(rdata_00898EB4));
        Allocate(0x168, 0x188, 20, NFS_AT(rdata_00898E98));
        Allocate(0x16c, 0x188, 8, NFS_AT(rdata_00898E7C));
    }
    void AllocateSpatialMixData() const {
        Allocate(0x150, 0xe0, 20, NFS_AT(rdata_00898E60));
        Allocate(0x154, 0x180, 0x20, NFS_AT(rdata_00898E44));
        Allocate(0x14c, 0x180, 8, NFS_AT(rdata_00898E28));
    }
    void AllocateEventMixData() const {
        Allocate(0x144, 0xe4, 4, NFS_AT(rdata_00898E0C));
        Allocate(0x148, 0x18c, 0x20, NFS_AT(rdata_00898DF0));
        Allocate(0x140, 0x18c, 8, NFS_AT(rdata_00898DD4));
    }

private:
    void Allocate(unsigned destination, unsigned countAt,
                  unsigned stride, unsigned label) const {
        const unsigned count = Field<unsigned>(map_, countAt);
        void* const block = Alloc(count * stride, Text(label), 0);
        Field<void*>(map_, destination) = block;
    }
    const unsigned map_;
};

__attribute__((naked, noipa))
Class_00898BBC* NFS_THISCALL DeleteMixMapState(Class_00898BBC*, unsigned) {
    NFS_DELETE_AFTER_BASE_DISPATCH(NFS_AT(rdata_00898BBC), &memory::runtime::ReleaseUnspecified);
}

} // namespace

void NFS_THISCALL NFSMixMap::AllocateWorkingBuffers(NFSMixMap* self) {
    WorkingBufferAllocation buffers(self);
    buffers.PrepareDynamicTable();
    buffers.AllocateChannelInputsAndOutput();
    buffers.ConstructStateArena();
    buffers.AllocateInputAndCurveData();
    buffers.AllocateMixControls();
    buffers.AllocateSubmixData();
    buffers.AllocateMasterMixData();
    buffers.AllocateSpatialMixData();
    buffers.AllocateEventMixData();
}
} // namespace nfs::audio

NFS_BIND_CODE(0x004e90f0, nfs::audio::NFSMixMap::AllocateWorkingBuffers);
NFS_DIAGNOSTIC_CODE(0x004e90f0, nfs::audio::NFSMixMap::AllocateWorkingBuffers);

NFS_BIND_CODE(0x004ea360, nfs::audio::DeleteMixMapState);
NFS_DIAGNOSTIC_CODE(0x004ea360, nfs::audio::DeleteMixMapState);
