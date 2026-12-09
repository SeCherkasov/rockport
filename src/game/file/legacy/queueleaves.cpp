#include "game/time/published_clock_ticks.h"
#include "game/file/archives/chunk_clear_gate.h"
#include "game/camera/motion/camera_impact_shake.h"
#include "core/hook.h"
#include "game/file/archives/resource_lookup_tables.h"
#include "game/file/archives/decompression_queue.h"
#include "game/input/replay/replay_runtime_slots.h"
#include "core/original.h"
#include "game/math/legacy/tenvelope.h"
#include "game/file/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Plain leaves from the 0x0064A000..0x0064DC00 stretch: field accessors,
// comparators, constructors that only zero, small clamps over module globals,
// and a handful of self-contained loops. None of them calls the game except
// one tail jump (0x0064BAB0), so the whole file stands on its own.
//
// The rows at self+8 with the count at self+0 (stride twelve:
// key, weight, extra) are shared by 0x0064B160..0x0064B320.
//
// Two bodies from the batch are not here; the reasons are on their addresses
// at the bottom of the file.

namespace nfs::file {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// The row of 0x0064B160..0x0064B320: twelve bytes, first at self+8, and the
// count of them at self+0.
struct Row {
    int key;
    int weight;
    int extra;
};

Row* RowsOf(void* self) {
    return reinterpret_cast<Row*>(static_cast<unsigned char*>(self) + 8);
}

int RowCount(void* self) {
    return At<int>(self, 0x0);
}

// The record 0x0064C180 builds on an object and 0x0064C370 builds twice over
// globals: five zeroed words, then 1.0f and 0x413BE1E5 (11.7426). The word at
// +0x0C is deliberately left alone -- neither original touches it.
void InitRecord(void* record) {
    At<unsigned>(record, 0x00) = 0;
    At<unsigned>(record, 0x04) = 0;
    At<unsigned>(record, 0x08) = 0;
    At<unsigned>(record, 0x10) = 0;
    At<unsigned>(record, 0x14) = 0;
    At<unsigned>(record, 0x18) = 0x3f800000;
    At<unsigned>(record, 0x1c) = 0x413be1e5;
}

}  // namespace

// ---------------------------------------------------------------- globals --

// The tick the whole file measures against; 0x0064A4C0, 0x0064BC20 and
// 0x0064BC30 all read it and nothing here writes it.
constexpr auto kClock = NFS_DATA_LOCATION(publishedWallClockTicks);

// 0x0064A4C0: start the span at self+0 and clear the mark at self+8.
unsigned NFS_THISCALL StoreClockAndClear_64a4c0(void* self) {
    const unsigned now = Global<unsigned>(NFS_LOCATION_ADDRESS(kClock));
    At<unsigned>(self, 0x0) = now;
    At<unsigned>(self, 0x8) = 0;
    return now;
}

// 0x0064BC20: mark the object with the current tick.
unsigned NFS_THISCALL StoreClock_64bc20(void* self) {
    const unsigned now = Global<unsigned>(NFS_LOCATION_ADDRESS(kClock));
    At<unsigned>(self, 0x8) = now;
    return now;
}

// 0x0064BC30: fold the tick since the mark into the total at self+0 and clear
// the mark. Zero and 0x7FFFFFFF both mean "not marked" and are returned as is;
// the original leaves them in eax on those two paths.
unsigned NFS_THISCALL AccumulateSpan_64bc30(void* self) {
    const unsigned started = At<unsigned>(self, 0x8);
    if (started == 0) {
        return started;
    }
    if (started == 0x7fffffffu) {
        return started;
    }
    const unsigned elapsed = Global<unsigned>(NFS_LOCATION_ADDRESS(kClock)) - At<unsigned>(self, 0x8);
    At<unsigned>(self, 0x0) += elapsed;
    At<unsigned>(self, 0x8) = 0;
    return elapsed;
}

// 0x0064A560: hand back the four numbers the pool at 0x005D0240 is built from
// -- size, name, and two counts. symbols.txt calls it FastMemEmergencyInitialization, the name EA gave it.
void Configure_64a560(unsigned* size, const char** name, unsigned* third,
                      unsigned* fourth) {
    *size = 0x21f400;
    *name = reinterpret_cast<const char*>(NFS_AT_INT(rdata_008A8920));
    *third = 0x2000;
    *fourth = 0x200;
}


