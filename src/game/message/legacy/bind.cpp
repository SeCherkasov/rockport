#include "game/message/events/arena_storage.h"
#include "game/lua/values/scalar_text_conversion.h"
#include "game/message/events/event_scratch.h"
#include "game/message/events/fire_event_list.h"
#include "game/lua/state/value_stack.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/message/sequencer/event_sequencer.h"
#include "game/message/original_data/objects.h"
#include "core/original_data/shared/objects.h"

using nfs::message::EventScratch;


// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs {
unsigned HashString(const char* text);
}  // namespace nfs
namespace nfs::init {
void* NFS_THISCALL Construct_62ef00(void* self, const char* name, int enable);
}  // namespace nfs::init
namespace nfs::message {
void* NFS_THISCALL Construct_62e0d0(void* self, const char* name, int hide);
}  // namespace nfs::message
namespace nfs::straight {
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

template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(*static_cast<void**>(object), offset);
}

// The record cursor shared by the event bindings.
constexpr auto kCursor62b180 = [] { return ::nfs::message::EventArenaCursorAddress(); };

// Takes the next record of the given size from the cursor.
unsigned char* Take62b180(unsigned size) {
    unsigned char* const record = Global<unsigned char*>(NFS_LOCATION_ADDRESS(kCursor62b180));
    Global<unsigned char*>(NFS_LOCATION_ADDRESS(kCursor62b180)) = record + size;
    return record;
}

// 0x0060B060: cdecl, two stack words, answers a float loaded from memory.
// 0x0062B890 as below: thiscall, ret 0x10.
using Construct62b890Fn = void* NFS_THISCALL(void* self, const char* text,
                                             float seconds, int first,
                                             int second);

}  // namespace

// 0x0062B990, 178 bytes. Lua binding: with exactly four arguments takes a
// 0x20-byte record and constructs it with 0x0062B890 from the first
// argument as a string, the second as a float (fstp at 0x0062BA03) and
// the third and fourth truncated by _ftol; the arguments are read from
// the fourth down. Answers zero. The SEH frame is not reproduced. cdecl,
// bare ret.
int Bind_62b990(void* state) {
    if (::nfs::lua::ValueStack::Count(static_cast<const ::nfs::lua::ValueStack*>(state)) != 4) {
        return 0;
    }
    unsigned char* const record = Take62b180(0x20);
    if (record == nullptr) {
        return 0;
    }
    const int fourth = static_cast<int>(
        static_cast<::nfs::lua::ValueStack*>(state)->Number(4));
    const int third = static_cast<int>(
        static_cast<::nfs::lua::ValueStack*>(state)->Number(3));
    volatile float second =
        static_cast<::nfs::lua::ValueStack*>(state)->Number(2);
    const char* const first =
        ::nfs::lua::ScalarTextConversion::Text(static_cast<::nfs::lua::ValueStack*>(state), 1);
    ::nfs::CodeAt<Construct62b890Fn>(0x0062b890u)(record, first, second,
                                                  third, fourth);
    return 0;
}

// 0x0062BFC0, 100 bytes. Lua binding: with exactly two arguments takes a
// 0x10-byte record and fills it -- +0x0C the second argument as a string,
// +0x08 the first truncated by _ftol, read in that order, size 0x10,
// vtable 0x008A6AC0. Answers zero. cdecl, bare ret.
int Bind_62bfc0(void* state) {
    if (::nfs::lua::ValueStack::Count(static_cast<const ::nfs::lua::ValueStack*>(state)) != 2) {
        return 0;
    }
    unsigned char* const record = Take62b180(0x10);
    if (record == nullptr) {
        return 0;
    }
    const char* const second =
        ::nfs::lua::ScalarTextConversion::Text(static_cast<::nfs::lua::ValueStack*>(state), 2);
    const int first = static_cast<int>(
        static_cast<::nfs::lua::ValueStack*>(state)->Number(1));
    At<const char*>(record, 0xc) = second;
    At<int>(record, 0x8) = first;
    At<unsigned>(record, 0x4) = 0x10;
    At<unsigned>(record, 0x0) = NFS_AT(rdata_008A6AAC, __builtin_offsetof(::nfs::copy::Rdata_008A6AAC, field_14));
    return 0;
}
namespace {

// 0x00622B60: thiscall, ret 0x10.
using Construct622b60Fn = void* NFS_THISCALL(void* self, int index,
                                             float first, float second,
                                             float third);
// 0x00622C20: thiscall, ret 0x14.
using Construct622c20Fn = void* NFS_THISCALL(void* self, int index,
                                             float first, float second,
                                             float third, float fourth);

}  // namespace

