#include "game/frontend/scripts/fekeytrack.h"

#include "core/opaque.h"
#include "platform/runtime_cleanup.h"
#include "game/frontend/original_data/objects.h"

namespace nfs::memory {
template<unsigned List, unsigned BlockSize, unsigned Construct>
void* NFS_THISCALL AcquirePoolNode(void*);
}

namespace nfs::frontend {
namespace {
template<class T>
volatile T& At(void* base, unsigned offset) {
    return *reinterpret_cast<volatile T*>(
        static_cast<unsigned char*>(base) + offset);
}

template<class T>
const volatile T& At(const void* base, unsigned offset) {
    return *reinterpret_cast<const volatile T*>(
        static_cast<const unsigned char*>(base) + offset);
}

// Native 5B95F2/5C1DD6 read the opaque packed word even in fresh storage.
// An ABI output value preserves those bits without a C++ indeterminate read.
unsigned PackedWord(const void* track) {
    unsigned value;
    asm volatile("mov %1,%0" : "=r"(value)
                 : "m"(At<unsigned>(track, 4)) : "memory");
    return value;
}

struct TrackDestruction {
    FEKeyTrack* track;
    bool armed = false;
};

void ReleaseBase(void* payload) {
    auto& state = *static_cast<TrackDestruction*>(payload);
    if (state.armed) {
        state.armed = false;
        At<unsigned>(state.track, 8) = NFS_AT(rdata_008A2C14);
    }
}

void DestroyTrack(void* payload) {
    auto& state = *static_cast<TrackDestruction*>(payload);
    const unsigned char borrowed = At<unsigned char>(state.track, 0x2c);
    state.armed = true;
    At<unsigned>(state.track, 0x28) = NFS_AT(rdata_008A2C14, 0xc);
    if (borrowed == 0) {
        FERefList::Clear(&state.track->references);
    }
    ReleaseBase(&state);
}
}

// 5B95F0: preserve the opaque high packed byte until its separate BYTE clear.
FEKeyTrack* NFS_THISCALL FEKeyTrack::Initialize(FEKeyTrack* self) {
    const unsigned packed = PackedWord(self);
    At<unsigned char>(self, 0) = 0;
    At<unsigned char>(self, 1) = 0;
    At<unsigned char>(self, 2) = 0;
    At<unsigned char>(self, 3) = 0;
    At<unsigned>(self, 4) = packed & 0xff000000u;
    At<unsigned char>(self, 7) = 0;
    At<unsigned>(self, 0xc) = 0xabadcafeu;
    At<unsigned>(self, 0x10) = 0xabadcafeu;
    At<unsigned>(self, 8) = NFS_AT(rdata_008A2C14, 0x10);
    At<unsigned>(self, 0x28) = NFS_AT(rdata_008A2C14, 0xc);
    At<void*>(self, 0x30) = nullptr;
    At<void*>(self, 0x34) = nullptr;
    At<unsigned char>(self, 0x2c) = 0;
    return self;
}

// 5BCAC0 and map8D6400 keep the base-key credit across reference cleanup.
void NFS_THISCALL FEKeyTrack::Destroy(FEKeyTrack* self) {
    TrackDestruction state{self};
    platform::RunWithRuntimeCleanup(DestroyTrack, ReleaseBase, &state);
}

void FEKeyTrack::CopyHeader(const FEKeyTrack* source) {
    const unsigned char first = At<unsigned char>(source, 0);
    const unsigned previous = PackedWord(this);
    At<unsigned char>(this, 0) = first;
    At<unsigned char>(this, 1) = At<unsigned char>(source, 1);
    At<unsigned char>(this, 2) = At<unsigned char>(source, 2);
    At<unsigned char>(this, 3) = At<unsigned char>(source, 3);
    const unsigned packed = PackedWord(source);
    At<unsigned>(this, 4) = previous ^ ((packed ^ previous) & 0xffffffu);
    At<unsigned char>(this, 7) = At<unsigned char>(source, 7);
    At<unsigned>(this, 0x14) = At<unsigned>(source, 0x14);
    At<unsigned>(this, 0x18) = At<unsigned>(source, 0x18);
    At<unsigned>(this, 0x1c) = At<unsigned>(source, 0x1c);
    At<unsigned>(this, 0x20) = At<unsigned>(source, 0x20);
    At<unsigned>(this, 0x24) = At<unsigned>(source, 0x24);
}

void FEKeyTrack::CopyReferences(const FEKeyTrack* source) {
    if (At<unsigned char>(source, 0x2c) != 0) {
        void* const single = At<void*>(source, 0x30);
        if (single == nullptr) {
            At<void*>(this, 0x30) = nullptr;
            At<void*>(this, 0x34) = nullptr;
            At<unsigned char>(this, 0x2c) = 0;
            return;
        }
        if (At<unsigned char>(this, 0x2c) == 0) {
            FERefList::Clear(&references);
        }
        At<void*>(this, 0x30) = single;
        At<unsigned char>(this, 0x2c) = 1;
        return;
    }
    void* node = At<void*>(source, 0x30);
    while (node != nullptr) {
        void* copy = memory::AcquirePoolNode<0x200cu, 0x2020u, 0x005bd710u>(
            reinterpret_cast<void*>(NFS_AT(bss_0091DD2C)));
        if (copy != nullptr) {
            At<unsigned>(copy, 4) = 0xabadcafeu;
            At<unsigned>(copy, 8) = 0xabadcafeu;
            At<unsigned>(copy, 0) = NFS_AT(rdata_008A2C14, 0x10);
        }
        // Native allocation failure still reaches the following stores.
        copy = Opaque(copy);
        At<unsigned>(copy, 0xc) = At<unsigned>(node, 0xc);
        At<unsigned>(copy, 0x10) = At<unsigned>(node, 0x10);
        At<unsigned>(copy, 0x14) = At<unsigned>(node, 0x14);
        At<unsigned>(copy, 0x18) = At<unsigned>(node, 0x18);
        At<unsigned>(copy, 0x1c) = At<unsigned>(node, 0x1c);
        references.AppendCopy(copy);
        node = At<void*>(node, 4);
    }
}

void FEKeyTrack::AssignBorrowed(const FEKeyTrack* volatile& incoming) {
    FERefList::Clear(&references);
    // Native 5C1DD0 reads the original source slot after Clear callbacks.
    const FEKeyTrack* const source = incoming;
    CopyHeader(source);
    CopyReferences(source);
}

}  // namespace nfs::frontend
