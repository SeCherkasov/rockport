#include "core/original_data/shared/gameplay_numeric_constants.h"
#include "core/hook.h"
#include "game/math/vectors/vector_constants.h"
#include "game/world/roads/road_network_publication.h"
#include "core/original.h"
#include "game/world/roads/wroadnav.h"
#include "game/ai/navigation/wroadsegment.h"
#include "core/original_data/shared/objects.h"
#include "game/world/original_data/objects.h"

// Leaves of one subsystem, 0x00764480..0x007659ba, taken as a block because
// they all read the same four global tables and nothing else. None of them
// calls anything, none of them allocates, none of them carries an SEH frame:
// what they do is index a table, copy a field, clamp a counter or flip a flag
// bit, and every one of them is decided by its own bytes alone.
//
// The tables are pointer variables, not arrays: the original loads the pointer
// out of .bss and only then indexes it, so the same is done here. Four of them
// appear, each with a stride of its own -- 0x009b38b8 with 0x40, 0x009b38bc
// with 0x20, 0x009b38c0 with 0x16, and 0x009b38c8 with 0x8. Two counters,
// 0x009b3874 and 0x009b3880, say how long the first two are; note that the
// original compares against 0x009b3874 signed in WRoadNetwork_ResetRaceSegments and
// unsigned in WRoadNetwork_ResetShortcuts, and both are kept as written.
//
// The float constants are read from their own addresses rather than spelled
// as literals, because that is what the disassembly does and because
// `make consts` reads the addresses, not the values. For the record they are
// 0x008b5b30 = -1/127, 0x00890bf0 = +1/127, 0x00890980 = 1/65536 and
// 0x00891214 = 2^32, the last one being the tail of the unsigned-to-float
// idiom MSVC emits whether or not the value can actually go negative.

namespace nfs::ai {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// The three tables that are indexed by more than one function here. Each of
// them is a pointer held in .bss, reloaded on every use exactly as the
// original reloads it.

// Records of 0x16 bytes: two identifiers at +0x00 and +0x02, a flag byte at
// +0x0a, a second flag byte at +0x0b, a signed index at +0x06.
unsigned char* RecordAt(int index) {
    return reinterpret_cast<unsigned char*>(::nfs::world::PublishedRoadNetwork().segments) + index * 0x16;
}

// Entries of 0x20 bytes, the first three dwords of which are copied around as
// a triple.
unsigned char* EntryAt(int index) {
    return reinterpret_cast<unsigned char*>(::nfs::world::PublishedRoadNetwork().nodes) + index * 0x20;
}

// Slots of 8 bytes with a byte field at +0x04.
unsigned char* SlotAt(int index) {
    return reinterpret_cast<unsigned char*>(::nfs::world::PublishedRoadNetwork().roads) + index * 0x8;
}

// The four dwords at 0x008a2fd0 are {0, 0, 0, 1.0f}; every constructor below
// copies them into +0x18 as dword moves, so they are copied as dwords here.
void CopyDefaultQuaternion(void* self) {
    At<unsigned>(self, 0x18) = ::nfs::math::vectorConstants.identityQuaternion[0];
    At<unsigned>(self, 0x1c) = ::nfs::math::vectorConstants.identityQuaternion[1];
    At<unsigned>(self, 0x20) = ::nfs::math::vectorConstants.identityQuaternion[2];
    At<unsigned>(self, 0x24) = ::nfs::math::vectorConstants.identityQuaternion[3];
}

}  // namespace

// Four constructors of one tagged object, distinguished by the tag they put at
// +0x00 and by which of their arguments they keep. All four leave `this` in
// eax the way MSVC leaves it; none of them writes every field, and the gaps
// are the original's, not an omission here -- the tag-0 form never touches
// +0x3c, the tag-1 form never touches +0x08, and so on.

void* NFS_THISCALL Construct_764480(void* self) {
    At<unsigned>(self, 0x0) = 0;
    CopyDefaultQuaternion(self);
    At<unsigned>(self, 0x28) = 0;
    At<unsigned>(self, 0x2c) = 0;
    At<unsigned>(self, 0x30) = 0;
    At<unsigned>(self, 0x34) = 0;
    At<unsigned>(self, 0x38) = 0;
    return self;
}

void* NFS_THISCALL Construct_7644c0(void* self, unsigned first, unsigned second,
                                    const unsigned* pair) {
    At<unsigned>(self, 0x0) = 1;
    CopyDefaultQuaternion(self);
    At<unsigned>(self, 0x28) = pair[0];
    At<unsigned>(self, 0x2c) = pair[1];
    At<unsigned>(self, 0x30) = second;
    At<unsigned>(self, 0x34) = first;
    At<unsigned>(self, 0x38) = 0;
    At<unsigned>(self, 0x3c) = 0;
    At<unsigned>(self, 0x4) = second;
    return self;
}

