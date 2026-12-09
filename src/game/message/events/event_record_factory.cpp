#include "game/message/events/event_record_factory.h"
#include "game/message/events/event_scratch.h"

#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/message/events/arena.h"
#include "game/message/events/event_record_storage.h"
#include "game/audio/original_data/objects.h"
#include "game/init/original_data/objects.h"
#include "game/message/original_data/objects.h"
#include "game/runtime/original_data/objects.h"
#include "core/original_data/shared/objects.h"

#include <bit>
#include <type_traits>

#include "platform/runtime_cleanup.h"

namespace nfs::attrib {
void* NFS_THISCALL ConstructKeyedRecord_62aa90(void*, unsigned);
}

namespace nfs::frontend {
void* NFS_THISCALL Construct_624360(void*, int);
}

namespace nfs::init {
void* NFS_THISCALL Construct_621e80(void*, unsigned);
void* NFS_THISCALL Construct_6233d0(void*, unsigned);
void* NFS_THISCALL Construct_623500(void*, unsigned);
void* NFS_THISCALL Construct_625030(void*, unsigned);
void* NFS_THISCALL Construct_62b720(void*, const char*);
void* NFS_THISCALL Construct_62f420(void*, const char*);
void* NFS_THISCALL Construct_63ad30(void*, unsigned);
}

namespace nfs::message {
void* NFS_THISCALL Construct_6245a0(void*, void*);
void* NFS_THISCALL Construct_624f50(void*, int);
void* NFS_THISCALL Construct_62c2d0(void*, unsigned);
void* NFS_THISCALL Construct_62d060(void*, void*);
void* NFS_THISCALL Construct_62df40(void*, int);
void* NFS_THISCALL Construct_62f820(void*, const char*);
void* NFS_THISCALL Construct_631420(void*, int);
void* NFS_THISCALL Construct_641c20(void*, void*);
void* NFS_THISCALL Construct_641fe0(void*, unsigned);
}

