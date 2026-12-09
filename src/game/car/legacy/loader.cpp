#include "game/world/original_data/world_object_slots.h"
#include "core/original_data/shared/split_scalar_operands.h"
#include "game/world/vehicles/vehicle_chunk_publication.h"
#include "game/world/vehicles/car_texture_usage.h"
#include "core/field.h"
#include "core/hash.h"
#include "game/world/legacy/wheelloadrecord.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/world/streaming/carloader.h"
#include "game/car/original_data/objects.h"
#include "game/car/parts/partslots.h"
#include "game/runtime/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::world {
void NFS_THISCALL CarLoader_ServiceLoading(void* self);
}  // namespace nfs::world



// Plain bodies from the 0x00739690..0x0073AD20 run: accessors over three
// global tables, a handful of small predicates, two jump-table switches read
// out of the image and three shapes that share one four-slot array of
// eighty-byte records.
//
// Nothing here allocates, nothing sets up an SEH frame and only one body
// leaves through a call into code that is still the game's own (0x0073AB20,
// which tail-jumps into 0x0075BED0). The rest is arithmetic over memory.
//
// Three tables recur and are named once at the top of the file:
//
//   0x009B09D8   a pointer to an array of 0xD0-byte records, indexed by a
//                small integer that several of these objects carry;
//   0x009053E0   87 rows of {int id; const char* name; unsigned key} with a
//                one-row tail table at 0x009057F4, searched by either end;
//   0x009AE930   four eighty-byte slots, 0x50 apart, selected by an id whose
//                base the original writes as the addend 0xACF47D50.
//
// Where the original writes only `al` (`mov al,1` / `or al,0xff`) the return
// type here is a byte-sized one, because that is what such an encoding says
// about the type in the source: an `int` would have been `mov eax,imm32`.

namespace nfs::car {
namespace {

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(reinterpret_cast<char*>(self) + offset);
}

template <class T>
const T& At(const void* self, unsigned offset) {
    return *reinterpret_cast<const T*>(reinterpret_cast<const char*>(self) +
                                       offset);
}

inline char* Bytes(void* self, unsigned offset) {
    return reinterpret_cast<char*>(self) + offset;
}

inline const char* Bytes(const void* self, unsigned offset) {
    return reinterpret_cast<const char*>(self) + offset;
}

// The 0xD0-byte record table behind 0x009B09D8. The global is a pointer, not
// the array: the original reads it (`mov ecx,ds:0x9B09D8`) before scaling the
// index.
inline char* RecordAt(unsigned index) {
    return Global<char*>(NFS_AT(bss_009B09D8)) + index * 0xd0u;
}

// The two tables of 0x00739690, folded into one. The argument picks a byte out
// of the array at 0x007396D8, the byte picks an arm of the jump table at
// 0x007396C4, and the five arms answer 0, 1, 4, 3 and 2 in that order; this is
// what the pair answers for each of the nineteen values it accepts. Written as
// a table rather than a switch because a switch is lowered with a scratch
// register of its own, and the original writes nothing but eax.
const unsigned char kMapValue739690[19] = {0, 1, 0, 1, 0, 0, 1, 0, 1, 0,
                                           1, 0, 0, 1, 0, 4, 3, 2, 3};

// The five arms of 0x007396F0, in the order its jump table names them.
const char kLetterFor7396f0[5] = {'A', 'B', 'C', 'D', 'E'};

unsigned InitializeBrakePartKey() {
    const unsigned key = Named<decltype(HashString)>(&HashString)(
        reinterpret_cast<const char*>(NFS_AT(rdata_008B586C)));
    Global<unsigned>(NFS_AT(data_009057FC)) = key;
    return key;
}

using IdNameRow = ::nfs::copy::Data_009044D8_Row;

}  // namespace

// ------------------------------------------------------------ switches ----

// 0x00739690. Two levels of table, read out of the image and folded into
// kMapValue739690 above. The bound is an unsigned one (`ja`), so a negative
// argument lands in the default arm rather than reading behind the table.
unsigned MapValue_739690(unsigned value) {
    if (value > 18u) {
        return 0u;
    }
    return kMapValue739690[value];
}

