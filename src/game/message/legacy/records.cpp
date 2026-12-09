#include "game/message/events/arena_storage.h"
#include "game/lua/values/scalar_text_conversion.h"
#include "game/message/events/event_scratch.h"
#include "game/message/events/random_event_list.h"
#include "game/lua/state/value_stack.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/message/original_data/objects.h"
#include "core/original_data/shared/objects.h"

using nfs::message::EventScratch;



// Message records from the original 0x0062E000..0x00632500 range.
//
// Every one of them takes memory the same way: the pointer at 0x00920390 is
// read, moved on by the record's own length, and the old value is the record.
// The move is stored back before the null test and therefore happens on the
// null path too -- the original writes the global first and branches after, so
// an exhausted arena still advances. The header is the same two dwords as in
// records.cpp, a kind address in .rdata at +0x00 and the length at +0x04, and
// what follows is copied out of the structure the caller passes by pointer.
// The argument is only read when the record was taken; the original does all
// of its loads inside the branch.
//
// Three shapes beyond the ones records.cpp covers appear here. Some records
// are longer than 0x10 -- 0x20, 0x30 -- and carry up to nine fields. Some pull
// a field out of a fixed global instead of the argument (0x0091F170 and the
// dwords around 0x0091F1C4). And six do not take a record unconditionally:
// they first ask 0x00605A50 how many eight-byte elements the argument holds
// and build nothing unless the answer is the count that shape expects, then
// read the elements back through 0x0060B060 or 0x00614D10. Those six return
// zero in eax on every path, so they are typed int rather than void.
//
// All of these are cdecl with a single pointer argument -- the argument is
// read from [esp+4] and every one ends on a bare ret. They sit in tables at
// 0x008F5F40 / 0x008F6084 / 0x008F6540 / 0x008F65B0, which hold plain function
// pointers, not this-pointers, which is why none of them is thiscall.
//
// 0x006300B0 is the odd one and the only thiscall here: the caller owns the
// memory, the hashed message id is written through the function we already
// have for it, and the eight stack arguments come back out as ret 0x20.



namespace nfs::message {
unsigned* ExplosionParams_TypeName(unsigned* out);
}  // namespace nfs::message

namespace nfs::message {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// The arena top the whole family bumps. Taking it by reference keeps the read
// and the write on the one object, which is what the original does: one load,
// one store, no re-read in between.
unsigned char*& ArenaTop() {
    return *reinterpret_cast<unsigned char**>(::nfs::message::EventArenaCursorAddress());
}

}  // namespace

// ---------------------------------------------------------------------------
// Records taken straight from the argument.
// ---------------------------------------------------------------------------

// 0x0062F360 -- three dwords from +0x04, +0x08 and +0x0C.
void* EPause_MakeEvent_Callback(void* source) {
    unsigned char*& top = ArenaTop();
    unsigned char* const record = top;
    top = record + 0x20;
    if (record != nullptr) {
        const unsigned third = At<unsigned>(source, 0xc);
        const unsigned second = At<unsigned>(source, 0x8);
        const unsigned first = At<unsigned>(source, 0x4);
        At<unsigned>(record, 0xc) = second;
        At<unsigned>(record, 0x4) = 0x20;
        At<unsigned>(record, 0x0) = NFS_AT_INT(rdata_008A70F8, __builtin_offsetof(::nfs::copy::Rdata_008A70F8, field_18));
        At<unsigned>(record, 0x8) = first;
        At<unsigned>(record, 0x10) = third;
    }
    return record;
}

// 0x0062F3A0 -- a dword and a float. The second field moves through the
// coprocessor in the original, so it is a float here and not a dword copy.
void* EPerfectLaunch_MakeEvent_Callback(void* source) {
    unsigned char*& top = ArenaTop();
    unsigned char* const record = top;
    top = record + 0x10;
    if (record != nullptr) {
        const float value = At<float>(source, 0x8);
        const unsigned first = At<unsigned>(source, 0x4);
        At<float>(record, 0xc) = value;
        At<unsigned>(record, 0x4) = 0x10;
        At<unsigned>(record, 0x0) = NFS_AT_INT(rdata_008A7118, __builtin_offsetof(::nfs::copy::Rdata_008A7118, field_08));
        At<unsigned>(record, 0x8) = first;
    }
    return record;
}

// 0x0062F3E0 -- 0x0062F3A0 under a different kind.
void* EPerfectShift_MakeEvent_Callback(void* source) {
    unsigned char*& top = ArenaTop();
    unsigned char* const record = top;
    top = record + 0x10;
    if (record != nullptr) {
        const float value = At<float>(source, 0x8);
        const unsigned first = At<unsigned>(source, 0x4);
        At<float>(record, 0xc) = value;
        At<unsigned>(record, 0x4) = 0x10;
        At<unsigned>(record, 0x0) = NFS_AT_INT(rdata_008A7128, __builtin_offsetof(::nfs::copy::Rdata_008A7128, field_10));
        At<unsigned>(record, 0x8) = first;
    }
    return record;
}