namespace nfs::message {
namespace {

// The factories publish these three words and leave the fourth untouched.
struct __attribute__((may_alias)) GlobalWordRecord {
    unsigned table;
    unsigned charge;
    unsigned payload;
};
static_assert(sizeof(GlobalWordRecord) == 0x0c);

}  // namespace

void* EventRecordFactory::ConstructFromBorrowedSource(
    const volatile EventSourceWord* sourceWord, SourceWordConstructor construct) {
    constexpr unsigned charge = 0x10u;
    void* const record = EventArena::ReserveRecord(charge);
    // The native null branch keeps the bumped cursor (0x10) in EAX.
    if (record == nullptr) return reinterpret_cast<void*>(charge);

    struct Construction {
        void* record;
        const volatile EventSourceWord* sourceWord;
        SourceWordConstructor construct;
        void* result = nullptr;
        volatile bool armed = true;
    } state{record, sourceWord, construct};
    platform::RunWithRuntimeCleanup(
        [](void* payload) {
            auto& operation = *static_cast<Construction*>(payload);
            const unsigned source = *operation.sourceWord;
            const unsigned word = *reinterpret_cast<const volatile EventSourceWord*>(
                source + sizeof(EventSourceWord));
            operation.result = operation.construct(operation.record, word);
            operation.armed = false;
        },
        [](void* payload) {
            auto& operation = *static_cast<Construction*>(payload);
            if (operation.armed) {
                operation.armed = false;
                EventArena::Account(operation.record);
            }
        }, &state);
    return state.result;
}

void* EventRecordFactory::CreateFromGlobalWord(
    unsigned table, const volatile EventSourceWord& payloadWord) {
    constexpr unsigned charge = 0x10;
    unsigned char* const storage = EventArena::ReserveRecord(charge);
    if (storage != nullptr) {
        // The source may overlap record storage. Read it after advancing
        // the cursor and before publishing any of the record words.
        const unsigned payload = payloadWord;
        auto& record = *reinterpret_cast<volatile GlobalWordRecord*>(storage);
        record.charge = charge;
        record.table = table;
        record.payload = payload;
    }
    return storage;
}

void* EventRecordFactory::CreateEmpty(unsigned table) {
    void* const record = EventArena::Allocate(0x10u);
    if (record != nullptr) {
        StoreWord(record, 4, 0x10u);
        StoreWord(record, 0, table);
    }
    return record;
}

void* EventRecordFactory::CreateFromSourceWord(
    unsigned table, const volatile EventSourceWord* sourceWord) {
    void* const record = EventArena::Allocate(0x10u);
    if (record != nullptr) {
        // 62A6E5 reads the original S4 only after cursor publication, and
        // never on the null branch. Snapshot source+4 before header stores.
        const unsigned source = *sourceWord;
        unsigned payload;
        __builtin_memcpy(&payload,
            reinterpret_cast<const unsigned char*>(source) + 4, sizeof payload);
        EventRecordStorage::InitializeOne(
            record, table, reinterpret_cast<void*>(payload));
    }
    return record;
}

namespace {

#define GLOBAL_WORD_EVENT_FACTORY(Address, Source, Table) \
void* Create_##Address() __attribute__((no_icf, force_align_arg_pointer)); \
void* Create_##Address() { \
    const volatile EventSourceWord& payload = EventScratch::Word(Source); \
    return EventRecordFactory::CreateFromGlobalWord(Table, payload); \
}

GLOBAL_WORD_EVENT_FACTORY(0062ae70, EventScratch::Slot::SourceKey, (NFS_AT_INT(rdata_008A687C, __builtin_offsetof(::nfs::copy::Rdata_008A687C, field_14))))
GLOBAL_WORD_EVENT_FACTORY(0062bb40, EventScratch::Slot::SourceKey, (NFS_AT_INT(rdata_008A6A14, __builtin_offsetof(::nfs::copy::Rdata_008A6A14, field_10))))
GLOBAL_WORD_EVENT_FACTORY(0062bbb0, EventScratch::Slot::SourceKey, (NFS_AT_INT(rdata_008A6A2C, __builtin_offsetof(::nfs::copy::Rdata_008A6A2C, field_10))))
GLOBAL_WORD_EVENT_FACTORY(0062cf20, EventScratch::Slot::AuxiliaryKey, (NFS_AT_INT(rdata_008A6CF0, __builtin_offsetof(::nfs::copy::Rdata_008A6CF0, field_14))))
GLOBAL_WORD_EVENT_FACTORY(0062d320, EventScratch::Slot::SourceKey, (NFS_AT_INT(rdata_008A6D90, __builtin_offsetof(::nfs::copy::Rdata_008A6D90, field_14))))
GLOBAL_WORD_EVENT_FACTORY(0062d740, EventScratch::Slot::SourceKey, (NFS_AT_INT(rdata_008A6E00, __builtin_offsetof(::nfs::copy::Rdata_008A6E00, field_14))))
GLOBAL_WORD_EVENT_FACTORY(00630620, EventScratch::Slot::SequencerOwnerWord, (NFS_AT_INT(rdata_008A736C, __builtin_offsetof(::nfs::copy::Rdata_008A736C, field_0C))))
GLOBAL_WORD_EVENT_FACTORY(00630cf0, EventScratch::Slot::TriggerPayload, (NFS_AT_INT(rdata_008A7438, __builtin_offsetof(::nfs::copy::Rdata_008A7438, field_14))))
GLOBAL_WORD_EVENT_FACTORY(00631d90, EventScratch::Slot::AuxiliaryKey, (NFS_AT_INT(rdata_008A75F0, __builtin_offsetof(::nfs::copy::Rdata_008A75F0, field_14))))
GLOBAL_WORD_EVENT_FACTORY(00632270, EventScratch::Slot::AuxiliaryKey, (NFS_AT_INT(rdata_008A76F4, __builtin_offsetof(::nfs::copy::Rdata_008A76F4, field_10))))

#undef GLOBAL_WORD_EVENT_FACTORY

#define EMPTY_EVENT_FACTORY(Address, Table) \
void* Create_##Address() __attribute__((no_icf, force_align_arg_pointer)); \
void* Create_##Address() { \
    return EventRecordFactory::CreateEmpty(Table); \
}

// Keep the caller's actual S4 address, rather than copying its value into a
// shorter C++ parameter frame before Allocate publishes the bumped cursor.
#define SOURCE_EVENT_FACTORY(Address, Table) \
void* Create_##Address(void*) __attribute__((naked, noipa, no_icf)); \
void* Create_##Address(void*) { \
    asm volatile( \
        "lea 4(%%esp), %%eax\n\t" \
        "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t" \
        "push $%c[table]\n\t.cfi_adjust_cfa_offset 4\n\t" \
        "call %P[create]\n\t" \
        "add $8, %%esp\n\t.cfi_adjust_cfa_offset -8\n\t" \
        "ret" \
        : : [table] "i"(Table), \
            [create] "i"(&EventRecordFactory::CreateFromSourceWord) : "memory"); \
}