// 0x0062DB80, 178 bytes. Lua binding: with exactly four arguments takes a
// 0x20-byte record and constructs it with 0x00622B60 from the first
// argument truncated by _ftol and the other three as floats (fstp at
// 0x0062DBD1, 0x0062DBE0, 0x0062DBEF); read from the fourth down.
// Answers zero. The SEH frame is not reproduced. cdecl, bare ret.
int Bind_62db80(void* state) {
    if (::nfs::lua::ValueStack::Count(static_cast<const ::nfs::lua::ValueStack*>(state)) != 4) {
        return 0;
    }
    unsigned char* const record = Take62b180(0x20);
    if (record == nullptr) {
        return 0;
    }
    volatile float fourth =
        static_cast<::nfs::lua::ValueStack*>(state)->Number(4);
    volatile float third =
        static_cast<::nfs::lua::ValueStack*>(state)->Number(3);
    volatile float second =
        static_cast<::nfs::lua::ValueStack*>(state)->Number(2);
    const int first = static_cast<int>(
        static_cast<::nfs::lua::ValueStack*>(state)->Number(1));
    ::nfs::CodeAt<Construct622b60Fn>(0x00622b60u)(record, first, second,
                                                  third, fourth);
    return 0;
}

// 0x0062DCB0, 132 bytes. Lua binding: with exactly five arguments takes a
// 0x20-byte record and constructs it with 0x00622C20 from the first
// argument truncated by _ftol and the other four as floats; read from the
// fifth down. Answers zero. cdecl, bare ret.
int Bind_62dcb0(void* state) {
    if (::nfs::lua::ValueStack::Count(static_cast<const ::nfs::lua::ValueStack*>(state)) != 5) {
        return 0;
    }
    unsigned char* const record = Take62b180(0x20);
    if (record == nullptr) {
        return 0;
    }
    volatile float fifth =
        static_cast<::nfs::lua::ValueStack*>(state)->Number(5);
    volatile float fourth =
        static_cast<::nfs::lua::ValueStack*>(state)->Number(4);
    volatile float third =
        static_cast<::nfs::lua::ValueStack*>(state)->Number(3);
    volatile float second =
        static_cast<::nfs::lua::ValueStack*>(state)->Number(2);
    const int first = static_cast<int>(
        static_cast<::nfs::lua::ValueStack*>(state)->Number(1));
    ::nfs::CodeAt<Construct622c20Fn>(0x00622c20u)(record, first, second,
                                                  third, fourth, fifth);
    return 0;
}
namespace {

// 0x0062E0D0 as above: thiscall, ret 0x8.
using Construct62e0d0Fn = void* NFS_THISCALL(void* self, const char* name,
                                             int hide);
// 0x006231F0: thiscall, ret 0xc.
using Construct6231f0Fn = void* NFS_THISCALL(void* self, int index,
                                             float first, float second);

}  // namespace

// 0x0062E250, 146 bytes. Lua binding: with exactly two arguments takes a
// 0x10-byte record and constructs it with 0x0062E0D0 from the first
// argument as a string and the second truncated by _ftol (read first).
// Answers zero. The SEH frame is not reproduced. cdecl, bare ret.
int Bind_62e250(void* state) {
    if (::nfs::lua::ValueStack::Count(static_cast<const ::nfs::lua::ValueStack*>(state)) != 2) {
        return 0;
    }
    unsigned char* const record = Take62b180(0x10);
    if (record == nullptr) {
        return 0;
    }
    const int second = static_cast<int>(
        static_cast<::nfs::lua::ValueStack*>(state)->Number(2));
    const char* const first =
        ::nfs::lua::ScalarTextConversion::Text(static_cast<::nfs::lua::ValueStack*>(state), 1);
    ::nfs::Named<Construct62e0d0Fn>(&::nfs::message::Construct_62e0d0)(record, first, second);
    return 0;
}