// 0x0062F590 -- four dwords and one byte. The byte at +0x10 is written as a
// byte, the three dwords around it are untouched by it.
void* EPlayerShift_MakeEvent_Callback(void* source) {
    unsigned char*& top = ArenaTop();
    unsigned char* const record = top;
    top = record + 0x20;
    if (record != nullptr) {
        const unsigned char flag = At<unsigned char>(source, 0xc);
        const unsigned second = At<unsigned>(source, 0x8);
        const unsigned fifth = At<unsigned>(source, 0x14);
        const unsigned fourth = At<unsigned>(source, 0x10);
        const unsigned first = At<unsigned>(source, 0x4);
        At<unsigned>(record, 0x14) = fourth;
        At<unsigned>(record, 0x18) = fifth;
        At<unsigned>(record, 0xc) = second;
        At<unsigned>(record, 0x4) = 0x20;
        At<unsigned>(record, 0x0) = NFS_AT_INT(rdata_008A7164, __builtin_offsetof(::nfs::copy::Rdata_008A7164, field_10));
        At<unsigned>(record, 0x8) = first;
        At<unsigned char>(record, 0x10) = flag;
    }
    return record;
}

// 0x0062FB90 -- three dwords and a float from the argument, then four dwords
// from the block at 0x0091F170. The tail of the record, +0x28 and +0x2C, is
// left as the arena had it.
void* EProcessAreaStimulus_MakeEvent_Callback(void* source) {
    unsigned char*& top = ArenaTop();
    unsigned char* const record = top;
    top = record + 0x30;
    if (record != nullptr) {
        const unsigned third = At<unsigned>(source, 0xc);
        const float value = At<float>(source, 0x10);
        const unsigned second = At<unsigned>(source, 0x8);
        const unsigned first = At<unsigned>(source, 0x4);
        At<unsigned>(record, 0x4) = 0x30;
        At<unsigned>(record, 0x0) = NFS_AT_INT(rdata_008A71D4, __builtin_offsetof(::nfs::copy::Rdata_008A71D4, field_10));
        At<unsigned>(record, 0x8) = first;
        At<unsigned>(record, 0xc) = second;
        At<unsigned>(record, 0x10) = third;
        At<float>(record, 0x14) = value;
        At<unsigned>(record, 0x18) = EventScratch::Word(EventScratch::Slot::PositionX);
        At<unsigned>(record, 0x1c) = EventScratch::Word(EventScratch::Slot::PositionY);
        At<unsigned>(record, 0x20) = EventScratch::Word(EventScratch::Slot::PositionZ);
        At<unsigned>(record, 0x24) = EventScratch::Word(EventScratch::Slot::PositionW);
    }
    return record;
}

// 0x0062FD20 -- three dwords from the argument, two from 0x0091F1C8.
void* EProcessStimulus_MakeEvent_Callback(void* source) {
    unsigned char*& top = ArenaTop();
    unsigned char* const record = top;
    top = record + 0x20;
    if (record != nullptr) {
        const unsigned third = At<unsigned>(source, 0xc);
        const unsigned second = At<unsigned>(source, 0x8);
        const unsigned first = At<unsigned>(source, 0x4);
        At<unsigned>(record, 0x4) = 0x20;
        At<unsigned>(record, 0x0) = NFS_AT_INT(rdata_008A71EC, __builtin_offsetof(::nfs::copy::Rdata_008A71EC, field_18));
        At<unsigned>(record, 0x8) = first;
        At<unsigned>(record, 0xc) = second;
        At<unsigned>(record, 0x10) = third;
        At<unsigned>(record, 0x14) = EventScratch::Word(EventScratch::Slot::SequencerOwnerWord);
        At<unsigned>(record, 0x18) = EventScratch::Word(EventScratch::Slot::SequencerSlot);
    }
    return record;
}

// 0x00630140 -- two dwords from the argument, one from 0x0091F1B0.
void* ERandomExplosion_MakeEvent_Callback(void* source) {
    unsigned char*& top = ArenaTop();
    unsigned char* const record = top;
    top = record + 0x20;
    if (record != nullptr) {
        const unsigned tag = EventScratch::Word(EventScratch::Slot::Trigger);
        const unsigned second = At<unsigned>(source, 0x8);
        const unsigned first = At<unsigned>(source, 0x4);
        At<unsigned>(record, 0xc) = second;
        At<unsigned>(record, 0x4) = 0x20;
        At<unsigned>(record, 0x0) = NFS_AT_INT(rdata_008A729C, __builtin_offsetof(::nfs::copy::Rdata_008A729C, field_10));
        At<unsigned>(record, 0x8) = first;
        At<unsigned>(record, 0x10) = tag;
    }
    return record;
}

