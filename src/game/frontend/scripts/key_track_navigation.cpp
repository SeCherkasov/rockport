#include "game/frontend/scripts/fereflist.h"
#include "game/frontend/scripts/fekeytrack.h"

#include "core/opaque.h"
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
        reinterpret_cast<unsigned>(base) + offset);
}

void* WalkToTime(void* key, int time) {
    while (At<void*>(key, 4) != nullptr) {
        if (At<int>(key, 0xc) >= time) {
            break;
        }
        key = At<void*>(key, 4);
    }
    return key;
}
}

void* FEKeyTrack::ResolveFirstKey() {
    if (At<unsigned char>(this, 0x2c) != 0) {
        return FERefList::ResolveHead(
            static_cast<FERefList*>(At<void*>(this, 0x30)));
    }
    return At<void*>(this, 0x30);
}

// 5AECB0 holds time before the optional head callback, including negative time.
void* NFS_THISCALL FEKeyTrack::LookupKey(FEKeyTrack* self, int time) {
    asm volatile("" : "+r"(time) : : "memory");
    if (time >= 0) {
        void* const key = self->ResolveFirstKey();
        if (key != nullptr) {
            return WalkToTime(key, time);
        }
    }
    return reinterpret_cast<unsigned char*>(self) + 8;
}

// 5AED25 first reads the actual time cell after the callback and next-key gate.
void* FEKeyTrack::LookupDeltaKeyBorrowed(volatile int& incoming) {
    void* const key = ResolveFirstKey();
    if (key == nullptr || At<void*>(key, 4) == nullptr) {
        return key;
    }
    const int time = incoming;
    void* selected = key;
    do {
        if (At<int>(selected, 0xc) >= time) {
            break;
        }
        selected = At<void*>(selected, 4);
    } while (At<void*>(selected, 4) != nullptr);
    return selected;
}

// 5C084A reads time after ResolveFirstKey, then holds it across allocation.
void* FEKeyTrack::FindOrCreateKeyBorrowed(volatile int& incoming) {
    void* key = ResolveFirstKey();
    int time = incoming;
    asm volatile("" : "+r"(time) : : "memory");
    while (key != nullptr) {
        const int at = At<int>(key, 0xc);
        if (at >= time) {
            if (at == time) {
                return key;
            }
            break;
        }
        key = At<void*>(key, 4);
    }

    void* fresh = memory::AcquirePoolNode<0x200cu, 0x2020u, 0x005bd710u>(
        reinterpret_cast<void*>(NFS_AT(bss_0091DD2C)));
    if (fresh != nullptr) {
        At<unsigned>(fresh, 4) = 0xabadcafeu;
        At<unsigned>(fresh, 8) = 0xabadcafeu;
        At<unsigned>(fresh, 0) = NFS_AT(rdata_008A2C14, 0x10);
    }
    // The original still stores the time and calls insertion on null.
    fresh = Opaque(fresh);
    At<int>(fresh, 0xc) = time;
    InsertKey(this, fresh);
    return fresh;
}

void* FEKeyTrack::SelectWritableKey(int time, unsigned char& added) {
    void* key = LookupKey(this, time);
    if (At<int>(key, 0xc) != time) {
        added = 1;
        key = FindOrCreateKey(this, time);
    }
    return key;
}

void FEKeyTrack::ClearFinishedFlag() {
    const unsigned char flags = At<unsigned char>(this, 3);
    At<unsigned char>(this, 3) = flags & 0x7f;
}

}  // namespace nfs::frontend