// 0x0064A7A0: raise the global to the argument, never lower it. The original
// stores unconditionally and puts the old value back when it was the larger
// one; written the same way here.
void RaiseGlobal_64a7a0(int value) {
    const int previous = Global<int>(NFS_AT(bss_00925850));
    Global<int>(NFS_AT(bss_00925850)) = value;
    if (value <= previous) {
        Global<int>(NFS_AT(bss_00925850)) = previous;
    }
}

// 0x0064A9A0: the tag test whose answer is one byte wide. `setne al` leaves
// the upper three bytes of the argument pointer sitting in eax and the `and`
// then works on the whole register, so only al carries the result -- the
// original's return type was a byte. Reproduced as such.
unsigned char MatchTag_64a9a0(unsigned* record) {
    const unsigned char mask = (*record == 0xb3320000u) ? 0xffu : 0x00u;
    return static_cast<unsigned char>(mask & ::nfs::file::ChunkClearMask());
}

// 0x0064AD20: nothing queued in either of the two counters.
int IsResourceLoadingComplete() {
    if (NFS_OBJ(bss_00925858) != 0) {
        return 0;
    }
    if (NFS_OBJ(bss_0092585C) != 0) {
        return 0;
    }
    return 1;
}

// 0x0064B100: drop both halves of the pair at 0x00925884.
void ClearPair_64b100() {
    NFS_OBJ(bss_00925884) = 0;
    Global<unsigned>(NFS_AT(bss_00925888)) = 0;
}

// 0x0064C870 and its byte-for-byte twin 0x0064C890: forget the pending item.
void ForgetPending_64c870() {
    if (replay::PlaybackState() != 0) {
        replay::PlaybackBuffer() = nullptr;
        replay::PlaybackState() = 0;
    }
}

// 0x0064CD10: how far the write cursor is ahead of the read one.
int Pending_64cd10() {
    return static_cast<int>(static_cast<unsigned>(ResourceDecompressionQueue::WriteCursor()) -
        static_cast<unsigned>(ResourceDecompressionQueue::ReadCursor()));
}

// 0x0064C180: build the record on the object.
void NFS_THISCALL Construct_64c180(void* self) {
    InitRecord(self);
}

// 0x0064C370: build the same record over both globals. The original has the
// two of them written out in full; the stride between them is 0x20.
void ResetCameraShakers() {
    InitRecord(&camera::CameraImpactShakeBank::At(0));
    InitRecord(&camera::CameraImpactShakeBank::At(1));
}

// 0x0064C400: is the word at +0x10 of the indexed record set. One byte wide
// again -- eax carries index*32 in its upper bytes.
bool IsRecordSet_64c400(int index) {
    return camera::CameraImpactShakeBank::At(static_cast<unsigned>(index)).envelope != nullptr;
}

// 0x0064C710..0x0064C730: the twelve-byte table at 0x008F8060, taken by
// index. The first hands out the row itself, the other two the word at +4 and
// the signed byte at +8.
void* TableRow_64c710(int index) {
    return reinterpret_cast<void*>(ReplayRecordAddress(static_cast<unsigned>(index)));
}

unsigned TableWord_64c720(int index) {
    const unsigned row = ReplayRecordAddress(static_cast<unsigned>(index));
    return reinterpret_cast<unsigned>(
        *reinterpret_cast<const char* const*>(row + offsetof(ReplayRecord, name)));
}

int TableByte_64c730(int index) {
    const unsigned row = ReplayRecordAddress(static_cast<unsigned>(index));
    return *reinterpret_cast<const signed char*>(row + offsetof(ReplayRecord, mode));
}

// ------------------------------------------------------------- accessors --

// 0x0064ADE0 and 0x0064AE00: the word at the head of the record against a
// fixed tag. Both sit in the table at 0x008F7DD8 and take the record on the
// stack, so neither is a thiscall.
template <unsigned Tag>
int HasTag(void* record) {
    return (At<unsigned>(record, 0x0) == Tag) ? 1 : 0;
}

