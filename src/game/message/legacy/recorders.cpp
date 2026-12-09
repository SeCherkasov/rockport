#include "game/audio/speech/current_sound_ai.h"
#include "game/message/events/arena_storage.h"
#include "game/message/events/vector_event.h"
#include "game/message/events/event_scratch.h"
#include "core/original_data/location.h"
#include "game/lua/values/scalar_text_conversion.h"
#include "game/lua/state/value_stack.h"
#include "game/message/events/arena.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/preserve.h"
#include "core/hash.h"
#include "game/message/legacy/class_008a6a0c.h"
#include "game/message/original_data/objects.h"
#include "core/original_data/shared/objects.h"

using nfs::message::EventScratch;

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs {
unsigned HashString(const char* text);
}  // namespace nfs



// The 0x0062A000-0x0062F000 recorders: one function per message shape, each
// appending a fixed-size entry to the arena whose cursor lives at 0x00920390.
//
// They all open the same way. The cursor is read, the size of the entry is
// added to it, the sum is stored back, and only then is the old value tested
// against zero. The arena is therefore left overrun when it is already
// exhausted -- the cursor keeps climbing past the end and the entry is simply
// not written. That order is the original's and is kept: a cursor that stops
// advancing would change what the next recorder sees.
//
// An entry begins with two words -- a vtable at +0 and its own size at +4 --
// and the payload follows. The payload is copied out of the message the
// caller hands in, out of the globals at 0x0091F170..0x0091F1C4, or out of the
// message's parameter list through the game's own accessors; several of the
// functions publish a copy of one field to a global of their own besides.
//
// Two families sit here, and they differ in what they answer with. The ones
// reached from the tables at 0x008F5F40 and 0x008F6084 leave eax as it fell
// out of the work and are void. The ones behind the tables at 0x008F6458 and
// upwards guard themselves with a parameter count and end in `xor eax,eax` on
// every path: those return int, and always zero.




namespace nfs::message {
unsigned* SmackableParams_TypeName(unsigned* out);
}  // namespace nfs::message

namespace nfs::straight {
void* NFS_THISCALL StoreFourteen_6216a0(void* self,
                                        unsigned v0, unsigned v1, unsigned v2,
                                        unsigned v3, unsigned v4, unsigned v5,
                                        unsigned v6, unsigned v7, unsigned v8,
                                        unsigned v9, unsigned v10,
                                        unsigned v11, unsigned v12,
                                        unsigned v13);
}  // namespace nfs::straight

namespace nfs::message {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// The two-word header, written after the payload wherever the original writes
// it after the payload -- which is everywhere except 0x0062BA50.
void WriteHeader(void* entry, unsigned vtable, unsigned size) {
    At<unsigned>(entry, 0x4) = size;
    At<unsigned>(entry, 0x0) = vtable;
}

// 0x0062D390 and 0x0062D3D0 write the same entry from the same two globals;
// only the guard in front of them differs.
void FillTwoGlobals(void* entry, unsigned vtable) {
    const unsigned second = EventScratch::Word(EventScratch::Slot::AuxiliaryKey);
    const unsigned first = EventScratch::Word(EventScratch::Slot::SourceKey);
    WriteHeader(entry, vtable, 0x10);
    At<unsigned>(entry, 0x8) = first;
    At<unsigned>(entry, 0xc) = second;
}

// 0x0062BA50 copies a block whose length it only learns at run time. The
// original does `rep movsd` and then `rep movsb` over the remainder, which
// writes the same bytes as one `rep movsb` over the whole length. It is the
// instruction itself here because a loop would be turned into a call to
// memcpy under -O3 and the original makes no call there.
void CopyBytes(void* destination, const void* source, unsigned count) {
    void* to = destination;
    const void* from = source;
    unsigned left = count;
    __asm__ volatile("rep movsb"
                     : "+D"(to), "+S"(from), "+c"(left)
                     :
                     : "memory");
}

}  // namespace

// ---------------------------------------------------------------------------
// The plain recorders. One message in, one entry out, nothing given back.
// ---------------------------------------------------------------------------

// Two words lifted out of the message unchanged.
template <auto Vtable>
void RecordTwoWords(void* message) {
    void* const entry = EventArena::ReserveRecord(0x10);
    if (entry == nullptr) {
        return;
    }
    const unsigned second = At<unsigned>(message, 0x8);
    const unsigned first = At<unsigned>(message, 0x4);
    WriteHeader(entry, Vtable.Address(), 0x10);
    At<unsigned>(entry, 0x8) = first;
    At<unsigned>(entry, 0xc) = second;
}

// One word out of the message and one out of a global. The global is read
// first, as the original reads it first.
template <auto Vtable, auto Address>
void RecordWordAndGlobal(void* message) {
    void* const entry = EventArena::ReserveRecord(0x10);
    if (entry == nullptr) {
        return;
    }
    const unsigned global = Global<unsigned>(Address.Address());
    const unsigned first = At<unsigned>(message, 0x4);
    WriteHeader(entry, Vtable.Address(), 0x10);
    At<unsigned>(entry, 0x8) = first;
    At<unsigned>(entry, 0xc) = global;
}

// 0x0062A430. The vtable is planted before the flag is looked at, and the
// flag decides only whether the object's own size at +4 is added to the
// counter at 0x00920394. Nothing is freed here; the counter is the accounting
// this arena keeps instead. `this` comes back in eax, as a deleting
// destructor's does.
void* NFS_THISCALL Release_62a430(void* self, int flags) {
    At<unsigned>(self, 0x0) = NFS_AT(rdata_008A66F8);
    if ((flags & 1) != 0) {
        Global<unsigned>(::nfs::message::EventArenaRetirementAddress()) += At<unsigned>(self, 0x4);
    }
    return self;
}

