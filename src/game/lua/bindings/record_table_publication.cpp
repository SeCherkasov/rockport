#include "core/original_data/shared/gameplay_numeric_constants.h"
#include "game/lua/bindings/record_table_publication.h"

#include "game/lua/tables/table_storage.h"
#include "game/lua/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::lua {

namespace {
struct __attribute__((may_alias)) NumericRecord {
    unsigned char unk_00[0x10];
    volatile int value;
};
struct __attribute__((may_alias)) FlagRecord {
    unsigned char unk_00[0x10];
    volatile unsigned char value;
};
struct __attribute__((may_alias)) TextRecord {
    unsigned char unk_00[0x28];
    const char* volatile text;
};
static_assert(offsetof(NumericRecord, value) == 0x10);
static_assert(offsetof(FlagRecord, value) == 0x10);
static_assert(offsetof(TextRecord, text) == 0x28);

void BeginField(ValueStack* state, const char* key) {
    TableStorage::PushEmpty(state);
    state->PushString(key);
}

unsigned RoundNumber(long double value) {
    volatile float rounded = static_cast<float>(value);
    return __builtin_bit_cast(unsigned, static_cast<float>(rounded));
}

const NumericRecord& Number(const RecordPublicationArguments& arguments) {
    return *static_cast<const NumericRecord*>(arguments.record);
}
}  // namespace

void RecordTablePublication::Signed(
    const RecordPublicationArguments& arguments, const char* key) {
    ValueStack* const state = arguments.state;
    BeginField(state, key);
    const int value = Number(arguments).value;
    state->PushNumberBits(RoundNumber(static_cast<long double>(value)));
    state->SetTable(-3);
}

void RecordTablePublication::Unsigned(
    const RecordPublicationArguments& arguments, const char* key) {
    ValueStack* const state = arguments.state;
    BeginField(state, key);
    const NumericRecord& record = Number(arguments);
    const int sign = record.value;
    long double wide = static_cast<long double>(record.value);
    if (sign < 0) {
        wide += *reinterpret_cast<const volatile float*>(
            ::nfs::copy::raw::sharedUnsigned32WrapFloat);
    }
    state->PushNumberBits(RoundNumber(wide));
    state->SetTable(-3);
}

void RecordTablePublication::NumberBits(
    const RecordPublicationArguments& arguments, const char* key) {
    ValueStack* const state = arguments.state;
    BeginField(state, key);
    state->PushNumberBits(static_cast<unsigned>(Number(arguments).value));
    state->SetTable(-3);
}

void RecordTablePublication::Flag(
    const RecordPublicationArguments& arguments, const char* key) {
    ValueStack* const state = arguments.state;
    BeginField(state, key);
    const auto* const record = static_cast<const FlagRecord*>(arguments.record);
    const unsigned value = record->value;
    state->PushBooleanPointer(reinterpret_cast<const void*>(value));
    state->SetTable(-3);
}

void RecordTablePublication::OptionalText(
    const RecordPublicationArguments& arguments) {
    ValueStack* const state = arguments.state;
    BeginField(state, reinterpret_cast<const char*>(::nfs::copy::raw::rdata_008A68C0));
    state->PushNil();
    state->SetTable(-3);
    state->PushString(reinterpret_cast<const char*>(::nfs::copy::raw::rdata_008A7968));
    state->PushNil();
    state->SetTable(-3);
    state->PushString(reinterpret_cast<const char*>(::nfs::copy::raw::rdata_008A795C));
    const auto* const record = static_cast<const TextRecord*>(arguments.record);
    state->PushString(record->text);
    state->SetTable(-3);
}

}  // namespace nfs::lua