void* NFS_THISCALL Construct_764520(void* self, unsigned first,
                                    const unsigned* pair) {
    At<unsigned>(self, 0x0) = 2;
    CopyDefaultQuaternion(self);
    At<unsigned>(self, 0x28) = pair[0];
    At<unsigned>(self, 0x2c) = pair[1];
    At<unsigned>(self, 0x30) = 0;
    At<unsigned>(self, 0x34) = 0;
    At<unsigned>(self, 0x38) = first;
    At<unsigned>(self, 0x3c) = 0;
    return self;
}

void* NFS_THISCALL Construct_764580(void* self, unsigned first,
                                    const unsigned* quaternion,
                                    const unsigned* pair) {
    At<unsigned>(self, 0x0) = 3;
    At<unsigned>(self, 0x8) = quaternion[0];
    At<unsigned>(self, 0xc) = quaternion[1];
    At<unsigned>(self, 0x10) = quaternion[2];
    At<unsigned>(self, 0x14) = quaternion[3];
    CopyDefaultQuaternion(self);
    At<unsigned>(self, 0x28) = pair[0];
    At<unsigned>(self, 0x2c) = pair[1];
    At<unsigned>(self, 0x30) = 0;
    At<unsigned>(self, 0x34) = 0;
    At<unsigned>(self, 0x38) = 0;
    At<unsigned>(self, 0x3c) = first;
    return self;
}

// Four byte counters at +0x08..+0x0b added up, scaled by four and offset by a
// header of 0x14 -- the size of something whose element count is the sum.
unsigned NFS_THISCALL SumBytesScaled_764600(void* self) {
    const unsigned total = At<unsigned char>(self, 0xa) +
                           At<unsigned char>(self, 0xb) +
                           At<unsigned char>(self, 0x9) +
                           At<unsigned char>(self, 0x8);
    return total * 4 + 0x14;
}

// A 16-bit field turned into a float in units of 1/256: the word is shifted up
// by eight and divided by 65536. The `fadd 2^32` under the sign test is the
// unsigned-to-float tail MSVC always emits; it cannot be reached here, because
// a zero-extended word shifted left by eight never reaches bit 31. It is kept
// so that the shape stays the shape the original has.
float NFS_THISCALL WordToFloat_764620(void* self) {
    const int raw = static_cast<int>(
        static_cast<unsigned>(At<unsigned short>(self, 0x0)) << 8);
    float value = static_cast<float>(raw);
    if (raw < 0) {
        value += Global<const float>(NFS_AT(sharedUnsigned32WrapFloat));
    }
    return value * Global<const float>(NFS_AT(sharedFixed16Unit));
}

// Two byte fields, +0x00 a limit and +0x01 a position. With the flag set the
// answer is how much room is left, without it the position itself.
int NFS_THISCALL SelectExtent_764640(void* self, unsigned char use_span) {
    if (use_span == 0) {
        return At<unsigned char>(self, 0x1);
    }
    return At<unsigned char>(self, 0x0) - At<unsigned char>(self, 0x1);
}

// Position plus a delta, capped one below the limit. The comparison is signed.
int NFS_THISCALL ClampForward_764660(void* self, int delta) {
    const int limit = At<unsigned char>(self, 0x0);
    const int value = At<unsigned char>(self, 0x1) + delta;
    return value < limit ? value : limit - 1;
}

// Position minus a delta and one more, floored at zero.
int NFS_THISCALL ClampBackward_764680(void* self, int delta) {
    const int value = At<unsigned char>(self, 0x1) - delta - 1;
    return value >= 0 ? value : 0;
}

// The two above under one roof, the direction coming in as the second
// argument. The position is loaded before the branch, as in the original.
int NFS_THISCALL StepClamped_764690(void* self, int delta,
                                    unsigned char forward) {
    const int start = At<unsigned char>(self, 0x1);
    if (forward == 0) {
        const int value = start - delta - 1;
        return value >= 0 ? value : 0;
    }
    const int limit = At<unsigned char>(self, 0x0);
    const int value = start + delta;
    return value < limit ? value : limit - 1;
}

