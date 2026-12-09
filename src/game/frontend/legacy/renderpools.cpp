#include "game/car/original_data/car_resource_slots.h"
#include "game/frontend/career/infraction_counters.h"
#include "game/frontend/legacy/eastereggs.h"
#include "core/original_data/location.h"
#include "game/text/game_language.h"
#include "game/race/database/race_database.h"
#include "game/runtime/flow/manager.h"
#include "game/frontend/garage/fecustomizationrecord.h"
#include "game/frontend/legacy/rideinfo.h"
#include "game/frontend/settings/option_records.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/preserve.h"
#include "game/audio/original_data/objects.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include "game/attrib/instances/attrib.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
void NFS_THISCALL ResetTuning_56d5e0(void* self);
}  // namespace nfs::frontend
namespace nfs::memory {
}  // namespace nfs::memory



// Leaves and near-leaves out of the 0x0056C500..0x0056FE00 stretch: the small
// bodies around the front-end's character filter, the two slot pools it hands
// out its render objects from, a handful of field initialisers, and the row of
// wrappers over the ring at 0x009B26A8.
//
// Two habits carried over from the neighbouring files are worth naming.
//
// Where a literal address of the game is handed to one of our own functions as
// its first argument, the address goes through ::nfs::Opaque first. Inlined
// without the barrier, the callee's own field offsets become absolute
// addresses the original never names, and `make consts` reports every one of
// them.

// Everything named below already stands in src/ with our jump on its first
// byte. Reaching any of them through OriginalAt would come straight back to
// us rather than to the game, which is what `make abi` is for.
namespace nfs::str {
unsigned Length(const char* text);
char* Copy(char* dst, const char* src);
char* CopyN(char* dst, const char* src, unsigned count);
char* ToUpper(char* text);
unsigned HashUpperUnsigned(const char* text);
}  // namespace nfs::str

namespace nfs::math {
unsigned RandomBelow(unsigned bound);
}  // namespace nfs::math

namespace nfs::frontend {
unsigned NFS_REGPARM3 FindByHash(unsigned unused_eax, unsigned key);
void ClearSubtree(void* node);
void MarkSubtree(void* node);
void* NFS_THISCALL ElementAt_747c00(void* self, int index);
}  // namespace nfs::frontend

namespace nfs::frontend {
void* NFS_THISCALL Find_56e640(void* self, int key, int high, int low);
}  // namespace nfs::frontend

namespace nfs::frontend {
}  // namespace nfs::frontend

namespace nfs::shape4 {
template <unsigned Target, unsigned Second>
unsigned NFS_THISCALL ForwardWithConst(void* self, void* a);
}  // namespace nfs::shape4


namespace nfs::frontend {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

unsigned char* Bytes(void* base, unsigned offset) {
    return static_cast<unsigned char*>(base) + offset;
}

// A four-byte float of the image read at the width the x87 holds it.
long double Constant(unsigned address) {
    return *reinterpret_cast<const float*>(address);
}

}  // namespace

// ------------------------------------------------------- character filter ---

// 0x0056C5B0. One of two resets of the same object at 0x00925E70, picked on a
// mode word. Both targets are ours, so they are called by name; the object
// goes through the barrier because otherwise their four field offsets would
// be folded into four absolute addresses the original never mentions.
void Dispatch_56c5b0() {
    if (*reinterpret_cast<const unsigned*>(NFS_AT(publishedGameFlow, __builtin_offsetof(::nfs::game::GameFlowManager, state))) == 3u) {
        ::nfs::game::GameFlowManager::Current().UnloadFrontend();
        return;
    }
    ::nfs::game::GameFlowManager::Current().RequestRegion();
}

// 0x0056C7C0 and 0x0056C7F0. A linear scan of a fixed table of dwords for one
// equal to the argument. The first compare stands before the bound check, so
// a zero-length range would still read one element; both ranges are non-empty
// and the do-while is what the original runs. The base goes through the
// barrier: unrolled against a literal it would become one absolute address per
// step, and the original names only the base and the end.
template <auto Base, unsigned Count>
bool TableHas(unsigned value) {
    const unsigned* probe =
        reinterpret_cast<const unsigned*>(::nfs::Opaque(Base.Address()));
    const unsigned* const end = probe + Count;
    do {
        if (*probe == value) {
            return true;
        }
        ++probe;
    } while (probe < end);
    return false;
}