// 0x0062E640, 102 bytes. Lua binding: with exactly three arguments takes
// a 0x20-byte record and constructs it with 0x006231F0 from the first
// argument truncated by _ftol and the other two as floats (fstp at
// 0x0062E66F and 0x0062E67E); read from the third down. Answers zero.
// cdecl, bare ret.
int Bind_62e640(void* state) {
    if (::nfs::lua::ValueStack::Count(static_cast<const ::nfs::lua::ValueStack*>(state)) != 3) {
        return 0;
    }
    unsigned char* const record = Take62b180(0x20);
    if (record == nullptr) {
        return 0;
    }
    volatile float third =
        static_cast<::nfs::lua::ValueStack*>(state)->Number(3);
    volatile float second =
        static_cast<::nfs::lua::ValueStack*>(state)->Number(2);
    const int first = static_cast<int>(
        static_cast<::nfs::lua::ValueStack*>(state)->Number(1));
    ::nfs::CodeAt<Construct6231f0Fn>(0x006231f0u)(record, first, second,
                                                  third);
    return 0;
}
namespace {

// 0x0062EF00 as below: thiscall, ret 0x8.
using Construct62ef00Fn = void* NFS_THISCALL(void* self, const char* name,
                                             int enable);

}  // namespace

// 0x0062F030, 146 bytes. Lua binding: with exactly two arguments takes a
// 0x10-byte record and constructs it with 0x0062EF00 from the first
// argument as a string and the second truncated by _ftol (read first).
// Answers zero. The SEH frame is not reproduced. cdecl, bare ret.
int Bind_62f030(void* state) {
    if (::nfs::lua::ValueStack::Count(static_cast<const ::nfs::lua::ValueStack*>(state)) != 2) {
        return 0;
    }
    unsigned char* const record = Take62b180(0x10);
    if (record == nullptr) {
        return 0;
    }
    const int second = static_cast<int>(
        static_cast<::nfs::lua::ValueStack*>(state)->Number(2));
    const char* const first =
        ::nfs::lua::ScalarTextConversion::Text(static_cast<::nfs::lua::ValueStack*>(state), 1);
    ::nfs::Named<Construct62ef00Fn>(&::nfs::init::Construct_62ef00)(record, first, second);
    return 0;
}
namespace {

// The same constructor as the Lua binding 0x0062F690 fills it.
using Effect623c40Fn = void* NFS_THISCALL(void* self, const char* name,
                                          unsigned group, float value,
                                          unsigned kind, int first,
                                          int second, unsigned g,
                                          unsigned h0, unsigned h1,
                                          unsigned h2, unsigned h3);
// 0x005CC240 stringhash32: cdecl, one stack word.
using Hash62f690Fn = unsigned(const char* text);

}  // namespace

// 0x0062F690, 267 bytes. Lua binding: with exactly six arguments takes a
// 0x40-byte record and constructs it with 0x00623C40 from: the first
// argument as a string, stringhash32 of the second, the third as a float
// (fstp at 0x0062F758), stringhash32 of the fourth, the fifth and sixth
// truncated by _ftol, then the word at 0x0091F1C4 and the sixteen bytes
// at 0x0091F190 (read before any argument). Arguments are read from the
// sixth down. Answers zero. The SEH frame is not reproduced. cdecl, bare
// ret.
int Bind_62f690(void* state) {
    if (::nfs::lua::ValueStack::Count(static_cast<const ::nfs::lua::ValueStack*>(state)) != 6) {
        return 0;
    }
    unsigned char* const record = Take62b180(0x40);
    if (record == nullptr) {
        return 0;
    }
    const unsigned h0 = EventScratch::Word(EventScratch::Slot::ThirdQuad0);
    const unsigned h1 = EventScratch::Word(EventScratch::Slot::ThirdQuad1);
    const unsigned h2 = EventScratch::Word(EventScratch::Slot::ThirdQuad2);
    const unsigned h3 = EventScratch::Word(EventScratch::Slot::ThirdQuad3);
    const unsigned g = EventScratch::Word(EventScratch::Slot::AuxiliaryKey);
    const int sixth = static_cast<int>(
        static_cast<::nfs::lua::ValueStack*>(state)->Number(6));
    const int fifth = static_cast<int>(
        static_cast<::nfs::lua::ValueStack*>(state)->Number(5));
    const unsigned fourth = ::nfs::Named<Hash62f690Fn>(&::nfs::HashString)(
        ::nfs::lua::ScalarTextConversion::Text(static_cast<::nfs::lua::ValueStack*>(state), 4));
    volatile float third =
        static_cast<::nfs::lua::ValueStack*>(state)->Number(3);
    const unsigned second = ::nfs::Named<Hash62f690Fn>(&::nfs::HashString)(
        ::nfs::lua::ScalarTextConversion::Text(static_cast<::nfs::lua::ValueStack*>(state), 2));
    const char* const first =
        ::nfs::lua::ScalarTextConversion::Text(static_cast<::nfs::lua::ValueStack*>(state), 1);
    ::nfs::CodeAt<Effect623c40Fn>(0x00623c40u)(record, first, second, third,
                                               fourth, fifth, sixth, g, h0,
                                               h1, h2, h3);
    return 0;
}