// The same again, except that the direction is not passed in but derived: the
// original xors the two byte arguments and branches on zero, so it steps
// forward when they differ and backward when they agree.
int NFS_THISCALL StepClampedIfDiffer_7646c0(void* self, int delta,
                                            unsigned char first,
                                            unsigned char second) {
    const int start = At<unsigned char>(self, 0x1);
    if (first == second) {
        const int value = start - delta - 1;
        return value >= 0 ? value : 0;
    }
    const int limit = At<unsigned char>(self, 0x0);
    const int value = start + delta;
    return value < limit ? value : limit - 1;
}

// A linear search over the inline word array at +0x12, whose length is the
// byte at +0x10. Only al carries the answer -- the original leaves the loop
// counter in the upper bytes of eax on the miss path.
bool NFS_THISCALL WRoadNode_IsSegment(void* self, unsigned short key) {
    const int count = At<unsigned char>(self, 0x10);
    const unsigned short* const words = &At<unsigned short>(self, 0x12);
    for (int index = 0; index < count; ++index) {
        if (words[index] == key) {
            return true;
        }
    }
    return false;
}

// Plain indexing of the 0x40-stride table.
void* NFS_STDCALL SlotAt_764bd0(int index) {
    return reinterpret_cast<unsigned char*>(::nfs::world::PublishedRoadNetwork().profiles) + index * 0x40;
}

// A dword state at +0x7c that counts as set unless it is 0 or 5.
bool NFS_THISCALL TestState_764cb0(void* self) {
    const int state = At<int>(self, 0x7c);
    return state != 0 && state != 5;
}

// The signed index the record named by +0x8e keeps at its own +0x06. Only ax
// is written, so the answer is sixteen bits wide.
short NFS_THISCALL RecordIndex_764d00(void* self) {
    return *reinterpret_cast<const short*>(RecordAt(At<short>(self, 0x8e)) + 6);
}

// One byte into two fields.
void NFS_THISCALL StoreByteTwice_764d20(void* self, unsigned char value) {
    At<unsigned char>(self, 0x2c3) = value;
    At<unsigned char>(self, 0x2c1) = value;
}

// One dword into three fields, in the original's order: +0x2c4, +0x2cc,
// +0x2c8.
void NFS_THISCALL StoreThrice_764d40(void* self, unsigned value) {
    At<unsigned>(self, 0x2c4) = value;
    At<unsigned>(self, 0x2cc) = value;
    At<unsigned>(self, 0x2c8) = value;
}

// A three-field record at +0x2d8: a byte cleared, a word and a dword taken
// from the arguments.
void NFS_THISCALL StoreEvent_764d80(void* self, unsigned short kind,
                                    unsigned payload) {
    At<unsigned char>(self, 0x2d8) = 0;
    At<unsigned short>(self, 0x2da) = kind;
    At<unsigned>(self, 0x2dc) = payload;
}

// The entry named by the signed word at +0x0c.
void* NFS_THISCALL EntryOf_764eb0(void* self) {
    return EntryAt(At<short>(self, 0xc));
}

// Whether the object still refers to the same thing the argument does: the
// dword at +0x34 must equal the argument's word at +0x0a, and the pointer at
// +0x30 must be either null or the entry the argument's word at +0x0c names.
bool NFS_THISCALL Matches_764f40(void* self, void* other) {
    if (At<int>(self, 0x34) != At<short>(other, 0xa)) {
        return false;
    }
    const void* const entry = At<void*>(self, 0x30);
    if (entry == nullptr) {
        return true;
    }
    return entry == EntryAt(At<short>(other, 0xc));
}

// The first record of the chain that carries bit 0x80 of +0x0a answers with
// the slot byte its +0x06 names; if the state is not 3, the chain is empty or
// no record carries the bit, the answer is 0xff. Only al is written on the
// miss path, so the answer is one byte wide.
unsigned char NFS_THISCALL FirstMarkedSlot_765350(void* self) {
    if (At<int>(self, 0x78) == 3) {
        const int count = static_cast<::nfs::world::WRoadNav*>(self)->field_2e0;
        const unsigned short* const chain = At<unsigned short*>(self, 0x2e4);
        for (int index = 0; index < count; ++index) {
            unsigned char* const record = RecordAt(chain[index]);
            if (((record[0xa] >> 7) & 1) != 0) {
                const short slot = *reinterpret_cast<const short*>(record + 6);
                return SlotAt(slot)[0x4];
            }
        }
    }
    return 0xff;
}

// The two entries a pair of words names, written out as pointers.
void NFS_STDCALL EntryPair_7653e0(const unsigned short* pair, void** out) {
    out[0] = EntryAt(pair[0]);
    out[1] = EntryAt(pair[1]);
}

