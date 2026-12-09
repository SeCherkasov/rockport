#include "game/time/published_clock_ticks.h"
#include "game/render/particles/emittersystem.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

namespace nfs::math {
unsigned RandomBelow_45d9a0(unsigned bound, unsigned* state);
}
namespace nfs::render {
namespace {
constinit unsigned worldTriggerRandomState = 0x69247365u;
unsigned* TriggerRandomState() {
    return &worldTriggerRandomState;
}
template<class T> T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}
template<class T> T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}
unsigned char* RingHead(unsigned address) {
    return ::nfs::OpaqueAt<unsigned char>(address);
}
unsigned char* RingNext(void* node) { return At<unsigned char*>(node, 0); }
}
// 0x00503A40.  Put the node at the tail of the ring whose head is self+0x380
// and count the addition at +0x388.
void EmitterSystem::AppendWorldTrigger(void* node) {
    void* const self = this;
    unsigned char* const head = static_cast<unsigned char*>(self) + 0x380;
    unsigned char* const tail = At<unsigned char*>(head, 0x4);
    At<void*>(tail, 0x0) = node;
    At<void*>(head, 0x4) = node;
    At<void*>(node, 0x4) = tail;
    At<void*>(node, 0x0) = head;
    At<unsigned>(self, 0x388) += 1u;
}

// 0x00503A70.  Take the node out of whatever ring it is in and count the
// removal at +0x388.  The head is not touched: the node's own two words name
// its neighbours.
void EmitterSystem::RemoveWorldTrigger(void* node) {
    void* const self = this;
    void* const next = At<void*>(node, 0x0);
    unsigned char* const previous = At<unsigned char*>(node, 0x4);
    At<void*>(previous, 0x0) = next;
    At<void*>(next, 0x4) = previous;
    At<unsigned>(self, 0x388) -= 1u;
}

// 0x005041A0.  One sweep of the ring at 0x00916A40 against the clock: the tick
// count at 0x00925AE8 scaled by the constant at 0x00890984, rounded to a float
// because the original stores it into a four-byte stack slot before using it.
// State 2 with an empty holder becomes state 3 and stamps the time; state 3
// whose age has run past the limit at +0x20 falls back to state 1.
void EmitterSystem::UpdateWorldTriggerCooldowns() {
    float scaled = static_cast<float>(NFS_OBJ(publishedWorldClockTicks)) *
                   NFS_OBJ(sharedQuarterMillisecond);
    // The original puts the product into a four-byte stack slot and reads it
    // back from there, so what the walk below compares is a float and not the
    // x87 register's eighty bits.  The barrier is what forces that round trip.
    const float now = *::nfs::Opaque(&scaled);
    unsigned char* const head = RingHead(reinterpret_cast<::nfs::Address>(&EmitterSystem::Current().field_380));
    for (unsigned char* node = RingNext(head); node != head; node = RingNext(node)) {
        const unsigned char state = At<unsigned char>(node, 0x26);
        if (state == 2) {
            void* const holder = At<void*>(node, 0x8);
            if (At<void*>(holder, 0xc) == nullptr) {
                At<unsigned char>(node, 0x26) = 3;
                At<float>(node, 0x28) = now;
            }
        } else if (state == 3) {
            if (now - At<float>(node, 0x28) > At<float>(node, 0x20)) {
                At<unsigned char>(node, 0x26) = 1;
            }
        }
    }
}

// 0x00504210.  Gather every ring member in state 1 whose sphere -- centre at
// +0x10 and radius at +0x0C -- contains the point, writing the member's holder
// at +0x08 into the caller's array and answering how many were written.
//
// The comparison is the original's, squared on both sides: it holds the radius
// against the sum of the three squared component distances.  The original
// takes each component through `fabs` first, which cannot change a square, so
// only the summation order is kept here.
//
// A member with a chance word at +0x24 that is neither zero nor 0xFFFF is
// rolled for through 0x0045D9A0 against the state word at 0x008F3218; losing
// the roll clears bit 1 and takes the member without arming it.
int EmitterSystem::CollectWorldTriggers(const float* point, void** out) {
    unsigned char* const head = RingHead(reinterpret_cast<::nfs::Address>(&EmitterSystem::Current().field_380));
    int written = 0;
    for (unsigned char* node = RingNext(head); node != head; node = RingNext(node)) {
        unsigned char* const holder = At<unsigned char*>(node, 0x8);
        if (At<unsigned char>(node, 0x26) != 1) {
            continue;
        }
        const float dx = point[0] - At<float>(node, 0x10);
        const float dy = point[1] - At<float>(node, 0x14);
        const float dz = point[2] - At<float>(node, 0x18);
        const float radius = At<float>(node, 0xc);
        if (!(radius * radius > dz * dz + dy * dy + dx * dx)) {
            At<unsigned char>(node, 0x27) &= 0xfcu;
            continue;
        }
        if ((At<unsigned char>(node, 0x27) & 1u) != 0) {
            continue;
        }
        unsigned char armed = 0;
        const unsigned short chance = At<unsigned short>(node, 0x24);
        if (chance != 0) {
            if (chance == 0xffffu) {
                armed = 1;
            } else {
                const unsigned roll = math::RandomBelow_45d9a0(
                    0xffffu, TriggerRandomState());
                if (roll <= At<unsigned short>(node, 0x24)) {
                    At<unsigned char>(node, 0x27) &= 0xfdu;
                } else {
                    At<unsigned char>(node, 0x27) |= 2u;
                    armed = 1;
                }
            }
            if (armed != 0) {
                At<unsigned char>(node, 0x26) = 2;
            }
        }
        At<unsigned char>(node, 0x27) |= 1u;
        if (armed != 0) {
            out[written++] = holder;
        }
    }
    return written;
}


}
namespace nfs::file {
void NFS_THISCALL PushBack_503a40(void* self, void* node) {
    static_cast<render::EmitterSystem*>(self)->AppendWorldTrigger(node);
}
void NFS_THISCALL Unlink_503a70(void* self, void* node) {
    static_cast<render::EmitterSystem*>(self)->RemoveWorldTrigger(node);
}
void Sweep_5041a0() { render::EmitterSystem::UpdateWorldTriggerCooldowns(); }
int Collect_504210(const float* point, void** out) {
    return render::EmitterSystem::CollectWorldTriggers(point, out);
}
}
NFS_BIND_CODE(0x00503a40, nfs::file::PushBack_503a40);
NFS_DIAGNOSTIC_CODE(0x00503a40, nfs::file::PushBack_503a40);
NFS_BIND_CODE(0x00503a70, nfs::file::Unlink_503a70);
NFS_DIAGNOSTIC_CODE(0x00503a70, nfs::file::Unlink_503a70);
NFS_BIND_CODE(0x005041a0, nfs::file::Sweep_5041a0);
NFS_DIAGNOSTIC_CODE(0x005041a0, nfs::file::Sweep_5041a0);
NFS_BIND_CODE(0x00504210, nfs::file::Collect_504210);
NFS_DIAGNOSTIC_CODE(0x00504210, nfs::file::Collect_504210);
