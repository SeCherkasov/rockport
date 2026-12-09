#include "game/lua/values/scalar_text_conversion.h"
#include "game/message/events/event_scratch.h"
#include "game/lua/state/value_stack.h"
#include "game/message/events/arena.h"
#include "game/message/events/visual_look_event.h"
#include "game/message/events/fire_trigger_speed_condition.h"
#include "game/message/events/random_trigger_event.h"
#include "game/math/scalar/integer_conversion.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/message/original_data/objects.h"
#include "core/original_data/shared/objects.h"

using nfs::message::EventScratch;

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs {
unsigned HashString(const char* text);
}  // namespace nfs
namespace nfs::straight {
}  // namespace nfs::straight



// Lua bindings that build one message record and leave it in the arena.
//
// Eleven of these, spread over the 0x0062A000..0x0063B000 band, and they are
// one shape written eleven times. A binding is a `lua_CFunction`: cdecl, a
// bare `ret`, the state as its only stack argument, and the answer is how many
// results were left on the Lua stack -- always zero here, on every path.
//
// The shape:
//
//   1. ask 0x00605A50 how many arguments came in and answer zero unless the
//      count is exactly the one this binding wants;
//   2. take the record out of the arena at 0x00920390 by moving its top on by
//      the record's size. The move happens whether or not the old top was
//      null, and the null check comes after it -- that is the original's
//      order and it is kept, because the pointer is only ever null once the
//      arena is spent and somebody else resets it;
//   3. read the values off the Lua stack from the LAST index down to the
//      first, and fill the record.
//
// The descending order is not decoration. 0x0060B060 reaches a string that
// looks like a number through 0x00607EE0, which converts the value in place,
// so the reads are not free of each other and the original's order is the one
// that has to happen. Each read is bound to a named local for that reason.
//
// Three kinds of read appear, and the original picks between them per slot:
//
//   0x0060B060  the number at an index, as a float on the register stack;
//   0x00614D10  text at an index, borrowed as an opaque event payload;
//   0x007C4B80  the CRT's `_ftol` behind either of those, where the field is
//               a whole number rather than a float.
//
// Six of the eleven hand the filled record to a constructor of the original
// rather than writing the fields themselves; those constructors write the
// kind word and the size too, so nothing here does.
//
// Six also open an SEH frame at fs:0 -- the cleanup for the record whose
// constructor is about to run. It is not reproduced: this module is built
// without unwinding, and nothing on these paths throws. The chain stays
// consistent either way, because each constructor pushes and pops a frame of
// its own around whatever fs:0 holds when it is entered.

namespace nfs::message {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T Global(unsigned address) {
    return *reinterpret_cast<const T*>(address);
}

// 0x0060B060 -- the number at a stack index. Ours already
// ValueStack::Number returns the value as a float.
inline float Number(void* state, int index) {
    return static_cast<::nfs::lua::ValueStack*>(state)->Number(index);
}

// 0x00614D10 -- borrowed text payload, or null; the existing event fields
// store the same address as opaque void*. This does not grant write ownership.
inline void* ReadEventPayload(void* state, int index) {
    return const_cast<char*>(::nfs::lua::ScalarTextConversion::Text(
        static_cast<::nfs::lua::ValueStack*>(state), index));
}

// 0x005CC240 -- the name hash. Ours already (nfs::HashString).
inline unsigned Hash(const void* text) {
    return ::nfs::Named<unsigned(const char*)>(&::nfs::HashString)(
        static_cast<const char*>(text));
}


}  // namespace

