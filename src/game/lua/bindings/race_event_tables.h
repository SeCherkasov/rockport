#pragma once

#include "game/lua/state/value_stack.h"

namespace nfs::lua {

// Lua payloads for racer reputation and pursuit duration notifications.
class RaceEventTables {
public:
    static void Racer(ValueStack* state, const void* record);
    static void Pursuit(ValueStack* state, const void* record);

    struct __attribute__((may_alias)) Arguments {
        ValueStack* state;
        const void* record;
    };
    static void __attribute__((noipa)) PublishIncoming(
        const volatile Arguments* original, bool reputation);

private:
    struct Record;
    static void PushSubject(ValueStack* state, const volatile Record* record);
    static void PublishNumber(ValueStack* state, const volatile Record* record,
                              bool reputation);
};
static_assert(sizeof(RaceEventTables::Arguments) == 8);
static_assert(offsetof(RaceEventTables::Arguments, record) == 4);

} // namespace nfs::lua
