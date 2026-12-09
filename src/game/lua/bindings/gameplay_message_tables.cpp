#include "core/original_data/shared/text_tokens.h"
#include "game/message/names/shared_message_keys.h"
#include "game/lua/original_data/owned_record_names.h"
#include "game/lua/values/object_associations.h"
#include "game/lua/bindings/gameplay_message_tables.h"
#include "game/lua/bindings/user_data_bindings.h"
#include "game/lua/tables/table_storage.h"
#include "core/original.h"
#include "game/lua/original_data/objects.h"
#include "game/init/original_data/objects.h"
#include "game/message/original_data/objects.h"
#include "core/original_data/shared/objects.h"

#include <cstddef>

namespace nfs::sweep09 {
void* NFS_THISCALL LookupGlobalRegistry_5e29e0(void* self);
}
namespace nfs::lua {

struct __attribute__((may_alias)) GameplayMessageTables::Arguments {
    ValueStack* state;
    void* message;
};

namespace {
struct __attribute__((may_alias)) EngineRevMessage {
    unsigned char unk_00[0x10];
    unsigned simable;
    unsigned carId;
    unsigned carState;
    unsigned patterToPlay;
};
struct __attribute__((may_alias)) ReflectionMessage {
    unsigned char unk_00[0x10];
    int playerNum;
    unsigned distance;
    unsigned char covered;
};
struct __attribute__((may_alias)) BreakerMessage {
    unsigned char unk_00[0x1c];
    unsigned duration;
    unsigned radius;
};
struct __attribute__((may_alias)) TrafficSpeedMessage {
    unsigned char unk_00[0x10];
    unsigned speedDefault;
    unsigned speedHighway;
    unsigned fixSpeed;
};
struct __attribute__((may_alias)) MomentMessage {
    unsigned char unk_00[0x40];
    unsigned simable;
};
struct __attribute__((may_alias)) PathfinderMessage {
    unsigned char unk_00[0x10];
    unsigned char unk_10;
    unsigned char unk_11[3];
    unsigned unk_14;
    unsigned unk_18;
    unsigned unk_1c;
};
struct __attribute__((may_alias)) FinishedMessage {
    unsigned char unk_00[0x10];
    unsigned handle;
};
struct __attribute__((may_alias)) RaceTimeMessage {
    unsigned char unk_00[0x10];
    unsigned time;
    unsigned char unk_14;
    unsigned char unk_15[3];
    unsigned unk_18;
};
struct __attribute__((may_alias)) SpeechMessage {
    unsigned char unk_00[0x10];
    unsigned status;
};
// Borrowed event payload prefixes; these exporters do not own record storage.
struct __attribute__((may_alias)) NamedTextMessage {
    unsigned char unk_00[0x10];
    const char* text;
};
static_assert(offsetof(NamedTextMessage, text) == 0x10);
struct __attribute__((may_alias)) MilestoneMessage {
    unsigned char unk_00[0x10];
    const char* milestoneName;
    unsigned valueReached;
};
struct __attribute__((may_alias)) SimTickMessage {
    unsigned char unk_00[0x10];
    unsigned simTime;
    unsigned timeStep;
};
static_assert(offsetof(MilestoneMessage, milestoneName) == 0x10);
static_assert(offsetof(MilestoneMessage, valueReached) == 0x14);
static_assert(offsetof(SimTickMessage, simTime) == 0x10);
static_assert(offsetof(SimTickMessage, timeStep) == 0x14);
struct __attribute__((may_alias)) SpawnCopMessage {
    unsigned char unk_00[0x28];
    const char* name;
    unsigned char unk_2c;
    unsigned char unk_2d;
};
static_assert(offsetof(EngineRevMessage, simable) == 0x10);
static_assert(offsetof(EngineRevMessage, carId) == 0x14);
static_assert(offsetof(EngineRevMessage, carState) == 0x18);
static_assert(offsetof(EngineRevMessage, patterToPlay) == 0x1c);
static_assert(offsetof(ReflectionMessage, playerNum) == 0x10);
static_assert(offsetof(ReflectionMessage, distance) == 0x14);
static_assert(offsetof(ReflectionMessage, covered) == 0x18);
static_assert(offsetof(BreakerMessage, duration) == 0x1c);
static_assert(offsetof(BreakerMessage, radius) == 0x20);
static_assert(offsetof(TrafficSpeedMessage, speedDefault) == 0x10);
static_assert(offsetof(TrafficSpeedMessage, speedHighway) == 0x14);
static_assert(offsetof(TrafficSpeedMessage, fixSpeed) == 0x18);
static_assert(offsetof(MomentMessage, simable) == 0x40);
static_assert(offsetof(PathfinderMessage, unk_10) == 0x10);
static_assert(offsetof(PathfinderMessage, unk_14) == 0x14);
static_assert(offsetof(PathfinderMessage, unk_18) == 0x18);
static_assert(offsetof(PathfinderMessage, unk_1c) == 0x1c);
static_assert(offsetof(FinishedMessage, handle) == 0x10);
static_assert(offsetof(RaceTimeMessage, time) == 0x10);
static_assert(offsetof(RaceTimeMessage, unk_14) == 0x14);
static_assert(offsetof(RaceTimeMessage, unk_18) == 0x18);
static_assert(offsetof(SpeechMessage, status) == 0x10);
static_assert(offsetof(SpawnCopMessage, name) == 0x28);
static_assert(offsetof(SpawnCopMessage, unk_2c) == 0x2c);
static_assert(offsetof(SpawnCopMessage, unk_2d) == 0x2d);

// Native unsigned conversion loads the word twice: FILD signed32 and a
// separate sign test with an exact 2^32 correction, then one FSTP32.
unsigned UnsignedNumber(const volatile unsigned& word, bool signFirst = false) {
    int sign;
    long double number;
    if (signFirst) {
        sign = __builtin_bit_cast(int, static_cast<unsigned>(word));
        number = __builtin_bit_cast(int, static_cast<unsigned>(word));
    } else {
        number = __builtin_bit_cast(int, static_cast<unsigned>(word));
        sign = __builtin_bit_cast(int, static_cast<unsigned>(word));
    }
    if (sign < 0) number += 4294967296.0L;
    volatile float rounded = number;
    return __builtin_bit_cast(unsigned, static_cast<float>(rounded));
}
unsigned SignedNumber(int word) {
    volatile float rounded = static_cast<long double>(word);
    return __builtin_bit_cast(unsigned, static_cast<float>(rounded));
}

// The builder owns the held state, never a snapshot of the message. Field
// reads remain at their call sites after their corresponding key callback.
class TableBuilder {
public:
    explicit TableBuilder(ValueStack* state) : state_(state) {
        TableStorage::PushEmpty(state_);
    }
    void Key(const char* name) { state_->PushString(name); }
    void Nil() { state_->PushNil(); }
    void Number(unsigned bits) { state_->PushNumberBits(bits); }
    void Boolean(unsigned char value) {
        state_->PushBooleanPointer(
            reinterpret_cast<const void*>(static_cast<unsigned>(value)));
    }
    void Text(const char* text) { state_->PushString(text); }
    void Store() { state_->SetTable(-3); }
    unsigned StoreReply() {
        // The native text-table entries return the published stack top in EAX.
        return reinterpret_cast<unsigned>(state_->SetTable(-3));
    }
    void* Box() { return UserDataBindings::AllocateAndPush(state_, sizeof(unsigned)); }
    void Metatable(const char* name) { ::nfs::lua::ObjectAssociations::SetNamedMetatable(static_cast<::nfs::lua::ValueStack*>(state_), name); }
private:
    ValueStack* const state_;
};
} // namespace

void GameplayMessageTables::EngineRevIncoming(const volatile Arguments* original) {
    static_assert(sizeof(Arguments) == 8);
    static_assert(offsetof(Arguments, message) == 4);
    TableBuilder table(original->state);
    table.Key(reinterpret_cast<const char*>(NFS_AT(rdata_008A6798)));
    auto* const message = static_cast<const volatile EngineRevMessage*>(original->message);
    table.Number(UnsignedNumber(message->simable, true));
    table.Store();
    table.Key(reinterpret_cast<const char*>(NFS_AT(rdata_008A6790)));
    table.Number(UnsignedNumber(message->carId));
    table.Store();
    table.Key(reinterpret_cast<const char*>(NFS_AT(rdata_008A6784)));
    if (message->carState != 0) {
        void* const box = table.Box();
        *static_cast<volatile unsigned*>(box) = message->carState;
        table.Metatable(reinterpret_cast<const char*>(NFS_AT(rdata_00897730)));
    } else table.Nil();
    table.Store();
    table.Key(reinterpret_cast<const char*>(NFS_AT(rdata_008A6774)));
    table.Number(UnsignedNumber(message->patterToPlay));
    table.Store();
}

void GameplayMessageTables::AudioReflectionIncoming(const volatile Arguments* original) {
    TableBuilder table(original->state);
    table.Key(reinterpret_cast<const char*>(NFS_AT(rdata_008A67FC)));
    auto* const message = static_cast<const volatile ReflectionMessage*>(original->message);
    table.Number(SignedNumber(message->playerNum));
    table.Store();
    table.Key(reinterpret_cast<const char*>(NFS_AT(rdata_008A67F4)));
    table.Number(message->distance);
    table.Store();
    table.Key(reinterpret_cast<const char*>(NFS_AT(rdata_008A67EC)));
    table.Boolean(message->covered);
    table.Store();
}

void GameplayMessageTables::BreakerStopCopsIncoming(const volatile Arguments* original) {
    TableBuilder table(original->state);
    table.Key(reinterpret_cast<const char*>(NFS_AT(rdata_008A68C0)));
    table.Nil();
    table.Store();
    table.Key(reinterpret_cast<const char*>(NFS_AT(rdata_008A68B4)));
    auto* const message = static_cast<const volatile BreakerMessage*>(original->message);
    table.Number(message->duration);
    table.Store();
    table.Key(reinterpret_cast<const char*>(NFS_AT(rdata_008A68AC)));
    table.Number(message->radius);
    table.Store();
}

void GameplayMessageTables::TrafficSpeedIncoming(const volatile Arguments* original) {
    TableBuilder table(original->state);
    table.Key(reinterpret_cast<const char*>(NFS_AT(speedDefaultBindingName)));
    auto* const message = static_cast<const volatile TrafficSpeedMessage*>(original->message);
    table.Number(message->speedDefault);
    table.Store();
    table.Key(reinterpret_cast<const char*>(NFS_AT(rdata_008A6D50)));
    table.Number(message->speedHighway);
    table.Store();
    table.Key(reinterpret_cast<const char*>(NFS_AT(rdata_008A6D44)));
    table.Number(UnsignedNumber(message->fixSpeed));
    table.Store();
}

void GameplayMessageTables::GameplayMomentIncoming(const volatile Arguments* original) {
    TableBuilder table(original->state);
    table.Key(reinterpret_cast<const char*>(NFS_AT(positionFieldToken)));
    table.Nil();
    table.Store();
    table.Key(reinterpret_cast<const char*>(NFS_AT(rdata_008A6E54)));
    table.Nil();
    table.Store();
    table.Key(reinterpret_cast<const char*>(NFS_AT(rdata_008A6E48)));
    table.Nil();
    table.Store();
    table.Key(reinterpret_cast<const char*>(NFS_AT(rdata_008A6798)));
    auto* const message = static_cast<const volatile MomentMessage*>(original->message);
    table.Number(UnsignedNumber(message->simable, true));
    table.Store();
    table.Key(reinterpret_cast<const char*>(NFS_AT(rdata_008A6E3C)));
    table.Nil();
    table.Store();
}

void GameplayMessageTables::ControlPathfinderIncoming(const volatile Arguments* original) {
    TableBuilder table(original->state);
    table.Key(reinterpret_cast<const char*>(NFS_AT(rdata_008A7764)));
    auto* const message = static_cast<const volatile PathfinderMessage*>(original->message);
    table.Boolean(message->unk_10);
    table.Store();
    table.Key(reinterpret_cast<const char*>(NFS_AT(rdata_008A7758)));
    table.Number(UnsignedNumber(message->unk_14));
    table.Store();
    table.Key(reinterpret_cast<const char*>(NFS_AT(rdata_008A774C)));
    table.Number(UnsignedNumber(message->unk_18));
    table.Store();
    table.Key(reinterpret_cast<const char*>(NFS_AT(rdata_008A7744)));
    table.Number(UnsignedNumber(message->unk_1c));
    table.Store();
}

void GameplayMessageTables::FinishedIncoming(const volatile Arguments* original) {
    TableBuilder table(original->state);
    table.Key(reinterpret_cast<const char*>(NFS_AT(rdata_008A77F8)));
    auto* const message = static_cast<const volatile FinishedMessage*>(original->message);
    void* const found = sweep09::LookupGlobalRegistry_5e29e0(
        const_cast<unsigned*>(&message->handle));
    if (found != nullptr) {
        void* const box = table.Box();
        *static_cast<void* volatile*>(box) = found;
        table.Metatable(reinterpret_cast<const char*>(NFS_AT(rdata_008A3A3C)));
    } else table.Nil();
    table.Store();
}

void GameplayMessageTables::RaceTimeIncoming(const volatile Arguments* original) {
    TableBuilder table(original->state);
    table.Key(reinterpret_cast<const char*>(NFS_AT(rdata_008A7868)));
    auto* const message = static_cast<const volatile RaceTimeMessage*>(original->message);
    table.Number(message->time);
    table.Store();
    table.Key(reinterpret_cast<const char*>(NFS_AT(rdata_008A7858)));
    table.Boolean(message->unk_14);
    table.Store();
    table.Key(reinterpret_cast<const char*>(NFS_AT(rdata_008A7848)));
    table.Number(message->unk_18);
    table.Store();
}

unsigned GameplayMessageTables::PublishTextIncoming(
    const volatile Arguments* original, const char* key) {
    TableBuilder table(original->state);
    table.Key(key);
    // Capture the incoming message only after table creation and key callbacks.
    auto* const message = static_cast<const volatile NamedTextMessage*>(original->message);
    table.Text(message->text);
    return table.StoreReply();
}

unsigned GameplayMessageTables::EnterSafeHouseIncoming(const volatile Arguments* original) {
    return PublishTextIncoming(original,
        reinterpret_cast<const char*>(NFS_AT(rdata_008A7784)));
}

unsigned GameplayMessageTables::NISCompleteIncoming(const volatile Arguments* original) {
    return PublishTextIncoming(original,
        reinterpret_cast<const char*>(NFS_AT(rdata_008A77B0)));
}

unsigned GameplayMessageTables::ChallengePassedIncoming(const volatile Arguments* original) {
    return PublishTextIncoming(original,
        reinterpret_cast<const char*>(NFS_AT(rdata_008A77E8)));
}

unsigned GameplayMessageTables::TimerIncoming(const volatile Arguments* original) {
    return PublishTextIncoming(original,
        reinterpret_cast<const char*>(NFS_AT(rdata_008A78CC)));
}

void GameplayMessageTables::MilestoneProgressIncoming(const volatile Arguments* original) {
    TableBuilder table(original->state);
    table.Key(reinterpret_cast<const char*>(NFS_AT(rdata_008A7810)));
    // Native captures the caller's message cell after the first key callback.
    auto* const message = static_cast<const volatile MilestoneMessage*>(original->message);
    table.Text(message->milestoneName);
    table.Store();
    table.Key(reinterpret_cast<const char*>(NFS_AT(rdata_008A7800)));
    table.Number(message->valueReached);
    table.Store();
}

void GameplayMessageTables::MilestoneReachedIncoming(const volatile Arguments* original) {
    TableBuilder table(original->state);
    table.Key(reinterpret_cast<const char*>(NFS_AT(rdata_008A7810)));
    // Native captures the caller's message cell after the first key callback.
    auto* const message = static_cast<const volatile MilestoneMessage*>(original->message);
    table.Text(message->milestoneName);
    table.Store();
    table.Key(reinterpret_cast<const char*>(NFS_AT(rdata_008A7800)));
    table.Number(message->valueReached);
    table.Store();
}

void GameplayMessageTables::SimTickIncoming(const volatile Arguments* original) {
    TableBuilder table(original->state);
    table.Key(reinterpret_cast<const char*>(NFS_AT(rdata_008A7890)));
    auto* const message = static_cast<const volatile SimTickMessage*>(original->message);
    table.Number(message->simTime);
    table.Store();
    table.Key(reinterpret_cast<const char*>(NFS_AT(rdata_008A7884)));
    table.Number(message->timeStep);
    table.Store();
}

void GameplayMessageTables::SpeechStatusIncoming(const volatile Arguments* original) {
    TableBuilder table(original->state);
    table.Key(reinterpret_cast<const char*>(NFS_AT(eventMessageKey)));
    auto* const message = static_cast<const volatile SpeechMessage*>(original->message);
    if (message->status != 0) {
        void* const box = table.Box();
        *static_cast<volatile unsigned*>(box) = message->status;
        table.Metatable(reinterpret_cast<const char*>(NFS_AT(rdata_008A78AC)));
    } else table.Nil();
    table.Store();
}

void GameplayMessageTables::SpawnCopIncoming(const volatile Arguments* original) {
    TableBuilder table(original->state);
    table.Key(reinterpret_cast<const char*>(NFS_AT(rdata_008A68C0)));
    table.Nil();
    table.Store();
    table.Key(reinterpret_cast<const char*>(NFS_AT(rdata_008A7968)));
    table.Nil();
    table.Store();
    table.Key(reinterpret_cast<const char*>(NFS_AT(rdata_008A795C)));
    auto* const message = static_cast<const volatile SpawnCopMessage*>(original->message);
    table.Text(message->name);
    table.Store();
    table.Key(reinterpret_cast<const char*>(NFS_AT(rdata_008A7950)));
    table.Boolean(message->unk_2c);
    table.Store();
    table.Key(reinterpret_cast<const char*>(NFS_AT(rdata_008A7944)));
    table.Boolean(message->unk_2d);
    table.Store();
}
} // namespace nfs::lua