// ----------------------------------------------------- field initialisers ---

// 0x0056D660. Three initialisers in one body: the object's own head, the one
// at 0x0056D5E0 run on the sub-object at +0x28, and the shapes of 0x0056D500
// and 0x0056D430 written out at +0x14, +0x5C and +0x70. The last three are
// inlined in the original and are inlined here; 0x0056D5E0 stays a call
// because the original leaves it one, and it is reached by address, which now
// names our own body in src/game/frontend/legacy/hud.cpp.
void NFS_THISCALL Init_56d660(void* self) {
    At<unsigned>(self, 0x0) = 0;
    At<unsigned>(self, 0x4) = 0x3f800000u;
    At<unsigned>(self, 0x8) = 0;
    At<unsigned>(self, 0xc) = 0;
    At<unsigned char>(self, 0x10) = 0;
    ::nfs::Named<void NFS_THISCALL(void*)>(&::nfs::frontend::ResetTuning_56d5e0)(Bytes(self, 0x28));

    At<unsigned char>(self, 0x19) = 0;
    At<unsigned char>(self, 0x22) = 0;
    At<unsigned>(self, 0x1c) = 0xffffffffu;
    At<unsigned>(self, 0x24) = 0x42ff0000u;
    At<unsigned char>(self, 0x14) = 1;
    At<unsigned char>(self, 0x15) = 1;
    At<unsigned char>(self, 0x16) = 1;
    At<unsigned char>(self, 0x18) = 1;
    At<unsigned char>(self, 0x20) = 1;
    At<unsigned char>(self, 0x23) = 1;
    At<unsigned char>(self, 0x21) = 2;
    At<unsigned char>(self, 0x17) =
        ::nfs::text::GameLanguage::Current() != 0 ? 1 : 0;

    At<unsigned>(self, 0x64) = 0;
    At<unsigned char>(self, 0x6c) = 0;
    At<unsigned char>(self, 0x6d) = 0;
    At<unsigned char>(self, 0x5c) = 1;
    At<unsigned char>(self, 0x5d) = 1;
    At<unsigned char>(self, 0x5e) = 1;
    At<unsigned char>(self, 0x5f) = 1;
    At<unsigned char>(self, 0x61) = 1;
    At<unsigned char>(self, 0x62) = 1;
    At<unsigned char>(self, 0x60) = 1;
    At<unsigned char>(self, 0x63) = 1;
    At<unsigned>(self, 0x68) = 2;
    At<unsigned char>(self, 0x6e) = 1;

    At<unsigned>(self, 0x78) = 0;
    At<unsigned char>(self, 0x80) = 0;
    At<unsigned char>(self, 0x81) = 0;
    At<unsigned char>(self, 0x70) = 1;
    At<unsigned char>(self, 0x71) = 1;
    At<unsigned char>(self, 0x72) = 1;
    At<unsigned char>(self, 0x73) = 1;
    At<unsigned char>(self, 0x75) = 1;
    At<unsigned char>(self, 0x76) = 1;
    At<unsigned char>(self, 0x74) = 1;
    At<unsigned char>(self, 0x77) = 1;
    At<unsigned>(self, 0x7c) = 2;
    At<unsigned char>(self, 0x82) = 1;
}

// 0x0056DA30. A name of at most 0x20 bytes into the object's own first 0x20
// bytes, with a byte at +0x20 saying whether it came from the argument or from
// the attribute table. The eight dwords are cleared on both paths before
// either name is written.
//
// The fall-back path copies through a stack buffer of the same 0x20 bytes and
// only then into the object, which is a copy more than it needs; it is what
// the original does, and 0x00460CA0 stops at the count either way.
void* NFS_THISCALL Name_56da30(void* self, const char* text, int variant) {
    bool given = false;
    if (text != nullptr && static_cast<int>(::nfs::str::Length(text)) > 0) {
        given = true;
    }

    unsigned* const words = static_cast<unsigned*>(self);
    words[0] = 0;
    words[1] = 0;
    words[2] = 0;
    words[3] = 0;
    words[4] = 0;
    words[5] = 0;
    words[6] = 0;
    words[7] = 0;

    if (given) {
        ::nfs::str::CopyN(static_cast<char*>(self), text, 0x20);
        At<unsigned char>(self, 0x20) = 1;
        return self;
    }

    unsigned found;
    if (static_cast<unsigned char>(variant) == 1) {
        found = ::nfs::frontend::FindByHash(0, 0x7b070984u);
        if (found == 0) {
            found = ::nfs::frontend::FindByHash(0, 0x9bb9ccc3u);
        }
    } else {
        found = ::nfs::frontend::FindByHash(0, 0x7b070985u);
        if (found == 0) {
            found = ::nfs::frontend::FindByHash(0, 0x9bb9ccc3u);
        }
    }

    char buffer[0x20];
    ::nfs::str::CopyN(buffer, reinterpret_cast<const char*>(found), 0x20);
    ::nfs::str::CopyN(static_cast<char*>(self), buffer, 0x20);
    At<unsigned char>(self, 0x20) = 0;
    return self;
}

