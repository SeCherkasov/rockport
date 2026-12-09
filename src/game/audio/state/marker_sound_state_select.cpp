#include "core/original_data/shared/shared_numeric_constants.h"
#include "game/audio/state/marker_sound_state_detail.h"
#include "core/original_data/shared/objects.h"

namespace nfs::audio {
unsigned char g_EAXIsPaused();
}
namespace nfs::math {
long double Distance3(const float*, const float*);
}

namespace nfs::audio {
using namespace marker_detail;
namespace {

__attribute__((noipa, optimize("no-omit-frame-pointer")))
bool IsTooClose(void* state, void* query) {
    unsigned rejected;
    // Native4D9C94 compares the wide return while both cdecl words remain
    // pending. No F32 transport is allowed between Distance3 and FCOMP.
    asm volatile(
        "mov %[query],%%eax\n\t"
        "add $0x10,%%eax\n\t"
        "push %%eax\n\t"
        "mov %[state],%%eax\n\t"
        "add $0x60,%%eax\n\t"
        "push %%eax\n\t"
        "call %P[distance]\n\t"
        "fcomps %[limit]\n\t"
        "add $8,%%esp\n\t"
        "fnstsw %%ax\n\t"
        "test $5,%%ah\n\t"
        "setnp %%al\n\t"
        "movzbl %%al,%%eax"
        : "=&a"(rejected)
        : [state] "m"(state), [query] "m"(query),
          [distance] "i"(&::nfs::math::Distance3),
          [limit] "m"(NFS_OBJ(sharedGeneralHalf))
        : "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    return rejected != 0;
}

}  // namespace

bool MarkerSoundStateManager::HasConflictingMarker(void* node, void* query) {
    while (node != nullptr) {
        if (Read<unsigned char>(node, 0x38) != 0) {
            if (IsTooClose(node, query)) return true;
            const unsigned owner = Read<unsigned>(query, 0x20);
            if (owner != 0 && owner == Read<unsigned>(node, 0x70)) {
                unsigned wanted = Read<unsigned>(query, 0);
                // Native4D9CB0 captures query order before reading state order.
                // Retain that boundary in the inlined PickMarker copy too.
                asm volatile("" : "+r"(wanted) : : "memory");
                const unsigned existing = Read<unsigned>(node, 0x50);
                if (wanted == existing) return true;
            }
        }
        node = Read<void*>(node, 4);
    }
    return false;
}

void* MarkerSoundStateManager::SelectAvailableMarker(void* head, void* query) {
    for (void* state = head; state != nullptr; state = Read<void*>(state, 4)) {
        if (Read<unsigned char>(state, 0x38) == 0) return state;
    }
    if (head == nullptr) return nullptr;
    const int wanted = Read<int>(query, 0);
    for (void* state = head; state != nullptr; state = Read<void*>(state, 4)) {
        if (Read<int>(state, 0x50) <= wanted) {
            using Pick = void NFS_THISCALL(void*);
            void* const table = Read<void*>(state, 0);
            Read<Pick*>(table, 0x1c)(state);
            return state;
        }
    }
    return nullptr;
}

void* MarkerSoundStateManager::PickMarker(const volatile unsigned& queryWord) {
    if (g_EAXIsPaused() != 0) return nullptr;
    void* const head = Read<void*>(this, 0x10);
    // Native4D9C79 captures the actual incoming word after the pause callback
    // and head read, even when that head is null; retain it for all three scans.
    void* const query = reinterpret_cast<void*>(queryWord);
    if (HasConflictingMarker(head, query)) return nullptr;
    return SelectAvailableMarker(Read<void*>(this, 0x10), query);
}

}  // namespace nfs::audio
