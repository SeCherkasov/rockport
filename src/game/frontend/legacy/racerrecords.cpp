#include "core/original_data/shared/gameplay_numeric_constants.h"
#include "game/frontend/career/infraction_counters.h"
#include "game/race/session/session_race_settings.h"
#include "game/attrib/vaults/gameplay_manager.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/frontend/legacy/class_008a071c.h"
#include "game/frontend/legacy/class_008a1140.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

#include "game/attrib/instances/attrib.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::sweep06 {
}  // namespace nfs::sweep06



// Declared here because the definitions live in a sibling file of the
// same wave; the original calls these by address, and hooking them
// would send an OriginalAt call back to us.
namespace nfs::frontend {
bool NFS_THISCALL Insert_56e6e0(void* self, void*, int key, int high, int low, void* source);
void NFS_THISCALL Format_56e800(void* self);
}  // namespace nfs::frontend

// 0x0057F8E0..0x00582870 -- the remaining racer-record bookkeeping.
//
// The object these bodies hang off keeps three tables side by side and a block
// of counters behind them. The first table is two hundred twenty-byte records
// starting at the object itself: a key at +0x00, a mask at +0x0C, and two byte
// indices at +0x10 and +0x11 that name a row in each of the other two. The
// second is seventy-five rows of 0x198 bytes at +0xFA0, the third twenty-six
// rows of 0x38 bytes at +0x8728, and both are addressed exactly the way
// nfs::frontend::RecordAt_56f100 and RecordAt_56f120 address them -- the
// originals here inline that lookup rather than call it. The counters live at
// +0x8CA0 and, on the object reached through +0x10, at +0x9AE4.
//
// Three shapes repeat and are written once each below: the scan for a record
// by key, and the two row lookups. Where the original goes on to read through
// a lookup that failed -- and three of these do, because MSVC proved the scan
// always succeeds and kept the fallthrough anyway -- the null is passed
// through the barrier so that read stays in the code.
//
// Several of the addresses these bodies reach are ours already and are called
// by name: OriginalAt on an address we have replaced would land on our own
// jump and come straight back here. 0x006530A0 is one of those and is a relay
// onto 0x00653050, so the far end is used one hop early.

namespace nfs::attrib {
struct CollectionHandle;
// 0x00410320 is ours since attrib/bind.cpp registered this same template on
// it. The class hash and the record size are that file's, copied so that the
// instantiation named here is the one it emits.
struct Lookup_410320 {
    static constexpr unsigned kClassKey = 0x551e22b3;
    static constexpr unsigned kRecordSize = 0xc8;
};
template <class T>
CollectionHandle* NFS_THISCALL HandleBindByKey(CollectionHandle* self,
                                               unsigned collection_key,
                                               unsigned unknown_0c,
                                               void* unknown_00);
void NFS_THISCALL HandleRelease(CollectionHandle* self);
}  // namespace nfs::attrib

namespace nfs::frontend {
}  // namespace nfs::frontend

namespace nfs::world {
void* FindByCode_722840(int code);
}  // namespace nfs::world

namespace nfs::frontend {
void* NFS_THISCALL RecordAt_56f100(void* self, unsigned char index);
void* NFS_THISCALL RecordAt_56f120(void* self, unsigned char index);
}  // namespace nfs::frontend

namespace nfs::frontend {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
const T& At(const void* base, unsigned offset) {
    return *reinterpret_cast<const T*>(
        static_cast<const unsigned char*>(base) + offset);
}

unsigned char* Bytes(void* base, unsigned offset) {
    return static_cast<unsigned char*>(base) + offset;
}

// A null the compiler cannot fold away. Three of the originals below read
// through a failed lookup; written as a plain nullptr the load would be gone
// from our code and the shapes would stop matching.
unsigned char* OpaqueNull() {
    return ::nfs::Opaque(static_cast<unsigned char*>(nullptr));
}

// The 0x38-byte row named by a record's +0x11 byte -- the shape of
// nfs::frontend::RecordAt_56f120. A row whose first byte is 0xFF is free and
// counts as absent.
unsigned char* NarrowRow(void* self, unsigned char index) {
    if (index <= 0x19u) {
        unsigned char* const row = Bytes(self, 0x8728u + index * 0x38u);
        if (*row != 0xff) {
            return row;
        }
    }
    return OpaqueNull();
}

}  // namespace

