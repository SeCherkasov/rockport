#include "core/original_data/shared/text_tokens.h"
#include "game/time/published_clock_ticks.h"
#include "game/frontend/race/pursuit_data.h"
#include "game/race/session/session_race_settings.h"
#include "game/containers/intrusive_list_disposal.h"
#include "game/memory/pools/slotpool_manager.h"
#include "game/frontend/garage/car_render_record_index.h"
#include "game/frontend/resources/geometry_slot_pools.h"
#include "game/frontend/language/language_catalog.h"
#include "game/frontend/flow/boot_flow_manager.h"
#include "game/text/game_language.h"
#include "game/memory/runtime_memory.h"
#include "game/memory/pools/slotpool.h"
#include "game/frontend/garage/player_car_database_records.h"
#include "game/frontend/legacy/feplayercardb.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/frontend/database/frontend_database.h"
#include "game/frontend/legacy/class_008a16d0.h"
#include "game/frontend/text/fekeyboard.h"
#include "game/frontend/legacy/ferenderobject.h"
#include "game/frontend/legacy/class_008a071c.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

#include <cstring>

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
unsigned NFS_THISCALL NameHash_591160(void* self);
unsigned NFS_THISCALL WeighInfractions_581cb0(void* self);
void* NFS_THISCALL ConstructBaseScreen_586290(void* self, void* argument);
}  // namespace nfs::frontend
namespace nfs::memory {
}  // namespace nfs::memory



namespace nfs::frontend {
void NFS_THISCALL Record_580550(void* self, int row, unsigned second, unsigned third, unsigned fourth, unsigned fifth, void* run);
}  // namespace nfs::frontend

// The block of leaves and constructors between 0x0058DFD0 and 0x00591D50.
//
// They belong together by neighbourhood rather than by subject: constructors
// that lay out a vtable pointer and a fixed set of fields, sweeps over the
// two hundred fixed-size slots the object at +0x00 keeps, and a handful of
// four-instruction relays into code that is still the original's. What they
// share is that each is readable end to end from its own disassembly, with no
// indirect call and no exception frame.
//
// Thirteen addresses of the batch open with `push -1 / push <handler> /
// mov fs:0, esp` and are left alone; the module is built without unwinding and
// reproducing the frame is not the same as reproducing the function. They are
// named in the closing comment.

namespace nfs::file {
int Exists(const char* path);
}  // namespace nfs::file

namespace nfs::memory {
int Format_4647e0(char* buffer, int size, const char* format, ...);
}  // namespace nfs::memory

namespace nfs::stl {
unsigned NFS_THISCALL ReturnZero(void* /*self*/, unsigned);
}  // namespace nfs::stl

namespace nfs::str {
char* CopyN(char* dst, const char* src, unsigned count);
unsigned HashUpperUnsigned(const char* text);
unsigned Length(const char* text);
}  // namespace nfs::str

namespace nfs::memory {
void NFS_THISCALL Release_45f2e0(void* self, void* block);
}  // namespace nfs::memory

namespace nfs::world {
void* FindByCode_722840(int code);
}  // namespace nfs::world

namespace nfs::frontend {
unsigned NFS_REGPARM3 FindByHash(unsigned unused_eax, unsigned key);
void* NFS_THISCALL Reset_581c20(void* self);
}  // namespace nfs::frontend

namespace nfs::frontend {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// The key the two lookups in 0x0058E520 fall back to; the original spells it
// out twice, once per branch.
constexpr unsigned kFallbackHash = 0x9bb9ccc3u;

}  // namespace

// 0x0058E040. A constructor: vtable, two arguments kept at +0x2C and +0x30,
// and two floats that are not zero -- -276.0 at +0x1C and -10.0 at +0x20. They
// are written as their bit patterns because that is what the instruction
// stream carries.
void* NFS_THISCALL Construct_58e040(void* self, void* first, void* second) {
    auto* const object = static_cast<::nfs::frontend::Class_008A16D0*>(self);
    object->field_c = 0u;
    object->field_10 = 0u;
    object->field_14 = 0u;
    object->field_18 = 0u;
    object->field_1c = 0xc38a0000u;
    object->field_20 = 0xc1200000u;
    object->field_24 = 0u;
    object->field_29 = 0u;
    object->field_2a = 0u;
    object->field_28 = 1u;
    object->field_34 = 0u;
    object->field_38 = 0u;
    object->field_3c = 0u;
    object->field_40 = 0u;
    object->field_44 = 0u;
    object->field_48 = 0u;
    object->field_0 = NFS_AT(rdata_008A16D0);
    object->field_2c = first;
    object->field_30 = second;
    return self;
}