// 0x0062A520. Three floats and three words out of the message, a word out of
// 0x0091F1B8 and a word out of 0x0091F1B0.
void EAccelerate_MakeEvent_Callback(void* message) {
    void* const entry = EventArena::ReserveRecord(0x30);
    if (entry == nullptr) {
        return;
    }
    const unsigned tail = EventScratch::Word(EventScratch::Slot::Trigger);
    const float third = At<float>(message, 0xc);
    const float second = At<float>(message, 0x8);
    const float first = At<float>(message, 0x4);
    const unsigned sixth = At<unsigned>(message, 0x14);
    const unsigned fifth = At<unsigned>(message, 0x10);
    const unsigned marker = EventScratch::Word(EventScratch::Slot::SourceKey);
    const unsigned seventh = At<unsigned>(message, 0x18);

    At<float>(entry, 0x8) = first;
    At<unsigned>(entry, 0x1c) = seventh;
    At<float>(entry, 0xc) = second;
    At<unsigned>(entry, 0x20) = marker;
    At<float>(entry, 0x10) = third;
    At<unsigned>(entry, 0x14) = fifth;
    At<unsigned>(entry, 0x18) = sixth;
    WriteHeader(entry, NFS_AT(rdata_008A6708, __builtin_offsetof(::nfs::copy::Rdata_008A6708, field_0C)), 0x30);
    At<unsigned>(entry, 0x24) = tail;
}

// 0x0062A9B0. Four fields of the object, all of which must agree before the
// answer is one: a count above zero, a signed field that is not negative, a
// flag byte that is set, and a pointer that is not null.
int NFS_THISCALL IsReady_62a9b0(void* self) {
    if (At<int>(self, 0x26c) <= 0) {
        return 0;
    }
    if (At<int>(self, 0x268) < 0) {
        return 0;
    }
    if (At<unsigned char>(self, 0x280) == 0) {
        return 0;
    }
    if (At<unsigned>(self, 0x270) == 0) {
        return 0;
    }
    return 1;
}

// 0x0062AF90. Two floats out of the message, then the four words at
// 0x0091F170 laid down whole at +0x10.
void EBreakerStopCops_MakeEvent_Callback(void* message) {
    void* const entry = EventArena::ReserveRecord(0x20);
    if (entry == nullptr) {
        return;
    }
    const unsigned basis0 = EventScratch::Word(EventScratch::Slot::PositionX);
    const unsigned basis1 = EventScratch::Word(EventScratch::Slot::PositionY);
    const float second = At<float>(message, 0x8);
    const float first = At<float>(message, 0x4);
    const unsigned basis2 = EventScratch::Word(EventScratch::Slot::PositionZ);
    const unsigned basis3 = EventScratch::Word(EventScratch::Slot::PositionW);

    At<float>(entry, 0x8) = first;
    At<unsigned>(entry, 0x4) = 0x20u;
    At<float>(entry, 0xc) = second;
    At<unsigned>(entry, 0x0) = NFS_AT(rdata_008A68C0, __builtin_offsetof(::nfs::copy::Rdata_008A68C0, field_0C));
    At<unsigned>(entry, 0x10) = basis0;
    At<unsigned>(entry, 0x14) = basis1;
    At<unsigned>(entry, 0x18) = basis2;
    At<unsigned>(entry, 0x1c) = basis3;
}

// 0x0062B430. Two words and a float, the float last in the entry.
void ECinematicMoment_MakeEvent_Callback(void* message) {
    void* const entry = EventArena::ReserveRecord(0x20);
    if (entry == nullptr) {
        return;
    }
    const float third = At<float>(message, 0xc);
    const unsigned second = At<unsigned>(message, 0x8);
    const unsigned first = At<unsigned>(message, 0x4);
    At<float>(entry, 0x10) = third;
    WriteHeader(entry, NFS_AT(rdata_008A6948, __builtin_offsetof(::nfs::copy::Rdata_008A6948, field_10)), 0x20);
    At<unsigned>(entry, 0x8) = first;
    At<unsigned>(entry, 0xc) = second;
}

// 0x0062BDA0. Fourteen words handed to 0x006216A0 with the entry as `this`:
// the message's first field, the twelve at 0x0091F170..0x0091F19C, and the
// word at 0x0091F1B8 last. The header of the entry is written by the callee.
void EDynamicRegion_MakeEvent_Callback(void* message) {
    void* const entry = EventArena::ReserveRecord(0x40);
    if (entry == nullptr) {
        return;
    }
    nfs::straight::StoreFourteen_6216a0(entry,
                                        At<unsigned>(message, 0x4),
                                        EventScratch::Word(EventScratch::Slot::PositionX),
                                        EventScratch::Word(EventScratch::Slot::PositionY),
                                        EventScratch::Word(EventScratch::Slot::PositionZ),
                                        EventScratch::Word(EventScratch::Slot::PositionW),
                                        EventScratch::Word(EventScratch::Slot::SecondQuad0),
                                        EventScratch::Word(EventScratch::Slot::SecondQuad1),
                                        EventScratch::Word(EventScratch::Slot::SecondQuad2),
                                        EventScratch::Word(EventScratch::Slot::SecondQuad3),
                                        EventScratch::Word(EventScratch::Slot::ThirdQuad0),
                                        EventScratch::Word(EventScratch::Slot::ThirdQuad1),
                                        EventScratch::Word(EventScratch::Slot::ThirdQuad2),
                                        EventScratch::Word(EventScratch::Slot::ThirdQuad3),
                                        EventScratch::Word(EventScratch::Slot::SourceKey));
}