// 0x0064AF00: the element the index picks, taken as an offset out of the
// twenty-byte descriptor row at self+0x10 and biased by both the base at
// self+0x8 and the object itself.
void* NFS_THISCALL Element_64af00(void* self, unsigned index) {
    return static_cast<unsigned char*>(self) + At<unsigned>(self, 0x8) +
           At<unsigned>(self, 0x10 + index * 20);
}

// 0x0064AF70: the object plus a byte offset.
void* NFS_THISCALL Offset_64af70(void* self, unsigned delta) {
    return static_cast<unsigned char*>(self) + delta;
}

// 0x0064B160: the indexed row of the twelve-byte array at self+8.
void* NFS_THISCALL Row_64b160(void* self, unsigned index) {
    return static_cast<unsigned char*>(self) + 8 + index * 12;
}




// 0x0064BF90: the two cursors at +0x28 and +0x2C stand apart.
bool NFS_THISCALL CursorsDiffer_64bf90(void* self) {
    return At<int>(self, 0x28) != At<int>(self, 0x2c);
}

// 0x0064C760: the position at self+0 has not reached the limit at self+0x10.
bool NFS_THISCALL BelowLimit_64c760(void* self) {
    return At<int>(self, 0x0) < At<int>(self, 0x10);
}

// 0x0064CC70: the two words at +0x14 and +0x18 are equal. The original spells
// the test as `neg; sbb; inc`, which is the whole register, not a byte.
int NFS_THISCALL WordsEqual_64cc70(void* self) {
    return (At<int>(self, 0x18) == At<int>(self, 0x14)) ? 1 : 0;
}

// 0x0064D570: the signed word at self+0xC is not negative.
int NFS_THISCALL NotNegative_64d570(void* self) {
    return (At<int>(self, 0xc) >= 0) ? 1 : 0;
}



// ------------------------------------------------------- constant answers --

// Retained for the non-file callback at 0x004C4520.
int NFS_STDCALL Zero5_4c4520(unsigned, unsigned, unsigned, unsigned, unsigned) {
    return 0;
}

// 0x0064B950: the size a format code stands for. The last two codes are
// folded into `setne; dec; and 0x10; add 0x10` by the original, which is the
// two-way choice written out below.
unsigned SizeForCode_64b950(unsigned code) {
    if (code == 0x33320003u) {
        return 0x1000;
    }
    if (code == 0x33320002u) {
        return 0x80;
    }
    if (code == 0x0003b400u) {
        return 0x80;
    }
    if (code == 0x00134802u) {
        return 0x20;
    }
    if (code == 0x00134b04u) {
        return 0x80;
    }
    if (code == 0x00134b01u) {
        return 0x80;
    }
    return (code == 0x00134b03u) ? 0x20u : 0x10u;
}

// 0x0064CAC0: the state at self+8 mapped onto three answers. Written as the
// original's chain of decrements, where the default falls out as zero.
int NFS_THISCALL MapState_64cac0(void* self) {
    switch (At<int>(self, 0x8)) {
        case 0:
            return 2;
        case 1:
            return 3;
        case 2:
            return 2;
        default:
            return 0;
    }
}

// 0x0064CFF0: one and six answer themselves, two answers two, everything else
// answers one. The original returns the argument itself on the first two
// paths, which is why they read that way here.
int MapCode_64cff0(int value) {
    if (value == 1) {
        return value;
    }
    if (value == 6) {
        return value;
    }
    return (value == 2) ? 2 : 1;
}

// ---------------------------------------------------------- zeroing bodies --

// 0x0064B560: the whole object cleared, byte at +0x14 included, and the
// object handed back.
void* NFS_THISCALL Construct_64b560(void* self) {
    At<unsigned>(self, 0x00) = 0;
    At<unsigned>(self, 0x04) = 0;
    At<unsigned>(self, 0x08) = 0;
    At<unsigned>(self, 0x0c) = 0;
    At<unsigned>(self, 0x10) = 0;
    At<unsigned char>(self, 0x14) = 0;
    At<unsigned>(self, 0x18) = 0;
    At<unsigned>(self, 0x1c) = 0;
    return self;
}