// 0x0056E3C0 and 0x0056E400. A name of at most 0x10 bytes into one of two
// fields of the object, the field picked by bit 6 of a word of the global at
// 0x0091CF90. A null name writes nothing at all.
template <unsigned Set, unsigned Clear>
void NFS_THISCALL CopyName(void* self, const char* text) {
    if (text == nullptr) {
        return;
    }
    void* const holder = *reinterpret_cast<void* const*>(NFS_AT(bss_0091CF90));
    const unsigned flags = At<unsigned>(holder, 0x12c);
    char* const field = reinterpret_cast<char*>(
        ((flags >> 6) & 1u) != 0 ? Bytes(self, Set) : Bytes(self, Clear));
    ::nfs::str::CopyN(field, text, 0x10);
}

// 0x0056E480. The same shape with the destination a fixed buffer of the image
// rather than a field: the object never enters the body, though the callers
// hand it in and the operand of `ret` counts only the one argument.
void NFS_THISCALL CopyToGlobal_56e480(void*, const char* text) {
    if (text == nullptr) {
        return;
    }
    char* const destination = reinterpret_cast<char*>(NFS_AT(
        data_008F42EC, __builtin_offsetof(::nfs::copy::Data_008F42EC, text)));
    unsigned index = 0;
    for (; index + 1u < sizeof(::nfs::copy::Data_008F42EC::text); ++index) {
        const char value = text[index];
        destination[index] = value;
        if (value == '\0') {
            return;
        }
    }
    destination[index] = '\0';
}

// 0x0056E4A0. A name of at most 0x15 bytes into the field at +0xE9, folded up
// in place afterwards. The two calls share one `add esp,0x10` in the original,
// which is only how MSVC grouped the cleanup; both are cdecl.
void NFS_THISCALL CopyUpper_56e4a0(void* self, const char* text) {
    if (text == nullptr) {
        return;
    }
    char* const field = static_cast<OnlineSettings*>(self)->accountName;
    ::nfs::str::CopyN(field, text, 0x15);
    // CopyN may fill its whole 21-byte prefix without a terminator.
    // Keep ToUpper inside that same writable prefix; short names are unchanged.
    field[0x14] = '\0';
    ::nfs::str::ToUpper(field);
}