// ---------------------------------------------------------------------------
// 0x0062A590 -- six numbers: three kept as floats, three truncated. Two
// globals ride along at the end of the record, and both are read before the
// first Lua call, which is where the original reads them.
int MakeRecord_62a590(void* state) {
    if (::nfs::lua::ValueStack::Count(static_cast<const ::nfs::lua::ValueStack*>(state)) != 6) {
        return 0;
    }
    unsigned char* const record = EventArena::ReserveRecord(0x30);
    if (record == nullptr) {
        return 0;
    }

    const unsigned tail = EventScratch::Word(EventScratch::Slot::Trigger);
    const unsigned owner = EventScratch::Word(EventScratch::Slot::SourceKey);

    const int sixth = ::nfs::math::IntegerConversion::ToInt32(Number(state, 6));
    const int fifth = ::nfs::math::IntegerConversion::ToInt32(Number(state, 5));
    const int fourth = ::nfs::math::IntegerConversion::ToInt32(Number(state, 4));
    const float third = Number(state, 3);
    const float second = Number(state, 2);
    const float first = Number(state, 1);

    At<unsigned>(record, 0x00) = NFS_AT_INT(rdata_008A6708, __builtin_offsetof(::nfs::copy::Rdata_008A6708, field_0C));
    At<unsigned>(record, 0x04) = 0x30;
    At<float>(record, 0x08) = first;
    At<float>(record, 0x0c) = second;
    At<float>(record, 0x10) = third;
    At<int>(record, 0x14) = fourth;
    At<int>(record, 0x18) = fifth;
    At<int>(record, 0x1c) = sixth;
    At<unsigned>(record, 0x20) = owner;
    At<unsigned>(record, 0x24) = tail;
    return 0;
}

// ---------------------------------------------------------------------------
// 0x0062BE40 -- one number, and twelve words of state copied out of
// 0x0091F170..0x0091F19C. The original lays those twelve out on the stack in
// three groups of four and hands the lot to the constructor at 0x006216A0,
// which is thiscall with fourteen stack arguments (`ret 0x38`) and writes the
// kind word and the size itself.
//
// The twelve are carried as words rather than floats on purpose: they are
// copied, never used, and a word copy cannot round what it moves.
int MakeRecord_62be40(void* state) {
    if (::nfs::lua::ValueStack::Count(static_cast<const ::nfs::lua::ValueStack*>(state)) != 1) {
        return 0;
    }
    unsigned char* const record = EventArena::ReserveRecord(0x40);
    if (record == nullptr) {
        return 0;
    }

    const unsigned owner = EventScratch::Word(EventScratch::Slot::SourceKey);
    const unsigned third0 = EventScratch::Word(EventScratch::Slot::ThirdQuad0);
    const unsigned third1 = EventScratch::Word(EventScratch::Slot::ThirdQuad1);
    const unsigned third2 = EventScratch::Word(EventScratch::Slot::ThirdQuad2);
    const unsigned third3 = EventScratch::Word(EventScratch::Slot::ThirdQuad3);
    const unsigned second0 = EventScratch::Word(EventScratch::Slot::SecondQuad0);
    const unsigned second1 = EventScratch::Word(EventScratch::Slot::SecondQuad1);
    const unsigned second2 = EventScratch::Word(EventScratch::Slot::SecondQuad2);
    const unsigned second3 = EventScratch::Word(EventScratch::Slot::SecondQuad3);
    const unsigned first0 = EventScratch::Word(EventScratch::Slot::PositionX);
    const unsigned first1 = EventScratch::Word(EventScratch::Slot::PositionY);
    const unsigned first2 = EventScratch::Word(EventScratch::Slot::PositionZ);
    const unsigned first3 = EventScratch::Word(EventScratch::Slot::PositionW);

    const int value = ::nfs::math::IntegerConversion::ToInt32(Number(state, 1));

    using ConstructFn = void NFS_THISCALL(void*, int, unsigned, unsigned,
                                          unsigned, unsigned, unsigned,
                                          unsigned, unsigned, unsigned,
                                          unsigned, unsigned, unsigned,
                                          unsigned, unsigned);
    // CodeAt: 0x006216A0 is ours, in src/game/frontend/legacy/straight.cpp.
    ::nfs::CodeAt<ConstructFn>(0x006216a0u)(
        record, value, first0, first1, first2, first3, second0, second1,
        second2, second3, third0, third1, third2, third3, owner);
    return 0;
}