// 0x0062BF10. A word, a float and a word.
void EEnableAIPhysics_MakeEvent_Callback(void* message) {
    void* const entry = EventArena::ReserveRecord(0x20);
    if (entry == nullptr) {
        return;
    }
    const unsigned third = At<unsigned>(message, 0xc);
    const float second = At<float>(message, 0x8);
    const unsigned first = At<unsigned>(message, 0x4);
    At<float>(entry, 0xc) = second;
    WriteHeader(entry, NFS_AT(rdata_008A6A94, __builtin_offsetof(::nfs::copy::Rdata_008A6A94, field_10)), 0x20);
    At<unsigned>(entry, 0x8) = first;
    At<unsigned>(entry, 0x10) = third;
}

// 0x0062D390. Nothing is read out of the message at all: the entry is the two
// globals and the header.
void EKillObject_MakeEvent_Callback(void*) {
    void* const entry = EventArena::ReserveRecord(0x10);
    if (entry == nullptr) {
        return;
    }
    FillTwoGlobals(entry, NFS_AT(rdata_008A6DAC, __builtin_offsetof(::nfs::copy::Rdata_008A6DAC, field_0C)));
}

// 0x0062D7B0. A word and a float.
void EMissShift_MakeEvent_Callback(void* message) {
    void* const entry = EventArena::ReserveRecord(0x10);
    if (entry == nullptr) {
        return;
    }
    const float second = At<float>(message, 0x8);
    const unsigned first = At<unsigned>(message, 0x4);
    At<float>(entry, 0xc) = second;
    WriteHeader(entry, NFS_AT(rdata_008A6E1C, __builtin_offsetof(::nfs::copy::Rdata_008A6E1C, field_0C)), 0x10);
    At<unsigned>(entry, 0x8) = first;
}

// 0x0062D8A0. Fifteen words handed to 0x006227D0 with the entry as `this`:
// the twelve at 0x0091F170..0x0091F19C, the one at 0x0091F1B8, and the
// message's first two fields last. The callee writes the header.
void EMomentStrm_MakeEvent_Callback(void* message) {
    void* const entry = EventArena::ReserveRecord(0x50);
    if (entry == nullptr) {
        return;
    }
    static_cast<::nfs::message::VectorEvent*>(entry)->Initialize({{
                                   EventScratch::Word(EventScratch::Slot::PositionX),
                                   EventScratch::Word(EventScratch::Slot::PositionY),
                                   EventScratch::Word(EventScratch::Slot::PositionZ),
                                   EventScratch::Word(EventScratch::Slot::PositionW),
                                   EventScratch::Word(EventScratch::Slot::SecondQuad0),
                                   EventScratch::Word(EventScratch::Slot::SecondQuad1),
                                   EventScratch::Word(EventScratch::Slot::SecondQuad2),
                                   EventScratch::Word(EventScratch::Slot::SecondQuad3),
                                   EventScratch::Word(EventScratch::Slot::ThirdQuad0),
                                   EventScratch::Word(EventScratch::Slot::ThirdQuad1),
                                   EventScratch::Word(EventScratch::Slot::ThirdQuad2),
                                   EventScratch::Word(EventScratch::Slot::ThirdQuad3),
                                   EventScratch::Word(EventScratch::Slot::SourceKey),
                                   At<unsigned>(message, 0x4),
                                   At<unsigned>(message, 0x8)}});
}

// 0x0062DD40. A float and the marker at 0x0091F1B8.
void ENISDetach_MakeEvent_Callback(void* message) {
    void* const entry = EventArena::ReserveRecord(0x10);
    if (entry == nullptr) {
        return;
    }
    const unsigned marker = EventScratch::Word(EventScratch::Slot::SourceKey);
    const float value = At<float>(message, 0x4);
    At<unsigned>(entry, 0x4) = 0x10u;
    At<float>(entry, 0x8) = value;
    At<unsigned>(entry, 0x0) = NFS_AT(rdata_008A6F18, __builtin_offsetof(::nfs::copy::Rdata_008A6F18, field_10));
    At<unsigned>(entry, 0xc) = marker;
}

// ---------------------------------------------------------------------------
// 0x0062B370 and 0x0062D290: not recorders, but the two ends of one object's
// life, and they sit in the same block.
// ---------------------------------------------------------------------------

// 0x0062B370. The head is the cached "SmackableParams" id at 0x00620FF0, which
// writes the vtable word at +0; then the tag, a back pointer to the object
// itself, sixty-four bytes copied out of the caller's block, and three loose
// arguments. The copy is written out because a loop would become memcpy.
void* NFS_THISCALL Construct_62b370(void* self, void* payload,
                                    unsigned char first, unsigned second,
                                    unsigned char third) {
    nfs::message::SmackableParams_TypeName(static_cast<unsigned*>(self));
    At<unsigned>(self, 0x4) = 0xa6b47facu;
    At<void*>(self, 0x8) = self;

    unsigned* const out = &At<unsigned>(self, 0x10);
    const unsigned* const in = static_cast<const unsigned*>(payload);
    out[0x0] = in[0x0];  out[0x1] = in[0x1];  out[0x2] = in[0x2];
    out[0x3] = in[0x3];  out[0x4] = in[0x4];  out[0x5] = in[0x5];
    out[0x6] = in[0x6];  out[0x7] = in[0x7];  out[0x8] = in[0x8];
    out[0x9] = in[0x9];  out[0xa] = in[0xa];  out[0xb] = in[0xb];
    out[0xc] = in[0xc];  out[0xd] = in[0xd];  out[0xe] = in[0xe];
    out[0xf] = in[0xf];

    At<unsigned char>(self, 0x50) = first;
    At<unsigned>(self, 0x54) = second;
    At<unsigned char>(self, 0x58) = third;
    return self;
}