// 0x0064C9C0: three arguments taken in, the rest of the object zeroed and the
// flag at +0x14 raised.
void* NFS_THISCALL Construct_64c9c0(void* self, unsigned first, unsigned second,
                                    unsigned third) {
    At<unsigned>(self, 0x08) = first;
    At<unsigned>(self, 0x00) = second;
    At<unsigned>(self, 0x14) = 1;
    At<unsigned>(self, 0x0c) = 0;
    At<unsigned>(self, 0x10) = 0;
    At<unsigned>(self, 0x04) = 0;
    At<unsigned>(self, 0x18) = third;
    At<unsigned>(self, 0x2c) = 0;
    At<unsigned>(self, 0x20) = 0;
    At<unsigned>(self, 0x24) = 0;
    At<unsigned>(self, 0x28) = 0;
    return self;
}

// 0x0064CA00: the same object from four arguments. Unlike 0x0064C9C0 this one
// leaves +0x24 and +0x28 alone and writes the second argument twice.
void* NFS_THISCALL Construct_64ca00(void* self, unsigned first, unsigned second,
                                    unsigned third, unsigned fourth) {
    At<unsigned>(self, 0x08) = first;
    At<unsigned>(self, 0x00) = second;
    At<unsigned>(self, 0x04) = second;
    At<unsigned>(self, 0x18) = fourth;
    At<unsigned>(self, 0x20) = 0;
    At<unsigned>(self, 0x14) = 1;
    At<unsigned>(self, 0x2c) = 0;
    At<unsigned>(self, 0x0c) = third;
    At<unsigned>(self, 0x10) = 0;
    return self;
}

// 0x0064B580, 0x0064B5B0 and 0x0064B5E0 work on one object: a word at +0, a
// byte flag at +0x14 and the pair the flag guards at +0x18. All three clear
// what they are about to overwrite first, which reads redundant and is what
// the original does.

// 0x0064B580: take the triple and leave the flag down. The third argument
// goes to +4, the second to +8 -- the original swaps them.
void NFS_THISCALL SetTriple_64b580(void* self, unsigned first, unsigned second,
                                   unsigned third) {
    if (At<unsigned>(self, 0x0) != 0) {
        At<unsigned>(self, 0x0) = 0;
    }
    if (At<unsigned char>(self, 0x14) != 0) {
        At<unsigned char>(self, 0x14) = 0;
    }
    At<unsigned>(self, 0x0) = first;
    At<unsigned>(self, 0x8) = second;
    At<unsigned>(self, 0x4) = third;
}

// 0x0064B5B0: take the pair at +0x18 instead and raise the flag.
void NFS_THISCALL SetPair_64b5b0(void* self, unsigned first, unsigned second) {
    if (At<unsigned>(self, 0x0) != 0) {
        At<unsigned>(self, 0x0) = 0;
    }
    if (At<unsigned char>(self, 0x14) != 0) {
        At<unsigned char>(self, 0x14) = 0;
    }
    At<unsigned char>(self, 0x14) = 1;
    At<unsigned>(self, 0x18) = first;
    At<unsigned>(self, 0x1c) = second;
}

// 0x0064B5E0: drop the flag alone.
void NFS_THISCALL ClearFlag_64b5e0(void* self) {
    if (At<unsigned char>(self, 0x14) != 0) {
        At<unsigned char>(self, 0x14) = 0;
    }
}

// -------------------------------------------------------------- row sums --

// 0x0064B170: append a row and carry its weight into the running total at
// self+4. The caller's second and third arguments land the other way round --
// third into the weight at +4, second into the extra at +8.
void* NFS_THISCALL PushRow_64b170(void* self, unsigned first, unsigned second,
                                  unsigned third) {
    const unsigned count = At<unsigned>(self, 0x0);
    At<unsigned>(self, 0x0) = count + 1;
    unsigned char* const row = static_cast<unsigned char*>(self) + 8 + count * 12;
    At<unsigned>(row, 0x0) = first;
    At<unsigned>(row, 0x8) = second;
    At<unsigned>(row, 0x4) = third;
    At<unsigned>(self, 0x4) += third;
    return row;
}