// Three counters bumped together: the total, one of a row indexed by the first
// argument where that is not -1, and one more where the second is set.
void NFS_THISCALL Tally_57f8e0(void* self, int slot, int flag) {
    ++At<unsigned>(self, 0x9ae4);
    if (slot != -1) {
        ++At<unsigned>(self, 0x9af0 + static_cast<unsigned>(slot) * 8u);
    }
    if (flag != 0) {
        ++At<unsigned>(self, 0x9b00);
    }
}

// Eight blocks of 0xC0 bytes from +0x10 on. Each gets two cleared words in
// front and behind, and two cleared rows of eleven words.
void* NFS_THISCALL InitBlocks_57fad0(void* self) {
    unsigned char* block = Bytes(self, 0x10);
    for (unsigned left = 8; left != 0; --left) {
        *reinterpret_cast<unsigned*>(block - 4) = 0;
        *reinterpret_cast<unsigned*>(block) = 0;
        auto* const firstRow = reinterpret_cast<volatile unsigned*>(block + 0x10);
        auto* const secondRow = reinterpret_cast<volatile unsigned*>(block + 0x3c);
        for (unsigned i = 0; i != 11; ++i) firstRow[i] = 0;
        for (unsigned i = 0; i != 11; ++i) secondRow[i] = 0;
        *reinterpret_cast<unsigned*>(block + 0x98) = 0;
        *reinterpret_cast<unsigned*>(block + 0x9c) = 0;
        block += 0xc0;
    }
    return self;
}

// The same three counters as Tally_57f8e0, on the object reached through +0x10
// and with the row index worked out here: the record 0x00722840 answers for
// the code at 0x00904FB8 carries two bits at +0x94 that pick row 1, row 0 or
// no row at all.
void NFS_THISCALL TallyCurrent_57fce0(void* self) {
    const bool second = At<unsigned char>(self, 0x0) == 2;
    void* const record =
        nfs::world::FindByCode_722840(
            static_cast<int>(race::SessionRaceSettings::Current().trackCode));
    int slot = -1;
    if (record != nullptr) {
        const unsigned flags = At<unsigned>(record, 0x94);
        if ((flags & 1u) != 0) {
            slot = 1;
        } else if ((flags & 4u) != 0) {
            slot = 0;
        }
    }
    void* const owner = At<void*>(self, 0x10);
    ++At<unsigned>(owner, 0x9ae4);
    if (slot != -1) {
        ++At<unsigned>(owner, 0x9af0 + static_cast<unsigned>(slot) * 8u);
    }
    if (second) {
        ++At<unsigned>(owner, 0x9b00);
    }
}

// A flag set, and one counter bumped only where the argument is zero.
void NFS_THISCALL Mark_57fd60(void* self, int reason) {
    At<unsigned>(self, 0xb74) = 1;
    if (reason == 0) {
        ++At<unsigned>(At<void*>(self, 0x10), 0x9aec);
    }
}