// The first three dwords of each of those two entries, copied out. Both
// pointers are resolved before either copy starts.
void NFS_STDCALL CopyEntryPair_7655c0(const unsigned short* pair,
                                      unsigned* first, unsigned* second) {
    const unsigned* const head = reinterpret_cast<const unsigned*>(EntryAt(pair[0]));
    const unsigned* const tail = reinterpret_cast<const unsigned*>(EntryAt(pair[1]));
    first[0] = head[0];
    first[1] = head[1];
    first[2] = head[2];
    second[0] = tail[0];
    second[1] = tail[1];
    second[2] = tail[2];
}

// Given a pair of words and one of the two entries they name, the other one --
// and the first of the two again if the argument is neither.
void* NFS_STDCALL WRoadNetwork_GetSegmentOppNode(const unsigned short* pair,
                                    const void* current) {
    unsigned char* const head = EntryAt(pair[0]);
    unsigned char* const tail = EntryAt(pair[1]);
    return current == head ? tail : head;
}

// A linear search over the chain at +0x2e4, whose length is at +0x2e0.
bool NFS_THISCALL ContainsWord_7658b0(void* self, unsigned short key) {
    const unsigned short* const chain = At<unsigned short*>(self, 0x2e4);
    if (chain == nullptr) {
        return false;
    }
    const int count = At<int>(self, 0x2e0);
    for (int index = 0; index < count; ++index) {
        if (chain[index] == key) {
            return true;
        }
    }
    return false;
}

// Whether the entry the object currently points at is one of the two the next
// link of its chain names.
//
// The target is found through the 0x16-byte record table read as a flat array
// of words: the row is the signed word at +0x8e, the column the signed byte at
// +0x8c, and a row is eleven words wide. The chain is then searched for that
// same row index, and the record one step past the hit supplies the two words
// whose entries are compared against the target. A miss in the search leaves
// the index at the count, so the step past it fails the bound check and the
// answer is false -- which is also the answer when the state is not 3, the
// flag at +0x50 is clear, or the chain is empty.
bool NFS_THISCALL WRoadNav_OnPath(void* self) {
    auto* const nav = static_cast<::nfs::world::WRoadNav*>(self);
    if (At<int>(self, 0x78) != 3) {
        return false;
    }
    if (nav->field_50 == 0) {
        return false;
    }
    const unsigned short* const chain = At<unsigned short*>(self, 0x2e4);
    if (chain == nullptr) {
        return false;
    }
    const int count = nav->field_2e0;
    if (count <= 0) {
        return false;
    }

    const int row = At<short>(self, 0x8e);
    const int column = At<signed char>(self, 0x8c);
    const unsigned short cell = reinterpret_cast<const unsigned short*>(
        reinterpret_cast<unsigned char*>(::nfs::world::PublishedRoadNetwork().segments))[row * 0xb + column];
    const unsigned char* const target = EntryAt(cell);

    int index = 0;
    while (index < count && row != static_cast<int>(chain[index])) {
        ++index;
    }
    ++index;
    if (index >= count) {
        return false;
    }

    const unsigned char* const record = RecordAt(chain[index]);
    const unsigned char* const head =
        EntryAt(*reinterpret_cast<const unsigned short*>(record));
    const unsigned char* const tail =
        EntryAt(*reinterpret_cast<const unsigned short*>(record + 2));
    return target == head || target == tail;
}

}  // namespace nfs::ai