// 0x00630460 -- two dwords.
void* ERequestEventInfoDialog_MakeEvent_Callback(void* source) {
    unsigned char*& top = ArenaTop();
    unsigned char* const record = top;
    top = record + 0x10;
    if (record != nullptr) {
        const unsigned second = At<unsigned>(source, 0x8);
        const unsigned first = At<unsigned>(source, 0x4);
        At<unsigned>(record, 0x4) = 0x10;
        At<unsigned>(record, 0x0) = NFS_AT_INT(rdata_008A7314, __builtin_offsetof(::nfs::copy::Rdata_008A7314, field_18));
        At<unsigned>(record, 0x8) = first;
        At<unsigned>(record, 0xc) = second;
    }
    return record;
}

// 0x00630690 -- one dword from the argument, two from 0x0091F1C8.
void* EResetSystem_MakeEvent_Callback(void* source) {
    unsigned char*& top = ArenaTop();
    unsigned char* const record = top;
    top = record + 0x20;
    if (record != nullptr) {
        const unsigned high = EventScratch::Word(EventScratch::Slot::SequencerSlot);
        const unsigned low = EventScratch::Word(EventScratch::Slot::SequencerOwnerWord);
        const unsigned first = At<unsigned>(source, 0x4);
        At<unsigned>(record, 0x4) = 0x20;
        At<unsigned>(record, 0x0) = NFS_AT_INT(rdata_008A7380, __builtin_offsetof(::nfs::copy::Rdata_008A7380, field_10));
        At<unsigned>(record, 0x8) = first;
        At<unsigned>(record, 0xc) = low;
        At<unsigned>(record, 0x10) = high;
    }
    return record;
}

// 0x006309E0 -- a dword and a float.
void* EScheduleEvent_MakeEvent_Callback(void* source) {
    unsigned char*& top = ArenaTop();
    unsigned char* const record = top;
    top = record + 0x10;
    if (record != nullptr) {
        const float value = At<float>(source, 0x8);
        const unsigned first = At<unsigned>(source, 0x4);
        At<float>(record, 0xc) = value;
        At<unsigned>(record, 0x4) = 0x10;
        At<unsigned>(record, 0x0) = NFS_AT_INT(rdata_008A73B8, __builtin_offsetof(::nfs::copy::Rdata_008A73B8, field_10));
        At<unsigned>(record, 0x8) = first;
    }
    return record;
}

// 0x00630A90 -- four dwords with a float third from last.
void* EScheduleEventUpdate_MakeEvent_Callback(void* source) {
    unsigned char*& top = ArenaTop();
    unsigned char* const record = top;
    top = record + 0x20;
    if (record != nullptr) {
        const unsigned fifth = At<unsigned>(source, 0x14);
        const float value = At<float>(source, 0x10);
        const unsigned third = At<unsigned>(source, 0xc);
        const unsigned second = At<unsigned>(source, 0x8);
        const unsigned first = At<unsigned>(source, 0x4);
        At<float>(record, 0x14) = value;
        At<unsigned>(record, 0xc) = second;
        At<unsigned>(record, 0x10) = third;
        At<unsigned>(record, 0x4) = 0x20;
        At<unsigned>(record, 0x0) = NFS_AT_INT(rdata_008A73D0, __builtin_offsetof(::nfs::copy::Rdata_008A73D0, field_10));
        At<unsigned>(record, 0x8) = first;
        At<unsigned>(record, 0x18) = fifth;
    }
    return record;
}

// 0x00630C10 -- two dwords.
void* ESetPlayerCarReset_MakeEvent_Callback(void* source) {
    unsigned char*& top = ArenaTop();
    unsigned char* const record = top;
    top = record + 0x10;
    if (record != nullptr) {
        const unsigned second = At<unsigned>(source, 0x8);
        const unsigned first = At<unsigned>(source, 0x4);
        At<unsigned>(record, 0x4) = 0x10;
        At<unsigned>(record, 0x0) = NFS_AT_INT(rdata_008A7418, __builtin_offsetof(::nfs::copy::Rdata_008A7418, field_18));
        At<unsigned>(record, 0x8) = first;
        At<unsigned>(record, 0xc) = second;
    }
    return record;
}

// 0x00630D90 -- two floats. Both are loaded before either is stored, which is
// why they are read into locals here and not copied one at a time.
void* ESetSimRate_MakeEvent_Callback(void* source) {
    unsigned char*& top = ArenaTop();
    unsigned char* const record = top;
    top = record + 0x10;
    if (record != nullptr) {
        const float second = At<float>(source, 0x8);
        const float first = At<float>(source, 0x4);
        At<unsigned>(record, 0x4) = 0x10;
        At<float>(record, 0x8) = first;
        At<unsigned>(record, 0x0) = NFS_AT_INT(rdata_008A7454, __builtin_offsetof(::nfs::copy::Rdata_008A7454, field_1C));
        At<float>(record, 0xc) = second;
    }
    return record;
}