// 0x0058E0C0. A constructor whose only interesting part is the empty ring at
// +0x04: both links point at the header itself. The two pointers at +0x10 and
// +0x14 are set to the empty string at 0x00890978, not to null.
void* NFS_THISCALL Construct_58e0c0(void* self) {
    void** const ring = &At<void*>(self, 0x4);
    At<unsigned>(self, 0x0) = NFS_AT(rdata_008A15B4, 0x8);
    ring[0] = ring;
    ring[1] = ring;
    At<unsigned>(self, 0xc) = 1u;
    At<unsigned>(self, 0x10) = NFS_AT(sharedZeroSentinel);
    At<unsigned>(self, 0x14) = NFS_AT(sharedZeroSentinel);
    return self;
}

// 0x0058E0F0. Empty the intrusive ring at +0x04 and reset the count to one.
void NFS_THISCALL ClearThenTag_58e0f0(void* self) {
    reinterpret_cast<::nfs::containers::IntrusiveObjectList*>(static_cast<unsigned char*>(self) + 0x4)->Clear();
    At<unsigned>(self, 0xc) = 1u;
}

// 0x0058E210. A constructor with five stack arguments. The third is a float
// and is clamped from below by the constant at 0x00890968, which is zero: the
// original compares with `fcomp` and branches on C0, so an unordered compare
// -- a NaN -- takes the same side as "below" and the constant is stored.
void* NFS_THISCALL Construct_58e210(void* self, void* first, void* second,
                                    float third, unsigned fourth,
                                    unsigned fifth) {
    const float bound = Global<const float>(NFS_AT(sharedFloatZero));
    At<unsigned>(self, 0xc) = 0u;
    At<unsigned>(self, 0x10) = 0u;
    At<unsigned char>(self, 0x15) = 0u;
    At<unsigned char>(self, 0x16) = 0u;
    At<unsigned char>(self, 0x17) = 0u;
    At<void*>(self, 0x18) = first;
    At<unsigned char>(self, 0x14) = 1u;
    At<unsigned>(self, 0x0) = NFS_AT(rdata_008A16D0, 0x44);
    At<void*>(self, 0x1c) = second;
    At<float>(self, 0x20) = (third >= bound) ? third : bound;
    At<unsigned>(self, 0x24) = fourth;
    At<unsigned>(self, 0x28) = fifth;
    return self;
}

// 0x0058E2B0. The same shape without the compare. The first argument lands
// twice, at +0x0C and at +0x14.
void* NFS_THISCALL Construct_58e2b0(void* self, unsigned first, unsigned second,
                                    unsigned third, unsigned fourth,
                                    unsigned fifth) {
    At<unsigned>(self, 0xc) = first;
    At<unsigned>(self, 0x14) = first;
    At<unsigned>(self, 0x18) = second;
    At<unsigned>(self, 0x1c) = third;
    At<unsigned>(self, 0x10) = 0u;
    At<unsigned>(self, 0x0) = NFS_AT(rdata_008A16D0, 0x4c);
    At<unsigned>(self, 0x20) = fourth;
    At<unsigned>(self, 0x24) = fifth;
    return self;
}