// 0x00630180, 116 bytes. Lua binding: with exactly two arguments takes a
// 0x20-byte record and fills it -- +0x0C the second argument and +0x08
// the first, both truncated by _ftol and read in that order, +0x10 the
// word at 0x0091F1B0 (read before them), size 0x20, vtable 0x008A72AC.
// Answers zero. cdecl, bare ret.
int Bind_630180(void* state) {
    if (::nfs::lua::ValueStack::Count(static_cast<const ::nfs::lua::ValueStack*>(state)) != 2) {
        return 0;
    }
    unsigned char* const record = Take62b180(0x20);
    if (record == nullptr) {
        return 0;
    }
    const unsigned extra = EventScratch::Word(EventScratch::Slot::Trigger);
    const int second = static_cast<int>(
        static_cast<::nfs::lua::ValueStack*>(state)->Number(2));
    const int first = static_cast<int>(
        static_cast<::nfs::lua::ValueStack*>(state)->Number(1));
    At<int>(record, 0xc) = second;
    At<unsigned>(record, 0x10) = extra;
    At<int>(record, 0x8) = first;
    At<unsigned>(record, 0x4) = 0x20;
    At<unsigned>(record, 0x0) = NFS_AT(rdata_008A729C, __builtin_offsetof(::nfs::copy::Rdata_008A729C, field_10));
    return 0;
}
namespace {

// 0x00605CE0: cdecl, two stack words, answers in eax.

}  // namespace

// 0x00631850, 103 bytes. Lua binding: with exactly two arguments takes a
// 0x10-byte record and fills it -- byte +0x0C whether the second argument
// is true (0x00605CE0), +0x08 the first truncated by _ftol, read in that
// order, size 0x10, vtable 0x008A7590. Answers zero. cdecl, bare ret.
int Bind_631850(void* state) {
    if (::nfs::lua::ValueStack::Count(static_cast<const ::nfs::lua::ValueStack*>(state)) != 2) {
        return 0;
    }
    unsigned char* const record = Take62b180(0x10);
    if (record == nullptr) {
        return 0;
    }
    const bool second =
        static_cast<::nfs::lua::ValueStack*>(state)->Boolean(2) != 0;
    const int first = static_cast<int>(
        static_cast<::nfs::lua::ValueStack*>(state)->Number(1));
    At<bool>(record, 0xc) = second;
    At<int>(record, 0x8) = first;
    At<unsigned>(record, 0x4) = 0x10;
    At<unsigned>(record, 0x0) = NFS_AT(rdata_008A7584, __builtin_offsetof(::nfs::copy::Rdata_008A7584, field_0C));
    return 0;
}
namespace {

// 0x00625430: thiscall, ret 0x28, ten words copied into +0x08..+0x2C.
using Construct625430Fn = void* NFS_THISCALL(void* self, unsigned name,
                                             float first, float second,
                                             float third, int a, int b,
                                             int c, int d, int e,
                                             unsigned extra);

}  // namespace

