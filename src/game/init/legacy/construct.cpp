#include "game/message/events/arena_storage.h"
#include "game/lua/values/scalar_text_conversion.h"
#include "game/message/events/original_event_tables.h"
#include "game/message/events/event_scratch.h"
#include "game/world/scenery/scenery_group_registry.h"
#include "game/message/events/arena.h"
#include "game/lua/state/value_stack.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/init/legacy/class_008a7b18.h"
#include "core/original_data/shared/objects.h"

using nfs::message::EventScratch;


// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs {
unsigned HashString(const char* text);
}  // namespace nfs
namespace nfs::str {
unsigned Hash(const char* text);
}  // namespace nfs::str


namespace nfs::init {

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

// 0x00629A90: cdecl, two stack words (the record, the text): copies the
// text to the cursor and grows the record's size word by it.

}  // namespace

// 0x0062B890, 108 bytes. Constructor of a 0x20-byte debug screen message
// record: size 0x20, vtable 0x008A7AAC, +0x08 the text copied to the
// cursor by 0x00629A90, then +0x0C, +0x14 and +0x10 from the other three
// words, copied as plain words. Answers self. The SEH frame is not
// reproduced. thiscall, ret 0x10.
void* NFS_THISCALL Construct_62b890(void* self, const char* text,
                                   unsigned seconds, int first,
                                   int second) {
    At<unsigned>(self, 0x4) = 0x20;
    At<unsigned>(self, 0x0) = NFS_AT(rdata_008A7A9C, 0x10);
    At<char*>(self, 0x8) =
        ::nfs::message::EventArena::CopyText(self, text);
    At<unsigned>(self, 0xc) = seconds;
    At<int>(self, 0x14) = second;
    At<int>(self, 0x10) = first;
    return self;
}
namespace {

// Slot 0x08 of the found interface: thiscall, no stack words.
using Call62d060Fn = void NFS_THISCALL(void* object);
using Get62e0d0Fn = void* NFS_THISCALL(void* object);
// 0x00460C50 bStrLen: cdecl, one stack word.
using StrLen62e0d0Fn = int(const char* text);

// 0x0064B410 EnableBarrierSceneryGroup: cdecl, two stack words.
// 0x00460BF0 bStringHash: cdecl, one stack word.
using Hash62ef00Fn = unsigned(const char* text);

}  // namespace

// 0x0062EF00, 149 bytes. ENISWolrdGeometry constructor: size 0x10,
// vtable 0x008A7B18, +0x08 the name copied to the cursor by 0x00629A90,
// +0x0C the flag. For a non-empty copy: with +0x0C set enables the
// barrier scenery group by name with zero, otherwise disables the group
// by its bStringHash. Answers self. The SEH frame is not reproduced.
// thiscall, ret 0x8.
void* NFS_THISCALL Construct_62ef00(void* self, const char* name,
                                   int enable) {
    auto* const object = static_cast<::nfs::init::Class_008A7B18*>(self);
    object->field_4 = 0x10;
    object->field_0 = NFS_AT(rdata_008A7B00, 0x18);
    char* const copy =
        ::nfs::message::EventArena::CopyText(self, name);
    At<char*>(self, 0x8) = copy;
    object->field_c = enable;
    if (copy == nullptr ||
        ::nfs::CodeAt<StrLen62e0d0Fn>(0x00460c50u)(copy) == 0) {
        return self;
    }
    if (object->field_c != 0) {
        ::nfs::world::SceneryGroupRegistry::EnableNamed(
            At<const char*>(self, 0x8), 0);
    } else {
        ::nfs::world::SceneryGroupRegistry::Disable(
            ::nfs::Named<Hash62ef00Fn>(&::nfs::str::Hash)(
                At<const char*>(self, 0x8)));
    }
    return self;
}
namespace {

// 0x005CC240 stringhash32: cdecl, one stack word.
using Hash62f690Fn = unsigned(const char* text);

// 0x00623E70: thiscall, ret 0x20: four words, then a sixteen-byte value
// copied into +0x18..+0x24 (passed here as its four words).
using Construct623e70Fn = void* NFS_THISCALL(void* self, unsigned first,
                                             unsigned second, unsigned third,
                                             float value, unsigned h0,
                                             unsigned h1, unsigned h2,
                                             unsigned h3);

}  // namespace

// 0x0062FC20, 243 bytes. Lua binding: with exactly four arguments takes a
// 0x30-byte record and constructs it with 0x00623E70 from stringhash32
// of the first three arguments, the fourth as a float (fstp at
// 0x0062FCA7) and the sixteen bytes at 0x0091F170 (read before any
// argument). Arguments are read from the fourth down. Answers zero. The
// SEH frame is not reproduced. cdecl, bare ret.
int Bind_62fc20(void* state) {
    if (::nfs::lua::ValueStack::Count(static_cast<const ::nfs::lua::ValueStack*>(state)) != 4) {
        return 0;
    }
    unsigned char* const record = Take62b180(0x30);
    if (record == nullptr) {
        return 0;
    }
    const unsigned h0 = EventScratch::Word(EventScratch::Slot::PositionX);
    const unsigned h1 = EventScratch::Word(EventScratch::Slot::PositionY);
    const unsigned h2 = EventScratch::Word(EventScratch::Slot::PositionZ);
    const unsigned h3 = EventScratch::Word(EventScratch::Slot::PositionW);
    volatile float fourth =
        static_cast<::nfs::lua::ValueStack*>(state)->Number(4);
    const unsigned third = ::nfs::Named<Hash62f690Fn>(&::nfs::HashString)(
        ::nfs::lua::ScalarTextConversion::Text(
            static_cast<::nfs::lua::ValueStack*>(state), 3));
    const unsigned second = ::nfs::Named<Hash62f690Fn>(&::nfs::HashString)(
        ::nfs::lua::ScalarTextConversion::Text(
            static_cast<::nfs::lua::ValueStack*>(state), 2));
    const unsigned first = ::nfs::Named<Hash62f690Fn>(&::nfs::HashString)(
        ::nfs::lua::ScalarTextConversion::Text(
            static_cast<::nfs::lua::ValueStack*>(state), 1));
    ::nfs::CodeAt<Construct623e70Fn>(0x00623e70u)(record, first, second,
                                                  third, fourth, h0, h1, h2,
                                                  h3);
    return 0;
}

}  // namespace nfs::init

NFS_BIND_CODE(0x0062b890, nfs::init::Construct_62b890);
NFS_DIAGNOSTIC_CODE(0x0062b890, nfs::init::Construct_62b890);
NFS_BIND_CODE(0x0062ef00, nfs::init::Construct_62ef00);
NFS_DIAGNOSTIC_CODE(0x0062ef00, nfs::init::Construct_62ef00);
NFS_BIND_CODE(0x0062fc20, nfs::init::Bind_62fc20);
NFS_DIAGNOSTIC_CODE(0x0062fc20, nfs::init::Bind_62fc20);