// 0x0064B2B0: the weight of the indexed row plus the weights of the rows
// after it whose key stands strictly above its own. Signed throughout; the
// walk stops at the first row that does not, not at the end of the array.
int NFS_THISCALL SumRunAfter_64b2b0(void* self, int index) {
    const Row* const rows = RowsOf(self);
    const int count = RowCount(self);
    const int key = rows[index].key;
    int total = rows[index].weight;
    int cursor = index + 1;
    if (cursor != count) {
        do {
            if (rows[cursor].key <= key) {
                break;
            }
            total += rows[cursor].weight;
            ++cursor;
        } while (cursor != count);
    }
    return total;
}

// 0x0064B2F0: the mirror of the above from the far end -- the key of the last
// row, and the weights of the rows walking backwards while their key stays at
// or above it. The last row's own key is read before the count is checked, as
// in the original.
int NFS_THISCALL SumRunBefore_64b2f0(void* self) {
    const Row* const rows = RowsOf(self);
    const int count = RowCount(self);
    const int key = rows[count - 1].key;
    int total = 0;
    int cursor = count - 1;
    while (cursor >= 0) {
        if (rows[cursor].key < key) {
            break;
        }
        total += rows[cursor].weight;
        --cursor;
    }
    return total;
}

// 0x0064B320: the same run sum as 0x0064B2B0 started at every row whose key is
// zero, added together. The inner comparison is against that zero key, which
// the original keeps in the register it tested with.
int NFS_THISCALL SumZeroRuns_64b320(void* self) {
    const int count = RowCount(self);
    if (count <= 0) {
        return 0;
    }
    const Row* const rows = RowsOf(self);
    int total = 0;
    int index = 0;
    int remaining = count;
    do {
        if (rows[index].key == 0) {
            int run = rows[index].weight;
            int cursor = index + 1;
            if (cursor != count) {
                do {
                    if (rows[cursor].key <= 0) {
                        break;
                    }
                    run += rows[cursor].weight;
                    ++cursor;
                } while (cursor != count);
            }
            total += run;
        }
        ++index;
        --remaining;
    } while (remaining != 0);
    return total;
}

// 0x0064ACC0: walk the byte chain at self+0x3C, whose end is that address plus
// the length at self+0x40. Every link is a word tag, a word payload length and
// then that many payload bytes, so the stride is the length plus eight. A zero
// tag matches every link. The count of matches goes to the optional second
// argument, the sum of their lengths is the answer.
unsigned NFS_THISCALL SumChain_64acc0(void* self, unsigned tag,
                                      unsigned* count_out) {
    unsigned total = 0;
    unsigned matched = 0;
    unsigned char* cursor = At<unsigned char*>(self, 0x3c);
    if (cursor != nullptr) {
        unsigned char* const end = cursor + At<unsigned>(self, 0x40);
        if (cursor != end) {
            do {
                if (tag == 0 || At<unsigned>(cursor, 0x0) == tag) {
                    total += At<unsigned>(cursor, 0x4);
                    ++matched;
                }
                cursor += At<unsigned>(cursor, 0x4) + 8;
            } while (cursor != end);
        }
    }
    if (count_out != nullptr) {
        *count_out = matched;
    }
    return total;
}

// 0x0064CA70: drop the first element of the eight-byte-strided array at
// self+0xC by sliding the rest one slot down, sixteen bytes at a time and
// three words of every four. The count at self+4 is lowered first and the flag
// at +0x14 raised. Both the base and the count are re-read on every turn of
// the loop, as the original does. The two float fields are moved as words:
// nothing here inspects them, and a bit-exact move cannot lose a payload the
// x87 round trip would have quieted.
int NFS_THISCALL DropFirst_64ca70(void* self) {
    const int remaining = At<int>(self, 0x4) - 1;
    At<int>(self, 0x14) = 1;
    At<int>(self, 0x4) = remaining;
    if (remaining <= 0) {
        return remaining;
    }
    int index = 0;
    unsigned offset = 0;
    do {
        unsigned char* const slot = At<unsigned char*>(self, 0xc) + offset;
        const unsigned first = At<unsigned>(slot, 0x10);
        const unsigned second = At<unsigned>(slot, 0x14);
        const unsigned third = At<unsigned>(slot, 0x18);
        At<unsigned>(slot, 0x0) = first;
        At<unsigned>(slot, 0x4) = second;
        At<unsigned>(slot, 0x8) = third;
        ++index;
        offset += 0x10;
    } while (index < At<int>(self, 0x4));
    return At<int>(self, 0x4);
}