EMPTY_EVENT_FACTORY(0062a490, (NFS_AT_INT(rdata_008A66F8, 0x8)))
EMPTY_EVENT_FACTORY(0062a840, (NFS_AT_INT(rdata_008A67A4, __builtin_offsetof(::nfs::copy::Rdata_008A67A4, field_10))))
EMPTY_EVENT_FACTORY(0062a980, (NFS_AT_INT(rdata_008A67FC, __builtin_offsetof(::nfs::copy::Rdata_008A67FC, field_0C))))
EMPTY_EVENT_FACTORY(0062aa20, (NFS_AT_INT(rdata_008A6810, __builtin_offsetof(::nfs::copy::Rdata_008A6810, field_10))))
EMPTY_EVENT_FACTORY(0062ad90, (NFS_AT_INT(rdata_008A684C, __builtin_offsetof(::nfs::copy::Rdata_008A684C, field_10))))
EMPTY_EVENT_FACTORY(0062ae00, (NFS_AT_INT(rdata_008A6864, __builtin_offsetof(::nfs::copy::Rdata_008A6864, field_10))))
EMPTY_EVENT_FACTORY(0062b0a0, (NFS_AT_INT(rdata_008A68D4, __builtin_offsetof(::nfs::copy::Rdata_008A68D4, field_14))))
EMPTY_EVENT_FACTORY(0062b110, (NFS_AT_INT(rdata_008A68F0, __builtin_offsetof(::nfs::copy::Rdata_008A68F0, field_14))))
EMPTY_EVENT_FACTORY(0062b520, (NFS_AT_INT(rdata_008A697C, __builtin_offsetof(::nfs::copy::Rdata_008A697C, field_0C))))
EMPTY_EVENT_FACTORY(0062b580, (NFS_AT_INT(rdata_008A6990, __builtin_offsetof(::nfs::copy::Rdata_008A6990, field_14))))
EMPTY_EVENT_FACTORY(0062b6b0, (NFS_AT_INT(rdata_008A69C8, __builtin_offsetof(::nfs::copy::Rdata_008A69C8, field_10))))
EMPTY_EVENT_FACTORY(0062bd00, (NFS_AT_INT(rdata_008A6A64, __builtin_offsetof(::nfs::copy::Rdata_008A6A64, field_10))))
EMPTY_EVENT_FACTORY(0062cea0, (NFS_AT_INT(rdata_008A6CB4, __builtin_offsetof(::nfs::copy::Rdata_008A6CB4, field_10))))
EMPTY_EVENT_FACTORY(0062ced0, (NFS_AT_INT(rdata_008A6CCC, __builtin_offsetof(::nfs::copy::Rdata_008A6CCC, field_10))))
EMPTY_EVENT_FACTORY(0062d2b0, (NFS_AT_INT(rdata_008A6D78, __builtin_offsetof(::nfs::copy::Rdata_008A6D78, field_10))))
EMPTY_EVENT_FACTORY(0062ff80, (NFS_AT_INT(rdata_008A7244, __builtin_offsetof(::nfs::copy::Rdata_008A7244, field_0C))))
EMPTY_EVENT_FACTORY(00630310, (NFS_AT_INT(rdata_008A72D0, __builtin_offsetof(::nfs::copy::Rdata_008A72D0, field_0C))))
EMPTY_EVENT_FACTORY(00630510, (NFS_AT_INT(rdata_008A7334, __builtin_offsetof(::nfs::copy::Rdata_008A7334, field_18))))
EMPTY_EVENT_FACTORY(006305b0, (NFS_AT_INT(rdata_008A7354, __builtin_offsetof(::nfs::copy::Rdata_008A7354, field_10))))
EMPTY_EVENT_FACTORY(00631190, (NFS_AT_INT(rdata_008A74E8, __builtin_offsetof(::nfs::copy::Rdata_008A74E8, field_10))))
EMPTY_EVENT_FACTORY(00631eb0, (NFS_AT_INT(rdata_008A7620, __builtin_offsetof(::nfs::copy::Rdata_008A7620, field_08))))
EMPTY_EVENT_FACTORY(00632310, (NFS_AT_INT(rdata_008A770C, __builtin_offsetof(::nfs::copy::Rdata_008A770C, field_0C))))
SOURCE_EVENT_FACTORY(0062a6d0, (NFS_AT_INT(rdata_008A671C, __builtin_offsetof(::nfs::copy::Rdata_008A671C, field_0C))))
SOURCE_EVENT_FACTORY(0062b2f0, (NFS_AT_INT(rdata_008A690C, __builtin_offsetof(::nfs::copy::Rdata_008A690C, field_10))))
SOURCE_EVENT_FACTORY(0062bc50, (NFS_AT_INT(rdata_008A6A44, __builtin_offsetof(::nfs::copy::Rdata_008A6A44, field_18))))
SOURCE_EVENT_FACTORY(0062c100, (NFS_AT_INT(rdata_008A6AE8, __builtin_offsetof(::nfs::copy::Rdata_008A6AE8, field_10))))
SOURCE_EVENT_FACTORY(0062c550, (NFS_AT_INT(rdata_008A6B64, __builtin_offsetof(::nfs::copy::Rdata_008A6B64, field_0C))))
SOURCE_EVENT_FACTORY(0062c5d0, (NFS_AT_INT(rdata_008A6B78, __builtin_offsetof(::nfs::copy::Rdata_008A6B78, field_18))))
SOURCE_EVENT_FACTORY(0062d420, (NFS_AT_INT(rdata_008A6DC0, __builtin_offsetof(::nfs::copy::Rdata_008A6DC0, field_0C))))
SOURCE_EVENT_FACTORY(0062de10, (NFS_AT_INT(rdata_008A6F30, __builtin_offsetof(::nfs::copy::Rdata_008A6F30, field_0C))))
SOURCE_EVENT_FACTORY(0062f560, (NFS_AT_INT(rdata_008A7150, __builtin_offsetof(::nfs::copy::Rdata_008A7150, field_0C))))
SOURCE_EVENT_FACTORY(0062f5e0, (NFS_AT_INT(rdata_008A717C, __builtin_offsetof(::nfs::copy::Rdata_008A717C, field_10))))
SOURCE_EVENT_FACTORY(00630400, (NFS_AT_INT(rdata_008A72F0, __builtin_offsetof(::nfs::copy::Rdata_008A72F0, field_08))))
SOURCE_EVENT_FACTORY(00630b90, (NFS_AT_INT(rdata_008A7400, __builtin_offsetof(::nfs::copy::Rdata_008A7400, field_10))))
SOURCE_EVENT_FACTORY(006312a0, (NFS_AT_INT(rdata_008A7500, __builtin_offsetof(::nfs::copy::Rdata_008A7500, field_14))))
SOURCE_EVENT_FACTORY(006317b0, (NFS_AT_INT(rdata_008A7568, __builtin_offsetof(::nfs::copy::Rdata_008A7568, field_14))))
SOURCE_EVENT_FACTORY(006321c0, (NFS_AT_INT(rdata_008A76C4, __builtin_offsetof(::nfs::copy::Rdata_008A76C4, field_0C))))