// The replacement for 0x0057FE80 is in frontendleaves.cpp; the
// body below is a second reading of the same code and carries no hook of its
// own.
//
// The object put back to its starting state. Two of the fields come from the
// globals at 0x00904FBC and 0x00904FD8 rather than from constants, and only
// where the word at 0x00926064 is not zero.
void NFS_THISCALL Reset_57fe80(void* self) {
    At<unsigned char>(self, 0x5d) = 0;
    At<unsigned char>(self, 0x5c) = 3;
    At<unsigned char>(self, 0x5e) = 0;
    At<unsigned>(self, 0x60) = 0;
    At<unsigned char>(self, 0x64) = 0;
    if (*reinterpret_cast<const unsigned*>(NFS_AT(bss_00926064)) != 0) {
        At<unsigned>(self, 0x34) = 1;
        At<unsigned char>(self, 0x5d) =
            ::nfs::race::SessionRaceSettings::LowByte(::nfs::race::SessionRaceSettings::Current().unk_4);
        At<unsigned char>(self, 0x5c) =
            ::nfs::race::SessionRaceSettings::LowByte(::nfs::race::SessionRaceSettings::Current().lapCount);
    }
    At<unsigned>(self, 0x0) = 1;
    At<unsigned char>(self, 0xc) = 1;
    At<unsigned char>(self, 0xd) = 1;
    At<unsigned char>(self, 0xf) = 1;
    At<unsigned char>(self, 0x2b) = 1;
    At<unsigned char>(self, 0x40) = 1;
    At<unsigned char>(self, 0x41) = 1;
    At<unsigned>(self, 0x54) = 1;
    At<unsigned char>(self, 0x4) = 2;
    At<unsigned>(self, 0x8) = 3;
    At<unsigned>(self, 0x68) = 0;
    At<unsigned>(self, 0x6c) = 0;
    At<unsigned char>(self, 0xe) = 0;
    At<unsigned char>(self, 0x38) = 0;
    At<unsigned char>(self, 0x10) = 0;
    At<unsigned char>(self, 0x39) = 0;
    At<unsigned char>(self, 0x3a) = 0;
    At<unsigned char>(self, 0x3f) = 0;
    At<unsigned char>(self, 0x43) = 0;
    At<unsigned char>(self, 0x44) = 0;
    At<unsigned>(self, 0x2c) = 6;
    At<unsigned char>(self, 0x42) = 0;

    At<unsigned>(self, 0x11) = 0;
    At<unsigned>(self, 0x15) = 0;
    At<unsigned>(self, 0x19) = 0;
    At<unsigned char>(self, 0x1d) = 0;

    At<unsigned>(self, 0x1e) = 0;
    At<unsigned>(self, 0x22) = 0;
    At<unsigned>(self, 0x26) = 0;
    At<unsigned char>(self, 0x2a) = 0;

    At<unsigned>(self, 0x70) = 0;
    At<unsigned>(self, 0x74) = 0;
    At<unsigned>(self, 0x78) = 0;
    At<unsigned>(self, 0x7c) = 0;
    At<unsigned>(self, 0x80) = 0;

    At<unsigned>(self, 0x84) = 0;
    At<unsigned>(self, 0x88) = 0;
    At<unsigned>(self, 0x8c) = 0;
    At<unsigned>(self, 0x90) = 0;
    At<unsigned>(self, 0x94) = 0;

    At<unsigned>(self, 0x98) = 0;
    At<unsigned>(self, 0x9c) = 0;
    At<unsigned>(self, 0xa0) = 0;
    At<unsigned>(self, 0xa4) = 0;
    At<unsigned>(self, 0xa8) = 0;

    At<unsigned>(self, 0xac) = 0;
    At<unsigned>(self, 0xb0) = 0;
    At<unsigned>(self, 0xb4) = 0;
    At<unsigned>(self, 0xb8) = 0;
    At<unsigned>(self, 0xbc) = 0;

    At<unsigned>(self, 0xc0) = 0;
    At<unsigned>(self, 0xc4) = 0;
    At<unsigned>(self, 0xc8) = 0;
    At<unsigned>(self, 0xcc) = 0;
    At<unsigned>(self, 0xd0) = 0;

    At<unsigned short>(self, 0x3b) = 0;
    At<unsigned char>(self, 0x3d) = 0;

    At<unsigned>(self, 0xe9) = 0;
    At<unsigned>(self, 0xed) = 0;
    At<unsigned>(self, 0xf1) = 0;
    At<unsigned>(self, 0xf5) = 0;
    At<unsigned>(self, 0xf9) = 0;
    At<unsigned char>(self, 0xfd) = 0;

    At<unsigned>(self, 0x4c) = 0;
    At<unsigned>(self, 0x50) = 0;
}

// Starting values for a scattered handful of fields, five bytes and four
// words. Everything else the object holds is left as it was found.
void* NFS_THISCALL InitFields_580120(void* self) {
    At<unsigned char>(self, 0x0) = 0;
    At<unsigned char>(self, 0x11) = 0;
    At<unsigned char>(self, 0x33) = 0;
    At<unsigned char>(self, 0x22) = 0;
    At<unsigned char>(self, 0x66) = 0;
    At<unsigned char>(self, 0xcc) = 1;
    At<unsigned char>(self, 0xcd) = 1;
    At<unsigned char>(self, 0xdc) = 0;
    At<unsigned>(self, 0xd0) = 1;
    At<unsigned>(self, 0xd4) = 1;
    At<unsigned>(self, 0xd8) = 0x7d3;
    At<unsigned>(self, 0xe0) = 0;
    return self;
}