NFS_BIND_CODE(0x00764480, nfs::ai::Construct_764480);
NFS_DIAGNOSTIC_CODE(0x00764480, nfs::ai::Construct_764480);
NFS_BIND_CODE(0x007644c0, nfs::ai::Construct_7644c0);
NFS_DIAGNOSTIC_CODE(0x007644c0, nfs::ai::Construct_7644c0);
NFS_BIND_CODE(0x00764520, nfs::ai::Construct_764520);
NFS_DIAGNOSTIC_CODE(0x00764520, nfs::ai::Construct_764520);
NFS_BIND_CODE(0x00764580, nfs::ai::Construct_764580);
NFS_DIAGNOSTIC_CODE(0x00764580, nfs::ai::Construct_764580);
NFS_BIND_CODE(0x00764600, nfs::ai::SumBytesScaled_764600);
NFS_DIAGNOSTIC_CODE(0x00764600, nfs::ai::SumBytesScaled_764600);
NFS_BIND_CODE(0x00764620, nfs::ai::WordToFloat_764620);
NFS_DIAGNOSTIC_CODE(0x00764620, nfs::ai::WordToFloat_764620);
NFS_BIND_CODE(0x00764640, nfs::ai::SelectExtent_764640);
NFS_DIAGNOSTIC_CODE(0x00764640, nfs::ai::SelectExtent_764640);
NFS_BIND_CODE(0x00764660, nfs::ai::ClampForward_764660);
NFS_DIAGNOSTIC_CODE(0x00764660, nfs::ai::ClampForward_764660);
NFS_BIND_CODE(0x00764680, nfs::ai::ClampBackward_764680);
NFS_DIAGNOSTIC_CODE(0x00764680, nfs::ai::ClampBackward_764680);
NFS_BIND_CODE(0x00764690, nfs::ai::StepClamped_764690);
NFS_DIAGNOSTIC_CODE(0x00764690, nfs::ai::StepClamped_764690);
NFS_BIND_CODE(0x007646c0, nfs::ai::StepClampedIfDiffer_7646c0);
NFS_DIAGNOSTIC_CODE(0x007646c0, nfs::ai::StepClampedIfDiffer_7646c0);
NFS_BIND_CODE(0x007646f0, nfs::ai::WRoadNode_IsSegment);
NFS_DIAGNOSTIC_CODE(0x007646f0, nfs::ai::WRoadNode_IsSegment);
// 0x00764850 is owned by WRoadSegment in navigation/road_segment_direction.cpp.
NFS_BIND_CODE(0x00764bd0, nfs::ai::SlotAt_764bd0);
NFS_DIAGNOSTIC_CODE(0x00764bd0, nfs::ai::SlotAt_764bd0);
NFS_BIND_CODE(0x00764cb0, nfs::ai::TestState_764cb0);
NFS_DIAGNOSTIC_CODE(0x00764cb0, nfs::ai::TestState_764cb0);
NFS_BIND_CODE(0x00764d00, nfs::ai::RecordIndex_764d00);
NFS_DIAGNOSTIC_CODE(0x00764d00, nfs::ai::RecordIndex_764d00);
NFS_BIND_CODE(0x00764d20, nfs::ai::StoreByteTwice_764d20);
NFS_DIAGNOSTIC_CODE(0x00764d20, nfs::ai::StoreByteTwice_764d20);
NFS_BIND_CODE(0x00764d40, nfs::ai::StoreThrice_764d40);
NFS_DIAGNOSTIC_CODE(0x00764d40, nfs::ai::StoreThrice_764d40);
NFS_BIND_CODE(0x00764d80, nfs::ai::StoreEvent_764d80);
NFS_DIAGNOSTIC_CODE(0x00764d80, nfs::ai::StoreEvent_764d80);
NFS_BIND_CODE(0x00764eb0, nfs::ai::EntryOf_764eb0);
NFS_DIAGNOSTIC_CODE(0x00764eb0, nfs::ai::EntryOf_764eb0);
NFS_BIND_CODE(0x00764f40, nfs::ai::Matches_764f40);
NFS_DIAGNOSTIC_CODE(0x00764f40, nfs::ai::Matches_764f40);
NFS_BIND_CODE(0x00765350, nfs::ai::FirstMarkedSlot_765350);
NFS_DIAGNOSTIC_CODE(0x00765350, nfs::ai::FirstMarkedSlot_765350);
NFS_BIND_CODE(0x007653e0, nfs::ai::EntryPair_7653e0);
NFS_DIAGNOSTIC_CODE(0x007653e0, nfs::ai::EntryPair_7653e0);
NFS_BIND_CODE(0x007655c0, nfs::ai::CopyEntryPair_7655c0);
NFS_DIAGNOSTIC_CODE(0x007655c0, nfs::ai::CopyEntryPair_7655c0);
NFS_BIND_CODE(0x00765730, nfs::ai::WRoadNetwork_GetSegmentOppNode);
NFS_DIAGNOSTIC_CODE(0x00765730, nfs::ai::WRoadNetwork_GetSegmentOppNode);
NFS_BIND_CODE(0x007658b0, nfs::ai::ContainsWord_7658b0);
NFS_DIAGNOSTIC_CODE(0x007658b0, nfs::ai::ContainsWord_7658b0);
NFS_BIND_CODE(0x007658f0, nfs::ai::WRoadNav_OnPath);
NFS_DIAGNOSTIC_CODE(0x007658f0, nfs::ai::WRoadNav_OnPath);

// Copies `make twins` found: byte for byte the same body at another address,
// with every relative operand still landing inside it. MSVC 7.1 instantiated
// each of these once per translation unit and the linker folded none of them.
NFS_BIND_CODE(0x00404280, nfs::ai::SelectExtent_764640);
NFS_DIAGNOSTIC_CODE(0x00404280, nfs::ai::SelectExtent_764640);