// 0x00630E40 -- one float from the argument, one dword from 0x0091F1B8.
void* EShockObject_MakeEvent_Callback(void* source) {
    unsigned char*& top = ArenaTop();
    unsigned char* const record = top;
    top = record + 0x10;
    if (record != nullptr) {
        const unsigned tag = EventScratch::Word(EventScratch::Slot::SourceKey);
        const float value = At<float>(source, 0x4);
        At<unsigned>(record, 0x4) = 0x10;
        At<float>(record, 0x8) = value;
        At<unsigned>(record, 0x0) = NFS_AT_INT(rdata_008A7478, __builtin_offsetof(::nfs::copy::Rdata_008A7478, field_0C));
        At<unsigned>(record, 0xc) = tag;
    }
    return record;
}

// 0x006316D0 -- a dword and a float.
void* EShowTimeExtension_MakeEvent_Callback(void* source) {
    unsigned char*& top = ArenaTop();
    unsigned char* const record = top;
    top = record + 0x10;
    if (record != nullptr) {
        const float value = At<float>(source, 0x8);
        const unsigned first = At<unsigned>(source, 0x4);
        At<float>(record, 0xc) = value;
        At<unsigned>(record, 0x4) = 0x10;
        At<unsigned>(record, 0x0) = NFS_AT_INT(rdata_008A7554, __builtin_offsetof(::nfs::copy::Rdata_008A7554, field_0C));
        At<unsigned>(record, 0x8) = first;
    }
    return record;
}

// 0x00631810 -- a dword and a byte. Only the byte at +0x0C is written; the
// three bytes above it keep whatever the arena held.
void* ESndGameState_MakeEvent_Callback(void* source) {
    unsigned char*& top = ArenaTop();
    unsigned char* const record = top;
    top = record + 0x10;
    if (record != nullptr) {
        const unsigned char flag = At<unsigned char>(source, 0x8);
        const unsigned first = At<unsigned>(source, 0x4);
        At<unsigned>(record, 0x4) = 0x10;
        At<unsigned>(record, 0x0) = NFS_AT_INT(rdata_008A7584, __builtin_offsetof(::nfs::copy::Rdata_008A7584, field_0C));
        At<unsigned>(record, 0x8) = first;
        At<unsigned char>(record, 0xc) = flag;
    }
    return record;
}

// 0x006318C0 -- the widest of them: a dword, three floats, five more dwords
// from the argument and one from 0x0091F1C4. The three floats sit on the
// coprocessor stack together in the original, so all three are read before any
// of them is stored.
void* ESpawnExplosion_MakeEvent_Callback(void* source) {
    unsigned char*& top = ArenaTop();
    unsigned char* const record = top;
    top = record + 0x30;
    if (record != nullptr) {
        const unsigned at1c = At<unsigned>(source, 0x1c);
        const float at10 = At<float>(source, 0x10);
        const float at0c = At<float>(source, 0xc);
        const unsigned at04 = At<unsigned>(source, 0x4);
        const unsigned at24 = At<unsigned>(source, 0x24);
        const float at08 = At<float>(source, 0x8);
        const unsigned at20 = At<unsigned>(source, 0x20);
        const unsigned tag = EventScratch::Word(EventScratch::Slot::AuxiliaryKey);
        const unsigned at18 = At<unsigned>(source, 0x18);
        const unsigned at14 = At<unsigned>(source, 0x14);
        At<unsigned>(record, 0x4) = 0x30;
        At<unsigned>(record, 0x0) = NFS_AT_INT(rdata_008A7598, __builtin_offsetof(::nfs::copy::Rdata_008A7598, field_10));
        At<unsigned>(record, 0x8) = at04;
        At<float>(record, 0xc) = at08;
        At<float>(record, 0x10) = at0c;
        At<unsigned>(record, 0x18) = at14;
        At<unsigned>(record, 0x1c) = at18;
        At<float>(record, 0x14) = at10;
        At<unsigned>(record, 0x20) = at1c;
        At<unsigned>(record, 0x24) = at20;
        At<unsigned>(record, 0x28) = at24;
        At<unsigned>(record, 0x2c) = tag;
    }
    return record;
}

// 0x00631CC0 -- one dword from the argument, one from 0x0091F1C4.
void* EStopObjectEffect_MakeEvent_Callback(void* source) {
    unsigned char*& top = ArenaTop();
    unsigned char* const record = top;
    top = record + 0x10;
    if (record != nullptr) {
        const unsigned tag = EventScratch::Word(EventScratch::Slot::AuxiliaryKey);
        const unsigned first = At<unsigned>(source, 0x4);
        At<unsigned>(record, 0x4) = 0x10;
        At<unsigned>(record, 0x0) = NFS_AT_INT(rdata_008A75D8, __builtin_offsetof(::nfs::copy::Rdata_008A75D8, field_10));
        At<unsigned>(record, 0x8) = first;
        At<unsigned>(record, 0xc) = tag;
    }
    return record;
}