// 0x0058E520. Build one line of text and hand it to 0x0057D750 together with a
// number and a tag. Which of the two counters at 0x0091D3F4 and 0x0091D3F8 is
// converted, which pair of attribute hashes names the text and which tag goes
// out are all decided by the single byte argument.
//
// The lookup is the body of 0x0056BC10 written out twice by the original's
// inliner: ask for the hash, and if the table has nothing under it ask again
// under 0x9BB9CCC3. Both halves are kept as they stand rather than replaced by
// a call to our FindOrFallback, because the original makes two calls here.
unsigned char NFS_THISCALL FormatThenPost_58e520(void* self,
                                                 unsigned char alternate) {
    char text[0x40];
    float amount;
    unsigned tag;

    if (alternate == 0) {
        amount = static_cast<float>(CurrentPursuitData().field_1c);
        tag = 0x033fa23au;
        unsigned name = frontend::FindByHash(0u, 0x4d64888du);
        if (name == 0u) {
            name = frontend::FindByHash(0u, kFallbackHash);
        }
        memory::Format_4647e0(text, 0x40,
                               reinterpret_cast<const char*>(NFS_AT(singleStringFormat)),
                               reinterpret_cast<const char*>(name));
    } else {
        amount = static_cast<float>(CurrentPursuitData().field_20);
        tag = 0x4fc942cau;
        unsigned name = frontend::FindByHash(0u, 0x23f6e732u);
        if (name == 0u) {
            name = frontend::FindByHash(0u, kFallbackHash);
        }
        memory::Format_4647e0(text, 0x40,
                               reinterpret_cast<const char*>(NFS_AT(rdata_008A173C)),
                               reinterpret_cast<const char*>(name),
                               static_cast<unsigned>(CurrentPursuitData().immobilizedPoliceVehicles));
    }

    ::nfs::CodeAt<void NFS_THISCALL(void*, unsigned, unsigned, float,
                                 const char*)>(0x0057d750u)(self, 0u, tag,
                                                           amount, text);
    return 1u;
}

// 0x0058E8F0. Base constructor, vtable, and the pointer kept at 0x00925B14
// copied into +0x2C. The original stores a zero there first and overwrites it
// on the next instruction; both stores are written out, the first of which the
// compiler is free to drop.
void* NFS_THISCALL ConstructThenTag_58e8f0(void* self, void* argument) {
    ::nfs::Named<void* NFS_THISCALL(void*, void*)>(&::nfs::frontend::ConstructBaseScreen_586290)(self, argument);
    At<unsigned>(self, 0x0) = NFS_AT(rdata_008A0F30, 0xc);
    At<unsigned>(self, 0x2c) = 0u;
    At<unsigned>(self, 0x2c) = Global<unsigned>(NFS_AT(publishedWallClockTicks));
    At<unsigned>(self, 0x30) = 0u;
    At<unsigned char>(self, 0x34) = 0u;
    return self;
}

// 0x0058EC50. Step the cursor at +0x0C back to the node four bytes below the
// pointer at +0x04 and pass that node's +0x0C field on to 0x0057DAF0.
//
// The original writes both arms out in full, and the null one reads
// [0x0000000C] before it can do anything with the answer -- the two arms are
// the same code with a different value for the cursor. The barrier is what
// keeps that read in place; without it the compiler is entitled to conclude
// the arm is unreachable and drop the whole branch.
void NFS_THISCALL StepBackThenCall_58ec50(void* self) {
    unsigned char* const head = At<unsigned char*>(self, 0x4);
    unsigned char* const node = (head != nullptr) ? head - 4 : nullptr;
    At<unsigned char*>(self, 0xc) = node;
    unsigned char* const probe = ::nfs::Opaque(node);
    // 0x0057DAF0 keeps `this` in ecx (`mov esi,ecx`), and the original never
    // writes ecx between its own entry and the call.
    BootFlowManager::Jump(static_cast<BootFlowManager*>(self),
                          At<const char*>(probe, 0xc));
}

// 0x0058F670. Walk the index kept at 0x008F41C0 one place in the direction the
// argument asks for, wrapping between 0 and 0x10, and stop on the first index
// the ten-entry table at 0x008F40F8 knows about and whose file exists. The one
// at 0x008F41C4 is skipped whatever the file says.
//
// The index is compared with itself at the top of every step, so a full lap
// ends the walk without changing the language.
void LanguageChangerCallback(int direction) {
    const int step = (direction > 0) ? 1 : -1;
    int index = __builtin_bit_cast(int, ::nfs::text::GameLanguage::Current());

    for (;;) {
        index += step;
        if (index >= 0x10) {
            index = 0;
        } else if (index <= 0) {
            index = 0x10;
        }
        if (index == __builtin_bit_cast(int, ::nfs::text::GameLanguage::Current())) {
            return;
        }

        const auto* const entry = language::LanguageCatalog::Find(static_cast<unsigned>(index));
        const bool blocked = entry == nullptr ||
            file::Exists(static_cast<const char*>(entry->chunkPath)) == 0;

        if (index != Global<int>(NFS_AT(data_008F41C4)) && !blocked) {
            ::nfs::frontend::language::LanguageCatalog::Select(static_cast<unsigned>(index));
            return;
        }
    }
}