#undef SOURCE_EVENT_FACTORY
#undef EMPTY_EVENT_FACTORY

// The providers already own construction and their thiscall signatures.
// Only the borrowed source word needs interpretation at this boundary.
template <class Argument, auto Construct>
void* ConstructFromWord(void* record, unsigned word) {
    if constexpr (std::is_pointer_v<Argument>) {
        return Construct(record, reinterpret_cast<Argument>(word));
    } else {
        return Construct(record, std::bit_cast<Argument>(word));
    }
}

#define CONSTRUCTED_SOURCE_EVENT_FACTORY(Address, Argument, Construct) \
void* Create_##Address(const unsigned*) __attribute__((naked, noipa, no_icf)); \
void* Create_##Address(const unsigned*) { \
    asm volatile( \
        "lea 4(%%esp), %%eax\n\t" \
        "push $%c[constructor]\n\t.cfi_adjust_cfa_offset 4\n\t" \
        "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t" \
        "call %P[create]\n\t" \
        "add $8, %%esp\n\t.cfi_adjust_cfa_offset -8\n\t" \
        "ret" \
        : : [constructor] "i"(&ConstructFromWord<Argument, &Construct>), \
            [create] "i"(&EventRecordFactory::ConstructFromBorrowedSource) : "memory"); \
}