// 0x00631F50 -- two dwords.
void* ETips_MakeEvent_Callback(void* source) {
    unsigned char*& top = ArenaTop();
    unsigned char* const record = top;
    top = record + 0x10;
    if (record != nullptr) {
        const unsigned second = At<unsigned>(source, 0x8);
        const unsigned first = At<unsigned>(source, 0x4);
        At<unsigned>(record, 0x4) = 0x10;
        At<unsigned>(record, 0x0) = NFS_AT_INT(rdata_008A763C, __builtin_offsetof(::nfs::copy::Rdata_008A763C, field_10));
        At<unsigned>(record, 0x8) = first;
        At<unsigned>(record, 0xc) = second;
    }
    return record;
}

// 0x00632000 -- two dwords.
void* ETireBlown_MakeEvent_Callback(void* source) {
    unsigned char*& top = ArenaTop();
    unsigned char* const record = top;
    top = record + 0x10;
    if (record != nullptr) {
        const unsigned second = At<unsigned>(source, 0x8);
        const unsigned first = At<unsigned>(source, 0x4);
        At<unsigned>(record, 0x4) = 0x10;
        At<unsigned>(record, 0x0) = NFS_AT_INT(rdata_008A7654, __builtin_offsetof(::nfs::copy::Rdata_008A7654, field_08));
        At<unsigned>(record, 0x8) = first;
        At<unsigned>(record, 0xc) = second;
    }
    return record;
}

// 0x00632040 -- two dwords.
void* ETirePunctured_MakeEvent_Callback(void* source) {
    unsigned char*& top = ArenaTop();
    unsigned char* const record = top;
    top = record + 0x10;
    if (record != nullptr) {
        const unsigned second = At<unsigned>(source, 0x8);
        const unsigned first = At<unsigned>(source, 0x4);
        At<unsigned>(record, 0x4) = 0x10;
        At<unsigned>(record, 0x0) = NFS_AT_INT(rdata_008A7664, __builtin_offsetof(::nfs::copy::Rdata_008A7664, field_0C));
        At<unsigned>(record, 0x8) = first;
        At<unsigned>(record, 0xc) = second;
    }
    return record;
}

// 0x00632080 -- one dword from the argument, one from 0x0091F1C4.
void* ETriggerMomentNIS_MakeEvent_Callback(void* source) {
    unsigned char*& top = ArenaTop();
    unsigned char* const record = top;
    top = record + 0x10;
    if (record != nullptr) {
        const unsigned tag = EventScratch::Word(EventScratch::Slot::AuxiliaryKey);
        const unsigned first = At<unsigned>(source, 0x4);
        At<unsigned>(record, 0x4) = 0x10;
        At<unsigned>(record, 0x0) = NFS_AT_INT(rdata_008A7678, __builtin_offsetof(::nfs::copy::Rdata_008A7678, field_10));
        At<unsigned>(record, 0x8) = first;
        At<unsigned>(record, 0xc) = tag;
    }
    return record;
}

// 0x00632120 -- two dwords.
void* ETuneVehicle_MakeEvent_Callback(void* source) {
    unsigned char*& top = ArenaTop();
    unsigned char* const record = top;
    top = record + 0x10;
    if (record != nullptr) {
        const unsigned second = At<unsigned>(source, 0x8);
        const unsigned first = At<unsigned>(source, 0x4);
        At<unsigned>(record, 0x4) = 0x10;
        At<unsigned>(record, 0x0) = NFS_AT_INT(rdata_008A7690, __builtin_offsetof(::nfs::copy::Rdata_008A7690, field_14));
        At<unsigned>(record, 0x8) = first;
        At<unsigned>(record, 0xc) = second;
    }
    return record;
}

// 0x006321F0 -- seven dwords, all of them plain copies. The original walks the
// argument through two lea-held cursors, +0x08 and +0x14, which is what a
// pair of three-word structures looks like after the optimiser; the values
// that land in the record are the seven dwords from +0x04 to +0x1C. The last
// two words of the 0x30 record are not written.
void* EVehicleReset_MakeEvent_Callback(void* source) {
    unsigned char*& top = ArenaTop();
    unsigned char* const record = top;
    top = record + 0x30;
    if (record != nullptr) {
        const unsigned at04 = At<unsigned>(source, 0x4);
        const unsigned at08 = At<unsigned>(source, 0x8);
        const unsigned at0c = At<unsigned>(source, 0xc);
        const unsigned at10 = At<unsigned>(source, 0x10);
        const unsigned at14 = At<unsigned>(source, 0x14);
        const unsigned at18 = At<unsigned>(source, 0x18);
        const unsigned at1c = At<unsigned>(source, 0x1c);
        At<unsigned>(record, 0x8) = at04;
        At<unsigned>(record, 0x4) = 0x30;
        At<unsigned>(record, 0x0) = NFS_AT_INT(rdata_008A76D8, __builtin_offsetof(::nfs::copy::Rdata_008A76D8, field_14));
        At<unsigned>(record, 0x18) = at14;
        At<unsigned>(record, 0x1c) = at18;
        At<unsigned>(record, 0xc) = at08;
        At<unsigned>(record, 0x20) = at1c;
        At<unsigned>(record, 0x10) = at0c;
        At<unsigned>(record, 0x14) = at10;
    }
    return record;
}