// 0x0056E6E0. One entry of the table of 0x140 eight-byte records either found
// or taken fresh, and a number written into its second dword.
//
// The first stack argument is never read: the original takes five and drops
// one, and the operand of `ret` is what fixes the count at five. The answer is
// a flag that stands only once an entry has been settled on, which is why it
// is set at the join and not at either of the two ways in.
//
// The x87 test on the fresh path is `n * 0.00025f != 0.0f` -- MSVC's `!=`,
// read off the parity of C3 and C2 rather than off the bits themselves. It can
// never fail here, n having just been tested against zero, and it is written
// out because it is what the original computes.
bool NFS_THISCALL Insert_56e6e0(void* self, void*, int key, int high, int low,
                                void* source) {
    unsigned char* slot = static_cast<unsigned char*>(
        ::nfs::frontend::Find_56e640(self, key, high, low));
    bool settled = false;

    if (slot == nullptr) {
        unsigned char* const table = static_cast<unsigned char*>(self);
        int index = 0;
        while (index < 0x140) {
            if (*reinterpret_cast<const unsigned short*>(table + index * 8) ==
                0) {
                break;
            }
            ++index;
        }
        if (index >= 0x140) {
            return settled;
        }
        slot = table + index * 8;

        const int fresh = At<int>(source, 0x10);
        if (fresh == 0 || fresh == 0x7fffffff) {
            return settled;
        }
        if (static_cast<long double>(fresh) * Constant(NFS_AT(sharedQuarterMillisecond)) ==
            Constant(NFS_AT(sharedFloatZero))) {
            return settled;
        }
        *reinterpret_cast<unsigned short*>(slot) =
            static_cast<unsigned short>(key);
        slot[3] = static_cast<unsigned char>(high);
        slot[2] = static_cast<unsigned char>(low);
    } else {
        const int found = At<int>(source, 0x10);
        if (found == 0 || found == 0x7fffffff) {
            return settled;
        }
        if (found >= *reinterpret_cast<const int*>(slot + 4)) {
            return settled;
        }
    }

    const int value = At<int>(source, 0x10);
    settled = true;
    if (value == 0 || value == 0x7fffffff) {
        return settled;
    }
    *reinterpret_cast<int*>(slot + 4) = value;
    return settled;
}

// 0x0056E800. Every used entry of the same table of 0x140 records handed to
// the formatter at 0x006547A0, whose answer nobody reads.
//
// The formatter writes text through its second argument, and the original
// hands it eight bytes of its own frame that nothing ever initialised or
// looked at afterwards. A frame of our own is given instead, sized so that the
// write cannot run past it; the bytes are dead either way, and the frame is
// the one thing about this body that is not the original's.
void NFS_THISCALL Format_56e800(void* self) {
    unsigned char* entry = static_cast<unsigned char*>(self);
    char text[0x40];
    for (int index = 0; index < 0x140; ++index, entry += 8) {
        if (*reinterpret_cast<const unsigned short*>(entry) == 0) {
            continue;
        }
        int value = *reinterpret_cast<const int*>(entry + 4);
        ::nfs::CodeAt<void NFS_THISCALL(int*, char*, int)>(0x006547a0u)(&value,
                                                                    text, 0);
    }
}

// 0x0056E840. A name of the form "MW-" followed by eleven characters that
// alternate digit, letter, digit -- the counter's low bit picks which.
//
// The terminator lands at +0x0B, three bytes short of where the eleven
// characters end, so the last two are written and then left behind the zero.
// That is the original's arithmetic and it is kept: moving the terminator
// would change what the field holds past it.
void NFS_THISCALL TopEvadedPursuitDetail_GeneratePursuitID(void* self) {
    char* const text = static_cast<char*>(self);
    text[0] = 0x4d;
    text[1] = 0x57;
    text[2] = 0x2d;
    char* out = text + 3;
    for (int index = 0; index < 0xb; ++index) {
        unsigned char letter;
        if ((index & 1) != 0) {
            letter = static_cast<unsigned char>(
                static_cast<unsigned char>(::nfs::math::RandomBelow(0x1a)) +
                0x41u);
        } else {
            letter = static_cast<unsigned char>(
                static_cast<unsigned char>(::nfs::math::RandomBelow(0xa)) +
                0x30u);
        }
        *out = static_cast<char>(letter);
        ++out;
    }
    text[0xb] = 0;
}

// -------------------------------------------------------- hashed strings ----

// 0x0056F010. Whether the upper-cased hash of a name is one of seven the
// original spells out. MSVC compiled the set into a search over the ordered
// keys, which is why two of the seven arrive as ranges of six and eight
// consecutive values rather than as single compares; the comparisons are
// unsigned throughout.
bool NFS_STDCALL FEPlayerCarDB_IsBonusCar(const char* text) {
    const unsigned hash = ::nfs::str::HashUpperUnsigned(text);
    if (hash > 0x2cf370f0u) {
        return hash == 0x2cf385b2u || hash == 0x34498eb2u ||
               hash == 0xcb6aaf2fu;
    }
    if (hash == 0x2cf370f0u) {
        return true;
    }
    if (hash > 0x136253u) {
        return hash == 0x3a94520u;
    }
    if (hash >= 0x13624eu) {
        return true;
    }
    if (hash < 0x965fu) {
        return false;
    }
    return hash <= 0x9666u;
}