// 0x00631940, 270 bytes. Lua binding: with exactly nine arguments takes a
// 0x30-byte record and constructs it with 0x00625430 from stringhash32 of
// the first argument, the second to fourth as floats (fstp at 0x006319F9,
// 0x00631A07, 0x00631A15), the fifth to ninth truncated by _ftol, and the
// word at 0x0091F1C4 (read before any argument). Arguments are read from
// the ninth down. Answers zero. The SEH frame is not reproduced. cdecl,
// bare ret.
int Bind_631940(void* state) {
    if (::nfs::lua::ValueStack::Count(static_cast<const ::nfs::lua::ValueStack*>(state)) != 9) {
        return 0;
    }
    unsigned char* const record = Take62b180(0x30);
    if (record == nullptr) {
        return 0;
    }
    const unsigned extra = EventScratch::Word(EventScratch::Slot::AuxiliaryKey);
    const auto whole = [state](int index) {
        return static_cast<int>(
            static_cast<::nfs::lua::ValueStack*>(state)->Number(index));
    };
    const int ninth = whole(9);
    const int eighth = whole(8);
    const int seventh = whole(7);
    const int sixth = whole(6);
    const int fifth = whole(5);
    volatile float fourth =
        static_cast<::nfs::lua::ValueStack*>(state)->Number(4);
    volatile float third =
        static_cast<::nfs::lua::ValueStack*>(state)->Number(3);
    volatile float second =
        static_cast<::nfs::lua::ValueStack*>(state)->Number(2);
    const unsigned first = ::nfs::Named<Hash62f690Fn>(&::nfs::HashString)(
        ::nfs::lua::ScalarTextConversion::Text(static_cast<::nfs::lua::ValueStack*>(state), 1));
    ::nfs::CodeAt<Construct625430Fn>(0x00625430u)(
        record, first, second, third, fourth, fifth, sixth, seventh, eighth,
        ninth, extra);
    return 0;
}

// 0x00631F90, 105 bytes. ETips Lua binding: with exactly two arguments
// takes a 0x10-byte record and fills it -- +0x0C the second argument and
// +0x08 the first, both truncated by _ftol and read in that order, size
// 0x10, vtable 0x008A764C. Answers zero. cdecl, bare ret.
int Bind_631f90(void* state) {
    if (::nfs::lua::ValueStack::Count(static_cast<const ::nfs::lua::ValueStack*>(state)) != 2) {
        return 0;
    }
    unsigned char* const record = Take62b180(0x10);
    if (record == nullptr) {
        return 0;
    }
    const int second = static_cast<int>(
        static_cast<::nfs::lua::ValueStack*>(state)->Number(2));
    const int first = static_cast<int>(
        static_cast<::nfs::lua::ValueStack*>(state)->Number(1));
    At<int>(record, 0xc) = second;
    At<int>(record, 0x8) = first;
    At<unsigned>(record, 0x4) = 0x10;
    At<unsigned>(record, 0x0) = NFS_AT(rdata_008A763C, __builtin_offsetof(::nfs::copy::Rdata_008A763C, field_10));
    return 0;
}
namespace {

// 0x006254B0 as the Lua binding 0x00631B20 fills it.
using Fragment6254b0Fn = void* NFS_THISCALL(
    void* self, unsigned h1, unsigned h2, unsigned h3, unsigned h4, int i5,
    float f6, int i7, int i8, int i9, int i10, int i11, unsigned extra,
    unsigned a0, unsigned a1, unsigned a2, unsigned a3, unsigned b0,
    unsigned b1, unsigned b2, unsigned b3);

}  // namespace