// 0x007396F0. A jump table at 0x00739714 whose five arms are in order, so the
// letters run 'A' through 'E'; anything else answers '?'. The original writes
// `al` alone, which is what makes the type a character and not an int, and it
// is also why the bound is unsigned.
char LetterFor_7396f0(unsigned value) {
    if (value > 4u) {
        return '?';
    }
    return kLetterFor7396f0[value];
}

// --------------------------------------------------------------- tables ----

// 0x00739870. The position of a word in the array at 0x009B09C4, whose length
// is at 0x009B09C8. Missing answers -1, and it is `or al,0xff` that answers
// it: only the low byte is set, so the type the source returned was a
// byte-sized one and an index past 127 was never expected here.
signed char MapCarTypeNameHashToIndex(unsigned value) {
    const unsigned count = static_cast<unsigned>(::nfs::world::VehiclePartRegistry().typeCount);
    if (count == 0u) {
        return -1;
    }
    const unsigned* const entries = reinterpret_cast<const unsigned*>(::nfs::world::VehiclePartRegistry().typeHashes);
    for (unsigned index = 0u; index < count; ++index) {
        if (entries[index] == value) {
            return static_cast<signed char>(index);
        }
    }
    return -1;
}

// 0x00739920. The record for an index in the 0xD0-byte table.
void* RecordAt_739920(unsigned index) {
    return RecordAt(index);
}

// 0x00739970. One at 0x94 answers one; anything else answers the signed byte
// at 0x59. The compare is against a register the original had just loaded
// with 1, so the answer on the short path is that same 1.
int NFS_THISCALL Value_739970(const void* self) {
    if (At<int>(self, 0x94) == 1) {
        return 1;
    }
    return At<signed char>(self, 0x59);
}

// 0x007399D0. A signed byte out of the array behind 0x009B09E0, addressed by
// the sum of the two arguments -- the original adds them into one pointer
// before the load, so neither is a scaled index.
int ByteAt_7399d0(unsigned first, unsigned second) {
    const signed char* const bytes = reinterpret_cast<const signed char*>(::nfs::world::VehicleAuxiliaryTables().byteTable);
    return bytes[first + second];
}

// 0x00739C80. A signed byte out of the object's own array at 0x274, the
// argument added to the base the same way. `ret 4` with the object in ecx.
int NFS_THISCALL ByteAt_739c80(const void* self, unsigned offset) {
    return *reinterpret_cast<const signed char*>(Bytes(self, 0x274) + offset);
}

// 0x00739C90. Whether any of the four words is set. The order the original
// reads them in is kept: the short-circuit stops at the first non-zero one
// exactly where the `jne` does.
bool NFS_THISCALL AnySet_739c90(const void* self) {
    return At<unsigned>(self, 0x1ec) != 0u || At<unsigned>(self, 0x20c) != 0u ||
           At<unsigned>(self, 0x1f0) != 0u || At<unsigned>(self, 0x210) != 0u;
}

// 0x00739CD0. How full the object's slot array is, as a fraction.
//
// The sixteen indices at 0x00905CA0 are walked (the original unrolls them four
// at a time), each one taken as a subscript into the word array at 0x48, and
// the non-empty ones are tallied. The tally is turned into a float and scaled
// by the constant at 0x008B493C, which is 1/16 -- so the answer is the share
// of the sixteen that are taken.
//
// The original converts the tally as unsigned: `fild` and then, if the word
// was negative, the 2^32 at 0x00891214 on top. A tally of at most sixteen
// never takes that arm, and an unsigned conversion here says the same thing.
float NFS_THISCALL CountedFraction_739cd0(const void* self) {
    const unsigned* order = reinterpret_cast<const unsigned*>(NFS_AT(data_00905CA0));
    // The barrier keeps the base opaque: at -O3 GCC otherwise folds it
    // into every store and the image sees addresses the original never
    // names, one per unrolled step.
    __asm__("" : "+r"(order));
    const unsigned* const slots =
        reinterpret_cast<const unsigned*>(Bytes(self, 0x48));
    unsigned taken = 0u;
    for (unsigned index = 0u; index < 16u; ++index) {
        if (slots[order[index]] != 0u) {
            ++taken;
        }
    }
    return static_cast<float>(taken) * Global<const float>(NFS_AT(sharedFloatOneSixteenth));
}