// 0x0062D290. The derived vtable goes on, the object at 0x00993CC8 is told
// about it if there is one, and the base vtable goes back -- a destructor
// body, which is why the vtable is written twice.
//
// Its one caller, 0x00638C60, calls it as its own first instruction and then
// reads `this` out of ecx (`mov eax,[ecx+4]`), because the original writes ecx
// nowhere. The thunk below keeps ecx across our body.
void NFS_THISCALL Reset_62d290Body(void* self) {
    At<unsigned>(self, 0x0) = NFS_AT(rdata_008A6D78, __builtin_offsetof(::nfs::copy::Rdata_008A6D78, field_10));
    void* const listener = Global<void*>(NFS_ADDR(::nfs::audio::CurrentSoundAI()));
    if (listener != nullptr) {
        At<unsigned>(listener, 0x138) = 2u;
    }
    At<unsigned>(self, 0x0) = NFS_AT(rdata_008A66F8);
}

NFS_KEEP_ECX_THISCALL_R(0, void, Reset_62d290, (void*), Reset_62d290Body)

// ---------------------------------------------------------------------------
// 0x0062BA50 and 0x0062BB00: the one entry whose payload is not fixed.
// ---------------------------------------------------------------------------

// 0x0062BA50. Header first this time, before the source is even looked at. A
// null source leaves the payload empty; otherwise the block's own length --
// the word at +8 of the block -- decides how much is copied into the arena and
// by how much the cursor moves, and those two are not the same number: the
// copy is the exact length, the cursor moves by that length rounded up to
// sixteen. The entry's size at +4 grows by the rounded amount, not the exact
// one.
void* NFS_THISCALL RecordBlob_62ba50(void* self, void* source, unsigned tag) {
    auto* const obj = static_cast<::nfs::message::Class_008A6A0C*>(self);
    obj->field_4 = 0x10u;
    obj->field_0 = NFS_AT(rdata_008A69F8, __builtin_offsetof(::nfs::copy::Rdata_008A69F8, field_14));
    if (source == nullptr) {
        At<unsigned>(self, 0x8) = 0;
        obj->field_c = tag;
        return self;
    }

    const unsigned length = At<unsigned>(source, 0x8);
    void* const destination =
        reinterpret_cast<void*>(Global<unsigned>(::nfs::message::EventArenaCursorAddress()));
    CopyBytes(destination, source, length);

    const unsigned rounded = (length + 0xf) & ~0xfu;
    obj->field_4 = 0x10u + rounded;
    At<void*>(self, 0x8) = destination;
    Global<unsigned>(::nfs::message::EventArenaCursorAddress()) += rounded;
    obj->field_c = tag;
    return self;
}

// 0x0062BB00. Reserves the sixteen-byte head of the entry and lets 0x0062BA50
// -- ours, so it is called by name -- append the block the message points at.
void EDeliverMessage_MakeEvent_Callback(void* message) {
    void* const entry = EventArena::ReserveRecord(0x10);
    if (entry == nullptr) {
        return;
    }
    RecordBlob_62ba50(entry, At<void*>(message, 0x4),
                      At<unsigned>(message, 0x8));
}

// ---------------------------------------------------------------------------
// The guarded recorders. Each asks 0x00605A50 how many parameters the message
// carries, works only on the count it was written for, and answers zero on
// every path -- including the one where the arena is spent.
// ---------------------------------------------------------------------------

// One parameter, resolved to a pointer by 0x00614D10 and stored as it is.
template <auto Vtable>
int RecordParameterPointer(void* message) {
    if (::nfs::lua::ValueStack::Count(static_cast<const ::nfs::lua::ValueStack*>(message)) != 1) {
        return 0;
    }
    void* const entry = EventArena::ReserveRecord(0x10);
    if (entry == nullptr) {
        return 0;
    }
    void* const value = const_cast<char*>(::nfs::lua::ScalarTextConversion::Text(
        static_cast<::nfs::lua::ValueStack*>(message), 1));
    WriteHeader(entry, Vtable.Address(), 0x10);
    At<void*>(entry, 0x8) = value;
    return 0;
}

// 0x0062AFF0. Two parameters read as floats, the second one first, and the
// four words at 0x0091F170 read before either call and laid down behind them.
int RecordTwoValuesAndBasis_62aff0(void* message) {
    if (::nfs::lua::ValueStack::Count(static_cast<const ::nfs::lua::ValueStack*>(message)) != 2) {
        return 0;
    }
    void* const entry = EventArena::ReserveRecord(0x20);
    if (entry == nullptr) {
        return 0;
    }
    const unsigned basis2 = EventScratch::Word(EventScratch::Slot::PositionZ);
    const unsigned basis3 = EventScratch::Word(EventScratch::Slot::PositionW);
    const unsigned basis0 = EventScratch::Word(EventScratch::Slot::PositionX);
    const unsigned basis1 = EventScratch::Word(EventScratch::Slot::PositionY);

    const float second = static_cast<::nfs::lua::ValueStack*>(message)->Number(2);
    const float first = static_cast<::nfs::lua::ValueStack*>(message)->Number(1);

    At<unsigned>(entry, 0x4) = 0x20u;
    At<unsigned>(entry, 0x0) = NFS_AT(rdata_008A68C0, __builtin_offsetof(::nfs::copy::Rdata_008A68C0, field_0C));
    At<float>(entry, 0xc) = second;
    At<float>(entry, 0x8) = first;
    At<unsigned>(entry, 0x10) = basis0;
    At<unsigned>(entry, 0x14) = basis1;
    At<unsigned>(entry, 0x18) = basis2;
    At<unsigned>(entry, 0x1c) = basis3;
    return 0;
}