// One finished run folded into the counters at +0xA00: a float total, a
// per-row tally where the row is not -1, a pair of counters split by whether
// the run's first word is one, and a flag word. The verdict 0x0056E6E0
// returns is kept in the run at +0xBC.
void NFS_THISCALL Record_580550(void* self, int row, unsigned second,
                                unsigned third, unsigned fourth,
                                unsigned fifth, void* run) {
    if (run == nullptr) {
        return;
    }
    const unsigned kind = At<unsigned>(run, 0x0);
    const unsigned one = kind == 1 ? 1u : 0u;
    const unsigned other = kind != 1 ? 1u : 0u;
    if (row != -1) {
        At<unsigned>(self, 0xa14 + static_cast<unsigned>(row) * 8u) += one;
    }
    if (fifth != 0) {
        At<unsigned>(self, 0xa24) = one;
    }
    At<float>(self, 0xa00) = At<float>(run, 0xa4) + At<float>(self, 0xa00);
    At<unsigned>(self, 0xa08) += At<unsigned>(run, 0x0) == 1 ? 1u : 0u;
    At<unsigned>(self, 0xa0c) += other;

    const unsigned char verdict =
        ::nfs::frontend::Insert_56e6e0(self, reinterpret_cast<void*>(row), static_cast<int>(second),
                                      static_cast<int>(third), static_cast<int>(fourth),
                      run);
    At<unsigned>(run, 0xbc) = verdict;
    nfs::world::FindByCode_722840(static_cast<int>(second));
    ::nfs::frontend::Format_56e800(self);
}

// A sweep over one of the two objects the table at 0x0091CF90 keeps: every
// record whose 0x38-byte row is live and busy has its countdown at +0x05
// stepped, and a row that reaches zero is parked in state 4 and reported to
// the object at 0x0091E00C. An index outside [0, 2) leaves the base at zero,
// which is where the original walks off -- and does so here too.
void Sweep_580990(int which) {
    unsigned char* base = nullptr;
    if (which >= 0 && which < 2) {
        void* const table = *reinterpret_cast<void**>(NFS_AT(bss_0091CF90));
        base = Bytes(At<void*>(table, 0x10 + static_cast<unsigned>(which) * 4u),
                     0x414);
    }
    base = ::nfs::Opaque(base);

    unsigned char* entry = base;
    for (unsigned index = 0; index < 0xc8u; ++index, entry += 0x14u) {
        unsigned char* const row = NarrowRow(base, entry[0x11]);
        if (row == nullptr) {
            continue;
        }
        const unsigned char state = row[0x4];
        if (state == 0) {
            continue;
        }
        if (row[0x5] != 0) {
            --row[0x5];
        }
        if (row[0x5] != 0) {
            continue;
        }
        if (state == 4) {
            continue;
        }
        row[0x4] = 4;
        ::nfs::CodeAt<void NFS_THISCALL(void*, unsigned)>(0x005f5120u)(
            static_cast<void*>(::nfs::attrib::GameplayManager::Current()), 0x78u);
    }
}

// A three-field object built in place: the vtable at 0x008A1140, a pointer and
// a byte.
void* NFS_THISCALL Construct_580de0(void* self, void* owner,
                                    unsigned char which) {
    auto* const obj = static_cast<::nfs::frontend::Class_008A1140*>(self);
    obj->field_0 = NFS_AT(rdata_008A111C, 0x24);
    At<void*>(self, 0x4) = owner;
    obj->field_8 = which;
    return self;
}

// The counter 0x0056F510 works out for the mask this object carries, taken
// from one of two sixteen-byte runs of the argument depending on the byte at
// +0x08.
unsigned short NFS_THISCALL CountForMask_580e20(void* self, void* record) {
    auto* const obj = static_cast<::nfs::frontend::Class_008A1140*>(self);
    void* const run =
        Bytes(record, obj->field_8 != 0 ? 0x18u : 0x28u);
    return nfs::frontend::FEInfractionsData::CounterForMask(
        static_cast<const FEInfractionsData*>(run), At<unsigned>(self, 0x4));
}

