#include "game/audio/mixer/nfsmixmapstate.h"
#include "game/audio/mixer/nfsmixmap.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::audio {

namespace {
template <class T>
volatile T& At(unsigned base, unsigned offset = 0) {
    return *reinterpret_cast<volatile T*>(base + offset);
}

int Signed(unsigned value) { return __builtin_bit_cast(int, value); }
void* Pointer(unsigned value) { return reinterpret_cast<void*>(value); }

// Original S4/S8/S12 remain caller-owned words. Only the count is read late,
// after the missing group's allocation counter and table entry are published.
struct CreateStateIncoming {
    volatile int index;
    volatile int count;
    volatile int slot;
};
static_assert(sizeof(CreateStateIncoming) == 12);
static_assert(offsetof(CreateStateIncoming, index) == 0);
static_assert(offsetof(CreateStateIncoming, count) == 4);
static_assert(offsetof(CreateStateIncoming, slot) == 8);

// Existing virtual slot and binding-service signatures, not inferred object size.
using OpenState = void NFS_THISCALL(void*, void*, int, int, int);
using BindState = void NFS_THISCALL(void*, int, void*);

class MapStateDirectory final {
public:
    explicit MapStateDirectory(NFSMixMap* map)
        : map_(reinterpret_cast<unsigned>(map)) {}

    int MapCount() const {
        return Signed(At<unsigned>(At<unsigned>(map_, 0x38), 4));
    }
    unsigned Table() const { return At<unsigned>(map_, 0x5c); }
    unsigned GroupFrom(unsigned table, unsigned index) const {
        return At<unsigned>(table, index * 4u);
    }

    void OpenMissingGroup(unsigned entry, int index, int slot,
                          CreateStateIncoming& incoming) const {
        const unsigned used = At<unsigned>(map_, 0x1b8);
        const unsigned arena = At<unsigned>(map_, 0x60);
        const unsigned destination = arena + used;
        At<unsigned>(map_, 0x1b8) = used + 0x60u;
        At<unsigned>(entry) = destination;
        const int count = incoming.count;
        const unsigned state = GroupFrom(Table(), static_cast<unsigned>(index));
        const unsigned table = At<unsigned>(state);
        auto* const open = reinterpret_cast<OpenState*>(At<unsigned>(table, 4));
        open(Pointer(state), Pointer(map_), index, count, slot);
    }

    void BindAndPrepare(int index, int slot) const {
        const unsigned owner = GroupFrom(Table(), static_cast<unsigned>(index));
        ::nfs::CodeAt<BindState>(0x004e3e40u)(Pointer(owner), slot, Pointer(owner));
        const unsigned group = GroupFrom(Table(), static_cast<unsigned>(index));
        const unsigned subBase = At<unsigned>(group, 0x5c);
        const unsigned bank = At<unsigned>(map_, 0x38);
        const unsigned sub = subBase + static_cast<unsigned>(slot) * 0x60u;
        const unsigned offsets = bank + At<unsigned>(bank, 8);
        At<unsigned>(sub, 0x1c) = bank + At<unsigned>(offsets,
                                                    static_cast<unsigned>(index) * 4u);
        NFSMixMapState::CreateNoteMixVoices(static_cast<NFSMixMapState*>(Pointer(sub)));
        NFSMixMapState::CreateSpatialMixControls(static_cast<NFSMixMapState*>(Pointer(sub)));
        NFSMixMapState::CreateRecordMixStates(static_cast<NFSMixMapState*>(Pointer(sub)));
    }

private:
    const unsigned map_;
};

__attribute__((noipa, force_align_arg_pointer))
void CreateMainMapStateIncoming(NFSMixMap* self, CreateStateIncoming& incoming) {
    const int index = incoming.index;
    MapStateDirectory directory(self);
    const unsigned entry = directory.Table() + static_cast<unsigned>(index) * 4u;
    const bool missing = At<unsigned>(entry) == 0;
    const int slot = incoming.slot;
    if (missing) directory.OpenMissingGroup(entry, index, slot, incoming);
    directory.BindAndPrepare(index, slot);
}
}  // namespace

void NFS_THISCALL NFSMixMap::InitializeStateChannels(NFSMixMap* self) {
    MapStateDirectory directory(self);
    if (directory.MapCount() <= 0) return;
    unsigned table = directory.Table();
    unsigned index = 0;
    int mapCount;
    do {
        unsigned group = directory.GroupFrom(table, index);
        if (group != 0 && Signed(At<unsigned>(group, 0x3c)) > 0) {
            unsigned state = 0;
            unsigned offset = 0;
            int stateCount;
            do {
                // Carry the group from entry or the preceding master callback.
                NFSMixMapState::InitializeSubChannels(static_cast<NFSMixMapState*>(Pointer(At<unsigned>(group, 0x5c) + offset)));
                table = directory.Table();
                group = directory.GroupFrom(table, index);
                NFSMixMapState::InitializeMasterChannels(static_cast<NFSMixMapState*>(Pointer(At<unsigned>(group, 0x5c) + offset)));
                table = directory.Table();
                group = directory.GroupFrom(table, index);
                stateCount = Signed(At<unsigned>(group, 0x3c));
                ++state;
                offset += 0x60u;
            } while (Signed(state) < stateCount);
        }
        mapCount = directory.MapCount();
        ++index;
    } while (Signed(index) < mapCount);
}

__attribute__((naked, noipa))
void NFS_THISCALL NFSMixMap::CreateMainMapState(NFSMixMap*, int, int, int) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %c0\n\t"
        "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $12"
        : : "i"(&CreateMainMapStateIncoming) : "memory");
}
}  // namespace nfs::audio

NFS_BIND_CODE(0x004e9ab0, nfs::audio::NFSMixMap::InitializeStateChannels);
NFS_DIAGNOSTIC_CODE(0x004e9ab0, nfs::audio::NFSMixMap::InitializeStateChannels);
NFS_BIND_CODE(0x004f16f0, nfs::audio::NFSMixMap::CreateMainMapState);
NFS_DIAGNOSTIC_CODE(0x004f16f0, nfs::audio::NFSMixMap::CreateMainMapState);
