#include "core/original_data/shared/text_tokens.h"
#include "game/race/status/race_publication.h"
#include "game/message/events/event_record_storage.h"
#include "game/frontend/screens/menuzonetrigger.h"

#include "game/race/database/race_database.h"
#include "game/race/parameters/race_parameters.h"
#include "platform/runtime_cleanup.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::memory { void* BumpAllocate(unsigned size); }
namespace nfs::str { int Compare(const char* left, const char* right); }
namespace nfs::frontend {
void* NFS_THISCALL Construct_624360(void* self, int kind);
extern "C" unsigned MenuZoneOpenScreenWord(void*, unsigned, const char*);
namespace {
typedef unsigned Word __attribute__((may_alias));
typedef unsigned char Byte __attribute__((may_alias));
typedef void* Pointer __attribute__((may_alias));
template<class T> volatile T& At(const void* object, unsigned offset) {
    return *reinterpret_cast<volatile T*>(reinterpret_cast<unsigned>(object) + offset);
}
template<class T> volatile T& Global(unsigned address) {
    return *reinterpret_cast<volatile T*>(address);
}
const char* Text(unsigned address) { return reinterpret_cast<const char*>(address); }
void ReleaseEvent(void* event, unsigned size) {
    CodeAt<void(void*, unsigned)>(0x00627420u)(event, size);
}
}

// High word is the recognized shop (1/2/3); low word retains the last full
// Compare result when no name matches. Every comparison reloads the name.
unsigned long long MenuZoneTrigger::ClassifyRequestedShop() {
    const auto* fields = static_cast<volatile MenuZoneTrigger*>(this);
    int reply = str::Compare(Text(fields->selectionKey), Text(NFS_AT(safehouseLocationToken)));
    if (reply == 0) return 1ull << 32;
    reply = str::Compare(Text(fields->selectionKey), Text(NFS_AT(rdata_008A0554)));
    if (reply == 0) return 2ull << 32;
    reply = str::Compare(Text(fields->selectionKey), Text(NFS_AT(rdata_008A0548)));
    if (reply == 0) return 3ull << 32;
    return static_cast<unsigned>(reply);
}

struct MenuZoneTrigger::EventRequest {
    MenuZoneTrigger* self;
    volatile unsigned* incoming;
    volatile unsigned* stage;
    volatile unsigned* allocation;
    volatile unsigned* outgoing;
    unsigned result;
    bool completed = false;
};
void MenuZoneTrigger::BuildEventRequest(void* payload) {
    auto& request = *static_cast<EventRequest*>(payload);
    auto* const fields = static_cast<volatile MenuZoneTrigger*>(request.self);
    void* const activity = fields->activity;
    if (activity == nullptr) { request.result = 0; return; }
    const auto* const database = reinterpret_cast<const race::RaceDatabase*>(
        Global<Pointer>(::nfs::race::PublishedRaceDatabase::Address()));
    void* const raceRecord = database->FindForActivity(
        reinterpret_cast<const race::GameplayActivity*>(activity));
    const bool boss = raceRecord != nullptr &&
        static_cast<const race::RaceParameters*>(raceRecord)->ReadFlag(0xff5ee5d6u, 5u) != 0;
    if (boss) {
        request.outgoing[1] = 12;
        void* const event = memory::BumpAllocate(12);
        // Own action871490 later frees the actual original argument cell.
        *request.incoming = reinterpret_cast<unsigned>(event);
        *request.stage = 0;
        if (event == nullptr) { request.result = 0; return; }
        request.outgoing[1] = 3;
        request.result = reinterpret_cast<unsigned>(Construct_624360(event, 3));
        return;
    }
    request.outgoing[1] = 16;
    void* const event = memory::BumpAllocate(16);
    *request.allocation = reinterpret_cast<unsigned>(event);
    *request.stage = 1;
    if (event == nullptr) { request.result = 0; return; }
    void* const currentActivity = fields->activity;
    void* const argument = reinterpret_cast<void*>(*request.incoming);
    request.outgoing[1] = reinterpret_cast<unsigned>(currentActivity);
    request.outgoing[0] = reinterpret_cast<unsigned>(argument);
    request.result = reinterpret_cast<unsigned>(::nfs::message::EventRecordStorage::InitializeTwo(
        event,
        NFS_AT_INT(rdata_008A7314, __builtin_offsetof(::nfs::copy::Rdata_008A7314, field_18)),
        argument,
        currentActivity));
}
void MenuZoneTrigger::ReleaseEventRequest(void* payload) {
    auto& request = *static_cast<EventRequest*>(payload);
    if (request.completed) return;
    const unsigned stage = *request.stage;
    if (stage == 0xffffffffu) return;
    // Both own map entries go directly to -1 before loading the late cell.
    *request.stage = 0xffffffffu;
    void* const event = reinterpret_cast<void*>(stage == 0 ?
        *request.incoming : *request.allocation);
    ReleaseEvent(event, stage == 0 ? 12u : 16u);
}
unsigned MenuZoneTrigger::RequestEventBorrowed(volatile unsigned* incoming,
    volatile unsigned* stage, volatile unsigned* allocation, volatile unsigned* outgoing) {
    EventRequest request{this, incoming, stage, allocation, outgoing, 0};
    platform::RunWithRuntimeCleanup([](void* payload) {
        BuildEventRequest(payload);
        static_cast<EventRequest*>(payload)->completed = true;
    }, ReleaseEventRequest, &request);
    return request.result;
}

struct MenuZoneTrigger::ActionRequest {
    MenuZoneTrigger* self;
    volatile unsigned* stage;
    volatile unsigned* allocation;
    volatile unsigned* outgoing;
    unsigned result;
    bool completed = false;
};
unsigned long long MenuZoneTrigger::PublishCustomizationRecord(volatile unsigned* outgoing) {
    void* const profile = Global<Pointer>(NFS_AT(bss_0091CF90));
    void* const database = At<Pointer>(profile, 0x10);
    const unsigned recordKey = At<Word>(database, 0xa8);
    void* const record = CodeAt<void* NFS_THISCALL(void*, unsigned)>(0x0056ecc0u)(
        reinterpret_cast<void*>(reinterpret_cast<unsigned>(database) + 0x414u), recordKey);
    if (At<Byte>(record, 0x10) == 0xff) return reinterpret_cast<unsigned>(record);
    // Native pushes the allocator size before these five publications.
    outgoing[1] = 16;
    Global<Byte>(NFS_AT(bss_0091D3D0)) = 0;
    Global<Byte>(NFS_AT(bss_0091D3D1)) = 0;
    Global<Byte>(NFS_AT(bss_0091D3D2)) = 0;
    Global<Word>(NFS_AT(data_008F5108)) = 0;
    Global<Pointer>(NFS_AT(bss_0091D3D4)) = record;
    return (1ull << 32) | reinterpret_cast<unsigned>(record);
}
void MenuZoneTrigger::BuildActionRequest(void* payload) {
    auto& request = *static_cast<ActionRequest*>(payload);
    const unsigned long long selection = request.self->ClassifyRequestedShop();
    const unsigned shop = static_cast<unsigned>(selection >> 32);
    if (shop == 0) { request.result = static_cast<unsigned>(selection); return; }
    unsigned kind;
    const char* screen;
    if (shop == 1) { kind = 2; screen = Text(NFS_AT(rdata_0089D1F0)); }
    else if (shop == 2) { kind = 5; screen = Text(NFS_AT(rdata_0089D998)); }
    else {
        const unsigned long long record = request.self->PublishCustomizationRecord(request.outgoing);
        if ((record >> 32) == 0) {
            request.result = static_cast<unsigned>(record);
            return;
        }
        kind = 3;
        screen = Text(NFS_AT(rdata_0089FAC0));
    }
    if (shop != 3) request.outgoing[1] = 16;
    void* const event = memory::BumpAllocate(16);
    *request.allocation = reinterpret_cast<unsigned>(event);
    *request.stage = shop - 1;
    if (event == nullptr) { request.result = 0; return; }
    request.outgoing[1] = reinterpret_cast<unsigned>(screen);
    request.outgoing[0] = kind;
    request.result = MenuZoneOpenScreenWord(event, kind, screen);
}
void MenuZoneTrigger::ReleaseActionRequest(void* payload) {
    auto& request = *static_cast<ActionRequest*>(payload);
    // Successful events remain owned by the arena until dispatch. Accounting
    // them here would advance its retired cursor before their queued turn.
    if (request.completed) return;
    if (*request.stage == 0xffffffffu) return;
    // All three own actions872430/3F/4E have the same late allocation load.
    *request.stage = 0xffffffffu;
    void* const event = reinterpret_cast<void*>(*request.allocation);
    ReleaseEvent(event, 16);
}
unsigned MenuZoneTrigger::RequestActionBorrowed(volatile unsigned* stage,
    volatile unsigned* allocation, volatile unsigned* outgoing) {
    ActionRequest request{this, stage, allocation, outgoing, 0};
    platform::RunWithRuntimeCleanup([](void* payload) {
        BuildActionRequest(payload);
        static_cast<ActionRequest*>(payload)->completed = true;
    }, ReleaseActionRequest, &request);
    return request.result;
}
// Secondary slot1 ignores its receiver; it tests the manager's +1960 word.
unsigned NFS_THISCALL MenuZoneTrigger::IsManagerField1960Empty(void*) {
    void* const manager = Global<Pointer>(::nfs::race::PublishedRaceStatus::Address());
    return At<Word>(manager, 0x1960) == 0 ? 1u : 0u;
}
}  // namespace nfs::frontend