// ---------------------------------------------------------------------------
// Records built only when the argument holds the expected number of elements.
//
// The count comes from 0x00605A50, which is ours; the elements come back
// through 0x0060B060 (a float, ours as well) or 0x00614D10 (a pointer, still
// the game's). All six answer zero in eax whichever way they go.
// ---------------------------------------------------------------------------

// 0x0062ECF0 -- four elements, read back highest index first and written to
// the record lowest index first.
int Make_62ecf0(void* source) {
    if (::nfs::lua::ValueStack::Count(static_cast<const ::nfs::lua::ValueStack*>(source)) != 4) {
        return 0;
    }
    unsigned char*& top = ArenaTop();
    unsigned char* const record = top;
    top = record + 0x20;
    if (record != nullptr) {
        const float fourth = static_cast<::nfs::lua::ValueStack*>(source)->Number(4);
        const float third = static_cast<::nfs::lua::ValueStack*>(source)->Number(3);
        const float second = static_cast<::nfs::lua::ValueStack*>(source)->Number(2);
        const float first = static_cast<::nfs::lua::ValueStack*>(source)->Number(1);
        At<float>(record, 0x8) = first;
        At<unsigned>(record, 0x4) = 0x20;
        At<unsigned>(record, 0x0) = NFS_AT_INT(rdata_008A709C, __builtin_offsetof(::nfs::copy::Rdata_008A709C, field_10));
        At<float>(record, 0xc) = second;
        At<float>(record, 0x10) = third;
        At<float>(record, 0x14) = fourth;
    }
    return 0;
}

// 0x00630060 -- one element, taken as a pointer rather than a float.
int MakeRandomEventListFromLua(void* source) {
    if (::nfs::lua::ValueStack::Count(static_cast<const ::nfs::lua::ValueStack*>(source)) != 1) {
        return 0;
    }
    unsigned char*& top = ArenaTop();
    unsigned char* const record = top;
    top = record + 0x10;
    if (record != nullptr) {
        void* const first = const_cast<char*>(::nfs::lua::ScalarTextConversion::Text(
            static_cast<::nfs::lua::ValueStack*>(source), 1));
        RandomEventListEvent::Initialize(
            reinterpret_cast<RandomEventListEvent*>(record), first);
    }
    return 0;
}

// 0x00630DD0 -- two elements, both floats.
int Make_630dd0(void* source) {
    if (::nfs::lua::ValueStack::Count(static_cast<const ::nfs::lua::ValueStack*>(source)) != 2) {
        return 0;
    }
    unsigned char*& top = ArenaTop();
    unsigned char* const record = top;
    top = record + 0x10;
    if (record != nullptr) {
        const float second = static_cast<::nfs::lua::ValueStack*>(source)->Number(2);
        const float first = static_cast<::nfs::lua::ValueStack*>(source)->Number(1);
        At<float>(record, 0x8) = first;
        At<unsigned>(record, 0x4) = 0x10;
        At<unsigned>(record, 0x0) = NFS_AT_INT(rdata_008A7454, __builtin_offsetof(::nfs::copy::Rdata_008A7454, field_1C));
        At<float>(record, 0xc) = second;
    }
    return 0;
}

// 0x00630E80 -- one element as a float, plus the dword at 0x0091F1B8.
int Make_630e80(void* source) {
    if (::nfs::lua::ValueStack::Count(static_cast<const ::nfs::lua::ValueStack*>(source)) != 1) {
        return 0;
    }
    unsigned char*& top = ArenaTop();
    unsigned char* const record = top;
    top = record + 0x10;
    if (record != nullptr) {
        const unsigned tag = EventScratch::Word(EventScratch::Slot::SourceKey);
        const float first = static_cast<::nfs::lua::ValueStack*>(source)->Number(1);
        At<unsigned>(record, 0xc) = tag;
        At<float>(record, 0x8) = first;
        At<unsigned>(record, 0x4) = 0x10;
        At<unsigned>(record, 0x0) = NFS_AT_INT(rdata_008A7478, __builtin_offsetof(::nfs::copy::Rdata_008A7478, field_0C));
    }
    return 0;
}

// 0x006312D0 -- one element as a pointer.
int Make_6312d0(void* source) {
    if (::nfs::lua::ValueStack::Count(static_cast<const ::nfs::lua::ValueStack*>(source)) != 1) {
        return 0;
    }
    unsigned char*& top = ArenaTop();
    unsigned char* const record = top;
    top = record + 0x10;
    if (record != nullptr) {
        void* const first = const_cast<char*>(::nfs::lua::ScalarTextConversion::Text(
            static_cast<::nfs::lua::ValueStack*>(source), 1));
        At<unsigned>(record, 0x4) = 0x10;
        At<unsigned>(record, 0x0) = NFS_AT_INT(rdata_008A7500, __builtin_offsetof(::nfs::copy::Rdata_008A7500, field_14));
        At<void*>(record, 0x8) = first;
    }
    return 0;
}