// 0x0064CB40: clear the third word of every element of the same array.
void NFS_THISCALL ClearThirds_64cb40(void* self) {
    if (At<int>(self, 0x4) <= 0) {
        return;
    }
    int index = 0;
    unsigned offset = 0;
    do {
        At<unsigned>(At<unsigned char*>(self, 0xc) + offset, 0x8) = 0;
        ++index;
        offset += 0x10;
    } while (index < At<int>(self, 0x4));
}

// 0x0064BC80: the first element of the eight-byte-strided array at self+0 whose
// leading float stands above the key, stepped back by one. The original opens
// the loop four ways; kept that way because the trailing loop starts wherever
// the unrolled one left the index, not at a multiple of four.
//
// The comparison is `fcomp; fnstsw; test ah,5; jnp`, which takes the branch on
// an odd number of set bits among C0 and C2 -- that is, on "less" alone.
// Unordered sets both and is even, so the branch is not taken there either,
// which is what `<` gives on a NaN as well.
int NFS_THISCALL IndexForKey_64bc80(void* self, float key) {
    auto* const obj = static_cast<::nfs::math::tEnvelope*>(self);
    const int count = obj->field_4;
    int index = 0;
    bool found = false;
    if (count >= 4) {
        unsigned char* row = At<unsigned char*>(self, 0x0);
        do {
            if (key < At<float>(row, 0x00)) {
                found = true;
                break;
            }
            if (key < At<float>(row, 0x08)) {
                index += 1;
                found = true;
                break;
            }
            if (key < At<float>(row, 0x10)) {
                index += 2;
                found = true;
                break;
            }
            if (key < At<float>(row, 0x18)) {
                index += 3;
                found = true;
                break;
            }
            index += 4;
            row += 0x20;
        } while (index < count - 3);
    }
    if (!found && index < count) {
        unsigned char* row = At<unsigned char*>(self, 0x0) + index * 8;
        do {
            if (key < At<float>(row, 0x0)) {
                break;
            }
            ++index;
            row += 8;
        } while (index < count);
    }
    if (index > 0) {
        --index;
    }
    return index;
}

// ------------------------------------------------------------------ misc --

// 0x0064D950: move the mark at +0x10 of the record. Zero sets it outright, one
// counts back from the limit at +0xC, two adds to what is already there;
// anything else, and a null record, do nothing.
void MoveMark_64d950(void* record, int amount, int mode) {
    if (record == nullptr) {
        return;
    }
    if (mode == 0) {
        At<int>(record, 0x10) = amount;
        return;
    }
    if (mode == 1) {
        At<int>(record, 0x10) = At<int>(record, 0xc) - amount;
        return;
    }
    if (mode == 2) {
        At<int>(record, 0x10) = At<int>(record, 0x10) + amount;
    }
}

}  // namespace nfs::file