// 0x00739D50. The word at 0x3C is set to the argument if the record's flag
// byte at 0xC7 is set, and to zero if it is not. The original spells the
// choice `neg al; sbb eax,eax; and eax,edx`, which is a mask of all ones or
// all zeros and not a branch; the answer stays in eax, so it is returned.
unsigned NFS_THISCALL StoreMasked_739d50(void* self, unsigned value) {
    const unsigned index = At<unsigned>(self, 0x0);
    const unsigned char flag =
        *reinterpret_cast<const unsigned char*>(RecordAt(index) + 0xc7);
    const unsigned stored = flag != 0u ? value : 0u;
    At<unsigned>(self, 0x3c) = stored;
    return stored;
}

// 0x00739E20. The name of a driver type. Seven of them are named and
// everything else is DRIVER_TYPE_DUNNO(?); the original loads that last pair
// the other way round -- the SUPER_COP string first and the fallback over it
// -- but the answer is the same.
const char* DriverTypeName_739e20(int type) {
    if (type == 0) {
        return reinterpret_cast<const char*>(NFS_AT(rdata_008B49E0));
    }
    if (type == 1) {
        return reinterpret_cast<const char*>(NFS_AT(rdata_008B49CC));
    }
    if (type == 2) {
        return reinterpret_cast<const char*>(NFS_AT(rdata_008B49B4));
    }
    if (type == 3) {
        return reinterpret_cast<const char*>(NFS_AT(rdata_008B499C));
    }
    if (type == 4) {
        return reinterpret_cast<const char*>(NFS_AT(rdata_008B4984));
    }
    if (type == 5) {
        return reinterpret_cast<const char*>(NFS_AT(rdata_008B4974));
    }
    if (type == 6) {
        return reinterpret_cast<const char*>(NFS_AT(rdata_008B495C));
    }
    return reinterpret_cast<const char*>(NFS_AT(rdata_008B4944));
}

// 0x00739E90. Append a pointer to an array unless it is already there.
//
// Returns the number added: zero for null, duplicate, full or malformed
// input, one for an insertion. The original full return was the count,
// which its caller added again and then used beyond the physical table.
int UsedCarTextureAddToTable(void** entries, int count, int capacity, void* value) {
    return ::nfs::world::CarTextureUsage::AppendUniqueDelta(
        reinterpret_cast<unsigned*>(entries), count, capacity,
        reinterpret_cast<unsigned>(value));
}

// 0x00739F60. The word at 0x009B2C64, less 0x80000 when the flag is set.
// The original reads the flag as a byte and then loads the word over the whole
// of eax, so nothing of the flag survives into the answer.
unsigned Value_739f60(unsigned char flag) {
    const unsigned value = NFS_OBJ(carLoaderStorage, .field_64);
    if (flag != 0u) {
        return value + 0xfff80000u;
    }
    return value;
}

// 0x00739FF0. The name for an id. The row whose subscript is the id itself is
// tried first, and only if it holds someone else's id does the whole table get
// walked. Out of range -- and the bound is signed here -- answers nothing.
const char* GetCarPartNameFromID(int id) {
    const unsigned wanted = static_cast<unsigned>(id);
    if (wanted >= kSlotCount) {
        return nullptr;
    }
    if (kSlots[wanted].index == wanted) {
        return kSlots[wanted].name;
    }
    for (unsigned index = 0; index < kSlotCount; ++index) {
        if (kSlots[index].index == wanted) {
            return kSlots[index].name;
        }
    }
    return nullptr;
}