// 0x006320C0 -- one element as a pointer, plus the dword at 0x0091F1C4.
int Make_6320c0(void* source) {
    if (::nfs::lua::ValueStack::Count(static_cast<const ::nfs::lua::ValueStack*>(source)) != 1) {
        return 0;
    }
    unsigned char*& top = ArenaTop();
    unsigned char* const record = top;
    top = record + 0x10;
    if (record != nullptr) {
        const unsigned tag = EventScratch::Word(EventScratch::Slot::AuxiliaryKey);
        void* const first = const_cast<char*>(::nfs::lua::ScalarTextConversion::Text(
            static_cast<::nfs::lua::ValueStack*>(source), 1));
        At<unsigned>(record, 0xc) = tag;
        At<void*>(record, 0x8) = first;
        At<unsigned>(record, 0x4) = 0x10;
        At<unsigned>(record, 0x0) = NFS_AT_INT(rdata_008A7678, __builtin_offsetof(::nfs::copy::Rdata_008A7678, field_10));
    }
    return 0;
}

// ---------------------------------------------------------------------------
// The one initialiser whose memory the caller owns.
// ---------------------------------------------------------------------------

// 0x006300B0 -- the object at ecx is filled in place: the hashed name of
// "ExplosionParams" through +0x00 (0x006244C0 is ours and is called by name),
// a fixed key at +0x04, the object's own address at +0x08, then five dwords,
// two bytes and one more dword out of the eight stack arguments. It hands the
// object back in eax and takes its own arguments off the stack, ret 0x20.
void* NFS_THISCALL Init_6300b0(void* self, void* first, void* second,
                               void* third, void* fourth, void* fifth,
                               unsigned char sixth, unsigned char seventh,
                               void* eighth) {
    nfs::message::ExplosionParams_TypeName(&At<unsigned>(self, 0x0));
    At<unsigned>(self, 0x4) = 0xa6b47fac;
    At<void*>(self, 0x10) = fourth;
    At<void*>(self, 0x14) = first;
    At<void*>(self, 0x1c) = second;
    At<void*>(self, 0x18) = third;
    At<void*>(self, 0x20) = fifth;
    At<unsigned char>(self, 0x25) = seventh;
    At<void*>(self, 0x8) = self;
    At<unsigned char>(self, 0x24) = sixth;
    At<void*>(self, 0x28) = eighth;
    return self;
}

}  // namespace nfs::message

