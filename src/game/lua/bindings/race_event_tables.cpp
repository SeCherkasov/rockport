#include "game/lua/values/object_associations.h"
#include "game/lua/bindings/race_event_tables.h"
#include "game/lua/bindings/user_data_bindings.h"
#include "game/lua/tables/table_storage.h"
#include "core/original.h"
#include "game/lua/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::stl {
void* FindPairByKey_5d51f0(const void* first, const void* last, unsigned key);
}

namespace nfs::lua {

struct __attribute__((may_alias)) RaceEventTables::Record {
    unsigned char unk_00[0x10];
    void* subject;
    unsigned metric;
};

namespace {
struct __attribute__((may_alias)) SimulationEntry {
    void* key;
    void* object;
};
static_assert(sizeof(SimulationEntry) == 8);
static_assert(offsetof(SimulationEntry, object) == 4);

template<class T> volatile T& Global(unsigned address) {
    return *reinterpret_cast<volatile T*>(address);
}
}

void RaceEventTables::PushSubject(ValueStack* state, const volatile Record* record) {
    static_assert(offsetof(Record, subject) == 0x10);
    static_assert(offsetof(Record, metric) == 0x14);
    void* const subject = record->subject;
    SimulationEntry* found = nullptr;
    if (subject != nullptr) {
        const unsigned count = Global<unsigned>(NFS_AT(bss_0092FEB0, 0xc));
        auto* const first = Global<SimulationEntry*>(NFS_AT(bss_0092FEB0, 4));
        const void* const last = reinterpret_cast<const void*>(
            reinterpret_cast<unsigned>(first) + count * sizeof(SimulationEntry));
        found = static_cast<SimulationEntry*>(stl::FindPairByKey_5d51f0(
            first, last, reinterpret_cast<unsigned>(subject)));
    }
    if (found == nullptr || static_cast<volatile SimulationEntry*>(found)->object == nullptr) {
        state->PushNil();
        return;
    }
    void* const block = UserDataBindings::AllocateAndPush(state, 4);
    // Allocation can change the event's subject; the box receives its fresh word.
    *static_cast<void* volatile*>(block) = record->subject;
    ::nfs::lua::ObjectAssociations::SetNamedMetatable(static_cast<::nfs::lua::ValueStack*>(state),
        reinterpret_cast<const char*>(NFS_AT(rdata_008A4750)));
}

void RaceEventTables::PublishNumber(ValueStack* state,
    const volatile Record* record, bool reputation) {
    state->PushString(reputation ?
        reinterpret_cast<const char*>(NFS_AT(rdata_008A7CB8)) :
        reinterpret_cast<const char*>(NFS_AT(rdata_008A7CC4)));
    const unsigned metric = record->metric;
    unsigned bits = metric;
    if (reputation) {
        // Native FILD signed32 -> FSTP32, once, after publishing the field key.
        volatile float rounded = static_cast<long double>(__builtin_bit_cast(int, metric));
        bits = __builtin_bit_cast(unsigned, static_cast<float>(rounded));
    }
    state->PushNumberBits(bits);
    state->SetTable(-3);
}

void RaceEventTables::PublishIncoming(const volatile Arguments* original,
                                     bool reputation) {
    ValueStack* const state = original->state;
    TableStorage::PushEmpty(state);
    state->PushString(reputation ?
        reinterpret_cast<const char*>(NFS_AT(rdata_008A7C18)) :
        reinterpret_cast<const char*>(NFS_AT(rdata_008A7CD4)));
    // The native EDI capture follows both table creation and subject-key callbacks.
    auto* const record = static_cast<const volatile Record*>(original->record);
    PushSubject(state, record);
    state->SetTable(-3);
    PublishNumber(state, record, reputation);
}

} // namespace nfs::lua