NFS_BIND_CODE(0x0064a4c0, nfs::file::StoreClockAndClear_64a4c0);
NFS_DIAGNOSTIC_CODE(0x0064a4c0, nfs::file::StoreClockAndClear_64a4c0);
NFS_BIND_CODE(0x0064a560, nfs::file::Configure_64a560);
NFS_DIAGNOSTIC_CODE(0x0064a560, nfs::file::Configure_64a560);
NFS_BIND_CODE(0x0064a7a0, nfs::file::RaiseGlobal_64a7a0);
NFS_DIAGNOSTIC_CODE(0x0064a7a0, nfs::file::RaiseGlobal_64a7a0);
NFS_BIND_CODE(0x0064a9a0, nfs::file::MatchTag_64a9a0);
NFS_DIAGNOSTIC_CODE(0x0064a9a0, nfs::file::MatchTag_64a9a0);
NFS_BIND_CODE(0x0064acc0, nfs::file::SumChain_64acc0);
NFS_DIAGNOSTIC_CODE(0x0064acc0, nfs::file::SumChain_64acc0);
NFS_BIND_CODE(0x0064ad20, nfs::file::IsResourceLoadingComplete);
NFS_DIAGNOSTIC_CODE(0x0064ad20, nfs::file::IsResourceLoadingComplete);
NFS_BIND_CODE(0x0064ade0, nfs::file::HasTag<0x17006>);
NFS_DIAGNOSTIC_CODE(0x0064ade0, nfs::file::HasTag<0x17006>);
NFS_BIND_CODE(0x0064ae00, nfs::file::HasTag<0x30201>);
NFS_DIAGNOSTIC_CODE(0x0064ae00, nfs::file::HasTag<0x30201>);
NFS_BIND_CODE(0x0064af00, nfs::file::Element_64af00);
NFS_DIAGNOSTIC_CODE(0x0064af00, nfs::file::Element_64af00);
NFS_BIND_CODE(0x0064af70, nfs::file::Offset_64af70);
NFS_DIAGNOSTIC_CODE(0x0064af70, nfs::file::Offset_64af70);
NFS_BIND_CODE(0x0064b100, nfs::file::ClearPair_64b100);
NFS_DIAGNOSTIC_CODE(0x0064b100, nfs::file::ClearPair_64b100);
NFS_BIND_CODE(0x0064b160, nfs::file::Row_64b160);
NFS_DIAGNOSTIC_CODE(0x0064b160, nfs::file::Row_64b160);
NFS_BIND_CODE(0x0064b170, nfs::file::PushRow_64b170);
NFS_DIAGNOSTIC_CODE(0x0064b170, nfs::file::PushRow_64b170);
NFS_BIND_CODE(0x0064b2b0, nfs::file::SumRunAfter_64b2b0);
NFS_DIAGNOSTIC_CODE(0x0064b2b0, nfs::file::SumRunAfter_64b2b0);
NFS_BIND_CODE(0x0064b2f0, nfs::file::SumRunBefore_64b2f0);
NFS_DIAGNOSTIC_CODE(0x0064b2f0, nfs::file::SumRunBefore_64b2f0);
NFS_BIND_CODE(0x0064b320, nfs::file::SumZeroRuns_64b320);
NFS_DIAGNOSTIC_CODE(0x0064b320, nfs::file::SumZeroRuns_64b320);
NFS_BIND_CODE(0x0064b560, nfs::file::Construct_64b560);
NFS_DIAGNOSTIC_CODE(0x0064b560, nfs::file::Construct_64b560);
NFS_BIND_CODE(0x0064b580, nfs::file::SetTriple_64b580);
NFS_DIAGNOSTIC_CODE(0x0064b580, nfs::file::SetTriple_64b580);
NFS_BIND_CODE(0x0064b5b0, nfs::file::SetPair_64b5b0);
NFS_DIAGNOSTIC_CODE(0x0064b5b0, nfs::file::SetPair_64b5b0);
NFS_BIND_CODE(0x0064b5e0, nfs::file::ClearFlag_64b5e0);
NFS_DIAGNOSTIC_CODE(0x0064b5e0, nfs::file::ClearFlag_64b5e0);
NFS_BIND_CODE(0x0064b950, nfs::file::SizeForCode_64b950);
NFS_DIAGNOSTIC_CODE(0x0064b950, nfs::file::SizeForCode_64b950);
NFS_BIND_CODE(0x0064bc20, nfs::file::StoreClock_64bc20);
NFS_DIAGNOSTIC_CODE(0x0064bc20, nfs::file::StoreClock_64bc20);
NFS_BIND_CODE(0x0064bc30, nfs::file::AccumulateSpan_64bc30);
NFS_DIAGNOSTIC_CODE(0x0064bc30, nfs::file::AccumulateSpan_64bc30);
NFS_BIND_CODE(0x0064bc80, nfs::file::IndexForKey_64bc80);
NFS_DIAGNOSTIC_CODE(0x0064bc80, nfs::file::IndexForKey_64bc80);
NFS_BIND_CODE(0x0064bf90, nfs::file::CursorsDiffer_64bf90);
NFS_DIAGNOSTIC_CODE(0x0064bf90, nfs::file::CursorsDiffer_64bf90);
NFS_BIND_CODE(0x0064c180, nfs::file::Construct_64c180);
NFS_DIAGNOSTIC_CODE(0x0064c180, nfs::file::Construct_64c180);
NFS_BIND_CODE(0x0064c370, nfs::file::ResetCameraShakers);
NFS_DIAGNOSTIC_CODE(0x0064c370, nfs::file::ResetCameraShakers);
NFS_BIND_CODE(0x0064c400, nfs::file::IsRecordSet_64c400);
NFS_DIAGNOSTIC_CODE(0x0064c400, nfs::file::IsRecordSet_64c400);
NFS_BIND_CODE(0x0064c710, nfs::file::TableRow_64c710);
NFS_DIAGNOSTIC_CODE(0x0064c710, nfs::file::TableRow_64c710);
NFS_BIND_CODE(0x0064c720, nfs::file::TableWord_64c720);
NFS_DIAGNOSTIC_CODE(0x0064c720, nfs::file::TableWord_64c720);
NFS_BIND_CODE(0x0064c730, nfs::file::TableByte_64c730);
NFS_DIAGNOSTIC_CODE(0x0064c730, nfs::file::TableByte_64c730);
NFS_BIND_CODE(0x0064c760, nfs::file::BelowLimit_64c760);
NFS_DIAGNOSTIC_CODE(0x0064c760, nfs::file::BelowLimit_64c760);