// 0x00631B20, 416 bytes. Lua binding: with exactly eleven arguments takes
// a 0x60-byte record and constructs it with 0x006254B0 from stringhash32
// of the first four arguments, the fifth truncated by _ftol, the sixth as
// a float (fstp at 0x00631C2A), the seventh to eleventh truncated by
// _ftol, the word at 0x0091F1C4 and the sixteen bytes at 0x0091F190 and
// 0x0091F1A0 (all read before any argument). Arguments are read from the
// eleventh down. Answers zero. The SEH frame is not reproduced. cdecl,
// bare ret.
int Bind_631b20(void* state) {
    if (::nfs::lua::ValueStack::Count(static_cast<const ::nfs::lua::ValueStack*>(state)) != 0xb) {
        return 0;
    }
    unsigned char* const record = Take62b180(0x60);
    if (record == nullptr) {
        return 0;
    }
    const unsigned b0 = EventScratch::Word(EventScratch::Slot::FourthQuad0);
    const unsigned b1 = EventScratch::Word(EventScratch::Slot::FourthQuad1);
    const unsigned b2 = EventScratch::Word(EventScratch::Slot::FourthQuad2);
    const unsigned b3 = EventScratch::Word(EventScratch::Slot::FourthQuad3);
    const unsigned a0 = EventScratch::Word(EventScratch::Slot::ThirdQuad0);
    const unsigned a1 = EventScratch::Word(EventScratch::Slot::ThirdQuad1);
    const unsigned a2 = EventScratch::Word(EventScratch::Slot::ThirdQuad2);
    const unsigned a3 = EventScratch::Word(EventScratch::Slot::ThirdQuad3);
    const unsigned extra = EventScratch::Word(EventScratch::Slot::AuxiliaryKey);
    const auto whole = [state](int index) {
        return static_cast<int>(
            static_cast<::nfs::lua::ValueStack*>(state)->Number(index));
    };
    const auto hashed = [state](int index) {
        return ::nfs::Named<Hash62f690Fn>(&::nfs::HashString)(
            ::nfs::lua::ScalarTextConversion::Text(static_cast<::nfs::lua::ValueStack*>(state), index));
    };
    const int i11 = whole(0xb);
    const int i10 = whole(0xa);
    const int i9 = whole(9);
    const int i8 = whole(8);
    const int i7 = whole(7);
    volatile float f6 =
        static_cast<::nfs::lua::ValueStack*>(state)->Number(6);
    const int i5 = whole(5);
    const unsigned h4 = hashed(4);
    const unsigned h3 = hashed(3);
    const unsigned h2 = hashed(2);
    const unsigned h1 = hashed(1);
    ::nfs::CodeAt<Fragment6254b0Fn>(0x006254b0u)(
        record, h1, h2, h3, h4, i5, f6, i7, i8, i9, i10, i11, extra, a0, a1,
        a2, a3, b0, b1, b2, b3);
    return 0;
}
namespace {

// Slot 0x20 of the owner in 0x00634130: thiscall, one stack word.
using Index634130Fn = unsigned NFS_THISCALL(void* self, int slot);
// Slot 0x04 of a filter in 0x00634130: thiscall, two stack words.
using Accept634130Fn = bool NFS_THISCALL(void* self, void* item,
                                         void* scratch);
// EventManager::FireEventList as 0x00634130 calls it: cdecl, two words
// (the second unused by the callee).
using Fire634130Fn = void(void* list, bool flag);

}  // namespace

// 0x00634130, 187 bytes. Publishes an item: clears the 0x19 words at
// 0x0091F170, stores there the owner's slot 0x20 answer for the item's
// 0x40-byte index (zero when +0x04 is clear), +0x20 and the owner's
// +0x08; asks the owner's +0x20 filter and then `filter` (either may be
// null) to accept it, and fires the event list chosen by `first` and
// `index` from the +0x0C table. thiscall, ret 0xc.
void NFS_THISCALL Publish_634130(void* self, int first, int index,
                                 void* filter) {
    auto* const obj = static_cast<::nfs::message::EventSequencerSystem*>(self);
    ::nfs::FillWords(EventScratch::Words(), 0u, EventScratch::kWordCount);
    unsigned slot = 0;
    if (At<unsigned>(self, 0x4) != 0) {
        void* const owner = obj->owner;
        const int offset = static_cast<int>(
            static_cast<unsigned char*>(self) -
            At<unsigned char*>(owner, 0x24));
        slot = Slot<Index634130Fn>(owner, 0x20)(owner, offset >> 6);
    }
    EventScratch::Word(EventScratch::Slot::SequencerSlot) = slot;
    EventScratch::Word(EventScratch::Slot::SequencerState) = obj->stateName;
    EventScratch::Word(EventScratch::Slot::SequencerOwnerWord) = At<unsigned>(obj->owner, 0x8);
    void* const own = At<void*>(obj->owner, 0x20);
    void* const scratch = EventScratch::Words();
    if (own != nullptr &&
        !Slot<Accept634130Fn>(own, 0x4)(own, self, scratch)) {
        return;
    }
    if (filter != nullptr &&
        !Slot<Accept634130Fn>(filter, 0x4)(filter, self, scratch)) {
        return;
    }
    const bool flag = At<unsigned char>(obj->owner, 0x2c) != 0;
    unsigned char* const table = At<unsigned char*>(self, 0xc);
    const unsigned base = At<unsigned>(table, 0x4);
    unsigned char* const lists =
        table + (At<unsigned>(table, 0x8) + base) * 4 + 0x10;
    const unsigned position =
        (static_cast<unsigned char>(first) != 0 ? 0u : base) + index;
    ::nfs::CodeAt<Fire634130Fn>(0x00633f40u)(
        At<void*>(lists, position * 4), flag);
}