CONSTRUCTED_SOURCE_EVENT_FACTORY(0062abe0, unsigned, ::nfs::attrib::ConstructKeyedRecord_62aa90)
CONSTRUCTED_SOURCE_EVENT_FACTORY(0062b7b0, const char*, ::nfs::init::Construct_62b720)
CONSTRUCTED_SOURCE_EVENT_FACTORY(0062c470, unsigned, Construct_62c2d0)
CONSTRUCTED_SOURCE_EVENT_FACTORY(0062c950, unsigned, ::nfs::init::Construct_621e80)
CONSTRUCTED_SOURCE_EVENT_FACTORY(0062d100, void*, Construct_62d060)
CONSTRUCTED_SOURCE_EVENT_FACTORY(0062dff0, int, Construct_62df40)
CONSTRUCTED_SOURCE_EVENT_FACTORY(0062e840, unsigned, ::nfs::init::Construct_6233d0)
CONSTRUCTED_SOURCE_EVENT_FACTORY(0062eac0, unsigned, ::nfs::init::Construct_623500)
CONSTRUCTED_SOURCE_EVENT_FACTORY(0062f480, const char*, ::nfs::init::Construct_62f420)
CONSTRUCTED_SOURCE_EVENT_FACTORY(0062f970, const char*, Construct_62f820)
CONSTRUCTED_SOURCE_EVENT_FACTORY(0062ffe0, int, ::nfs::frontend::Construct_624360)
CONSTRUCTED_SOURCE_EVENT_FACTORY(00630230, void*, Construct_6245a0)
CONSTRUCTED_SOURCE_EVENT_FACTORY(00630f10, int, Construct_624f50)
CONSTRUCTED_SOURCE_EVENT_FACTORY(00631020, unsigned, ::nfs::init::Construct_625030)
CONSTRUCTED_SOURCE_EVENT_FACTORY(00631580, int, Construct_631420)
CONSTRUCTED_SOURCE_EVENT_FACTORY(0063ae30, unsigned, ::nfs::init::Construct_63ad30)
CONSTRUCTED_SOURCE_EVENT_FACTORY(00641d40, void*, Construct_641c20)
CONSTRUCTED_SOURCE_EVENT_FACTORY(006420f0, unsigned, Construct_641fe0)

#undef CONSTRUCTED_SOURCE_EVENT_FACTORY

}  // namespace
}  // namespace nfs::message