// 0x0062D3D0. The same entry as 0x0062D390, written only for a message that
// carries no parameters at all.
int RecordTwoGlobalsIfEmpty_62d3d0(void* message) {
    if (::nfs::lua::ValueStack::Count(static_cast<const ::nfs::lua::ValueStack*>(message)) != 0) {
        return 0;
    }
    void* const entry = EventArena::ReserveRecord(0x10);
    if (entry == nullptr) {
        return 0;
    }
    FillTwoGlobals(entry, NFS_AT(rdata_008A6DAC, __builtin_offsetof(::nfs::copy::Rdata_008A6DAC, field_0C)));
    return 0;
}

// 0x0062DD80. The guarded twin of 0x0062DD40. The marker is read before the
// parameter is fetched, and it is written into the entry before the float.
int RecordValueAndGlobal_62dd80(void* message) {
    if (::nfs::lua::ValueStack::Count(static_cast<const ::nfs::lua::ValueStack*>(message)) != 1) {
        return 0;
    }
    void* const entry = EventArena::ReserveRecord(0x10);
    if (entry == nullptr) {
        return 0;
    }
    const unsigned marker = EventScratch::Word(EventScratch::Slot::SourceKey);
    const float value = static_cast<::nfs::lua::ValueStack*>(message)->Number(1);
    At<unsigned>(entry, 0xc) = marker;
    At<float>(entry, 0x8) = value;
    At<unsigned>(entry, 0x4) = 0x10u;
    At<unsigned>(entry, 0x0) = NFS_AT(rdata_008A6F18, __builtin_offsetof(::nfs::copy::Rdata_008A6F18, field_10));
    return 0;
}

// 0x0062DEF0. One parameter as a float and nothing else.
int RecordValue_62def0(void* message) {
    if (::nfs::lua::ValueStack::Count(static_cast<const ::nfs::lua::ValueStack*>(message)) != 1) {
        return 0;
    }
    void* const entry = EventArena::ReserveRecord(0x10);
    if (entry == nullptr) {
        return 0;
    }
    At<float>(entry, 0x8) = static_cast<::nfs::lua::ValueStack*>(message)->Number(1);
    At<unsigned>(entry, 0x4) = 0x10u;
    At<unsigned>(entry, 0x0) = NFS_AT(rdata_008A6F44, __builtin_offsetof(::nfs::copy::Rdata_008A6F44, field_0C));
    return 0;
}

// 0x0062E430. Four parameters as floats, fetched from the last to the first
// and laid down in order.
int RecordFourValues_62e430(void* message) {
    if (::nfs::lua::ValueStack::Count(static_cast<const ::nfs::lua::ValueStack*>(message)) != 4) {
        return 0;
    }
    void* const entry = EventArena::ReserveRecord(0x20);
    if (entry == nullptr) {
        return 0;
    }
    const float fourth = static_cast<::nfs::lua::ValueStack*>(message)->Number(4);
    const float third = static_cast<::nfs::lua::ValueStack*>(message)->Number(3);
    const float second = static_cast<::nfs::lua::ValueStack*>(message)->Number(2);
    const float first = static_cast<::nfs::lua::ValueStack*>(message)->Number(1);

    At<float>(entry, 0x8) = first;
    At<unsigned>(entry, 0x4) = 0x20u;
    At<unsigned>(entry, 0x0) = NFS_AT(rdata_008A6FB8, __builtin_offsetof(::nfs::copy::Rdata_008A6FB8, field_0C));
    At<float>(entry, 0xc) = second;
    At<float>(entry, 0x10) = third;
    At<float>(entry, 0x14) = fourth;
    return 0;
}


// The recorders that do not fill the entry themselves. Eleven of them, and the
// guard, the arena and the sixteen bytes are the file's own; what is different
// is that the payload is none of this function's business. The entry is handed
// to a constructor belonging to its class -- ecx is the entry, the parameter
// is the only argument -- and vtable, size and fields are all written there.
//
// The two halves differ only in how the parameter is read. Six take it as a
// word through 0x00614D10, which is still the game's. Five read it as a number
// and cut it to a whole one: 0x0060B060 is ours and so is the _ftol behind it,
// and the original keeps only the low half of the edx:eax that answers.
//
// The exception frames are not reproduced. Their one job is to give the
// sixteen bytes back on a throw this build cannot produce, and the arena has
// no way to take them back in any case.

// A parameter read as a word.
template <unsigned Construct>
int RecordThroughConstructor(void* message) {
    if (::nfs::lua::ValueStack::Count(static_cast<const ::nfs::lua::ValueStack*>(message)) != 1) {
        return 0;
    }
    void* const entry = EventArena::ReserveRecord(0x10);
    if (entry == nullptr) {
        return 0;
    }
    using Build = void NFS_THISCALL(void* entry, unsigned value);
    const unsigned value = reinterpret_cast<unsigned>(
        ::nfs::lua::ScalarTextConversion::Text(
            static_cast<::nfs::lua::ValueStack*>(message), 1));
    CodeAt<Build>(Construct)(entry, value);
    return 0;
}

// The same, for a parameter read as a number.
template <unsigned Construct>
int RecordValueThroughConstructor(void* message) {
    if (::nfs::lua::ValueStack::Count(static_cast<const ::nfs::lua::ValueStack*>(message)) != 1) {
        return 0;
    }
    void* const entry = EventArena::ReserveRecord(0x10);
    if (entry == nullptr) {
        return 0;
    }
    using Build = void NFS_THISCALL(void* entry, unsigned value);
    const long long whole =
        static_cast<long long>(static_cast<::nfs::lua::ValueStack*>(message)->Number(1));
    CodeAt<Build>(Construct)(entry, static_cast<unsigned>(whole));
    return 0;
}

