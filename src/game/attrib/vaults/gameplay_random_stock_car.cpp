#include "game/race/status/race_publication.h"
#include "game/attrib/vaults/gameplay_manager.h"
#include "game/memory/legacy/memory.h"

#include "core/hook.h"
#include "core/original.h"
#include "game/containers/word_range.h"
#include "game/race/parameters/race_parameters.h"
#include "game/stl/algorithms/sortedmap.h"
#include "platform/runtime_cleanup.h"
#include "core/original_data/shared/objects.h"

namespace nfs::attrib {
namespace {
using StockTree = stl::Tree<stl::Node18::Value>;
using StockNode = stl::TreeNode<stl::Node18::Value>;

// The reserve/insert entries use the MSVC allocator word before three pointers.
struct __attribute__((may_alias)) CandidateVector {
    unsigned allocator;
    void** begin;
    void** end;
    void** capacity;
};
static_assert(sizeof(CandidateVector) == 0x10);
static_assert(offsetof(CandidateVector, begin) == 4);
static_assert(offsetof(CandidateVector, end) == 8);
static_assert(offsetof(CandidateVector, capacity) == 0xc);
static_assert(offsetof(StockNode, value) +
              offsetof(stl::Node18::Value, rest) == 0x10);

struct RandomStockCar {
    GameplayManager* manager;
    CandidateVector candidates;
    volatile bool armed;
    void* result;
};

int WordCount(unsigned first, unsigned last) {
    return __builtin_bit_cast(int, last - first) >> 2;
}

void FreeCandidates(unsigned first, unsigned capacity) {
    const unsigned bytes = static_cast<unsigned>(WordCount(first, capacity)) << 2;
    ::nfs::memory::FastMemFree(::nfs::memory::kFastMem,
        reinterpret_cast<void*>(first), bytes, nullptr);
}

void ReleaseFailedCandidates(void* payload) {
    auto& operation = *static_cast<RandomStockCar*>(payload);
    if (!operation.armed) return;
    operation.armed = false;
    auto& vector = static_cast<volatile CandidateVector&>(operation.candidates);
    // State0's 876000 funclet invokes5EEFE0: read the live vector, release
    // its allocation when nonnull, then clear begin/end/capacity in that order.
    const unsigned first = reinterpret_cast<unsigned>(vector.begin);
    if (first != 0) {
        const unsigned capacity = reinterpret_cast<unsigned>(vector.capacity);
        FreeCandidates(first, capacity);
    }
    vector.begin = nullptr;
    vector.end = nullptr;
    vector.capacity = nullptr;
}

void SelectStockCar(void* payload) {
    auto& operation = *static_cast<RandomStockCar*>(payload);
    auto& vector = static_cast<volatile CandidateVector&>(operation.candidates);
    auto& manager = *static_cast<volatile GameplayManager*>(operation.manager);
    using Reserve = void NFS_THISCALL(void*, unsigned);
    using Insert = void NFS_THISCALL(void*, void**, unsigned, void* const*);
    using Random = unsigned(int);

    vector.begin = nullptr;
    vector.end = nullptr;
    vector.capacity = nullptr;
    operation.armed = true;
    CodeAt<Reserve>(0x005f2350u)(&operation.candidates, manager.tree_8c.size);

    StockNode* node = manager.tree_8c.head->left;
    unsigned first = reinterpret_cast<unsigned>(vector.begin);
    unsigned last = reinterpret_cast<unsigned>(vector.end);
    unsigned capacity = reinterpret_cast<unsigned>(vector.capacity);
    while (node != manager.tree_8c.head) {
        void* const value = reinterpret_cast<void*>(node->value.rest[0]);
        void* interfaces = nullptr;
        if (value != nullptr) {
            interfaces = *reinterpret_cast<void* const*>(
                static_cast<unsigned char*>(value) + 4);
        }
        if (value == nullptr || stl::SortedFindValue8(
                interfaces, CodeAddress(0x004040d0u)) == nullptr) {
            if (first != 0 &&
                static_cast<unsigned>(WordCount(first, last)) <
                    static_cast<unsigned>(WordCount(first, capacity))) {
                containers::FillWords(reinterpret_cast<unsigned*>(last), 1u,
                    reinterpret_cast<const unsigned*>(&node));
                last += 4u;
                vector.end = reinterpret_cast<void**>(last);
            } else {
                CodeAt<Insert>(0x005f1450u)(&operation.candidates,
                    reinterpret_cast<void**>(last), 1u,
                    reinterpret_cast<void* const*>(&node));
                capacity = reinterpret_cast<unsigned>(vector.capacity);
                last = reinterpret_cast<unsigned>(vector.end);
                first = reinterpret_cast<unsigned>(vector.begin);
            }
        }
        StockTree::Next<stl::Node18>(&node);
    }

    void* result = nullptr;
    if (first != 0) {
        const int count = WordCount(first, last);
        if (count > 0) {
            const unsigned choice = CodeAt<Random>(0x0045da30u)(count);
            auto* const picked = *reinterpret_cast<StockNode* const*>(first + choice * 4u);
            // Erase releases the index node. Hold the vehicle before that call.
            result = reinterpret_cast<void*>(picked->value.rest[0]);
            operation.manager->tree_8c.Erase<stl::Node18>(&node, picked);
        }
    }
    // Native normal cleanup uses the cached allocation, disarms state0 before
    // the pool callback, and does not clear the three vector words afterwards.
    operation.armed = false;
    if (first != 0) FreeCandidates(first, capacity);
    operation.result = result;
}
}  // namespace

// 5FB550: thiscall0, full vehicle pointer or zero in EAX, bare RET.
__attribute__((force_align_arg_pointer))
void* NFS_THISCALL GameplayManager::TakeRandomStockCar(GameplayManager* manager) {
    void* const world = *reinterpret_cast<void* volatile*>(::nfs::race::PublishedRaceStatus::Address());
    auto* const parameters = *reinterpret_cast<race::RaceParameters* volatile*>(
        static_cast<unsigned char*>(world) + 0x1968);
    if (parameters != nullptr && parameters->RaceType() != 2u) return nullptr;
    RandomStockCar operation;
    operation.manager = manager;
    operation.armed = false;
    operation.result = nullptr;
    platform::RunWithRuntimeCleanup(SelectStockCar, ReleaseFailedCandidates, &operation);
    return operation.result;
}
}  // namespace nfs::attrib

NFS_BIND_CODE(0x005fb550, nfs::attrib::GameplayManager::TakeRandomStockCar);
NFS_DIAGNOSTIC_CODE(0x005fb550, nfs::attrib::GameplayManager::TakeRandomStockCar);