// 0x0056F0C0. A bit raised in a flag word of the global at 0x0091CF90, but
// only if the object at 0x008F8408 answers and the bit is not already up. The
// answer is read as a byte, not as a word: the original tests al.
void FEPlayerCarDB_AwardBonusCars() {
    const unsigned answer = ::nfs::shape4::ForwardWithConst<0x653050u, 0x0u>(
        ::nfs::Opaque(static_cast<void*>(CurrentEasterEggs())), reinterpret_cast<void*>(4));
    if (static_cast<unsigned char>(answer) == 0) {
        return;
    }
    void* const holder = *reinterpret_cast<void* const*>(NFS_AT(bss_0091CF90));
    void* const object = At<void*>(holder, 0x10);
    if (((At<unsigned>(object, 0xac) >> 0x12) & 1u) != 0) {
        return;
    }
    At<unsigned>(object, 0xac) |= 0x40000u;
}

// ------------------------------------------------- wrappers over the ring ---

// 0x0056F210. A lookup at 0x0067F800 over the object's own sub-object at
// +0x118, its byte answer narrowed to a flag.
bool NFS_THISCALL Test_56f210(void* self, void* key) {
    return ::nfs::CodeAt<unsigned char(void*, void*)>(0x0067f800u)(
               key, Bytes(self, 0x118)) != 0;
}

// 0x0056F250. The element of the ring at 0x009B26A8 named by a signed word of
// the object. The first of the two stack arguments is never read; the operand
// of `ret` is what counts them.
void* NFS_THISCALL ElementForIndex_56f250(void* self, unsigned, unsigned index) {
    if (index >= 0x8bu) {
        return nullptr;
    }
    const int slot = static_cast<const FECustomizationRecord*>(self)->field_0[index];
    return ::nfs::frontend::ElementAt_747c00(::nfs::OpaqueAt<void>(NFS_AT(carPartTableCatalog)),
                                             slot);
}

// 0x0056F270. The reverse: an element's index in the ring stored as a word of
// the object, with 0xFFFF for a null element. The original asks the ring twice
// over and drops the first answer -- both calls are kept, the second being the
// one that is stored.
void NFS_THISCALL Store_56f270(void* self, unsigned index, void* item) {
    if (index >= 0x8bu) {
        return;
    }
    unsigned short* const slot = reinterpret_cast<unsigned short*>(
        &static_cast<FECustomizationRecord*>(self)->field_0[index]);
    if (item == nullptr) {
        *slot = 0xffffu;
        return;
    }
    using RingFn = unsigned NFS_THISCALL(void*, void*);
    static_cast<void>(::nfs::CodeAt<RingFn>(0x00747bb0u)(
        ::nfs::OpaqueAt<void>(NFS_AT(carPartTableCatalog)), item));
    const unsigned answer = ::nfs::CodeAt<RingFn>(0x00747bb0u)(
        ::nfs::OpaqueAt<void>(NFS_AT(carPartTableCatalog)), item);
    *slot = static_cast<unsigned short>(answer);
}

// 0x0056F2B0. The object's 0x8B signed words resolved through the ring and
// pushed one by one into the sink handed in.
void NFS_THISCALL Fill_56f2b0(void* self, void* sink) {
    const auto* const record = static_cast<const FECustomizationRecord*>(self);
    for (int index = 0; index < 0x8b; ++index) {
        void* const element = ::nfs::frontend::ElementAt_747c00(
            ::nfs::OpaqueAt<void>(NFS_AT(carPartTableCatalog)), record->field_0[index]);
        ::nfs::Named<void* NFS_THISCALL(::nfs::frontend::RideInfo*, int, void*, char)>(
            &::nfs::frontend::RideInfo::SetPart)(
                static_cast<::nfs::frontend::RideInfo*>(sink), index, element, 1);
    }
}

