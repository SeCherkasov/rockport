#include "core/hash.h"
#include "game/ai/actions/activity_names.h"
#include "game/ai/pursuit/aicopmanager.h"
#include "game/ai/pursuit/cop_manager_interfaces.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

namespace nfs::stl { void* NFS_THISCALL SortedFindValue8(void*, unsigned); }
namespace nfs::ai {
namespace {
template<class T> T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}
}

void* AICopManager::FindTrackedPursuit(void* target) {
    cop::Links* const volatile& sentinel = pursuits.head;
    cop::Links* link = sentinel->next;
    if (link == sentinel) return nullptr;
    for (;;) {
        void* const pursuit = static_cast<cop::UnitNode*>(static_cast<void*>(link))->unit;
        auto* const subject = static_cast<cop::SubjectView*>(
            cop::TableOf<cop::PursuitSubjectTable>(pursuit).subject(pursuit));
        if (subject != nullptr) {
            if (subject->vehicle == nullptr) {
                if (target == nullptr) return pursuit;
            } else if (target != nullptr &&
                       cop::Registry(subject->vehicle) == cop::Registry(target)) {
                return pursuit;
            }
        }
        link = link->next;
        if (link == sentinel) return nullptr;
    }
}

void* AICopManager::CreatePursuitActivity(void* target) {
    const unsigned wanted = ::nfs::HashString_5cc240(
        reinterpret_cast<const char*>(NFS_AT(aiPursuitActivityName)));
    void* node = nullptr;
    for (auto* factory = NFS_OBJ(bss_0092C668); factory != nullptr;) {
        auto* const entry = static_cast<cop::Factory*>(factory);
        if (entry->key == wanted) {
            // 4267F9: reserve16, write three zero words, retain fourth cell.
            node = cop::CreateWithEmptyContext(entry->create);
            break;
        }
        factory = entry->next;
    }
    // Native continues through the registry read even without a factory.
    asm volatile("" : "+r"(node));
    void* const pursuit = stl::SortedFindValue8(cop::Registry(node),
                                               CodeAddress(0x004038c0u));
    void* const board = &field_2c;
    cop::TableOf<cop::PursuitBoardTable>(board).adopt(board, pursuit);
    asm volatile("" : "+r"(target));
    void* const seat = stl::SortedFindValue8(cop::Registry(target),
                                           CodeAddress(0x00402820u));
    if (seat != nullptr) cop::TableOf<cop::PursuitSeatTable>(seat).attach(seat, node);
    return pursuit;
}

void* AICopManager::FindOrCreatePursuitActivity(void* target) {
    void* const pursuit = FindTrackedPursuit(target);
    return pursuit != nullptr ? pursuit : CreatePursuitActivity(target);
}
}  // namespace nfs::ai
