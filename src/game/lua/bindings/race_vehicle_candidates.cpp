#include "game/lua/bindings/race_vehicle_candidates.h"
#include "game/attrib/collections/collection_handle.h"
#include "game/containers/word_vector.h"
#include "game/memory/pools/fast_memory.h"
#include "platform/runtime_cleanup.h"
#include "core/original.h"

namespace nfs::attrib {

void* DefaultValuePtr(unsigned);
}
namespace nfs::math {
void NFS_THISCALL AdvanceThreeClamped(void*, float);
unsigned RandomBelow(unsigned);
}
namespace nfs::car {
void CollectOverlaps_684610(const float*, const float*, void*);
}
namespace nfs::stl {
struct Res_619b70;
struct Push_61cbe0;
template<class T> void NFS_THISCALL Reserve(Vector*, unsigned);
template<class T> void NFS_THISCALL PushBack(Vector*, const unsigned*);
void NFS_THISCALL ListClear_60c540(void*);
void NFS_THISCALL ElementFree_613790(void*);
}

namespace nfs::lua {
namespace {
unsigned Address(const void* pointer) { return reinterpret_cast<unsigned>(pointer); }
unsigned SignedWordSpan(const unsigned* first, const unsigned* last) {
    const unsigned delta = Address(last) - Address(first);
    return static_cast<unsigned>(__builtin_bit_cast(int, delta) >> 2);
}
unsigned* Advance(unsigned* first, unsigned words) {
    return reinterpret_cast<unsigned*>(Address(first) + words * 4u);
}
containers::NodeList* Output(volatile unsigned* arguments) {
    return reinterpret_cast<containers::NodeList*>(arguments[0]);
}
}

struct RaceVehicleCandidates::Selection {
    volatile unsigned* arguments;
    containers::NodeList found;
    stl::Vector kept;
    attrib::CollectionHandle instance;
    containers::RingValueNode* node;
    unsigned* first;
    unsigned count;
    unsigned high[3];
    unsigned low[3];
    bool result;
    volatile bool normalKeptRelease;
};

bool RaceVehicleCandidates::SelectIncoming(volatile unsigned* arguments) {
    // Point is consumed once, before output reset. Its original pointer word
    // is subsequently reused by native as the candidate key and append index.
    auto* const point = reinterpret_cast<const volatile unsigned*>(arguments[2]);
    unsigned grown[3];
    grown[0] = point[0];
    grown[1] = point[1];
    grown[2] = point[2];
    math::AdvanceThreeClamped(grown, 0.2f);
    stl::ListClear_60c540(Output(arguments));
    Selection selection;
    selection.arguments = arguments;
    selection.high[0] = grown[0];
    selection.high[1] = grown[1];
    selection.high[2] = grown[2];
    selection.low[0] = 0;
    selection.low[1] = 0;
    selection.low[2] = 0;
    selection.result = false;
    selection.found.head = static_cast<containers::RingLinks*>(
        containers::NodeList::CreateSentinel(12));
    selection.found.size = 0;
    platform::RunWithRuntimeCleanup(CollectAndSelect, ReleaseFound, &selection);
    return selection.result;
}

void RaceVehicleCandidates::CollectAndSelect(void* context) {
    auto& selection = *static_cast<Selection*>(context);
    car::CollectOverlaps_684610(reinterpret_cast<const float*>(selection.low),
        reinterpret_cast<const float*>(selection.high), &selection.found);
    if (static_cast<volatile containers::NodeList&>(selection.found).size == 0) return;
    selection.kept.first = nullptr;
    selection.kept.last = nullptr;
    selection.kept.end = nullptr;
    selection.normalKeptRelease = false;
    platform::RunWithRuntimeCleanup(FilterAndSelect, ReleaseKept, &selection);
}

void RaceVehicleCandidates::FilterAndSelect(void* context) {
    auto& selection = *static_cast<Selection*>(context);
    stl::Reserve<stl::Res_619b70>(&selection.kept,
        static_cast<volatile containers::NodeList&>(selection.found).size);
    selection.node = static_cast<containers::RingValueNode*>(selection.found.head->next);
    while (reinterpret_cast<containers::RingLinks*>(selection.node) !=
        static_cast<volatile containers::NodeList&>(selection.found).head) {
        const unsigned key = static_cast<volatile containers::RingValueNode*>(selection.node)->value;
        selection.arguments[2] = key;
        ::nfs::attrib::CollectionHandle::BindPhysicsVehicle(&selection.instance, key);
        // Credit2 only after the handle has been constructed successfully.
        platform::RunWithRuntimeCleanup(FilterOne, ReleaseInstance, &selection);
        selection.node = static_cast<containers::RingValueNode*>(
            static_cast<volatile containers::RingValueNode*>(selection.node)->links.next);
    }
    selection.first = static_cast<volatile stl::Vector&>(selection.kept).first;
    selection.count = selection.first != nullptr
        ? SignedWordSpan(selection.first, static_cast<volatile stl::Vector&>(selection.kept).last)
        : 0u;
    if (selection.count == 0) {
        selection.normalKeptRelease = true;
        return;
    }
    Shuffle(selection);
    Append(selection);
    selection.normalKeptRelease = true;
}

void RaceVehicleCandidates::FilterOne(void* context) {
    auto& selection = *static_cast<Selection*>(context);
    if (static_cast<volatile attrib::CollectionHandle&>(selection.instance).collection == nullptr) return;
    const void* value = selection.instance.ValuePointer(0x6df0abfeu, 0);
    if (value == nullptr) value = attrib::DefaultValuePtr(1);
    if (*static_cast<const volatile unsigned char*>(value) != 0) {
        // Pass the actual third incoming word: callbacks can overwrite this
        // scratch key, just as native61DA30 hands its address to PushBack.
        stl::PushBack<stl::Push_61cbe0>(&selection.kept,
            const_cast<const unsigned*>(&selection.arguments[2]));
    }
}

void RaceVehicleCandidates::ReleaseInstance(void* context) {
    static_cast<Selection*>(context)->instance.Release();
}

void RaceVehicleCandidates::Shuffle(Selection& selection) {
    for (unsigned index = 0; index < selection.count; ++index) {
        const unsigned other = math::RandomBelow(selection.count);
        volatile unsigned* const mine = Advance(selection.first, index);
        volatile unsigned* const theirs = Advance(selection.first, other);
        const unsigned heldMine = *mine;
        const unsigned heldOther = *theirs;
        *mine = heldOther;
        *theirs = heldMine;
    }
}

void RaceVehicleCandidates::Append(Selection& selection) {
    selection.arguments[2] = 0;
    unsigned index = 0;
    unsigned* entry = selection.first;
    while (index < selection.count && index < selection.arguments[1]) {
        auto* const output = Output(selection.arguments);
        containers::RingLinks* const head = static_cast<volatile containers::NodeList*>(output)->head;
        void* const previous = static_cast<volatile containers::RingLinks*>(head)->previous;
        auto* const node = containers::NodeList::CreateValueNode(head, previous, entry);
        Output(selection.arguments)->AddSize(1);
        static_cast<volatile containers::RingLinks*>(head)->previous = node;
        static_cast<volatile containers::RingLinks*>(node->links.previous)->next = node;
        // The next index is freshly reloaded from the caller's scratch word
        // after allocation/AddSize. The held entry pointer advances separately.
        index = selection.arguments[2] + 1u;
        selection.arguments[2] = index;
        entry = Advance(entry, 1);
    }
    selection.result = static_cast<volatile containers::NodeList*>(Output(selection.arguments))->size != 0;
}

void RaceVehicleCandidates::ReleaseKept(void* context) {
    auto& selection = *static_cast<Selection*>(context);
    // Normal native paths retain ESI across Random/append callbacks; unwind
    // instead destroys the vector using its current first field.
    unsigned* const first = selection.normalKeptRelease ? selection.first
        : static_cast<volatile stl::Vector&>(selection.kept).first;
    if (first != nullptr) {
        const unsigned bytes = SignedWordSpan(first,
            static_cast<volatile stl::Vector&>(selection.kept).end) << 2;
        memory::FastMem::Global().Free(first, bytes, nullptr);
    }
}

void RaceVehicleCandidates::ReleaseFound(void* context) {
    stl::ElementFree_613790(&static_cast<Selection*>(context)->found);
}
} // namespace nfs::lua