// Through the address rather than by name: the original makes a plain
// `call` here, and the call has to land on whatever stands at that
// address -- our body today, a neighbouring plugin's patch tomorrow.
using HashStringFn = decltype(::nfs::HashString);

// 0x0062B5F0, 0x0062CFD0 and 0x00631D00. The guarded twin of
// RecordWordAndGlobal, and the parameter does not go into the entry as it
// comes: what 0x00614D10 hands back is a name, and what lands at +0x8 is its
// hash. 0x005CC240 is one of the copies of that hash and is ours -- it goes by
// name, because through the address the call would meet our own jump and come
// back here.
//
// The global is read after the name has been hashed and before any of the
// entry is written, which is where the original reads it. 0x00631D00 sits
// outside the 0x0062A000-0x0062F000 run the rest of this file covers; the
// shape is the same to the byte.
template <auto Vtable, auto Address>
int RecordHashedNameAndGlobal(void* message) {
    if (::nfs::lua::ValueStack::Count(static_cast<const ::nfs::lua::ValueStack*>(message)) != 1) {
        return 0;
    }
    void* const entry = EventArena::ReserveRecord(0x10);
    if (entry == nullptr) {
        return 0;
    }
    const unsigned name =
        ::nfs::Named<HashStringFn>(&::nfs::HashString)(
            ::nfs::lua::ScalarTextConversion::Text(
                static_cast<::nfs::lua::ValueStack*>(message), 1));
    const unsigned global = Global<unsigned>(Address.Address());
    WriteHeader(entry, Vtable.Address(), 0x10);
    At<unsigned>(entry, 0x8) = name;
    At<unsigned>(entry, 0xc) = global;
    return 0;
}

}  // namespace nfs::message