// 0x0073A040. The same table read the other way: the row is found by its third
// word and the id is the answer. The one-row tail table at 0x009057F4 is
// searched after the main one -- the original's second loop steps by twelve
// while its offset is below twelve, so it makes exactly one pass. Nothing
// found answers -1.
int IdForKey_73a040(unsigned key) {
    for (unsigned index = 0; index < kSlotCount; ++index) {
        if (kSlots[index].hash == key) {
            return static_cast<int>(kSlots[index].index);
        }
    }
    if (Global<unsigned>(NFS_AT(data_009057FC)) == key) {
        return Global<int>(NFS_AT(data_009057F4));
    }
    return -1;
}

// 0x0073A110. The same shape as 0x00739FF0 over the eight-byte table at
// 0x009044D8: the row at the id's own subscript first, the walk after it.
const char* NameForId_73a110(int id) {
    if (id < 0 || id >= 0x8b) {
        return nullptr;
    }
    const IdNameRow* const rows = reinterpret_cast<const IdNameRow*>(NFS_AT(data_009044D8));
    if (static_cast<int>(rows[id].id) == id) {
        return static_cast<const char*>(rows[id].string);
    }
    const IdNameRow* row = rows;
    for (int index = 0; index < 0x8b; ++index, ++row) {
        // Without the barrier GCC walks a pointer and compares it with
        // rows + 0x8b, which is an address of its own; the original
        // counts the rows instead and names only the base.
        __asm__("" : "+r"(row));
        if (static_cast<int>(row->id) == id) {
            return static_cast<const char*>(row->string);
        }
    }
    return nullptr;
}

// 0x0073A280. The record for the index the object points at: the word at 0x08
// is a pointer to the index, not the index itself. 0x0073A2E0 below takes the
// word at 0x08 as the index directly, and the two really do differ.
void* NFS_THISCALL RecordFor_73a280(const void* self) {
    const unsigned index = *At<const unsigned*>(self, 0x8);
    return RecordAt(index);
}

// 0x0073A2E0. Whether the record for the index at 0x08 holds anything but two
// in its word at 0x94. The original spells it `cmp; setne`, so the answer is
// one or zero over the whole of eax.
int NFS_THISCALL Test_73a2e0(const void* self) {
    const unsigned index = At<unsigned>(self, 0x8);
    const unsigned state =
        *reinterpret_cast<const unsigned*>(RecordAt(index) + 0x94);
    return state != 2u ? 1 : 0;
}

// 0x0073A420. Three fields set from two arguments; the word at 0xC records
// whether the first of them was zero. The store order is the original's --
// 0x08, then 0x10, then 0x0C -- because the flag is worked out before the
// second argument is loaded and written last.


// 0x0073A440. Whether the value falls inside the half-open span the object
// keeps at 0x60 (its start) and 0x64 (its length). A start of zero means no
// span at all. All three compares are unsigned.
int NFS_THISCALL InRange_73a440(const void* self, unsigned value) {
    const unsigned start = At<unsigned>(self, 0x60);
    if (start == 0u) {
        return 0;
    }
    if (value < start) {
        return 0;
    }
    if (value >= start + At<unsigned>(self, 0x64)) {
        return 0;
    }
    return 1;
}

// 0x0073A7B0. Step down the block's own count at 0x08 and, when it reaches
// zero, step down the owner's count at 0x20 as well. The answer says whether
// that happened.


// 0x0073AB20. A callback: the dispatcher at 0x00508AE0 is handed this address
// along with the argument. It marks the task finished, clears the word at
// 0x009B2C14 and hands the object at 0x009B2C00 to 0x0075BED0.
//
// The original ends in a bare `jmp` rather than a call, and 0x0075BED0 ends in
// a bare `ret` and takes nothing on the stack -- 0x0073A5B0 calls it with no
// push and no cleanup afterwards, which settles both the arity and who clears
// what. So the jump is a call here and this function returns to its caller,
// which the operand of that `ret` says is right.


}  // namespace nfs::car

