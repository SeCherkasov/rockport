#include "game/ai/navigation/current_gps.h"
#include "game/ai/legacy/gps.h"

#include "core/hook.h"
#include "core/original.h"
#include "game/ai/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::ai {
namespace {
template<class T>
T& Global(unsigned address) { return *reinterpret_cast<T*>(address); }

}  // namespace

// 0x0041AD20, 21 bytes. With the object at 0x0090D8E4 present, publishes
// its heading basis (0x0041A7D0) for `owner`. Cdecl, one word, bare `ret`.
void Publish_41ad20(void* owner) {
    Gps* const gps = CurrentGpsSlot();
    if (gps != nullptr) {
        gps->PublishArrow(owner);
    }
}

}  // namespace nfs::ai

namespace nfs::ai {
namespace {
// Gps::Engage accepts the complete target pointer and range word.

}  // namespace

// 0x0042C830, 29 bytes. GPS_Engage: with a GPS object at 0x0090D8E4,
// answers its Engage (0x0042C6C0) on the two words; without one, al = 0.
// Cdecl, two words, bare `ret`.
unsigned char Engage_42c830(const unsigned* target, unsigned range) {
    Gps* const gps = CurrentGpsSlot();
    if (gps == nullptr) {
        return 0;
    }
    return gps->Engage(target, range);
}

}  // namespace nfs::ai

NFS_BIND_CODE(0x0041ad20, nfs::ai::Publish_41ad20);
NFS_DIAGNOSTIC_CODE(0x0041ad20, nfs::ai::Publish_41ad20);
NFS_BIND_CODE(0x0042c830, nfs::ai::Engage_42c830);
NFS_DIAGNOSTIC_CODE(0x0042c830, nfs::ai::Engage_42c830);