NFS_BIND_CODE(0x0062a490, nfs::message::Create_0062a490);
NFS_DIAGNOSTIC_CODE(0x0062a490, nfs::message::Create_0062a490);
NFS_BIND_CODE(0x0062a840, nfs::message::Create_0062a840);
NFS_DIAGNOSTIC_CODE(0x0062a840, nfs::message::Create_0062a840);
NFS_BIND_CODE(0x0062a980, nfs::message::Create_0062a980);
NFS_DIAGNOSTIC_CODE(0x0062a980, nfs::message::Create_0062a980);
NFS_BIND_CODE(0x0062aa20, nfs::message::Create_0062aa20);
NFS_DIAGNOSTIC_CODE(0x0062aa20, nfs::message::Create_0062aa20);
NFS_BIND_CODE(0x0062ad90, nfs::message::Create_0062ad90);
NFS_DIAGNOSTIC_CODE(0x0062ad90, nfs::message::Create_0062ad90);
NFS_BIND_CODE(0x0062ae00, nfs::message::Create_0062ae00);
NFS_DIAGNOSTIC_CODE(0x0062ae00, nfs::message::Create_0062ae00);
NFS_BIND_CODE(0x0062b0a0, nfs::message::Create_0062b0a0);
NFS_DIAGNOSTIC_CODE(0x0062b0a0, nfs::message::Create_0062b0a0);
NFS_BIND_CODE(0x0062b110, nfs::message::Create_0062b110);
NFS_DIAGNOSTIC_CODE(0x0062b110, nfs::message::Create_0062b110);
NFS_BIND_CODE(0x0062b520, nfs::message::Create_0062b520);
NFS_DIAGNOSTIC_CODE(0x0062b520, nfs::message::Create_0062b520);
NFS_BIND_CODE(0x0062b580, nfs::message::Create_0062b580);
NFS_DIAGNOSTIC_CODE(0x0062b580, nfs::message::Create_0062b580);
NFS_BIND_CODE(0x0062b6b0, nfs::message::Create_0062b6b0);
NFS_DIAGNOSTIC_CODE(0x0062b6b0, nfs::message::Create_0062b6b0);
NFS_BIND_CODE(0x0062bd00, nfs::message::Create_0062bd00);
NFS_DIAGNOSTIC_CODE(0x0062bd00, nfs::message::Create_0062bd00);
NFS_BIND_CODE(0x0062cea0, nfs::message::Create_0062cea0);
NFS_DIAGNOSTIC_CODE(0x0062cea0, nfs::message::Create_0062cea0);
NFS_BIND_CODE(0x0062ced0, nfs::message::Create_0062ced0);
NFS_DIAGNOSTIC_CODE(0x0062ced0, nfs::message::Create_0062ced0);
NFS_BIND_CODE(0x0062d2b0, nfs::message::Create_0062d2b0);
NFS_DIAGNOSTIC_CODE(0x0062d2b0, nfs::message::Create_0062d2b0);
NFS_BIND_CODE(0x0062ff80, nfs::message::Create_0062ff80);
NFS_DIAGNOSTIC_CODE(0x0062ff80, nfs::message::Create_0062ff80);
NFS_BIND_CODE(0x00630310, nfs::message::Create_00630310);
NFS_DIAGNOSTIC_CODE(0x00630310, nfs::message::Create_00630310);
NFS_BIND_CODE(0x00630510, nfs::message::Create_00630510);
NFS_DIAGNOSTIC_CODE(0x00630510, nfs::message::Create_00630510);
NFS_BIND_CODE(0x006305b0, nfs::message::Create_006305b0);
NFS_DIAGNOSTIC_CODE(0x006305b0, nfs::message::Create_006305b0);
NFS_BIND_CODE(0x00631190, nfs::message::Create_00631190);
NFS_DIAGNOSTIC_CODE(0x00631190, nfs::message::Create_00631190);
NFS_BIND_CODE(0x00631eb0, nfs::message::Create_00631eb0);
NFS_DIAGNOSTIC_CODE(0x00631eb0, nfs::message::Create_00631eb0);
NFS_BIND_CODE(0x00632310, nfs::message::Create_00632310);
NFS_DIAGNOSTIC_CODE(0x00632310, nfs::message::Create_00632310);
NFS_BIND_CODE(0x0062a6d0, nfs::message::Create_0062a6d0);
NFS_DIAGNOSTIC_CODE(0x0062a6d0, nfs::message::Create_0062a6d0);
NFS_BIND_CODE(0x0062b2f0, nfs::message::Create_0062b2f0);
NFS_DIAGNOSTIC_CODE(0x0062b2f0, nfs::message::Create_0062b2f0);
NFS_BIND_CODE(0x0062bc50, nfs::message::Create_0062bc50);
NFS_DIAGNOSTIC_CODE(0x0062bc50, nfs::message::Create_0062bc50);
NFS_BIND_CODE(0x0062c100, nfs::message::Create_0062c100);
NFS_DIAGNOSTIC_CODE(0x0062c100, nfs::message::Create_0062c100);
NFS_BIND_CODE(0x0062c550, nfs::message::Create_0062c550);
NFS_DIAGNOSTIC_CODE(0x0062c550, nfs::message::Create_0062c550);
NFS_BIND_CODE(0x0062c5d0, nfs::message::Create_0062c5d0);
NFS_DIAGNOSTIC_CODE(0x0062c5d0, nfs::message::Create_0062c5d0);
NFS_BIND_CODE(0x0062d420, nfs::message::Create_0062d420);
NFS_DIAGNOSTIC_CODE(0x0062d420, nfs::message::Create_0062d420);
NFS_BIND_CODE(0x0062de10, nfs::message::Create_0062de10);
NFS_DIAGNOSTIC_CODE(0x0062de10, nfs::message::Create_0062de10);
NFS_BIND_CODE(0x0062f560, nfs::message::Create_0062f560);
NFS_DIAGNOSTIC_CODE(0x0062f560, nfs::message::Create_0062f560);
NFS_BIND_CODE(0x0062f5e0, nfs::message::Create_0062f5e0);
NFS_DIAGNOSTIC_CODE(0x0062f5e0, nfs::message::Create_0062f5e0);
NFS_BIND_CODE(0x00630400, nfs::message::Create_00630400);
NFS_DIAGNOSTIC_CODE(0x00630400, nfs::message::Create_00630400);
NFS_BIND_CODE(0x00630b90, nfs::message::Create_00630b90);
NFS_DIAGNOSTIC_CODE(0x00630b90, nfs::message::Create_00630b90);
NFS_BIND_CODE(0x006312a0, nfs::message::Create_006312a0);
NFS_DIAGNOSTIC_CODE(0x006312a0, nfs::message::Create_006312a0);
NFS_BIND_CODE(0x006317b0, nfs::message::Create_006317b0);
NFS_DIAGNOSTIC_CODE(0x006317b0, nfs::message::Create_006317b0);
NFS_BIND_CODE(0x006321c0, nfs::message::Create_006321c0);
NFS_DIAGNOSTIC_CODE(0x006321c0, nfs::message::Create_006321c0);