// Through the address rather than by name: the original makes a plain
// `call` here, and the call has to land on whatever stands at that
// address -- our body today, a neighbouring plugin's patch tomorrow.
using ReturnZeroFn = unsigned NFS_THISCALL (void* /*self*/, unsigned);

// 0x00590060. Collect five values and hand them, with the first free record of
// the array at +0x570, to 0x00580550.
//
// The record is looked for by its +0x04 field being equal to what 0x00733C30
// answers, which is zero -- that function is ours and returns zero for every
// argument. The one stack argument is never read; the original takes it and
// drops it.
void NFS_THISCALL Dispatch_590060(void* self, unsigned unused) {
    static_cast<void>(unused);

    unsigned selected = 0u;
    if ((At<unsigned char>(self, 0x12c) & 0x4u) != 0u &&
        At<unsigned char>(self, 0x0) == 2u) {
        selected = 1u;
    }

    int mode = -1;
    void* const record = world::FindByCode_722840(
        static_cast<int>(race::SessionRaceSettings::Current().trackCode));
    if (record != nullptr) {
        const unsigned flags = At<unsigned>(record, 0x94);
        if ((flags & 0x1u) != 0u) {
            mode = 1;
        } else if ((flags & 0x4u) != 0u) {
            mode = 0;
        }
    }

    const auto& settings = race::SessionRaceSettings::Current();
    const unsigned third = settings.lapCount;
    const unsigned first = settings.trackCode;
    const unsigned second = settings.unk_4;
    const unsigned wanted = ::nfs::Named<ReturnZeroFn>(&::nfs::stl::ReturnZero)(nullptr, 0u);

    void* found = nullptr;
    const int count = At<int>(self, 0xb70);
    unsigned char* const table = static_cast<unsigned char*>(self) + 0x570;
    for (int index = 0; index < count; ++index) {
        unsigned char* const entry = table + index * 0xc0;
        if (At<unsigned>(entry, 0x4) == wanted) {
            found = entry;
            break;
        }
    }

    ::nfs::frontend::Record_580550(
        At<unsigned char*>(self, 0x10) + 0x90e0, mode, first, second, third,
        selected, found);
}

// 0x00590160, 0x005901E0, 0x00590260. The same sweep three times over, with a
// different function called on each hit.
//
// The table is the one at +0x414 of the entry the argument selects out of the
// pair at 0x0091CF90; an argument outside 0..1 leaves it null, and the sweep
// then reads through the null pointer exactly as the original does. The
// barrier is what keeps that read: without it the compiler folds the whole
// loop away.
//
// The original masks the walking pointer with the loop bound on every step --
// `cmp esi,0xC8 / setge al / dec eax / and eax,edi` -- but the loop runs from
// 0 to 0xC7, so the mask is always all ones and the pointer always survives.
template <unsigned Callee>
void SweepSlots(int index) {
    unsigned char* table = nullptr;
    if (index >= 0 && index < 2) {
        table = At<unsigned char*>(NFS_OBJ(bss_0091CF90, .field_00),
                                   0x10 + static_cast<unsigned>(index) * 4u) +
                0x414;
    }

    unsigned char* const base = ::nfs::Opaque(table);
    unsigned char* slot = base;
    for (int step = 0; step < 0xc8; ++step, slot += 0x14) {
        const unsigned kind = slot[0x11];
        if (kind > 0x19u) {
            continue;
        }
        unsigned char* const entry = base + kind * 0x38u + 0x8728u;
        if (entry[0] != 0xffu && entry != nullptr) {
            CodeAt<void NFS_THISCALL(void*)>(Callee)(entry);
        }
    }
}