// 0x006386A0, 163 bytes. Lua binding (vtable 0x008F65E0): with exactly
// three arguments takes a 0x20-byte record and constructs an
// EFireEventList in it (0x00638540) from the first argument's string and
// the second and third truncated by _ftol (the third read first). Answers
// zero. The SEH frame is not reproduced. cdecl, bare ret.
int Bind_6386a0(void* state) {
    if (::nfs::lua::ValueStack::Count(static_cast<const ::nfs::lua::ValueStack*>(state)) != 3) {
        return 0;
    }
    unsigned char* const record = Take62b180(0x20);
    if (record == nullptr) {
        return 0;
    }
    const int flag = static_cast<int>(
        static_cast<::nfs::lua::ValueStack*>(state)->Number(3));
    const int held = static_cast<int>(
        static_cast<::nfs::lua::ValueStack*>(state)->Number(2));
    const char* const list =
        ::nfs::lua::ScalarTextConversion::Text(static_cast<::nfs::lua::ValueStack*>(state), 1);
    FireEventListEvent::Initialize(
        reinterpret_cast<FireEventListEvent*>(record), const_cast<char*>(list),
        static_cast<unsigned>(held), static_cast<unsigned>(flag));
    return 0;
}

}  // namespace nfs::message

NFS_BIND_CODE(0x0062b990, nfs::message::Bind_62b990);
NFS_DIAGNOSTIC_CODE(0x0062b990, nfs::message::Bind_62b990);
NFS_BIND_CODE(0x0062bfc0, nfs::message::Bind_62bfc0);
NFS_DIAGNOSTIC_CODE(0x0062bfc0, nfs::message::Bind_62bfc0);
NFS_BIND_CODE(0x0062db80, nfs::message::Bind_62db80);
NFS_DIAGNOSTIC_CODE(0x0062db80, nfs::message::Bind_62db80);
NFS_BIND_CODE(0x0062dcb0, nfs::message::Bind_62dcb0);
NFS_DIAGNOSTIC_CODE(0x0062dcb0, nfs::message::Bind_62dcb0);
NFS_BIND_CODE(0x0062e250, nfs::message::Bind_62e250);
NFS_DIAGNOSTIC_CODE(0x0062e250, nfs::message::Bind_62e250);
NFS_BIND_CODE(0x0062e640, nfs::message::Bind_62e640);
NFS_DIAGNOSTIC_CODE(0x0062e640, nfs::message::Bind_62e640);
NFS_BIND_CODE(0x0062f030, nfs::message::Bind_62f030);
NFS_DIAGNOSTIC_CODE(0x0062f030, nfs::message::Bind_62f030);
NFS_BIND_CODE(0x0062f690, nfs::message::Bind_62f690);
NFS_DIAGNOSTIC_CODE(0x0062f690, nfs::message::Bind_62f690);
NFS_BIND_CODE(0x00630180, nfs::message::Bind_630180);
NFS_DIAGNOSTIC_CODE(0x00630180, nfs::message::Bind_630180);
NFS_BIND_CODE(0x00631850, nfs::message::Bind_631850);
NFS_DIAGNOSTIC_CODE(0x00631850, nfs::message::Bind_631850);
NFS_BIND_CODE(0x00631940, nfs::message::Bind_631940);
NFS_DIAGNOSTIC_CODE(0x00631940, nfs::message::Bind_631940);
NFS_BIND_CODE(0x00631f90, nfs::message::Bind_631f90);
NFS_DIAGNOSTIC_CODE(0x00631f90, nfs::message::Bind_631f90);
NFS_BIND_CODE(0x00631b20, nfs::message::Bind_631b20);
NFS_DIAGNOSTIC_CODE(0x00631b20, nfs::message::Bind_631b20);
NFS_BIND_CODE(0x00634130, nfs::message::Publish_634130);
NFS_DIAGNOSTIC_CODE(0x00634130, nfs::message::Publish_634130);
NFS_BIND_CODE(0x006386a0, nfs::message::Bind_6386a0);
NFS_DIAGNOSTIC_CODE(0x006386a0, nfs::message::Bind_6386a0);
