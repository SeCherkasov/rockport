#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/race/status/race_publication.h"
#include "game/frontend/screens/blacklist_roll_screen.h"
#include "game/frontend/screens/screen_event_post.h"
#include "game/attrib/database/attribute_entries.h"
#include "game/memory/runtime_memory.h"
#include "game/race/parameters/race_parameters.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "platform/runtime_cleanup.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs { unsigned HashString(const char*); }
namespace nfs::sweep09 { unsigned NFS_THISCALL SumFields04(void*); }
namespace nfs::frontend {
void* NFS_THISCALL RecordAt_56ecf0(void*, int);
void* NFS_THISCALL SlotAt_5dc930(void*, unsigned);
unsigned char Allowed_576a20(unsigned);

namespace {
template<class T> volatile T& Field(void* object, unsigned offset) {
    return *reinterpret_cast<volatile T*>(static_cast<unsigned char*>(object) + offset);
}
template<class T> volatile T& Global(unsigned address) {
    return *reinterpret_cast<volatile T*>(address);
}
using BindHandleFn = void NFS_THISCALL(attrib::CollectionHandle*, unsigned, unsigned, void*);
using MatchesMaskFn = unsigned char NFS_THISCALL(void*, unsigned);
using EventOpenFn = unsigned char(int, unsigned, int);

// The two rings share links/key, but retain their distinct native allocation
// and payload widths. No initialization is added for their unused padding.
struct __attribute__((may_alias)) RivalNode {
    BlacklistRollScreen::Node row;
    volatile unsigned char kind;
};
struct __attribute__((may_alias)) RaceNode {
    BlacklistRollScreen::Node row;
    volatile unsigned char kind;
    unsigned char padding[3];
    volatile unsigned extra;
};
static_assert(sizeof(RivalNode) == 0x10);
static_assert(offsetof(RivalNode, kind) == 0xc);
static_assert(sizeof(RaceNode) == 0x14);
static_assert(offsetof(RaceNode, extra) == 0x10);
}

struct BlacklistRollScreen::RivalChoice {
    Links* ring;
    void* car;
    int tier;
    attrib::CollectionHandle handle;
    volatile bool active = false;
};

void BlacklistRollScreen::AppendChoice(Links* ring, Node* node) {
    auto* const tail = ring->previous;
    tail->next = node;
    ring->previous = node;
    node->previous = tail;
    node->next = reinterpret_cast<Node*>(ring);
}

void BlacklistRollScreen::ReleaseRivalHandle(void* payload) {
    auto& choice = *static_cast<RivalChoice*>(payload);
    if (!choice.active) return;
    choice.active = false;
    attrib::HandleRelease(&choice.handle);
}

void BlacklistRollScreen::AddRivalWithHandle(void* payload) {
    auto& choice = *static_cast<RivalChoice*>(payload);
    const unsigned collectionKey = Field<unsigned>(choice.car, 4);
    CodeAt<BindHandleFn>(0x0051e1a0u)(&choice.handle, collectionKey, 0, nullptr);
    auto* const data = reinterpret_cast<void*>(
        static_cast<volatile attrib::CollectionHandle*>(&choice.handle)->base);
    const int carTier = Field<unsigned char>(data, 0x59);
    // Native state0 is armed after the tier read, before its comparisons.
    choice.active = true;
    if (carTier >= choice.tier - 1 && carTier <= choice.tier + 3 &&
        attrib::HandleGetCollectionKey(&choice.handle) != 0xc1c32dafu) {
        auto* const allocation = static_cast<RivalNode*>(memory::runtime::Allocate(0x10));
        if (allocation) {
            allocation->row.key = Field<unsigned>(choice.car, 0);
            allocation->kind = 0;
        }
        // Native publishes even a failed allocation before dereferencing it.
        // Preserve that failure policy rather than silently skipping a row.
        AppendChoice(choice.ring, reinterpret_cast<Node*>(Opaque(allocation)));
    }
    choice.active = false;
    attrib::HandleRelease(&choice.handle);
}

void BlacklistRollScreen::RefillRivals(BlacklistRollScreen* screen) {
    DrainRing(&screen->rivals);
    auto* const profile = Field<unsigned char*>(Global<void*>(NFS_AT(bss_0091CF90)), 0x10);
    const int tier = Field<unsigned char>(profile, 0xb0);
    void* const table = profile + 0x414;
    for (int index = 0; index != 200; ++index) {
        void* const car = RecordAt_56ecf0(table, index);
        if (Field<unsigned>(car, 0) == 0xffffffffu ||
            CodeAt<MatchesMaskFn>(0x0056f180u)(car, 0x000f0001u) == 0) continue;
        RivalChoice choice;
        choice.ring = &screen->rivals;
        choice.car = car;
        choice.tier = tier;
        platform::RunWithRuntimeCleanup(AddRivalWithHandle, ReleaseRivalHandle, &choice);
    }
}

void BlacklistRollScreen::AppendAvailableRaces(BlacklistRollScreen* screen) {
    const auto database = [] { return Global<void*>(::nfs::race::PublishedRaceDatabase::Address()); };
    for (unsigned index = 0; index < sweep09::SumFields04(database()); ++index) {
        auto* const race = static_cast<race::RaceParameters*>(SlotAt_5dc930(database(), index));
        // Each getter may observe callbacks: do not fold the five type reads
        // or the three event-hash reads into cached values.
        if (race->RaceType() == 8 || race->RaceType() == 9 || race->RaceType() == 10 ||
            static_cast<int>(race->RaceType()) == -1 || race->RaceType() == 4) continue;
        const unsigned event = race->EventHash();
        if (event == HashString(reinterpret_cast<const char*>(NFS_AT(rdata_008A0498)))) continue;
        if (Allowed_576a20(race->EventHash()) == 0 ||
            CodeAt<EventOpenFn>(0x00576790u)(1, race->EventHash(), 0) == 0) continue;
        auto* const allocation = static_cast<RaceNode*>(memory::runtime::Allocate(0x14));
        if (allocation) {
            allocation->row.key = reinterpret_cast<unsigned>(race);
            allocation->kind = 1;
            allocation->extra = 0;
        }
        AppendChoice(&screen->races, reinterpret_cast<Node*>(Opaque(allocation)));
    }
}

void NFS_THISCALL BlacklistRollScreen::RefillChoices(BlacklistRollScreen* screen) {
    RefillRivals(screen);
    // The race ring is intentionally appended to; only the rival ring drains.
    AppendAvailableRaces(screen);
    const char* const package = static_cast<volatile BlacklistRollScreen*>(screen)->base.packageName;
    void* const engine = Global<void*>(NFS_AT(publishedFrontendController));
    PostScreenEvent(
        engine, reinterpret_cast<void*>(static_cast<unsigned>(Notification::BeginRoll)),
        package, 0xff);
}
}  // namespace nfs::frontend

NFS_BIND_CODE(0x007ba1a0, nfs::frontend::BlacklistRollScreen::RefillChoices);
NFS_DIAGNOSTIC_CODE(0x007ba1a0, nfs::frontend::BlacklistRollScreen::RefillChoices);