// 0x005902E0. The whole object back to its starting state: two hundred records
// of 0x14 bytes from +0x00, seventy-five sub-objects of 0x198 bytes from
// +0xFA0 handed to 0x00581C20, twenty-five blocks of 0x38 bytes from +0x8740
// cleared in their first 0x20 bytes, and two groups of four words at +0x8CA8
// and +0x8CB8.
void* NFS_THISCALL Construct_5902e0(void* self) {
    // The save-format version CRC includes this entire block, including
    // padding left untouched by the constructors below. Existing profiles
    // use 0xCD there, formerly supplied by the debug heap. Initialize the
    // serialized representation explicitly, independent of the allocator.
    std::memset(self, 0xcd, 0x8cc8);
    unsigned char* record = static_cast<unsigned char*>(self);
    for (unsigned left = 0xc8u; left != 0u; --left, record += 0x14) {
        At<unsigned>(record, 0x0) = 0xffffffffu;
        At<unsigned>(record, 0x4) = 0u;
        At<unsigned>(record, 0x8) = 0u;
        At<unsigned>(record, 0xc) = 0u;
        record[0x10] = 0xffu;
        record[0x11] = 0xffu;
    }

    unsigned char* child = static_cast<unsigned char*>(self) + 0xfa0;
    for (unsigned left = 0x4bu; left != 0u; --left, child += 0x198) {
        frontend::Reset_581c20(child);
    }

    unsigned char* block = static_cast<unsigned char*>(self) + 0x8740;
    for (unsigned left = 0x19u; left != 0u; --left, block += 0x38) {
        At<unsigned>(block, 0x0) = 0u;
        At<unsigned>(block, 0x4) = 0u;
        At<unsigned>(block, 0x8) = 0u;
        At<unsigned>(block, 0xc) = 0u;
        At<unsigned>(block, 0x10) = 0u;
        At<unsigned>(block, 0x14) = 0u;
        At<unsigned>(block, 0x18) = 0u;
        At<unsigned>(block, 0x1c) = 0u;
    }

    At<unsigned>(self, 0x8ca8) = 0u;
    At<unsigned>(self, 0x8cac) = 0u;
    At<unsigned>(self, 0x8cb0) = 0u;
    At<unsigned>(self, 0x8cb4) = 0u;
    At<unsigned>(self, 0x8cb8) = 0u;
    At<unsigned>(self, 0x8cbc) = 0u;
    At<unsigned>(self, 0x8cc0) = 0u;
    At<unsigned>(self, 0x8cc4) = 0u;
    return self;
}

// 0x00590380. Find the first of the two hundred records whose first word is
// -1, reset it through 0x005815B0 and write its own index into that word.
// Nothing free means a null answer.
void* NFS_THISCALL FEPlayerCarDB_CreateNewCarRecord(void* self) {
    unsigned char* record = static_cast<unsigned char*>(self);
    for (int index = 0; index < 0xc8; ++index, record += 0x14) {
        if (At<int>(record, 0x0) == -1) {
            reinterpret_cast<PlayerCarRecord*>(record)->RefreshFlags();
            At<int>(record, 0x0) = index;
            return record;
        }
    }
    return nullptr;
}

// 0x00590680. A vtable entry: pick one of two sub-objects of the argument by
// the flag at +0x04 and let 0x00581CB0 work on it.
unsigned NFS_THISCALL PickThenCall_590680(void* self, void* target) {
    auto* const obj = static_cast<Class_008A071C*>(self);
    const unsigned offset = (obj->field_4 != 0u) ? 0x18u : 0x28u;
    return ::nfs::Named<unsigned NFS_THISCALL(void*)>(&::nfs::frontend::WeighInfractions_581cb0)(
        static_cast<unsigned char*>(target) + offset);
}

// 0x00590D00 and 0x00590D20. Two calls into the release at 0x00581370 with the
// middle argument fixed. Neither writes ecx, so the table the callee walks is
// the one their own caller left there; both are thiscall with the object
// passing straight through.
void NFS_THISCALL Release_590d00(void* self, unsigned key) {
    static_cast<FEPlayerCarDB*>(self)->Retire(key, 0x4u, 0u);
}