NFS_BIND_CODE(0x0062ecf0, nfs::message::Make_62ecf0);
NFS_DIAGNOSTIC_CODE(0x0062ecf0, nfs::message::Make_62ecf0);
NFS_BIND_CODE(0x0062f360, nfs::message::EPause_MakeEvent_Callback);
NFS_DIAGNOSTIC_CODE(0x0062f360, nfs::message::EPause_MakeEvent_Callback);
NFS_BIND_CODE(0x0062f3a0, nfs::message::EPerfectLaunch_MakeEvent_Callback);
NFS_DIAGNOSTIC_CODE(0x0062f3a0, nfs::message::EPerfectLaunch_MakeEvent_Callback);
NFS_BIND_CODE(0x0062f3e0, nfs::message::EPerfectShift_MakeEvent_Callback);
NFS_DIAGNOSTIC_CODE(0x0062f3e0, nfs::message::EPerfectShift_MakeEvent_Callback);
NFS_BIND_CODE(0x0062f590, nfs::message::EPlayerShift_MakeEvent_Callback);
NFS_DIAGNOSTIC_CODE(0x0062f590, nfs::message::EPlayerShift_MakeEvent_Callback);
NFS_BIND_CODE(0x0062fb90, nfs::message::EProcessAreaStimulus_MakeEvent_Callback);
NFS_DIAGNOSTIC_CODE(0x0062fb90, nfs::message::EProcessAreaStimulus_MakeEvent_Callback);
NFS_BIND_CODE(0x0062fd20, nfs::message::EProcessStimulus_MakeEvent_Callback);
NFS_DIAGNOSTIC_CODE(0x0062fd20, nfs::message::EProcessStimulus_MakeEvent_Callback);
NFS_BIND_CODE(0x00630060, nfs::message::MakeRandomEventListFromLua);
NFS_DIAGNOSTIC_CODE(0x00630060, nfs::message::MakeRandomEventListFromLua);
NFS_BIND_CODE(0x006300b0, nfs::message::Init_6300b0);
NFS_DIAGNOSTIC_CODE(0x006300b0, nfs::message::Init_6300b0);
NFS_BIND_CODE(0x00630140, nfs::message::ERandomExplosion_MakeEvent_Callback);
NFS_DIAGNOSTIC_CODE(0x00630140, nfs::message::ERandomExplosion_MakeEvent_Callback);
NFS_BIND_CODE(0x00630460, nfs::message::ERequestEventInfoDialog_MakeEvent_Callback);
NFS_DIAGNOSTIC_CODE(0x00630460, nfs::message::ERequestEventInfoDialog_MakeEvent_Callback);
NFS_BIND_CODE(0x00630690, nfs::message::EResetSystem_MakeEvent_Callback);
NFS_DIAGNOSTIC_CODE(0x00630690, nfs::message::EResetSystem_MakeEvent_Callback);
NFS_BIND_CODE(0x006309e0, nfs::message::EScheduleEvent_MakeEvent_Callback);
NFS_DIAGNOSTIC_CODE(0x006309e0, nfs::message::EScheduleEvent_MakeEvent_Callback);
NFS_BIND_CODE(0x00630a90, nfs::message::EScheduleEventUpdate_MakeEvent_Callback);
NFS_DIAGNOSTIC_CODE(0x00630a90, nfs::message::EScheduleEventUpdate_MakeEvent_Callback);
NFS_BIND_CODE(0x00630c10, nfs::message::ESetPlayerCarReset_MakeEvent_Callback);
NFS_DIAGNOSTIC_CODE(0x00630c10, nfs::message::ESetPlayerCarReset_MakeEvent_Callback);
NFS_BIND_CODE(0x00630d90, nfs::message::ESetSimRate_MakeEvent_Callback);
NFS_DIAGNOSTIC_CODE(0x00630d90, nfs::message::ESetSimRate_MakeEvent_Callback);
NFS_BIND_CODE(0x00630dd0, nfs::message::Make_630dd0);
NFS_DIAGNOSTIC_CODE(0x00630dd0, nfs::message::Make_630dd0);
NFS_BIND_CODE(0x00630e40, nfs::message::EShockObject_MakeEvent_Callback);
NFS_DIAGNOSTIC_CODE(0x00630e40, nfs::message::EShockObject_MakeEvent_Callback);
NFS_BIND_CODE(0x00630e80, nfs::message::Make_630e80);
NFS_DIAGNOSTIC_CODE(0x00630e80, nfs::message::Make_630e80);
NFS_BIND_CODE(0x006312d0, nfs::message::Make_6312d0);
NFS_DIAGNOSTIC_CODE(0x006312d0, nfs::message::Make_6312d0);
NFS_BIND_CODE(0x006316d0, nfs::message::EShowTimeExtension_MakeEvent_Callback);
NFS_DIAGNOSTIC_CODE(0x006316d0, nfs::message::EShowTimeExtension_MakeEvent_Callback);
NFS_BIND_CODE(0x00631810, nfs::message::ESndGameState_MakeEvent_Callback);
NFS_DIAGNOSTIC_CODE(0x00631810, nfs::message::ESndGameState_MakeEvent_Callback);
NFS_BIND_CODE(0x006318c0, nfs::message::ESpawnExplosion_MakeEvent_Callback);
NFS_DIAGNOSTIC_CODE(0x006318c0, nfs::message::ESpawnExplosion_MakeEvent_Callback);
NFS_BIND_CODE(0x00631cc0, nfs::message::EStopObjectEffect_MakeEvent_Callback);
NFS_DIAGNOSTIC_CODE(0x00631cc0, nfs::message::EStopObjectEffect_MakeEvent_Callback);
NFS_BIND_CODE(0x00631f50, nfs::message::ETips_MakeEvent_Callback);
NFS_DIAGNOSTIC_CODE(0x00631f50, nfs::message::ETips_MakeEvent_Callback);
NFS_BIND_CODE(0x00632000, nfs::message::ETireBlown_MakeEvent_Callback);
NFS_DIAGNOSTIC_CODE(0x00632000, nfs::message::ETireBlown_MakeEvent_Callback);
NFS_BIND_CODE(0x00632040, nfs::message::ETirePunctured_MakeEvent_Callback);
NFS_DIAGNOSTIC_CODE(0x00632040, nfs::message::ETirePunctured_MakeEvent_Callback);
NFS_BIND_CODE(0x00632080, nfs::message::ETriggerMomentNIS_MakeEvent_Callback);
NFS_DIAGNOSTIC_CODE(0x00632080, nfs::message::ETriggerMomentNIS_MakeEvent_Callback);
NFS_BIND_CODE(0x006320c0, nfs::message::Make_6320c0);
NFS_DIAGNOSTIC_CODE(0x006320c0, nfs::message::Make_6320c0);
NFS_BIND_CODE(0x00632120, nfs::message::ETuneVehicle_MakeEvent_Callback);
NFS_DIAGNOSTIC_CODE(0x00632120, nfs::message::ETuneVehicle_MakeEvent_Callback);
NFS_BIND_CODE(0x006321f0, nfs::message::EVehicleReset_MakeEvent_Callback);
NFS_DIAGNOSTIC_CODE(0x006321f0, nfs::message::EVehicleReset_MakeEvent_Callback);
