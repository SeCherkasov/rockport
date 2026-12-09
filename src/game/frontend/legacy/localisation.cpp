#include "game/race/session/session_race_settings.h"
#include "game/race/status/race_publication.h"
#include "game/frontend/packages/fepackage.h"
#include "game/frontend/language/package_text.h"
#include "game/race/database/race_database.h"
#include "game/frontend/language/language_services.h"
#include "game/memory/runtime_memory.h"
#include "game/memory/release_transport.h"
#include "game/memory/scalar_deleting_entry.h"
#include "game/file/archives/stream_pack_entry_residency.h"
#include "game/runtime/flow/manager.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/preserve.h"
#include "game/frontend/legacy/pursuitboard.h"
#include "game/frontend/screens/career_event_result_screen.h"
#include "game/frontend/screens/loading_tip_presentation.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include "game/sim/original_data/objects.h"


// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
}  // namespace nfs::frontend



// A run of the front-end and localisation code that sits between 0x00568C60
// and 0x0056C560: vtable accessors of the career screens, the small fixed
// tables the text layer walks, and the byte/word converters that turn the
// game's UTF-8 resources into the sixteen-bit units the font code wants.
// Nothing here is a family of one shape -- they are neighbours in the image
// and share the two tables at 0x008F3D78 and 0x008F40F8 and the flag word at
// 0x0091CF20, which is why they are written together.
//
// The declarations below name what is already restored elsewhere in src/. A
// call by address to any of them would land on our own jump and come straight
// back, which is what `make abi` is for; the two five-byte relays 0x00652AD0
// and 0x00652B10 are used one hop early for the same reason -- both are a bare
// E9 onto 0x007C66D0 and 0x007C7250.

namespace nfs::math {
unsigned RandomBelow(unsigned bound);
}  // namespace nfs::math




namespace nfs::str {
int Compare(const char* left, const char* right);
unsigned HashUpperUnsigned(const char* text);
unsigned Length(const char* text);
}  // namespace nfs::str

namespace nfs::frontend {
void SelectEntryByKey(void* self, const void* key, char alsoClear);
void SetField24_515b90(void* object, unsigned value);
}  // namespace nfs::frontend