// ---------------------------------------------------------------------------
// 0x0062CC00 -- eight arguments alternating userdata and number, odd indices
// being the userdata. One global closes the record.
int MakeRandomTriggerFromLua(void* state) {
    if (::nfs::lua::ValueStack::Count(static_cast<const ::nfs::lua::ValueStack*>(state)) != 8) {
        return 0;
    }
    unsigned char* const record = EventArena::ReserveRecord(0x30);
    if (record == nullptr) {
        return 0;
    }

    const unsigned owner = EventScratch::Word(EventScratch::Slot::SourceKey);

    const float eighth = Number(state, 8);
    void* const seventh = ReadEventPayload(state, 7);
    const float sixth = Number(state, 6);
    void* const fifth = ReadEventPayload(state, 5);
    const float fourth = Number(state, 4);
    void* const third = ReadEventPayload(state, 3);
    const float second = Number(state, 2);
    void* const first = ReadEventPayload(state, 1);

    unsigned firstWeightBits, secondWeightBits, thirdWeightBits, fourthWeightBits;
    __builtin_memcpy(&firstWeightBits, &second, sizeof(firstWeightBits));
    __builtin_memcpy(&secondWeightBits, &fourth, sizeof(secondWeightBits));
    __builtin_memcpy(&thirdWeightBits, &sixth, sizeof(thirdWeightBits));
    __builtin_memcpy(&fourthWeightBits, &eighth, sizeof(fourthWeightBits));
    RandomTriggerEvent::PublishLua(
        reinterpret_cast<RandomTriggerEvent*>(record), first, firstWeightBits,
        third, secondWeightBits, fifth, thirdWeightBits,
        seventh, fourthWeightBits, owner);
    return 0;
}

// ---------------------------------------------------------------------------
// 0x0062CD40 -- userdata, number, whole number.
int EFireTriggerSpeedCondition_MakeEvent_LuaBinding(void* state) {
    if (::nfs::lua::ValueStack::Count(static_cast<const ::nfs::lua::ValueStack*>(state)) != 3) {
        return 0;
    }
    unsigned char* const record = EventArena::ReserveRecord(0x20);
    if (record == nullptr) {
        return 0;
    }

    const unsigned owner = EventScratch::Word(EventScratch::Slot::SourceKey);

    const int third = ::nfs::math::IntegerConversion::ToInt32(Number(state, 3));
    const float second = Number(state, 2);
    void* const first = ReadEventPayload(state, 1);

    unsigned thresholdBits;
    __builtin_memcpy(&thresholdBits, &second, sizeof(thresholdBits));
    FireTriggerSpeedConditionEvent::PublishLua(
        reinterpret_cast<FireTriggerSpeedConditionEvent*>(record), first, thresholdBits,
        static_cast<unsigned>(third), owner);
    return 0;
}

// ---------------------------------------------------------------------------
// 0x0062E550 -- two userdata, handed to the constructor at 0x00623060
// (thiscall, `ret 0x8`). The second index is read first.
int ENISOverlayMessage_MakeEvent_LuaBinding(void* state) {
    if (::nfs::lua::ValueStack::Count(static_cast<const ::nfs::lua::ValueStack*>(state)) != 2) {
        return 0;
    }
    unsigned char* const record = EventArena::ReserveRecord(0x10);
    if (record == nullptr) {
        return 0;
    }

    void* const second = ReadEventPayload(state, 2);
    void* const first = ReadEventPayload(state, 1);

    ::nfs::CodeAt<void NFS_THISCALL(void*, void*, void*)>(0x00623060u)(
        record, first, second);
    return 0;
}