// 0x0064C890 is 0x0064C870 byte for byte.
NFS_BIND_CODE(0x0064c870, nfs::file::ForgetPending_64c870);
NFS_DIAGNOSTIC_CODE(0x0064c870, nfs::file::ForgetPending_64c870);
NFS_BIND_CODE(0x0064c890, nfs::file::ForgetPending_64c870);
NFS_DIAGNOSTIC_CODE(0x0064c890, nfs::file::ForgetPending_64c870);

NFS_BIND_CODE(0x0064c9c0, nfs::file::Construct_64c9c0);
NFS_DIAGNOSTIC_CODE(0x0064c9c0, nfs::file::Construct_64c9c0);
NFS_BIND_CODE(0x0064ca00, nfs::file::Construct_64ca00);
NFS_DIAGNOSTIC_CODE(0x0064ca00, nfs::file::Construct_64ca00);
NFS_BIND_CODE(0x0064ca70, nfs::file::DropFirst_64ca70);
NFS_DIAGNOSTIC_CODE(0x0064ca70, nfs::file::DropFirst_64ca70);
NFS_BIND_CODE(0x0064cac0, nfs::file::MapState_64cac0);
NFS_DIAGNOSTIC_CODE(0x0064cac0, nfs::file::MapState_64cac0);
NFS_BIND_CODE(0x0064cb40, nfs::file::ClearThirds_64cb40);
NFS_DIAGNOSTIC_CODE(0x0064cb40, nfs::file::ClearThirds_64cb40);
NFS_BIND_CODE(0x0064cc70, nfs::file::WordsEqual_64cc70);
NFS_DIAGNOSTIC_CODE(0x0064cc70, nfs::file::WordsEqual_64cc70);
NFS_BIND_CODE(0x0064cd10, nfs::file::Pending_64cd10);
NFS_DIAGNOSTIC_CODE(0x0064cd10, nfs::file::Pending_64cd10);
NFS_BIND_CODE(0x0064cff0, nfs::file::MapCode_64cff0);
NFS_DIAGNOSTIC_CODE(0x0064cff0, nfs::file::MapCode_64cff0);

NFS_BIND_CODE(0x0064d570, nfs::file::NotNegative_64d570);
NFS_DIAGNOSTIC_CODE(0x0064d570, nfs::file::NotNegative_64d570);
NFS_BIND_CODE(0x0064d950, nfs::file::MoveMark_64d950);
NFS_DIAGNOSTIC_CODE(0x0064d950, nfs::file::MoveMark_64d950);

// Not taken, and why.
//
// 0x0064D9B0 (80 bytes) reads edi as a length and esi as a pointer without
// ever writing either, and 0x0064DA00 (20 bytes) reads eax, edx and edi the
// same way. No convention hands arguments over in those registers, neither
// address is the target of a call, and the two lie back to back with no
// padding between them -- 0x0064D9B0 ends on the byte 0x0064DA00 starts on.
// They are the tail of somebody else's word-then-byte compare reached by a
// jump, not functions we could be entered at.

NFS_BIND_CODE(0x004c4520, nfs::file::Zero5_4c4520);
NFS_DIAGNOSTIC_CODE(0x004c4520, nfs::file::Zero5_4c4520);