NFS_BIND_CODE(0x0062ae70, nfs::message::Create_0062ae70);
NFS_DIAGNOSTIC_CODE(0x0062ae70, nfs::message::Create_0062ae70);
NFS_BIND_CODE(0x0062bb40, nfs::message::Create_0062bb40);
NFS_DIAGNOSTIC_CODE(0x0062bb40, nfs::message::Create_0062bb40);
NFS_BIND_CODE(0x0062bbb0, nfs::message::Create_0062bbb0);
NFS_DIAGNOSTIC_CODE(0x0062bbb0, nfs::message::Create_0062bbb0);
NFS_BIND_CODE(0x0062cf20, nfs::message::Create_0062cf20);
NFS_DIAGNOSTIC_CODE(0x0062cf20, nfs::message::Create_0062cf20);
NFS_BIND_CODE(0x0062d320, nfs::message::Create_0062d320);
NFS_DIAGNOSTIC_CODE(0x0062d320, nfs::message::Create_0062d320);
NFS_BIND_CODE(0x0062d740, nfs::message::Create_0062d740);
NFS_DIAGNOSTIC_CODE(0x0062d740, nfs::message::Create_0062d740);
NFS_BIND_CODE(0x00630620, nfs::message::Create_00630620);
NFS_DIAGNOSTIC_CODE(0x00630620, nfs::message::Create_00630620);
NFS_BIND_CODE(0x00630cf0, nfs::message::Create_00630cf0);
NFS_DIAGNOSTIC_CODE(0x00630cf0, nfs::message::Create_00630cf0);
NFS_BIND_CODE(0x00631d90, nfs::message::Create_00631d90);
NFS_DIAGNOSTIC_CODE(0x00631d90, nfs::message::Create_00631d90);
NFS_BIND_CODE(0x00632270, nfs::message::Create_00632270);
NFS_DIAGNOSTIC_CODE(0x00632270, nfs::message::Create_00632270);

NFS_BIND_CODE(0x0062abe0, nfs::message::Create_0062abe0);
NFS_DIAGNOSTIC_CODE(0x0062abe0, nfs::message::Create_0062abe0);
NFS_BIND_CODE(0x0062b7b0, nfs::message::Create_0062b7b0);
NFS_DIAGNOSTIC_CODE(0x0062b7b0, nfs::message::Create_0062b7b0);
NFS_BIND_CODE(0x0062c470, nfs::message::Create_0062c470);
NFS_DIAGNOSTIC_CODE(0x0062c470, nfs::message::Create_0062c470);
NFS_BIND_CODE(0x0062c950, nfs::message::Create_0062c950);
NFS_DIAGNOSTIC_CODE(0x0062c950, nfs::message::Create_0062c950);
NFS_BIND_CODE(0x0062d100, nfs::message::Create_0062d100);
NFS_DIAGNOSTIC_CODE(0x0062d100, nfs::message::Create_0062d100);
NFS_BIND_CODE(0x0062dff0, nfs::message::Create_0062dff0);
NFS_DIAGNOSTIC_CODE(0x0062dff0, nfs::message::Create_0062dff0);
NFS_BIND_CODE(0x0062e840, nfs::message::Create_0062e840);
NFS_DIAGNOSTIC_CODE(0x0062e840, nfs::message::Create_0062e840);
NFS_BIND_CODE(0x0062eac0, nfs::message::Create_0062eac0);
NFS_DIAGNOSTIC_CODE(0x0062eac0, nfs::message::Create_0062eac0);
NFS_BIND_CODE(0x0062f480, nfs::message::Create_0062f480);
NFS_DIAGNOSTIC_CODE(0x0062f480, nfs::message::Create_0062f480);
NFS_BIND_CODE(0x0062f970, nfs::message::Create_0062f970);
NFS_DIAGNOSTIC_CODE(0x0062f970, nfs::message::Create_0062f970);
NFS_BIND_CODE(0x0062ffe0, nfs::message::Create_0062ffe0);
NFS_DIAGNOSTIC_CODE(0x0062ffe0, nfs::message::Create_0062ffe0);
NFS_BIND_CODE(0x00630230, nfs::message::Create_00630230);
NFS_DIAGNOSTIC_CODE(0x00630230, nfs::message::Create_00630230);
NFS_BIND_CODE(0x00630f10, nfs::message::Create_00630f10);
NFS_DIAGNOSTIC_CODE(0x00630f10, nfs::message::Create_00630f10);
NFS_BIND_CODE(0x00631020, nfs::message::Create_00631020);
NFS_DIAGNOSTIC_CODE(0x00631020, nfs::message::Create_00631020);
NFS_BIND_CODE(0x00631580, nfs::message::Create_00631580);
NFS_DIAGNOSTIC_CODE(0x00631580, nfs::message::Create_00631580);
NFS_BIND_CODE(0x0063ae30, nfs::message::Create_0063ae30);
NFS_DIAGNOSTIC_CODE(0x0063ae30, nfs::message::Create_0063ae30);
NFS_BIND_CODE(0x00641d40, nfs::message::Create_00641d40);
NFS_DIAGNOSTIC_CODE(0x00641d40, nfs::message::Create_00641d40);
NFS_BIND_CODE(0x006420f0, nfs::message::Create_006420f0);
NFS_DIAGNOSTIC_CODE(0x006420f0, nfs::message::Create_006420f0);