// The eight words of one of those two runs, added up. Summed from the far end
// down, which is what the original does; sixteen bits wide throughout.
unsigned short NFS_THISCALL SumRun_580e60(void* self, void* record) {
    auto* const obj = static_cast<Class_008A071C*>(self);
    const unsigned short* const run = reinterpret_cast<unsigned short*>(
        Bytes(record, obj->field_4 != 0 ? 0x18u : 0x28u));
    unsigned short total = run[7];
    total = static_cast<unsigned short>(total + run[6]);
    total = static_cast<unsigned short>(total + run[5]);
    total = static_cast<unsigned short>(total + run[4]);
    total = static_cast<unsigned short>(total + run[3]);
    total = static_cast<unsigned short>(total + run[2]);
    total = static_cast<unsigned short>(total + run[1]);
    total = static_cast<unsigned short>(total + run[0]);
    return total;
}

// One field out of the attribute collection this object's +0x04 names. The
// handle is built on the stack, read at +0x4C and taken apart again.
int NFS_THISCALL Attribute_581730(void* self) {
    nfs::attrib::CollectionHandle handle;
    nfs::attrib::CollectionHandle::BindFrontend(&handle, At<unsigned>(self, 0x4));
    const int value = *reinterpret_cast<const int*>(handle.base + 0x4c);
    handle.Release();
    return value;
}

// The same field scaled by the float at 0x008F4310 and truncated. The original
// reads the field as signed and then repairs a negative one with 2^32 from
// 0x00891214, which makes the scale run over the unsigned value. The truncation
// is MSVC's _ftol at 0x007C4B80 -- ours, and naked, so it is spelled as a cast.
long long NFS_THISCALL ScaledAttribute_581760(void* self) {
    const int value = Attribute_581730(self);
    long double widened = static_cast<long double>(value);
    if (value < 0) {
        widened += *reinterpret_cast<const float*>(NFS_AT(sharedUnsigned32WrapFloat));
    }
    return static_cast<long long>(
        *reinterpret_cast<const float*>(NFS_AT(data_008F4310)) * widened);
}

// The same shape on the collection named by +0x08 and the field at +0x24.
int NFS_THISCALL Attribute_581bf0(void* self) {
    unsigned handle[5];
    ::nfs::attrib::CollectionHandle::BindPhysicsVehicle(
        reinterpret_cast<nfs::attrib::CollectionHandle*>(handle), At<unsigned>(self, 0x8));
    const int value = *reinterpret_cast<const int*>(handle[2] + 0x24);
    nfs::attrib::HandleRelease(
        reinterpret_cast<nfs::attrib::CollectionHandle*>(handle));
    return value;
}

// The float at +0x0C scaled by one field of the collection 0xEEC2271A names.
// Three of these stand in a row and differ only in which field they take.
template <unsigned Field>
void NFS_THISCALL ScaleByAttribute(void* self) {
    unsigned handle[5];
    nfs::attrib::HandleBindByKey<nfs::attrib::Lookup_410320>(
        reinterpret_cast<nfs::attrib::CollectionHandle*>(handle),
        0xeec2271au, 0u, nullptr);
    At<float>(self, 0xc) =
        *reinterpret_cast<const float*>(handle[2] + Field) *
        At<float>(self, 0xc);
    nfs::attrib::HandleRelease(
        reinterpret_cast<nfs::attrib::CollectionHandle*>(handle));
}