NFS_BIND_CODE(0x0062a430, nfs::message::Release_62a430);
NFS_DIAGNOSTIC_CODE(0x0062a430, nfs::message::Release_62a430);
NFS_BIND_CODE(0x0062a520, nfs::message::EAccelerate_MakeEvent_Callback);
NFS_DIAGNOSTIC_CODE(0x0062a520, nfs::message::EAccelerate_MakeEvent_Callback);
NFS_BIND_CODE(0x0062a9b0, nfs::message::IsReady_62a9b0);
NFS_DIAGNOSTIC_CODE(0x0062a9b0, nfs::message::IsReady_62a9b0);
NFS_BIND_CODE(0x0062ace0, nfs::message::RecordTwoWords<NFS_COPY_LOCATION(rdata_008A6834, 0x10)>);
NFS_DIAGNOSTIC_CODE(0x0062ace0, nfs::message::RecordTwoWords<NFS_COPY_LOCATION(rdata_008A6834, 0x10)>);
NFS_BIND_CODE(0x0062af90, nfs::message::EBreakerStopCops_MakeEvent_Callback);
NFS_DIAGNOSTIC_CODE(0x0062af90, nfs::message::EBreakerStopCops_MakeEvent_Callback);
NFS_BIND_CODE(0x0062aff0, nfs::message::RecordTwoValuesAndBasis_62aff0);
NFS_DIAGNOSTIC_CODE(0x0062aff0, nfs::message::RecordTwoValuesAndBasis_62aff0);
NFS_BIND_CODE(0x0062b370, nfs::message::Construct_62b370);
NFS_DIAGNOSTIC_CODE(0x0062b370, nfs::message::Construct_62b370);
NFS_BIND_CODE(0x0062b3f0, nfs::message::RecordTwoWords<NFS_COPY_LOCATION(rdata_008A6930, 0x10)>);
NFS_DIAGNOSTIC_CODE(0x0062b3f0, nfs::message::RecordTwoWords<NFS_COPY_LOCATION(rdata_008A6930, 0x10)>);
NFS_BIND_CODE(0x0062b430, nfs::message::ECinematicMoment_MakeEvent_Callback);
NFS_DIAGNOSTIC_CODE(0x0062b430, nfs::message::ECinematicMoment_MakeEvent_Callback);
NFS_BIND_CODE(0x0062b5b0, nfs::message::RecordWordAndGlobal<NFS_COPY_LOCATION(rdata_008A69AC, 0x14), ::nfs::message::EventScratchLocation<EventScratch::Slot::SourceKey>{}>);
NFS_DIAGNOSTIC_CODE(0x0062b5b0, nfs::message::RecordWordAndGlobal<NFS_COPY_LOCATION(rdata_008A69AC, 0x14), ::nfs::message::EventScratchLocation<EventScratch::Slot::SourceKey>{}>);
NFS_BIND_CODE(0x0062ba50, nfs::message::RecordBlob_62ba50);
NFS_DIAGNOSTIC_CODE(0x0062ba50, nfs::message::RecordBlob_62ba50);
NFS_BIND_CODE(0x0062bb00, nfs::message::EDeliverMessage_MakeEvent_Callback);
NFS_DIAGNOSTIC_CODE(0x0062bb00, nfs::message::EDeliverMessage_MakeEvent_Callback);
NFS_BIND_CODE(0x0062bc80, nfs::message::RecordParameterPointer<NFS_COPY_LOCATION(rdata_008A6A44, 0x18)>);
NFS_DIAGNOSTIC_CODE(0x0062bc80, nfs::message::RecordParameterPointer<NFS_COPY_LOCATION(rdata_008A6A44, 0x18)>);
NFS_BIND_CODE(0x0062bda0, nfs::message::EDynamicRegion_MakeEvent_Callback);
NFS_DIAGNOSTIC_CODE(0x0062bda0, nfs::message::EDynamicRegion_MakeEvent_Callback);
NFS_BIND_CODE(0x0062bf10, nfs::message::EEnableAIPhysics_MakeEvent_Callback);
NFS_DIAGNOSTIC_CODE(0x0062bf10, nfs::message::EEnableAIPhysics_MakeEvent_Callback);
NFS_BIND_CODE(0x0062bf80, nfs::message::RecordTwoWords<NFS_COPY_LOCATION(rdata_008A6AAC, 0x14)>);
NFS_DIAGNOSTIC_CODE(0x0062bf80, nfs::message::RecordTwoWords<NFS_COPY_LOCATION(rdata_008A6AAC, 0x14)>);
NFS_BIND_CODE(0x0062c030, nfs::message::RecordWordAndGlobal<NFS_COPY_LOCATION(rdata_008A6AC8, 0x18), ::nfs::message::EventScratchLocation<EventScratch::Slot::SourceKey>{}>);
NFS_DIAGNOSTIC_CODE(0x0062c030, nfs::message::RecordWordAndGlobal<NFS_COPY_LOCATION(rdata_008A6AC8, 0x18), ::nfs::message::EventScratchLocation<EventScratch::Slot::SourceKey>{}>);
NFS_BIND_CODE(0x0062c130, nfs::message::RecordParameterPointer<NFS_COPY_LOCATION(rdata_008A6AE8, 0x10)>);
NFS_DIAGNOSTIC_CODE(0x0062c130, nfs::message::RecordParameterPointer<NFS_COPY_LOCATION(rdata_008A6AE8, 0x10)>);
NFS_BIND_CODE(0x0062c180, nfs::message::RecordWordAndGlobal<NFS_COPY_LOCATION(rdata_008A6B00, 0x10), ::nfs::message::EventScratchLocation<EventScratch::Slot::SourceKey>{}>);
NFS_DIAGNOSTIC_CODE(0x0062c180, nfs::message::RecordWordAndGlobal<NFS_COPY_LOCATION(rdata_008A6B00, 0x10), ::nfs::message::EventScratchLocation<EventScratch::Slot::SourceKey>{}>);
NFS_BIND_CODE(0x0062c580, nfs::message::RecordParameterPointer<NFS_COPY_LOCATION(rdata_008A6B64, 0xc)>);
NFS_DIAGNOSTIC_CODE(0x0062c580, nfs::message::RecordParameterPointer<NFS_COPY_LOCATION(rdata_008A6B64, 0xc)>);
NFS_BIND_CODE(0x0062c600, nfs::message::RecordParameterPointer<NFS_COPY_LOCATION(rdata_008A6B78, 0x18)>);
NFS_DIAGNOSTIC_CODE(0x0062c600, nfs::message::RecordParameterPointer<NFS_COPY_LOCATION(rdata_008A6B78, 0x18)>);
NFS_BIND_CODE(0x0062cdd0, nfs::message::RecordWordAndGlobal<NFS_COPY_LOCATION(rdata_008A6C90, 0x1c), ::nfs::message::EventScratchLocation<EventScratch::Slot::SourceKey>{}>);
NFS_DIAGNOSTIC_CODE(0x0062cdd0, nfs::message::RecordWordAndGlobal<NFS_COPY_LOCATION(rdata_008A6C90, 0x1c), ::nfs::message::EventScratchLocation<EventScratch::Slot::SourceKey>{}>);
NFS_BIND_CODE(0x0062cf90, nfs::message::RecordWordAndGlobal<NFS_COPY_LOCATION(rdata_008A6D0C, 0xc), ::nfs::message::EventScratchLocation<EventScratch::Slot::AuxiliaryKey>{}>);
NFS_DIAGNOSTIC_CODE(0x0062cf90, nfs::message::RecordWordAndGlobal<NFS_COPY_LOCATION(rdata_008A6D0C, 0xc), ::nfs::message::EventScratchLocation<EventScratch::Slot::AuxiliaryKey>{}>);
NFS_BIND_CODE(0x0062d290, nfs::message::Reset_62d290);
NFS_DIAGNOSTIC_CODE(0x0062d290, nfs::message::Reset_62d290);
NFS_BIND_CODE(0x0062d390, nfs::message::EKillObject_MakeEvent_Callback);
NFS_DIAGNOSTIC_CODE(0x0062d390, nfs::message::EKillObject_MakeEvent_Callback);
NFS_BIND_CODE(0x0062d3d0, nfs::message::RecordTwoGlobalsIfEmpty_62d3d0);
NFS_DIAGNOSTIC_CODE(0x0062d3d0, nfs::message::RecordTwoGlobalsIfEmpty_62d3d0);
NFS_BIND_CODE(0x0062d7b0, nfs::message::EMissShift_MakeEvent_Callback);
NFS_DIAGNOSTIC_CODE(0x0062d7b0, nfs::message::EMissShift_MakeEvent_Callback);
NFS_BIND_CODE(0x0062d8a0, nfs::message::EMomentStrm_MakeEvent_Callback);
NFS_DIAGNOSTIC_CODE(0x0062d8a0, nfs::message::EMomentStrm_MakeEvent_Callback);
NFS_BIND_CODE(0x0062dd40, nfs::message::ENISDetach_MakeEvent_Callback);
NFS_DIAGNOSTIC_CODE(0x0062dd40, nfs::message::ENISDetach_MakeEvent_Callback);
NFS_BIND_CODE(0x0062dd80, nfs::message::RecordValueAndGlobal_62dd80);
NFS_DIAGNOSTIC_CODE(0x0062dd80, nfs::message::RecordValueAndGlobal_62dd80);
NFS_BIND_CODE(0x0062def0, nfs::message::RecordValue_62def0);
NFS_DIAGNOSTIC_CODE(0x0062def0, nfs::message::RecordValue_62def0);
NFS_BIND_CODE(0x0062e430, nfs::message::RecordFourValues_62e430);
NFS_DIAGNOSTIC_CODE(0x0062e430, nfs::message::RecordFourValues_62e430);
NFS_BIND_CODE(0x0062e920, nfs::message::RecordWordAndGlobal<NFS_COPY_LOCATION(rdata_008A7030, 0xc), ::nfs::message::EventScratchLocation<EventScratch::Slot::SourceKey>{}>);
NFS_DIAGNOSTIC_CODE(0x0062e920, nfs::message::RecordWordAndGlobal<NFS_COPY_LOCATION(rdata_008A7030, 0xc), ::nfs::message::EventScratchLocation<EventScratch::Slot::SourceKey>{}>);