NFS_BIND_CODE(0x00620920, nfs::message::EventRecordStorage::InitializeHeader<nfs::message::QueuedEventHeader::AutoSave>);
NFS_DIAGNOSTIC_CODE(0x00620920, nfs::message::EventRecordStorage::InitializeHeader<nfs::message::QueuedEventHeader::AutoSave>);
NFS_BIND_CODE(0x00620a20, nfs::message::EventRecordStorage::InitializeHeader<nfs::message::QueuedEventHeader::BecomeAiCar>);
NFS_DIAGNOSTIC_CODE(0x00620a20, nfs::message::EventRecordStorage::InitializeHeader<nfs::message::QueuedEventHeader::BecomeAiCar>);
NFS_BIND_CODE(0x00620a50, nfs::message::EventRecordStorage::InitializeHeader<nfs::message::QueuedEventHeader::BecomePlayerCar>);
NFS_DIAGNOSTIC_CODE(0x00620a50, nfs::message::EventRecordStorage::InitializeHeader<nfs::message::QueuedEventHeader::BecomePlayerCar>);
NFS_BIND_CODE(0x00621210, nfs::message::EventRecordStorage::InitializeHeader<nfs::message::QueuedEventHeader::CommitAudioAssets>);
NFS_DIAGNOSTIC_CODE(0x00621210, nfs::message::EventRecordStorage::InitializeHeader<nfs::message::QueuedEventHeader::CommitAudioAssets>);
NFS_BIND_CODE(0x00621280, nfs::message::EventRecordStorage::InitializeHeader<nfs::message::QueuedEventHeader::CommitRenderAssets>);
NFS_DIAGNOSTIC_CODE(0x00621280, nfs::message::EventRecordStorage::InitializeHeader<nfs::message::QueuedEventHeader::CommitRenderAssets>);
NFS_BIND_CODE(0x006222e0, nfs::message::EventRecordStorage::InitializeHeader<nfs::message::QueuedEventHeader::GPSFinished>);
NFS_DIAGNOSTIC_CODE(0x006222e0, nfs::message::EventRecordStorage::InitializeHeader<nfs::message::QueuedEventHeader::GPSFinished>);
NFS_BIND_CODE(0x00622310, nfs::message::EventRecordStorage::InitializeHeader<nfs::message::QueuedEventHeader::GPSLost>);
NFS_DIAGNOSTIC_CODE(0x00622310, nfs::message::EventRecordStorage::InitializeHeader<nfs::message::QueuedEventHeader::GPSLost>);
NFS_BIND_CODE(0x006242f0, nfs::message::EventRecordStorage::InitializeHeader<nfs::message::QueuedEventHeader::RaceSheetOff>);
NFS_DIAGNOSTIC_CODE(0x006242f0, nfs::message::EventRecordStorage::InitializeHeader<nfs::message::QueuedEventHeader::RaceSheetOff>);
NFS_BIND_CODE(0x00624700, nfs::message::EventRecordStorage::InitializeHeader<nfs::message::QueuedEventHeader::ReloadHud>);
NFS_DIAGNOSTIC_CODE(0x00624700, nfs::message::EventRecordStorage::InitializeHeader<nfs::message::QueuedEventHeader::ReloadHud>);
NFS_BIND_CODE(0x00624920, nfs::message::EventRecordStorage::InitializeHeader<nfs::message::QueuedEventHeader::ResetProps>);
NFS_DIAGNOSTIC_CODE(0x00624920, nfs::message::EventRecordStorage::InitializeHeader<nfs::message::QueuedEventHeader::ResetProps>);
NFS_BIND_CODE(0x00625a40, nfs::message::EventRecordStorage::InitializeHeader<nfs::message::QueuedEventHeader::WorldMapOff>);
NFS_DIAGNOSTIC_CODE(0x00625a40, nfs::message::EventRecordStorage::InitializeHeader<nfs::message::QueuedEventHeader::WorldMapOff>);
