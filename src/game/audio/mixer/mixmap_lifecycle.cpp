#include "game/audio/mixer/nfsmixmap.h"
#include "game/audio/legacy/audiomem.h"
#include "core/hook.h"
#include "game/audio/original_data/objects.h"

namespace nfs::audio {

namespace {
template <class T>
volatile T& Field(NFSMixMap* self, unsigned offset = 0) {
    return *reinterpret_cast<volatile T*>(reinterpret_cast<unsigned char*>(self) + offset);
}

class MainMapStorage final {
public:
    explicit MainMapStorage(NFSMixMap* self) : self_(self) {}

    void InitializeTable() {
        Field<unsigned>(self_, 0x5c) = 0;
        Field<unsigned>(self_, 0x64) = 0;
        Field<unsigned>(self_) = NFS_AT(rdata_00898B98, 4);
        Field<unsigned>(self_, 0x1dc) = 0x3f800000u;
        Field<unsigned>(self_, 0x1d8) = 0x3f800000u;
    }

    void AttachDescription(int* map, void* owner) {
        Field<void*>(self_, 0x50) = owner;
        Field<int*>(self_, 0x54) = map;
        Field<int*>(self_, 0x38) = map;
        Field<int>(self_, 0x3c) = *reinterpret_cast<volatile int*>(map);
    }

    void ClearDescriptionSlots(int* map) {
        if (reinterpret_cast<volatile int*>(map)[1] <= 0) return;
        unsigned slot = 4;
        unsigned index = 0;
        do {
            Field<unsigned>(self_, slot) = 0;
            slot += 4;
            ++index;
        } while (__builtin_bit_cast(int, index) <
                 reinterpret_cast<volatile int*>(Field<int*>(self_, 0x38))[1]);
    }

    void ReleaseFirst(unsigned offset) {
        Free(Field<void*>(self_, offset));
    }

    void ReleaseFollowing(unsigned previous, unsigned next) {
        // The next block is held before clearing the previous publication.
        void* const block = Field<void*>(self_, next);
        Field<void*>(self_, previous) = nullptr;
        Free(block);
    }

    void FinishRelease(unsigned offset) {
        Field<void*>(self_, offset) = nullptr;
    }

private:
    NFSMixMap* const self_;
};
}  // namespace

NFSMixMap* NFS_THISCALL NFSMixMap::Construct(NFSMixMap* self) {
    MainMapStorage(self).InitializeTable();
    return self;
}

void NFS_THISCALL NFSMixMap::Initialize(NFSMixMap* self, int* map, void* owner) {
    MainMapStorage storage(self);
    storage.AttachDescription(map, owner);
    storage.ClearDescriptionSlots(map);
    CountWorkingBuffers(self);
}

void NFS_THISCALL NFSMixMap::ReleaseMainBuffers(NFSMixMap* self) {
    MainMapStorage storage(self);
    storage.ReleaseFirst(0x5c);
    storage.ReleaseFollowing(0x5c, 0x1b0);
    storage.ReleaseFollowing(0x1b0, 0x1b4);
    storage.ReleaseFollowing(0x1b4, 0x124);
    storage.ReleaseFollowing(0x124, 0x60);
    storage.ReleaseFollowing(0x60, 0x12c);
    storage.ReleaseFollowing(0x12c, 0x130);
    storage.ReleaseFollowing(0x130, 0x134);
    storage.ReleaseFollowing(0x134, 0x138);
    storage.ReleaseFollowing(0x138, 0x13c);
    storage.ReleaseFollowing(0x13c, 0x158);
    storage.ReleaseFollowing(0x158, 0x15c);
    storage.ReleaseFollowing(0x15c, 0x160);
    storage.ReleaseFollowing(0x160, 0x164);
    storage.ReleaseFollowing(0x164, 0x168);
    storage.ReleaseFollowing(0x168, 0x16c);
    storage.ReleaseFollowing(0x16c, 0x150);
    storage.ReleaseFollowing(0x150, 0x154);
    storage.ReleaseFollowing(0x154, 0x14c);
    storage.ReleaseFollowing(0x14c, 0x144);
    storage.ReleaseFollowing(0x144, 0x148);
    storage.ReleaseFollowing(0x148, 0x140);
    storage.ReleaseFollowing(0x140, 0x128);
    storage.FinishRelease(0x128);
}
}  // namespace nfs::audio

NFS_BIND_CODE(0x004e1f80, nfs::audio::NFSMixMap::Construct);
NFS_DIAGNOSTIC_CODE(0x004e1f80, nfs::audio::NFSMixMap::Construct);
NFS_BIND_CODE(0x004e90a0, nfs::audio::NFSMixMap::Initialize);
NFS_DIAGNOSTIC_CODE(0x004e90a0, nfs::audio::NFSMixMap::Initialize);
NFS_BIND_CODE(0x004e1fc0, nfs::audio::NFSMixMap::ReleaseMainBuffers);
NFS_DIAGNOSTIC_CODE(0x004e1fc0, nfs::audio::NFSMixMap::ReleaseMainBuffers);