// ---------------------------------------------------------------------------
// 0x0062E740 -- one userdata and six numbers.
int MakeRecord_62e740(void* state) {
    if (::nfs::lua::ValueStack::Count(static_cast<const ::nfs::lua::ValueStack*>(state)) != 7) {
        return 0;
    }
    unsigned char* const record = EventArena::ReserveRecord(0x30);
    if (record == nullptr) {
        return 0;
    }

    const float seventh = Number(state, 7);
    const float sixth = Number(state, 6);
    const float fifth = Number(state, 5);
    const float fourth = Number(state, 4);
    const float third = Number(state, 3);
    const float second = Number(state, 2);
    void* const first = ReadEventPayload(state, 1);

    At<unsigned>(record, 0x00) = NFS_AT_INT(rdata_008A7000, __builtin_offsetof(::nfs::copy::Rdata_008A7000, field_10));
    At<unsigned>(record, 0x04) = 0x30;
    At<void*>(record, 0x08) = first;
    At<float>(record, 0x0c) = second;
    At<float>(record, 0x10) = third;
    At<float>(record, 0x14) = fourth;
    At<float>(record, 0x18) = fifth;
    At<float>(record, 0x1c) = sixth;
    At<float>(record, 0x20) = seventh;
    return 0;
}

// ---------------------------------------------------------------------------
// 0x0062EB10 -- one number, handed to the constructor at 0x00623500
// (thiscall, `ret 0x4`). The float goes over as the four bytes the original
// pushes, so the argument is a float rather than a word.
int MakeRecord_62eb10(void* state) {
    if (::nfs::lua::ValueStack::Count(static_cast<const ::nfs::lua::ValueStack*>(state)) != 1) {
        return 0;
    }
    unsigned char* const record = EventArena::ReserveRecord(0x10);
    if (record == nullptr) {
        return 0;
    }

    const float first = Number(state, 1);

    ::nfs::CodeAt<void NFS_THISCALL(void*, float)>(0x00623500u)(record,
                                                                   first);
    return 0;
}

// ---------------------------------------------------------------------------
// 0x0062EE20 -- six numbers, the fourth of them truncated, handed to the
// constructor at 0x006236C0 (thiscall, `ret 0x18`).
int ENISVisualLook_MakeEvent_LuaBinding(void* state) {
    return VisualLookEvent::FromLua(static_cast<::nfs::lua::ValueStack*>(state));
}

// ---------------------------------------------------------------------------
// 0x0062FD80 -- three userdata, each of them a name, each hashed. The two
// globals are read after the last hash, which is where the original reads
// them.
int MakeRecord_62fd80(void* state) {
    if (::nfs::lua::ValueStack::Count(static_cast<const ::nfs::lua::ValueStack*>(state)) != 3) {
        return 0;
    }
    unsigned char* const record = EventArena::ReserveRecord(0x20);
    if (record == nullptr) {
        return 0;
    }

    const unsigned third = Hash(ReadEventPayload(state, 3));
    const unsigned second = Hash(ReadEventPayload(state, 2));
    const unsigned first = Hash(ReadEventPayload(state, 1));
    const unsigned tail = EventScratch::Word(EventScratch::Slot::SequencerSlot);
    const unsigned owner = EventScratch::Word(EventScratch::Slot::SequencerOwnerWord);

    At<unsigned>(record, 0x04) = 0x20;
    At<unsigned>(record, 0x00) = NFS_AT_INT(rdata_008A71EC, __builtin_offsetof(::nfs::copy::Rdata_008A71EC, field_18));
    At<unsigned>(record, 0x08) = first;
    At<unsigned>(record, 0x0c) = second;
    At<unsigned>(record, 0x10) = third;
    At<unsigned>(record, 0x14) = owner;
    At<unsigned>(record, 0x18) = tail;
    return 0;
}

// ---------------------------------------------------------------------------
// 0x006306E0 -- one name, hashed, and the same pair of globals.
int MakeRecord_6306e0(void* state) {
    if (::nfs::lua::ValueStack::Count(static_cast<const ::nfs::lua::ValueStack*>(state)) != 1) {
        return 0;
    }
    unsigned char* const record = EventArena::ReserveRecord(0x20);
    if (record == nullptr) {
        return 0;
    }

    const unsigned first = Hash(ReadEventPayload(state, 1));
    const unsigned tail = EventScratch::Word(EventScratch::Slot::SequencerSlot);
    const unsigned owner = EventScratch::Word(EventScratch::Slot::SequencerOwnerWord);

    At<unsigned>(record, 0x04) = 0x20;
    At<unsigned>(record, 0x00) = NFS_AT_INT(rdata_008A7380, __builtin_offsetof(::nfs::copy::Rdata_008A7380, field_10));
    At<unsigned>(record, 0x08) = first;
    At<unsigned>(record, 0x0c) = owner;
    At<unsigned>(record, 0x10) = tail;
    return 0;
}