void NFS_THISCALL FEPlayerCarDB_DeleteCareerCar(void* self, unsigned key, unsigned mask) {
    static_cast<FEPlayerCarDB*>(self)->Retire(key, 0x2u, mask);
}

// 0x005910A0. True when one of the two hundred records holds the key and
// 0x005816B0 answers 0x29 for it.
bool NFS_THISCALL AnySlotMatches_5910a0(void* self, void* key) {
    unsigned char* record = static_cast<unsigned char*>(self);
    for (int index = 0; index < 0xc8; ++index, record += 0x14) {
        if (At<void*>(record, 0x0) == key &&
            FindCarRenderRecordIndex(record) == 0x29u) {
            return true;
        }
    }
    return false;
}

// 0x005913B0. Fill a request of 0x14 bytes on the stack and pass it to
// 0x00591160. A null argument is answered with zero and the request is not
// built at all.
unsigned GetFECarNameHashFromFEKey(void* argument) {
    if (argument == nullptr) {
        return 0u;
    }

    unsigned char request[0x14];
    request[0x10] = 0xffu;
    request[0x11] = 0xffu;
    At<unsigned>(request, 0x8) = 0u;
    At<unsigned>(request, 0x0) = 0xffffffffu;
    At<unsigned>(request, 0xc) = 0u;
    At<void*>(request, 0x4) = argument;
    return ::nfs::Named<unsigned NFS_THISCALL(void*)>(&::nfs::frontend::NameHash_591160)(request);
}

// 0x005913F0. A constructor. Past the two arguments and the empty ring at
// +0x18 it lays down a four-by-four identity: sixteen words from +0x30, ones
// at +0x30, +0x44, +0x58 and +0x6C. The fields at +0x00, +0x04 and +0x24
// through +0x2C are left as they were.
void* NFS_THISCALL Construct_5913f0(void* self, void* first, void* second) {
    At<void*>(self, 0x8) = first;
    At<void*>(self, 0x14) = second;
    At<unsigned>(self, 0xc) = 0u;
    At<unsigned>(self, 0x10) = 0u;

    void** const ring = &At<void*>(self, 0x18);
    ring[0] = ring;
    ring[1] = ring;
    At<unsigned>(self, 0x20) = 0u;

    At<unsigned>(self, 0x30) = 0x3f800000u;
    At<unsigned>(self, 0x34) = 0u;
    At<unsigned>(self, 0x38) = 0u;
    At<unsigned>(self, 0x3c) = 0u;
    At<unsigned>(self, 0x40) = 0u;
    At<unsigned>(self, 0x44) = 0x3f800000u;
    At<unsigned>(self, 0x48) = 0u;
    At<unsigned>(self, 0x4c) = 0u;
    At<unsigned>(self, 0x50) = 0u;
    At<unsigned>(self, 0x54) = 0u;
    At<unsigned>(self, 0x58) = 0x3f800000u;
    At<unsigned>(self, 0x5c) = 0u;
    At<unsigned>(self, 0x60) = 0u;
    At<unsigned>(self, 0x64) = 0u;
    At<unsigned>(self, 0x68) = 0u;
    At<unsigned>(self, 0x6c) = 0x3f800000u;
    return self;
}

// 0x00591A00. Empty the ring at +0x18, giving every node back to whichever of
// the two pools at 0x0091CFA0 and 0x0091CFA4 owns it: the first if it knows
// the node's index, the second otherwise. When the second pool comes out empty
// it is itself released and the slot cleared.
//
// The one stack argument is never read. Both pools and the node are ours, so
// the four calls are made by name.
void NFS_THISCALL DrainList_591a00(void* self, unsigned unused) {
    auto* const ferenderobject = static_cast<FERenderObject*>(self);
    static_cast<void>(unused);

    void** const ring = &ferenderobject->field_18;
    if (*ring != ring) {
        do {
            unsigned char* const node = static_cast<unsigned char*>(*ring);
            void* const next = At<void*>(node, 0x0);
            unsigned char* const previous = At<unsigned char*>(node, 0x4);
            At<void*>(previous, 0x0) = next;
            At<void*>(next, 0x4) = previous;

            if (memory::SlotPool::FindIndex(
                    static_cast<const memory::SlotPool*>(NFS_OBJ(bss_0091CFA0)), node) >= 0) {
                memory::Release_45f2e0(NFS_OBJ(bss_0091CFA0), node);
            } else {
                memory::Release_45f2e0(NFS_OBJ(bss_0091CFA4), node);
                void* const spare = NFS_OBJ(bss_0091CFA4);
                if (At<unsigned>(spare, 0x18) == 0u) {
                    ::nfs::memory::SlotPoolManager::DestroyCurrent(spare);
                    NFS_OBJ(bss_0091CFA4) = nullptr;
                }
            }
        } while (*ring != ring);
    }

    At<unsigned>(self, 0x20) = 0u;
    ferenderobject->field_10 = 0u;
    ferenderobject->field_c = ferenderobject->field_c & 0xfffffffdu;
}