NFS_BIND_CODE(0x00739690, nfs::car::MapValue_739690);
NFS_DIAGNOSTIC_CODE(0x00739690, nfs::car::MapValue_739690);
NFS_BIND_CODE(0x007396f0, nfs::car::LetterFor_7396f0);
NFS_DIAGNOSTIC_CODE(0x007396f0, nfs::car::LetterFor_7396f0);
NFS_BIND_CODE(0x00739870, nfs::car::MapCarTypeNameHashToIndex);
NFS_DIAGNOSTIC_CODE(0x00739870, nfs::car::MapCarTypeNameHashToIndex);
NFS_BIND_CODE(0x00739920, nfs::car::RecordAt_739920);
NFS_DIAGNOSTIC_CODE(0x00739920, nfs::car::RecordAt_739920);
NFS_BIND_CODE(0x00739970, nfs::car::Value_739970);
NFS_DIAGNOSTIC_CODE(0x00739970, nfs::car::Value_739970);
NFS_BIND_CODE(0x007399d0, nfs::car::ByteAt_7399d0);
NFS_DIAGNOSTIC_CODE(0x007399d0, nfs::car::ByteAt_7399d0);
NFS_BIND_CODE(0x00739c80, nfs::car::ByteAt_739c80);
NFS_DIAGNOSTIC_CODE(0x00739c80, nfs::car::ByteAt_739c80);
NFS_BIND_CODE(0x00739c90, nfs::car::AnySet_739c90);
NFS_DIAGNOSTIC_CODE(0x00739c90, nfs::car::AnySet_739c90);
NFS_BIND_CODE(0x00739cd0, nfs::car::CountedFraction_739cd0);
NFS_DIAGNOSTIC_CODE(0x00739cd0, nfs::car::CountedFraction_739cd0);
NFS_BIND_CODE(0x00739d50, nfs::car::StoreMasked_739d50);
NFS_DIAGNOSTIC_CODE(0x00739d50, nfs::car::StoreMasked_739d50);
NFS_BIND_CODE(0x00739e20, nfs::car::DriverTypeName_739e20);
NFS_DIAGNOSTIC_CODE(0x00739e20, nfs::car::DriverTypeName_739e20);
NFS_BIND_CODE(0x00739e90, nfs::car::UsedCarTextureAddToTable);
NFS_DIAGNOSTIC_CODE(0x00739e90, nfs::car::UsedCarTextureAddToTable);
NFS_BIND_CODE(0x00739f60, nfs::car::Value_739f60);
NFS_DIAGNOSTIC_CODE(0x00739f60, nfs::car::Value_739f60);
NFS_BIND_CODE(0x00739ff0, nfs::car::GetCarPartNameFromID);
NFS_DIAGNOSTIC_CODE(0x00739ff0, nfs::car::GetCarPartNameFromID);
NFS_BIND_CODE(0x0073a040, nfs::car::IdForKey_73a040);
NFS_DIAGNOSTIC_CODE(0x0073a040, nfs::car::IdForKey_73a040);
NFS_BIND_CODE(0x0073a110, nfs::car::NameForId_73a110);
NFS_DIAGNOSTIC_CODE(0x0073a110, nfs::car::NameForId_73a110);
NFS_BIND_CODE(0x0073a280, nfs::car::RecordFor_73a280);
NFS_DIAGNOSTIC_CODE(0x0073a280, nfs::car::RecordFor_73a280);
NFS_BIND_CODE(0x0073a2e0, nfs::car::Test_73a2e0);
NFS_DIAGNOSTIC_CODE(0x0073a2e0, nfs::car::Test_73a2e0);
NFS_BIND_CODE(0x0073a440, nfs::car::InRange_73a440);
NFS_DIAGNOSTIC_CODE(0x0073a440, nfs::car::InRange_73a440);

// Copies `make twins` found: byte for byte the same body at another address,
// with every relative operand still landing inside it. MSVC 7.1 instantiated
// each of these once per translation unit and the linker folded none of them.
NFS_BIND_CODE(0x00668370, nfs::car::RecordAt_739920);
NFS_DIAGNOSTIC_CODE(0x00668370, nfs::car::RecordAt_739920);

NFS_BIND_CODE(0x0088c550, nfs::car::InitializeBrakePartKey);
NFS_DIAGNOSTIC_CODE(0x0088c550, nfs::car::InitializeBrakePartKey);