// 0x0056F2F0. The same 0x8B words filled the other way round: each element is
// taken out of the source's own array at +0x48 and its ring index written into
// the object, 0xFFFF standing for an element that is not there. The ring is
// asked twice here as well.
void NFS_THISCALL FECustomizationRecord_WriteRideIntoRecord(void* self, void* source) {
    auto* const record = static_cast<FECustomizationRecord*>(self);
    using RingFn = unsigned NFS_THISCALL(void*, void*);
    for (int index = 0; index < 0x8b; ++index) {
        void* const element =
            RideInfo::PartAt(static_cast<const RideInfo*>(source), static_cast<unsigned>(index));
        if (element == nullptr) {
            record->field_0[index] = -1;
            continue;
        }
        static_cast<void>(::nfs::CodeAt<RingFn>(0x00747bb0u)(
            ::nfs::OpaqueAt<void>(NFS_AT(carPartTableCatalog)), element));
        const unsigned answer = ::nfs::CodeAt<RingFn>(0x00747bb0u)(
            ::nfs::OpaqueAt<void>(NFS_AT(carPartTableCatalog)), element);
        record->field_0[index] = static_cast<std::int16_t>(answer);
    }
}

// ------------------------------------------------------------- counters -----

// 0x0056F7C0. The eight counters that 0x0056F410 lays out from a bit mask,
// added into the eight words at +0x18, and a total and one of two tallies
// moved on beside them. 0x0056F410 works in a scratch of sixteen bytes on the
// caller's frame and hands its address straight back, which is what the eight
// words are then read through.
void NFS_THISCALL FECareerRecord_CommitPursuitCarData(void* self, unsigned flags, unsigned amount,
                                    int counted) {
    unsigned scratch[4];
    const unsigned short* const counters =
        static_cast<const unsigned short*>(::nfs::frontend::FEInfractionsData::SetFromMask(
            static_cast<FEInfractionsData*>(static_cast<void*>(scratch)),
            static_cast<unsigned char>(flags)));
    At<unsigned short>(self, 0x18) += counters[0];
    At<unsigned short>(self, 0x1a) += counters[1];
    At<unsigned short>(self, 0x1c) += counters[2];
    At<unsigned short>(self, 0x1e) += counters[3];
    At<unsigned short>(self, 0x20) += counters[4];
    At<unsigned short>(self, 0x22) += counters[5];
    At<unsigned short>(self, 0x24) += counters[6];
    At<unsigned short>(self, 0x26) += counters[7];
    if (static_cast<unsigned char>(counted) != 0) {
        At<unsigned>(self, 0x10) += amount;
        ++At<unsigned short>(self, 0x14);
        return;
    }
    ++At<unsigned short>(self, 0x16);
}

// 0x0056F8F0. One of those counters out of one of two sets of eight, the flag
// picking the set. The answer is a word, widened on the way out because
// 0x0056F510 leaves the upper half of eax alone.
unsigned short NFS_THISCALL Counter_56f8f0(void* self, unsigned mask,
                                           int second) {
    if (static_cast<unsigned char>(second) != 0) {
        return ::nfs::frontend::FEInfractionsData::CounterForMask(
            static_cast<const FEInfractionsData*>(static_cast<const void*>(Bytes(self, 0x18))), mask);
    }
    return ::nfs::frontend::FEInfractionsData::CounterForMask(
            static_cast<const FEInfractionsData*>(static_cast<const void*>(Bytes(self, 0x28))), mask);
}

// 0x0056C7F0 through a thunk. The original writes eax alone and never touches
// edx, and 0x0056C820 carries a live edx across the call at 0x0056C8AB to push
// it at 0x0056C8B7. GCC takes edx for a temporary. See core/preserve.h.
bool TableHas_56c7f0Body(unsigned value) {
    return TableHas<NFS_COPY_LOCATION(data_008F5360, 0x114), 3u>(value);
}

NFS_KEEP_EDX_CDECL_R(1, bool, TableHas_56c7f0, (unsigned), TableHas_56c7f0Body)

}  // namespace nfs::frontend