// 0x00591AB0. Take a node out of the pool at 0x0091CF9C, run 0x005913F0 over
// it with the two arguments, and leave it at +0x58 of the first. An empty pool
// leaves a null there. The answer is the node, and the caller at 0x0059A1A0
// reads it.
void* NFS_THISCALL Allocate_591ab0(void* /*self*/, void* owner, void* argument) {
    void* const node = GeometrySlotPools::AllocateRenderObject();
    if (node == nullptr) {
        At<void*>(owner, 0x58) = nullptr;
        return nullptr;
    }
    void* const built = Construct_5913f0(node, owner, argument);
    At<void*>(owner, 0x58) = built;
    return built;
}

// 0x00591AF0. Open the two named pools and clear the 0x7BC0 bytes behind
// +0x10. The clear goes through volatile words for the reason given at
// 0x0058E5D0: a plain loop of this length becomes a call to memset.
void* NFS_THISCALL Construct_591af0(void* self) {
    At<unsigned>(self, 0x0) = 0u;

    GeometrySlotPools::CreatePrimary();

    volatile unsigned* slot =
        reinterpret_cast<volatile unsigned*>(static_cast<unsigned char*>(self) + 0x10);
    for (unsigned left = 0x1ef0u; left != 0u; --left, ++slot) {
        *slot = 0u;
    }
    return self;
}



// Left alone, and why.
//
// 0x0058E320, 0x0058E490, 0x0058E940, 0x0058EEC0, 0x005903B0, 0x00590430,
// 0x00590500, 0x00590550, 0x005905A0, 0x005905F0, 0x00590630, 0x005906B0 and
// 0x00591B50 all open by pushing an unwind handler and installing it at fs:0.
// The module is built without unwinding; a body without the frame is a
// different function, and two of them -- 0x0058E320 and 0x0058E490 -- are
// already reached through OriginalAt from msvc/delete.cpp and msvc/new.cpp.
//
// 0x0058FC00 opens 0x12C4 bytes of stack through the probe at 0x007C94B0 and
// returns its first argument plus that same 0x12C4. Neither the frame nor that
// answer is something to reproduce from a reading this thin: a local of that
// size brings the compiler's own probe with it, and the return needs a caller
// to confirm it, of which the one there is does not read eax.

}  // namespace nfs::frontend