NFS_BIND_CODE(0x0062b800, nfs::message::RecordThroughConstructor<0x0062b720u>);
NFS_DIAGNOSTIC_CODE(0x0062b800, nfs::message::RecordThroughConstructor<0x0062b720u>);
NFS_BIND_CODE(0x0062c4c0,
            nfs::message::RecordValueThroughConstructor<0x0062c2d0u>);
NFS_DIAGNOSTIC_CODE(0x0062c4c0,
            nfs::message::RecordValueThroughConstructor<0x0062c2d0u>);
NFS_BIND_CODE(0x0062d150, nfs::message::RecordThroughConstructor<0x0062d060u>);
NFS_DIAGNOSTIC_CODE(0x0062d150, nfs::message::RecordThroughConstructor<0x0062d060u>);
NFS_BIND_CODE(0x0062e040,
            nfs::message::RecordValueThroughConstructor<0x0062df40u>);
NFS_DIAGNOSTIC_CODE(0x0062e040,
            nfs::message::RecordValueThroughConstructor<0x0062df40u>);
NFS_BIND_CODE(0x0062f4d0, nfs::message::RecordThroughConstructor<0x0062f420u>);
NFS_DIAGNOSTIC_CODE(0x0062f4d0, nfs::message::RecordThroughConstructor<0x0062f420u>);

NFS_BIND_CODE(0x0062b5f0,
            nfs::message::RecordHashedNameAndGlobal<NFS_COPY_LOCATION(rdata_008A69AC, 0x14), ::nfs::message::EventScratchLocation<EventScratch::Slot::SourceKey>{}>);
NFS_DIAGNOSTIC_CODE(0x0062b5f0,
            nfs::message::RecordHashedNameAndGlobal<NFS_COPY_LOCATION(rdata_008A69AC, 0x14), ::nfs::message::EventScratchLocation<EventScratch::Slot::SourceKey>{}>);
NFS_BIND_CODE(0x0062cfd0,
            nfs::message::RecordHashedNameAndGlobal<NFS_COPY_LOCATION(rdata_008A6D0C, 0xc), ::nfs::message::EventScratchLocation<EventScratch::Slot::AuxiliaryKey>{}>);
NFS_DIAGNOSTIC_CODE(0x0062cfd0,
            nfs::message::RecordHashedNameAndGlobal<NFS_COPY_LOCATION(rdata_008A6D0C, 0xc), ::nfs::message::EventScratchLocation<EventScratch::Slot::AuxiliaryKey>{}>);
NFS_BIND_CODE(0x00631d00,
            nfs::message::RecordHashedNameAndGlobal<NFS_COPY_LOCATION(rdata_008A75D8, 0x10), ::nfs::message::EventScratchLocation<EventScratch::Slot::AuxiliaryKey>{}>);
NFS_DIAGNOSTIC_CODE(0x00631d00,
            nfs::message::RecordHashedNameAndGlobal<NFS_COPY_LOCATION(rdata_008A75D8, 0x10), ::nfs::message::EventScratchLocation<EventScratch::Slot::AuxiliaryKey>{}>);
NFS_BIND_CODE(0x0062f9c0, nfs::message::RecordThroughConstructor<0x0062f820u>);
NFS_DIAGNOSTIC_CODE(0x0062f9c0, nfs::message::RecordThroughConstructor<0x0062f820u>);
NFS_BIND_CODE(0x00630280, nfs::message::RecordThroughConstructor<0x006245a0u>);
NFS_DIAGNOSTIC_CODE(0x00630280, nfs::message::RecordThroughConstructor<0x006245a0u>);
NFS_BIND_CODE(0x00630f60,
            nfs::message::RecordValueThroughConstructor<0x00624f50u>);
NFS_DIAGNOSTIC_CODE(0x00630f60,
            nfs::message::RecordValueThroughConstructor<0x00624f50u>);
NFS_BIND_CODE(0x00631070,
            nfs::message::RecordValueThroughConstructor<0x00625030u>);
NFS_DIAGNOSTIC_CODE(0x00631070,
            nfs::message::RecordValueThroughConstructor<0x00625030u>);
NFS_BIND_CODE(0x006315d0,
            nfs::message::RecordValueThroughConstructor<0x00631420u>);
NFS_DIAGNOSTIC_CODE(0x006315d0,
            nfs::message::RecordValueThroughConstructor<0x00631420u>);
NFS_BIND_CODE(0x00641d90, nfs::message::RecordThroughConstructor<0x00641c20u>);
NFS_DIAGNOSTIC_CODE(0x00641d90, nfs::message::RecordThroughConstructor<0x00641c20u>);