// Eleven of the twelve arguments passed straight on; the eleventh is kept back
// and written into whatever comes out, at +0xB0.
// 0x00582660 keeps `this` in ecx (`mov ebx,ecx` at its head), and this one
// never writes ecx before the call: the object it forwards is its own.
void* NFS_THISCALL MakeThenTag_582820(void* self, unsigned a1, unsigned a2,
                                      unsigned a3, unsigned a4, unsigned a5,
                                      unsigned a6, unsigned a7, unsigned a8,
                                      unsigned a9, unsigned a10, unsigned a11,
                                      unsigned a12) {
    void* const made =
        ::nfs::CodeAt<void* NFS_THISCALL(void*, unsigned, unsigned, unsigned,
                                      unsigned, unsigned, unsigned, unsigned,
                                      unsigned, unsigned, unsigned,
                                      unsigned)>(0x00582660u)(
            self, a1, a2, a3, a4, a5, a6, a7, a8, a9, a10, a12);
    if (made != nullptr) {
        At<unsigned>(made, 0xb0) = a11;
    }
    return made;
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x0057f8e0, nfs::frontend::Tally_57f8e0);
NFS_DIAGNOSTIC_CODE(0x0057f8e0, nfs::frontend::Tally_57f8e0);
NFS_BIND_CODE(0x0057fad0, nfs::frontend::InitBlocks_57fad0);
NFS_DIAGNOSTIC_CODE(0x0057fad0, nfs::frontend::InitBlocks_57fad0);
NFS_BIND_CODE(0x0057fce0, nfs::frontend::TallyCurrent_57fce0);
NFS_DIAGNOSTIC_CODE(0x0057fce0, nfs::frontend::TallyCurrent_57fce0);
NFS_BIND_CODE(0x0057fd60, nfs::frontend::Mark_57fd60);
NFS_DIAGNOSTIC_CODE(0x0057fd60, nfs::frontend::Mark_57fd60);
NFS_BIND_CODE(0x00580120, nfs::frontend::InitFields_580120);
NFS_DIAGNOSTIC_CODE(0x00580120, nfs::frontend::InitFields_580120);
NFS_BIND_CODE(0x00580550, nfs::frontend::Record_580550);
NFS_DIAGNOSTIC_CODE(0x00580550, nfs::frontend::Record_580550);
NFS_BIND_CODE(0x00580990, nfs::frontend::Sweep_580990);
NFS_DIAGNOSTIC_CODE(0x00580990, nfs::frontend::Sweep_580990);
NFS_BIND_CODE(0x00580de0, nfs::frontend::Construct_580de0);
NFS_DIAGNOSTIC_CODE(0x00580de0, nfs::frontend::Construct_580de0);
NFS_BIND_CODE(0x00580e20, nfs::frontend::CountForMask_580e20);
NFS_DIAGNOSTIC_CODE(0x00580e20, nfs::frontend::CountForMask_580e20);
NFS_BIND_CODE(0x00580e60, nfs::frontend::SumRun_580e60);
NFS_DIAGNOSTIC_CODE(0x00580e60, nfs::frontend::SumRun_580e60);
NFS_BIND_CODE(0x00581730, nfs::frontend::Attribute_581730);
NFS_DIAGNOSTIC_CODE(0x00581730, nfs::frontend::Attribute_581730);
NFS_BIND_CODE(0x00581760, nfs::frontend::ScaledAttribute_581760);
NFS_DIAGNOSTIC_CODE(0x00581760, nfs::frontend::ScaledAttribute_581760);
NFS_BIND_CODE(0x00581bf0, nfs::frontend::Attribute_581bf0);
NFS_DIAGNOSTIC_CODE(0x00581bf0, nfs::frontend::Attribute_581bf0);
NFS_BIND_CODE(0x00581f70, nfs::frontend::ScaleByAttribute<0x84u>);
NFS_DIAGNOSTIC_CODE(0x00581f70, nfs::frontend::ScaleByAttribute<0x84u>);
NFS_BIND_CODE(0x00581fb0, nfs::frontend::ScaleByAttribute<0x60u>);
NFS_DIAGNOSTIC_CODE(0x00581fb0, nfs::frontend::ScaleByAttribute<0x60u>);
NFS_BIND_CODE(0x00581ff0, nfs::frontend::ScaleByAttribute<0xa8u>);
NFS_DIAGNOSTIC_CODE(0x00581ff0, nfs::frontend::ScaleByAttribute<0xa8u>);
NFS_BIND_CODE(0x00582820, nfs::frontend::MakeThenTag_582820);
NFS_DIAGNOSTIC_CODE(0x00582820, nfs::frontend::MakeThenTag_582820);