NFS_BIND_CODE(0x0056c5b0, nfs::frontend::Dispatch_56c5b0);
NFS_DIAGNOSTIC_CODE(0x0056c5b0, nfs::frontend::Dispatch_56c5b0);
NFS_BIND_CODE(0x0056c7c0, nfs::frontend::TableHas<NFS_COPY_LOCATION(data_008F5360, 0x90), 0x21u>);
NFS_DIAGNOSTIC_CODE(0x0056c7c0, nfs::frontend::TableHas<NFS_COPY_LOCATION(data_008F5360, 0x90), 0x21u>);
NFS_BIND_CODE(0x0056c7f0, nfs::frontend::TableHas_56c7f0);
NFS_DIAGNOSTIC_CODE(0x0056c7f0, nfs::frontend::TableHas_56c7f0);
NFS_BIND_CODE(0x0056d660, nfs::frontend::Init_56d660);
NFS_DIAGNOSTIC_CODE(0x0056d660, nfs::frontend::Init_56d660);
NFS_BIND_CODE(0x0056da30, nfs::frontend::Name_56da30);
NFS_DIAGNOSTIC_CODE(0x0056da30, nfs::frontend::Name_56da30);
NFS_BIND_CODE(0x0056e3c0, nfs::frontend::CopyName<0xc0u, 0x84u>);
NFS_DIAGNOSTIC_CODE(0x0056e3c0, nfs::frontend::CopyName<0xc0u, 0x84u>);
NFS_BIND_CODE(0x0056e400, nfs::frontend::CopyName<0xd4u, 0x98u>);
NFS_DIAGNOSTIC_CODE(0x0056e400, nfs::frontend::CopyName<0xd4u, 0x98u>);
NFS_BIND_CODE(0x0056e480, nfs::frontend::CopyToGlobal_56e480);
NFS_DIAGNOSTIC_CODE(0x0056e480, nfs::frontend::CopyToGlobal_56e480);
NFS_BIND_CODE(0x0056e4a0, nfs::frontend::CopyUpper_56e4a0);
NFS_DIAGNOSTIC_CODE(0x0056e4a0, nfs::frontend::CopyUpper_56e4a0);
NFS_BIND_CODE(0x0056e6e0, nfs::frontend::Insert_56e6e0);
NFS_DIAGNOSTIC_CODE(0x0056e6e0, nfs::frontend::Insert_56e6e0);
NFS_BIND_CODE(0x0056e800, nfs::frontend::Format_56e800);
NFS_DIAGNOSTIC_CODE(0x0056e800, nfs::frontend::Format_56e800);
NFS_BIND_CODE(0x0056e840, nfs::frontend::TopEvadedPursuitDetail_GeneratePursuitID);
NFS_DIAGNOSTIC_CODE(0x0056e840, nfs::frontend::TopEvadedPursuitDetail_GeneratePursuitID);
NFS_BIND_CODE(0x0056f010, nfs::frontend::FEPlayerCarDB_IsBonusCar);
NFS_DIAGNOSTIC_CODE(0x0056f010, nfs::frontend::FEPlayerCarDB_IsBonusCar);
NFS_BIND_CODE(0x0056f0c0, nfs::frontend::FEPlayerCarDB_AwardBonusCars);
NFS_DIAGNOSTIC_CODE(0x0056f0c0, nfs::frontend::FEPlayerCarDB_AwardBonusCars);
NFS_BIND_CODE(0x0056f210, nfs::frontend::Test_56f210);
NFS_DIAGNOSTIC_CODE(0x0056f210, nfs::frontend::Test_56f210);
NFS_BIND_CODE(0x0056f250, nfs::frontend::ElementForIndex_56f250);
NFS_DIAGNOSTIC_CODE(0x0056f250, nfs::frontend::ElementForIndex_56f250);
NFS_BIND_CODE(0x0056f270, nfs::frontend::Store_56f270);
NFS_DIAGNOSTIC_CODE(0x0056f270, nfs::frontend::Store_56f270);
NFS_BIND_CODE(0x0056f2b0, nfs::frontend::Fill_56f2b0);
NFS_DIAGNOSTIC_CODE(0x0056f2b0, nfs::frontend::Fill_56f2b0);
NFS_BIND_CODE(0x0056f2f0, nfs::frontend::FECustomizationRecord_WriteRideIntoRecord);
NFS_DIAGNOSTIC_CODE(0x0056f2f0, nfs::frontend::FECustomizationRecord_WriteRideIntoRecord);
NFS_BIND_CODE(0x0056f7c0, nfs::frontend::FECareerRecord_CommitPursuitCarData);
NFS_DIAGNOSTIC_CODE(0x0056f7c0, nfs::frontend::FECareerRecord_CommitPursuitCarData);
NFS_BIND_CODE(0x0056f8f0, nfs::frontend::Counter_56f8f0);
NFS_DIAGNOSTIC_CODE(0x0056f8f0, nfs::frontend::Counter_56f8f0);