// ---------------------------------------------------------------------------
// 0x0063A290 -- one whole number, handed to the constructor at 0x0063A140
// (thiscall, `ret 0x8`) together with a global. The global is read before the
// Lua call here, unlike the two above.
int MakeRecord_63a290(void* state) {
    if (::nfs::lua::ValueStack::Count(static_cast<const ::nfs::lua::ValueStack*>(state)) != 1) {
        return 0;
    }
    unsigned char* const record = EventArena::ReserveRecord(0x10);
    if (record == nullptr) {
        return 0;
    }

    const unsigned owner = EventScratch::Word(EventScratch::Slot::SourceKey);
    const int first = ::nfs::math::IntegerConversion::ToInt32(Number(state, 1));

    ::nfs::CodeAt<void NFS_THISCALL(void*, int, unsigned)>(0x0063a140u)(
        record, first, owner);
    return 0;
}

}  // namespace nfs::message

NFS_BIND_CODE(0x0062a590, nfs::message::MakeRecord_62a590);
NFS_DIAGNOSTIC_CODE(0x0062a590, nfs::message::MakeRecord_62a590);
NFS_BIND_CODE(0x0062be40, nfs::message::MakeRecord_62be40);
NFS_DIAGNOSTIC_CODE(0x0062be40, nfs::message::MakeRecord_62be40);
NFS_BIND_CODE(0x0062cc00, nfs::message::MakeRandomTriggerFromLua);
NFS_DIAGNOSTIC_CODE(0x0062cc00, nfs::message::MakeRandomTriggerFromLua);
NFS_BIND_CODE(0x0062cd40, nfs::message::EFireTriggerSpeedCondition_MakeEvent_LuaBinding);
NFS_DIAGNOSTIC_CODE(0x0062cd40, nfs::message::EFireTriggerSpeedCondition_MakeEvent_LuaBinding);
NFS_BIND_CODE(0x0062e550, nfs::message::ENISOverlayMessage_MakeEvent_LuaBinding);
NFS_DIAGNOSTIC_CODE(0x0062e550, nfs::message::ENISOverlayMessage_MakeEvent_LuaBinding);
NFS_BIND_CODE(0x0062e740, nfs::message::MakeRecord_62e740);
NFS_DIAGNOSTIC_CODE(0x0062e740, nfs::message::MakeRecord_62e740);
NFS_BIND_CODE(0x0062eb10, nfs::message::MakeRecord_62eb10);
NFS_DIAGNOSTIC_CODE(0x0062eb10, nfs::message::MakeRecord_62eb10);
NFS_BIND_CODE(0x0062ee20, nfs::message::ENISVisualLook_MakeEvent_LuaBinding);
NFS_DIAGNOSTIC_CODE(0x0062ee20, nfs::message::ENISVisualLook_MakeEvent_LuaBinding);
NFS_BIND_CODE(0x0062fd80, nfs::message::MakeRecord_62fd80);
NFS_DIAGNOSTIC_CODE(0x0062fd80, nfs::message::MakeRecord_62fd80);
NFS_BIND_CODE(0x006306e0, nfs::message::MakeRecord_6306e0);
NFS_DIAGNOSTIC_CODE(0x006306e0, nfs::message::MakeRecord_6306e0);
NFS_BIND_CODE(0x0063a290, nfs::message::MakeRecord_63a290);
NFS_DIAGNOSTIC_CODE(0x0063a290, nfs::message::MakeRecord_63a290);