namespace nfs::frontend {
namespace {

template <class T>
T& At(void* base, int offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

const char* Text(unsigned address) {
    return reinterpret_cast<const char*>(address);
}

// The attribute helpers the career screens reach for. All of them are cdecl in
// the image and take the object they act on as their first stack slot. The two
// that answer do so in al, and the original never keeps that answer beyond a
// byte test.
using AttribTestFn = char(void* object, unsigned key, unsigned name);
using AttribStorePtrFn = int (void* object, unsigned key, void* value);
using AttribDropFn = void(void* object, unsigned key);

// The registration at 0x00508B10 takes five
// stack slots and hands them on to 0x00508560 over a fixed object.
using RegisterFn = void(void* slot, int one, unsigned callback, void* owner,
                        int zero);

// 0x007C66D0 and 0x007C7250 behind the relays at 0x00652AD0 and 0x00652B10.
using AllocFn = void*(unsigned size);
using FreeFn = int (void* block);

// The release the two teardown loops and the single-slot one perform: the
// value is copied into a stack slot and the address of the slot is what goes
// out, together with a literal one.
void ReleaseCopy(void* value) {
    unsigned held = reinterpret_cast<unsigned>(value);
    ::nfs::file::StreamPackEntryResidency::ReleaseTextureReferences(&held, 1);
}

}  // namespace

// 0x00568C60. The byte of the record at +0x60, records twenty-four bytes
// apart; past the count at +0x40 the answer is a plain one. The original
// reaches the byte as [ecx+(3*index+12)*8], which is the same address.
unsigned char NFS_THISCALL RecordFlag_568c60(void* self, int index) {
    if (index >= At<int>(self, 0x40)) {
        return 1;
    }
    return At<unsigned char>(self, 0x60 + index * 24);
}

// 0x00568E80 and 0x00568EA0. A word stored over itself. The original compares
// first and skips the store when nothing changes; the compare decides nothing
// and only the store is kept.
template <int Offset>
void NFS_THISCALL StoreWord(void* self, unsigned value) {
    At<unsigned>(self, Offset) = value;
}

// 0x00568EF0. The float at +0xC is replaced and the byte at +0x8 raised when
// the new value differs from the old one. The original's test is
// fnstsw/test ah,0x44/jnp, which is "not equal or unordered" -- exactly what
// != means. The store copies the four bytes as they came rather than putting
// them through the coprocessor.
void NFS_THISCALL TurboMeter_SetInductionPsi(void* self, float value) {
    if (At<float>(self, 0xc) != value) {
        At<unsigned>(self, 0xc) = __builtin_bit_cast(unsigned, value);
        At<unsigned char>(self, 0x8) = 1;
    }
}

struct FrontendLocalisationRecord { unsigned table; unsigned fields[2]; };

__attribute__((naked, noipa))
FrontendLocalisationRecord* NFS_THISCALL DeleteLocalisationRecord(FrontendLocalisationRecord*, unsigned) {
    NFS_DELETE_AFTER_BASE_DISPATCH(NFS_AT(rdata_008A04A4, 0x10), &memory::runtime::ReleaseUnspecified);
}

// 0x00569480. The vtable at 0x008A04B4 and two empty words after it.
void* NFS_THISCALL Construct_569480(void* self) {
    At<unsigned>(self, 0) = NFS_AT(rdata_008A04A4, 0x10);
    At<unsigned>(self, 4) = 0;
    At<unsigned>(self, 8) = 0;
    return self;
}

// 0x00569CF0. The object emptied out to 0x128 bytes and handed back. The
// original clears the first word, runs a rep stosd of 0x40 words from +0x4 and
// then writes the last nine one at a time; the stores are spelled out here
// because a loop at -O3 turns into a memset that is not there to call.
void* NFS_THISCALL Construct_569cf0(void* self) {
    unsigned* const words = static_cast<unsigned*>(self);
    words[0x00] = 0; words[0x01] = 0; words[0x02] = 0; words[0x03] = 0;
    words[0x04] = 0; words[0x05] = 0; words[0x06] = 0; words[0x07] = 0;
    words[0x08] = 0; words[0x09] = 0; words[0x0a] = 0; words[0x0b] = 0;
    words[0x0c] = 0; words[0x0d] = 0; words[0x0e] = 0; words[0x0f] = 0;
    words[0x10] = 0; words[0x11] = 0; words[0x12] = 0; words[0x13] = 0;
    words[0x14] = 0; words[0x15] = 0; words[0x16] = 0; words[0x17] = 0;
    words[0x18] = 0; words[0x19] = 0; words[0x1a] = 0; words[0x1b] = 0;
    words[0x1c] = 0; words[0x1d] = 0; words[0x1e] = 0; words[0x1f] = 0;
    words[0x20] = 0; words[0x21] = 0; words[0x22] = 0; words[0x23] = 0;
    words[0x24] = 0; words[0x25] = 0; words[0x26] = 0; words[0x27] = 0;
    words[0x28] = 0; words[0x29] = 0; words[0x2a] = 0; words[0x2b] = 0;
    words[0x2c] = 0; words[0x2d] = 0; words[0x2e] = 0; words[0x2f] = 0;
    words[0x30] = 0; words[0x31] = 0; words[0x32] = 0; words[0x33] = 0;
    words[0x34] = 0; words[0x35] = 0; words[0x36] = 0; words[0x37] = 0;
    words[0x38] = 0; words[0x39] = 0; words[0x3a] = 0; words[0x3b] = 0;
    words[0x3c] = 0; words[0x3d] = 0; words[0x3e] = 0; words[0x3f] = 0;
    words[0x40] = 0;
    words[0x41] = 0; words[0x42] = 0; words[0x43] = 0; words[0x44] = 0;
    words[0x45] = 0; words[0x46] = 0; words[0x47] = 0; words[0x48] = 0;
    words[0x49] = 0;
    return self;
}

// 0x00569F90. The two flag bytes at +0x39 and +0x3A disagree.
unsigned NFS_THISCALL FlagsDiffer_569f90(void* self) {
    const bool first = At<unsigned char>(self, 0x39) != 0;
    const bool second = At<unsigned char>(self, 0x3a) != 0;
    return first != second ? 1u : 0u;
}

// 0x0056A030. The count at +0x34, never above 0x9C.
void NFS_THISCALL StoreClamped_56a030(void* self, int value) {
    At<int>(self, 0x34) = value > 0x9c ? 0x9c : value;
}

// 0x0056A1D0 and 0x0056A230. Two membership tests over a run of characters the
// original builds on its own stack a byte at a time. Neither reads ecx, so
// both are written with the argument on the stack alone.
bool NFS_STDCALL IsPunctuation_56a1d0Body(char letter) {
    return letter == '/' || letter == '\\' || letter == '|' || letter == '`' ||
           letter == '~' || letter == '#' || letter == '%' || letter == '+' ||
           letter == '*' || letter == '=';
}

// The thunk. The original writes eax alone and never touches edx, and its only
// caller 0x0056A270 knows it: after the call at 0x0056A32D it does
// `mov ecx,edx` at 0x0056A349. GCC takes edx for a temporary.
// See core/preserve.h.
NFS_KEEP_EDX_STDCALL_R(1, bool, IsPunctuation_56a1d0, (char),
                       IsPunctuation_56a1d0Body)

bool NFS_STDCALL IsSeparator_56a230Body(char letter) {
    return letter == ':' || letter == ';' || letter == '(' || letter == ')';
}

// The same thunk for the same caller: 0x0056A270 carries a live edx across the
// call at 0x0056A321 and reads it at 0x0056A32B.
NFS_KEEP_EDX_STDCALL_R(1, bool, IsSeparator_56a230, (char),
                       IsSeparator_56a230Body)

// 0x0056A500. Append to the thirty-two slot list at +0x2C whose count sits at
// +0x28. A full list refuses.
bool NFS_THISCALL Append_56a500(void* self, void* entry) {
    const int count = At<int>(self, 0x28);
    if (count >= 0x20) {
        return false;
    }
    At<void*>(self, 0x2c + count * 4) = entry;
    At<int>(self, 0x28) = count + 1;
    return true;
}

// 0x0056A520. The same list read back; the count is not consulted, only the
// size of the list.
void* NFS_THISCALL EntryAt_56a520(void* self, int index) {
    if (index >= 0x20) {
        return nullptr;
    }
    return At<void*>(self, 0x2c + index * 4);
}

// 0x0056A5E0. The end of a career event: the node at +0x2C is let go and four
// attributes are raised on the object at +0x10. The last two carry the hash of
// "POS2" as their value, computed twice because the original computes it
// twice. The object is re-read before every call.
void NFS_THISCALL Finish_56a5e0(void* self) {
    auto* const obj = static_cast<::nfs::frontend::CareerEventResultScreen*>(self);
    ::nfs::frontend::SelectEntryByKey(
        obj->field_2c, reinterpret_cast<const void*>(0x0016a259u), 1);
    ::nfs::frontend::FEPackage::SelectCurrentObjectScript(obj->base.packageName, 0xe526d0d2u, 0x033113acu, 1);
    ::nfs::frontend::FEPackage::SelectCurrentObjectScript(obj->base.packageName, 0xe1045a4fu, 0x033113acu, 1);
    void* owner = const_cast<char*>(obj->base.packageName);
    unsigned hash = ::nfs::str::HashUpperUnsigned(Text(NFS_AT(rdata_008A0610, 0x4)));  // "POS2"
    ::nfs::frontend::FEPackage::SelectCurrentObjectScript(static_cast<const char*>(owner), 0x962b9c62u, hash, 1);
    owner = const_cast<char*>(obj->base.packageName);
    hash = ::nfs::str::HashUpperUnsigned(Text(NFS_AT(rdata_008A0610, 0x4)));
    ::nfs::frontend::FEPackage::SelectCurrentObjectScript(static_cast<const char*>(owner), 0xec85c7e4u, hash, 1);
}

// 0x0056A670. The finishing-position name for a key, hashed and kept at +0x3C.
// The original walks a signed decision tree over the key; the outcomes are
// equalities, so the tree is written out as the switch it stands for. The one
// key with two names picks between them on the byte argument. An unknown key
// clears the field and the answer is whether anything was stored.
unsigned NFS_THISCALL SetPositionName_56a670(void* self, unsigned char alternate,
                                             unsigned key) {
    auto* const obj = static_cast<::nfs::frontend::CareerEventResultScreen*>(self);
    const char* name = nullptr;
    switch (key) {
        case 0xa61cac24u: name = Text(NFS_AT(rdata_008A0610, 0x4)); break;  // "POS2"
        case 0x850a64bcu: name = Text(NFS_AT(rdata_008A065C)); break;  // "POS6"
        case 0xcdf36fc2u: name = Text(NFS_AT(rdata_008A0654)); break;  // "POS5"
        case 0xeb45f99du: name = Text(NFS_AT(rdata_008A064C)); break;  // "POS4"
        case 0xfd989a3au: name = Text(NFS_AT(rdata_008A0644)); break;  // "POS3"
        case 0x2377e50du: name = Text(NFS_AT(rdata_008A063C)); break;  // "POS1"
        case 0x033fa23au:
            name = alternate != 0 ? Text(NFS_AT(rdata_008A0634))   // "POS7"
                                  : Text(NFS_AT(rdata_008A062C));  // "POS0"
            break;
        case 0x4fc942cau: name = Text(NFS_AT(rdata_008A0624)); break;  // "POS00"
        case 0x5392e4fdu: name = Text(NFS_AT(rdata_008A061C)); break;  // "POS8"
        default: break;
    }
    if (name == nullptr) {
        obj->field_3c = 0;
        return obj->field_3c != 0 ? 1u : 0u;
    }
    obj->field_3c = ::nfs::str::HashUpperUnsigned(name);
    return obj->field_3c != 0 ? 1u : 0u;
}

// 0x0056ABA0. The result of a career event written down: the number at +0x38
// and the four words the second argument points at copied to +0x3C. Whether
// the object at +0x30 is there decides which of the two attribute writers
// carries the first word out; the second write and the drop that follows are
// the same either way. The four words are copied one at a time in the order
// the original copies them, which is what makes a copy onto itself safe.
void NFS_THISCALL Record_56aba0(void* self, unsigned value, const unsigned* source) {
    At<unsigned>(self, 0x38) = value;
    unsigned* const target = &At<unsigned>(self, 0x3c);
    target[0] = source[0];
    target[1] = source[1];
    target[2] = source[2];
    target[3] = source[3];
    void* const held = At<void*>(self, 0x30);
    if (held == nullptr) {
        ::nfs::frontend::language::SetObjectTextKey(At<void*>(self, 0x10),
                                              0x1e2640fau, target[0]);
    } else {
        ::nfs::frontend::FormatPackageText(At<void*>(self, 0x10),
                                                  0x1e2640fau, static_cast<const char*>(held));
    }
    ::nfs::frontend::language::SetObjectTextKey(At<void*>(self, 0x10), 0xb8a7c6ccu,
                                          At<unsigned>(self, 0x40));
    ::nfs::CodeAt<AttribDropFn>(0x00515e90u)(At<void*>(self, 0x10), 0xb8a7c6ccu);
}

// 0x0056ADA0. Pick one of the twenty-eight records at 0x008F3D78 at random
// among those whose three mask words at +0x4, +0x8 and +0xC all overlap the
// masks this call builds; record 0x1B is never picked and an empty pick
// answers 0x1C. The original unrolls the walk four records at a time, which
// changes nothing but the shape.
//
// The first mask comes from the two bytes of the object behind 0x0091CF90:
// bit 0 of +0xAC says take one shifted by +0xB0, otherwise only mode one has a
// mask of its own. The second is 1, or 0x11 when the object at 0x0091E004 is
// there and answers nothing. The third is the sbb/and/add the original writes
// for "mode one or everything else".
unsigned PickRecord_56ada0(int mode) {
    void* const settings = At<void*>(NFS_OBJ(bss_0091CF90, .field_00), 0x10);
    const unsigned char flags = At<unsigned char>(settings, 0xac);

    unsigned first = 0;
    unsigned second = 1;
    if ((flags & 1) != 0) {
        first = 1u << At<unsigned char>(settings, 0xb0);
    } else if (mode == 1) {
        first = 0x1e000u;
    }
    void* const watched = Global<void*>(::nfs::race::PublishedRaceDatabase::Address());
    const auto* database = static_cast<const ::nfs::race::RaceDatabase*>(watched);
    if (database != nullptr && ::nfs::race::RaceDatabase::ReadStartupRace(database) == nullptr) {
        second = 0x11;
    }
    const unsigned third = mode == 1 ? 0x20fu : 0x100u;

    unsigned picked[28];
    unsigned count = 0;
    const auto candidates = LoadingTipCatalog::Candidates();
    for (unsigned index = 0; index < candidates.size(); ++index) {
        const auto& record = candidates[index];
        if ((record.categoryMask & first) == 0) {
            continue;
        }
        if ((record.progressMask & second) == 0) {
            continue;
        }
        if ((record.flags & third) == 0) {
            continue;
        }
        if (index == 0x1bu) {
            continue;
        }
        picked[count] = index;
        ++count;
    }
    if (count == 0) {
        return 0x1c;
    }
    return picked[::nfs::math::RandomBelow(count)];
}

// 0x0056AF30. Whether the zeroth something may be shown: bit 0 and bit 0x11 of
// the word at +0x12C of the object behind 0x0091CF90 both up, bit 5 of the
// byte at +0xAC of what it keeps at +0x10 down.
bool AllowedZero_56af30(int which) {
    void* const owner = NFS_OBJ(bss_0091CF90, .field_00);
    if ((At<unsigned char>(owner, 0x12c) & 1) == 0) {
        return false;
    }
    if (which != 0) {
        return false;
    }
    void* const settings = At<void*>(owner, 0x10);
    if (((At<unsigned>(settings, 0xac) >> 5) & 1u) != 0) {
        return false;
    }
    return ((At<unsigned>(owner, 0x12c) >> 0x11) & 1u) != 0;
}

// 0x0056AFB0. The record of a number, or the shared row 16 fallback.
void* NFS_STDCALL RecordOf_56afb0(int index) {
    return LoadingTipCatalog::ForNumber(index);
}

// 0x0056B010. The first 0x46 words of the object copied out. The original is a
// rep movsd and answers with the destination it was handed.
void* NFS_THISCALL CopyOut_56b010(void* self, void* destination) {
    const unsigned* const from = static_cast<const unsigned*>(self);
    unsigned* const to = static_cast<unsigned*>(destination);
    to[0x00] = from[0x00]; to[0x01] = from[0x01]; to[0x02] = from[0x02];
    to[0x03] = from[0x03]; to[0x04] = from[0x04]; to[0x05] = from[0x05];
    to[0x06] = from[0x06]; to[0x07] = from[0x07]; to[0x08] = from[0x08];
    to[0x09] = from[0x09]; to[0x0a] = from[0x0a]; to[0x0b] = from[0x0b];
    to[0x0c] = from[0x0c]; to[0x0d] = from[0x0d]; to[0x0e] = from[0x0e];
    to[0x0f] = from[0x0f]; to[0x10] = from[0x10]; to[0x11] = from[0x11];
    to[0x12] = from[0x12]; to[0x13] = from[0x13]; to[0x14] = from[0x14];
    to[0x15] = from[0x15]; to[0x16] = from[0x16]; to[0x17] = from[0x17];
    to[0x18] = from[0x18]; to[0x19] = from[0x19]; to[0x1a] = from[0x1a];
    to[0x1b] = from[0x1b]; to[0x1c] = from[0x1c]; to[0x1d] = from[0x1d];
    to[0x1e] = from[0x1e]; to[0x1f] = from[0x1f]; to[0x20] = from[0x20];
    to[0x21] = from[0x21]; to[0x22] = from[0x22]; to[0x23] = from[0x23];
    to[0x24] = from[0x24]; to[0x25] = from[0x25]; to[0x26] = from[0x26];
    to[0x27] = from[0x27]; to[0x28] = from[0x28]; to[0x29] = from[0x29];
    to[0x2a] = from[0x2a]; to[0x2b] = from[0x2b]; to[0x2c] = from[0x2c];
    to[0x2d] = from[0x2d]; to[0x2e] = from[0x2e]; to[0x2f] = from[0x2f];
    to[0x30] = from[0x30]; to[0x31] = from[0x31]; to[0x32] = from[0x32];
    to[0x33] = from[0x33]; to[0x34] = from[0x34]; to[0x35] = from[0x35];
    to[0x36] = from[0x36]; to[0x37] = from[0x37]; to[0x38] = from[0x38];
    to[0x39] = from[0x39]; to[0x3a] = from[0x3a]; to[0x3b] = from[0x3b];
    to[0x3c] = from[0x3c]; to[0x3d] = from[0x3d]; to[0x3e] = from[0x3e];
    to[0x3f] = from[0x3f]; to[0x40] = from[0x40]; to[0x41] = from[0x41];
    to[0x42] = from[0x42]; to[0x43] = from[0x43]; to[0x44] = from[0x44];
    to[0x45] = from[0x45];
    return destination;
}

// Through the address rather than by name: the original makes a plain
// `call` here, and the call has to land on whatever stands at that
// address -- our body today, a neighbouring plugin's patch tomorrow.
using SetField24_515b90Fn = decltype(::nfs::frontend::SetField24_515b90);

// 0x0056B190. The slot at +0x34 is cleared, looked up afresh on the object at
// +0x10 and handed to the setter with a zero; then 0x00508B10 is asked to
// register 0x0056B160 against this object with the looked-up value beside it.
// The original shares one stack slot between the zero the setter takes and the
// zero the registration takes -- one write, two readers.
void NFS_THISCALL Register_56b190(void* self) {
    At<unsigned>(self, 0x34) = 0;
    void* const found =
        FEPackage::FindCurrentObjectByHash(
            static_cast<const char*>(At<void*>(self, 0x10)), 0x922a39c4u, FEObjectKind::Image);
    ::nfs::Named<SetField24_515b90Fn>(&::nfs::frontend::SetField24_515b90)(found, 0);
    unsigned slot = At<unsigned>(self, 0x34);
    ::nfs::CodeAt<RegisterFn>(0x00508b10u)(&slot, 1, CodeAddress(0x0056b160u), self,
                                    0);
}

// 0x0056B1E0. The value at +0x34 let go, when there is one. The slot itself is
// not cleared.
void NFS_THISCALL Release_56b1e0(void* self) {
    void* const held = At<void*>(self, 0x34);
    if (held != nullptr) {
        ReleaseCopy(held);
    }
}

// 0x0056B200. Marked as running, here and in the byte at 0x00988E1D.
void NFS_THISCALL MarkRunning_56b200(void* self) {
    At<unsigned>(self, 0x2c) = 1;
    NFS_OBJ(bss_00988E1D) = 1;
}

// 0x0056C0F0. One more sighting of a unit counted, in the table of words at
// +0x1808 and in the total at +0x1804. A unit of 0xFF80 or above is counted
// 0x100 places further along, which is where the negative half of the range
// lives.
void NFS_THISCALL Count_56c0f0(void* self, unsigned unit) {
    if (static_cast<unsigned short>(unit) >= 0xff80u) {
        unit += 0x100u;
    }
    const unsigned slot = static_cast<unsigned short>(unit);
    At<unsigned>(self, 0x1808 + static_cast<int>(slot * 4u)) += 1;
    At<unsigned>(self, 0x1804) += 1;
}

// 0x0056C230. As many distinct records as asked for, drawn at random from the
// forty-eight names at 0x008F41F8. A scratch block of 0xC0 bytes remembers
// which were taken; a hundred tries per place and the place is left as it was.
// The block comes from and goes back to 0x007C66D0 and 0x007C7250, which is
// where the two relays the original calls end up.
void PickNames_56c230(unsigned* out, int count) {
    unsigned* const taken =
        static_cast<unsigned*>(::nfs::memory::runtime::Allocate(0xc0));
    taken[0x00] = 0; taken[0x01] = 0; taken[0x02] = 0; taken[0x03] = 0;
    taken[0x04] = 0; taken[0x05] = 0; taken[0x06] = 0; taken[0x07] = 0;
    taken[0x08] = 0; taken[0x09] = 0; taken[0x0a] = 0; taken[0x0b] = 0;
    taken[0x0c] = 0; taken[0x0d] = 0; taken[0x0e] = 0; taken[0x0f] = 0;
    taken[0x10] = 0; taken[0x11] = 0; taken[0x12] = 0; taken[0x13] = 0;
    taken[0x14] = 0; taken[0x15] = 0; taken[0x16] = 0; taken[0x17] = 0;
    taken[0x18] = 0; taken[0x19] = 0; taken[0x1a] = 0; taken[0x1b] = 0;
    taken[0x1c] = 0; taken[0x1d] = 0; taken[0x1e] = 0; taken[0x1f] = 0;
    taken[0x20] = 0; taken[0x21] = 0; taken[0x22] = 0; taken[0x23] = 0;
    taken[0x24] = 0; taken[0x25] = 0; taken[0x26] = 0; taken[0x27] = 0;
    taken[0x28] = 0; taken[0x29] = 0; taken[0x2a] = 0; taken[0x2b] = 0;
    taken[0x2c] = 0; taken[0x2d] = 0; taken[0x2e] = 0; taken[0x2f] = 0;
    if (count > 0) {
        unsigned char* const names = ::nfs::OpaqueAt<unsigned char>(NFS_AT(data_008F41F8));
        for (int place = 0; place < count; ++place) {
            for (int tries = 0; tries < 100; ++tries) {
                const unsigned drawn = ::nfs::math::RandomBelow(0x30);
                if (taken[drawn] != 0) {
                    continue;
                }
                out[place] = At<unsigned>(names, static_cast<int>(drawn * 4u));
                taken[drawn] = 1;
                break;
            }
        }
    }
    ::nfs::memory::runtime::Release(taken);
}

// 0x0056C530. The word at 0x00926064 raised and the object at 0x00925E70 put
// back to its starting words. The original leaves through a jump onto
// 0x00666FE0; that address is ours, so the reset is asked for by name -- a
// call by address would land on our own jump and come back here.
void ResetLoadingRegion_56c530() {
    NFS_OBJ(bss_00926064) = 1;
    ::nfs::game::GameFlowManager::Current().RequestRegion();
}

// 0x0056C550. The block of globals around 0x00904FB8 put back to their
// starting values. Two of them are bytes and one word carries 0x12C1.
void ResetGlobals_56c550() {
    auto& settings = ::nfs::race::SessionRaceSettings::Current();
    settings.unk_24 = 1;
    settings.unk_28 = 0;
    settings.unk_14 = 1;
    settings.unk_8 = 0;
    settings.unk_34 = 1;
    settings.unk_35 = 2;
    settings.unk_60 = 0;
    settings.unk_5c = 0;
    settings.unk_36 = 0;
    settings.lapCount = 0;
    settings.trackCode = 0x12c1;
    settings.unk_4 = 0;
    settings.unk_18 = 0;
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x00568c60, nfs::frontend::RecordFlag_568c60);
NFS_DIAGNOSTIC_CODE(0x00568c60, nfs::frontend::RecordFlag_568c60);
NFS_BIND_CODE(0x00568e80, nfs::frontend::StoreWord<0x34>);
NFS_DIAGNOSTIC_CODE(0x00568e80, nfs::frontend::StoreWord<0x34>);
NFS_BIND_CODE(0x00568ea0, nfs::frontend::StoreWord<0x3c>);
NFS_DIAGNOSTIC_CODE(0x00568ea0, nfs::frontend::StoreWord<0x3c>);
NFS_BIND_CODE(0x00568ef0, nfs::frontend::TurboMeter_SetInductionPsi);
NFS_DIAGNOSTIC_CODE(0x00568ef0, nfs::frontend::TurboMeter_SetInductionPsi);
NFS_BIND_CODE(0x00569480, nfs::frontend::Construct_569480);
NFS_DIAGNOSTIC_CODE(0x00569480, nfs::frontend::Construct_569480);
NFS_BIND_CODE(0x00569cf0, nfs::frontend::Construct_569cf0);
NFS_DIAGNOSTIC_CODE(0x00569cf0, nfs::frontend::Construct_569cf0);
NFS_BIND_CODE(0x00569f90, nfs::frontend::FlagsDiffer_569f90);
NFS_DIAGNOSTIC_CODE(0x00569f90, nfs::frontend::FlagsDiffer_569f90);
NFS_BIND_CODE(0x0056a030, nfs::frontend::StoreClamped_56a030);
NFS_DIAGNOSTIC_CODE(0x0056a030, nfs::frontend::StoreClamped_56a030);
NFS_BIND_CODE(0x0056a1d0, nfs::frontend::IsPunctuation_56a1d0);
NFS_DIAGNOSTIC_CODE(0x0056a1d0, nfs::frontend::IsPunctuation_56a1d0);
NFS_BIND_CODE(0x0056a230, nfs::frontend::IsSeparator_56a230);
NFS_DIAGNOSTIC_CODE(0x0056a230, nfs::frontend::IsSeparator_56a230);
NFS_BIND_CODE(0x0056a500, nfs::frontend::Append_56a500);
NFS_DIAGNOSTIC_CODE(0x0056a500, nfs::frontend::Append_56a500);
NFS_BIND_CODE(0x0056a520, nfs::frontend::EntryAt_56a520);
NFS_DIAGNOSTIC_CODE(0x0056a520, nfs::frontend::EntryAt_56a520);
NFS_BIND_CODE(0x0056a5e0, nfs::frontend::Finish_56a5e0);
NFS_DIAGNOSTIC_CODE(0x0056a5e0, nfs::frontend::Finish_56a5e0);
NFS_BIND_CODE(0x0056a670, nfs::frontend::SetPositionName_56a670);
NFS_DIAGNOSTIC_CODE(0x0056a670, nfs::frontend::SetPositionName_56a670);
NFS_BIND_CODE(0x0056aba0, nfs::frontend::Record_56aba0);
NFS_DIAGNOSTIC_CODE(0x0056aba0, nfs::frontend::Record_56aba0);
NFS_BIND_CODE(0x0056ada0, nfs::frontend::PickRecord_56ada0);
NFS_DIAGNOSTIC_CODE(0x0056ada0, nfs::frontend::PickRecord_56ada0);
NFS_BIND_CODE(0x0056af30, nfs::frontend::AllowedZero_56af30);
NFS_DIAGNOSTIC_CODE(0x0056af30, nfs::frontend::AllowedZero_56af30);
NFS_BIND_CODE(0x0056afb0, nfs::frontend::RecordOf_56afb0);
NFS_DIAGNOSTIC_CODE(0x0056afb0, nfs::frontend::RecordOf_56afb0);
NFS_BIND_CODE(0x0056b010, nfs::frontend::CopyOut_56b010);
NFS_DIAGNOSTIC_CODE(0x0056b010, nfs::frontend::CopyOut_56b010);
NFS_BIND_CODE(0x0056b190, nfs::frontend::Register_56b190);
NFS_DIAGNOSTIC_CODE(0x0056b190, nfs::frontend::Register_56b190);
NFS_BIND_CODE(0x0056b1e0, nfs::frontend::Release_56b1e0);
NFS_DIAGNOSTIC_CODE(0x0056b1e0, nfs::frontend::Release_56b1e0);
NFS_BIND_CODE(0x0056b200, nfs::frontend::MarkRunning_56b200);
NFS_DIAGNOSTIC_CODE(0x0056b200, nfs::frontend::MarkRunning_56b200);
NFS_BIND_CODE(0x0056c0f0, nfs::frontend::Count_56c0f0);
NFS_DIAGNOSTIC_CODE(0x0056c0f0, nfs::frontend::Count_56c0f0);
NFS_BIND_CODE(0x0056c230, nfs::frontend::PickNames_56c230);
NFS_DIAGNOSTIC_CODE(0x0056c230, nfs::frontend::PickNames_56c230);
NFS_BIND_CODE(0x0056c530, nfs::frontend::ResetLoadingRegion_56c530);
NFS_DIAGNOSTIC_CODE(0x0056c530, nfs::frontend::ResetLoadingRegion_56c530);
NFS_BIND_CODE(0x0056c550, nfs::frontend::ResetGlobals_56c550);
NFS_DIAGNOSTIC_CODE(0x0056c550, nfs::frontend::ResetGlobals_56c550);
NFS_BIND_CODE(0x00567130, nfs::frontend::DeleteLocalisationRecord);
NFS_DIAGNOSTIC_CODE(0x00567130, nfs::frontend::DeleteLocalisationRecord);