NFS_BIND_CODE(0x0058e040, nfs::frontend::Construct_58e040);
NFS_DIAGNOSTIC_CODE(0x0058e040, nfs::frontend::Construct_58e040);
NFS_BIND_CODE(0x0058e0c0, nfs::frontend::Construct_58e0c0);
NFS_DIAGNOSTIC_CODE(0x0058e0c0, nfs::frontend::Construct_58e0c0);
NFS_BIND_CODE(0x0058e0f0, nfs::frontend::ClearThenTag_58e0f0);
NFS_DIAGNOSTIC_CODE(0x0058e0f0, nfs::frontend::ClearThenTag_58e0f0);
NFS_BIND_CODE(0x0058e210, nfs::frontend::Construct_58e210);
NFS_DIAGNOSTIC_CODE(0x0058e210, nfs::frontend::Construct_58e210);
NFS_BIND_CODE(0x0058e2b0, nfs::frontend::Construct_58e2b0);
NFS_DIAGNOSTIC_CODE(0x0058e2b0, nfs::frontend::Construct_58e2b0);
NFS_BIND_CODE(0x0058e520, nfs::frontend::FormatThenPost_58e520);
NFS_DIAGNOSTIC_CODE(0x0058e520, nfs::frontend::FormatThenPost_58e520);
NFS_BIND_CODE(0x0058e8f0, nfs::frontend::ConstructThenTag_58e8f0);
NFS_DIAGNOSTIC_CODE(0x0058e8f0, nfs::frontend::ConstructThenTag_58e8f0);
NFS_BIND_CODE(0x0058ec50, nfs::frontend::StepBackThenCall_58ec50);
NFS_DIAGNOSTIC_CODE(0x0058ec50, nfs::frontend::StepBackThenCall_58ec50);
NFS_BIND_CODE(0x0058f670, nfs::frontend::LanguageChangerCallback);
NFS_DIAGNOSTIC_CODE(0x0058f670, nfs::frontend::LanguageChangerCallback);
NFS_BIND_CODE(0x00590060, nfs::frontend::Dispatch_590060);
NFS_DIAGNOSTIC_CODE(0x00590060, nfs::frontend::Dispatch_590060);
NFS_BIND_CODE(0x00590160, nfs::frontend::SweepSlots<0x00581ff0u>);
NFS_DIAGNOSTIC_CODE(0x00590160, nfs::frontend::SweepSlots<0x00581ff0u>);
NFS_BIND_CODE(0x005901e0, nfs::frontend::SweepSlots<0x00581fb0u>);
NFS_DIAGNOSTIC_CODE(0x005901e0, nfs::frontend::SweepSlots<0x00581fb0u>);
NFS_BIND_CODE(0x00590260, nfs::frontend::SweepSlots<0x00581f70u>);
NFS_DIAGNOSTIC_CODE(0x00590260, nfs::frontend::SweepSlots<0x00581f70u>);
NFS_BIND_CODE(0x005902e0, nfs::frontend::Construct_5902e0);
NFS_DIAGNOSTIC_CODE(0x005902e0, nfs::frontend::Construct_5902e0);
NFS_BIND_CODE(0x00590380, nfs::frontend::FEPlayerCarDB_CreateNewCarRecord);
NFS_DIAGNOSTIC_CODE(0x00590380, nfs::frontend::FEPlayerCarDB_CreateNewCarRecord);
NFS_BIND_CODE(0x00590680, nfs::frontend::PickThenCall_590680);
NFS_DIAGNOSTIC_CODE(0x00590680, nfs::frontend::PickThenCall_590680);
NFS_BIND_CODE(0x00590d00, nfs::frontend::Release_590d00);
NFS_DIAGNOSTIC_CODE(0x00590d00, nfs::frontend::Release_590d00);
NFS_BIND_CODE(0x00590d20, nfs::frontend::FEPlayerCarDB_DeleteCareerCar);
NFS_DIAGNOSTIC_CODE(0x00590d20, nfs::frontend::FEPlayerCarDB_DeleteCareerCar);
NFS_BIND_CODE(0x005910a0, nfs::frontend::AnySlotMatches_5910a0);
NFS_DIAGNOSTIC_CODE(0x005910a0, nfs::frontend::AnySlotMatches_5910a0);
NFS_BIND_CODE(0x005913b0, nfs::frontend::GetFECarNameHashFromFEKey);
NFS_DIAGNOSTIC_CODE(0x005913b0, nfs::frontend::GetFECarNameHashFromFEKey);
NFS_BIND_CODE(0x005913f0, nfs::frontend::Construct_5913f0);
NFS_DIAGNOSTIC_CODE(0x005913f0, nfs::frontend::Construct_5913f0);
NFS_BIND_CODE(0x00591a00, nfs::frontend::DrainList_591a00);
NFS_DIAGNOSTIC_CODE(0x00591a00, nfs::frontend::DrainList_591a00);
NFS_BIND_CODE(0x00591ab0, nfs::frontend::Allocate_591ab0);
NFS_DIAGNOSTIC_CODE(0x00591ab0, nfs::frontend::Allocate_591ab0);
NFS_BIND_CODE(0x00591af0, nfs::frontend::Construct_591af0);
NFS_DIAGNOSTIC_CODE(0x00591af0, nfs::frontend::Construct_591af0);
