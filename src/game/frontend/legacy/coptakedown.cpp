#include "game/ai/ai_asset_names.h"
#include "game/sim/interface_index_storage.h"
#include "game/frontend/language/language_services.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/frontend/legacy/pursuitboard.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs {
unsigned HashString(const char* text);
}  // namespace nfs
namespace nfs::frontend {
unsigned NFS_REGPARM3 FindByHash(unsigned unused_eax, unsigned key);
}  // namespace nfs::frontend
namespace nfs::stl {
void* NFS_THISCALL SortedFindValue8(void* self, unsigned key);
}  // namespace nfs::stl
namespace nfs::str {
unsigned Hash(const char* text);
}  // namespace nfs::str



// 0x00595AF0, slot 23 of vtable_008A23F8 -- thiscall with four stack words and
// `ret 0x10`. The counter of cops taken out went up, and the screen says so
// once per pursuit vehicle kind.
//
// The first argument is the new count and +0x2C the one it was last called
// with. Equal, and nothing happens at all; lower, and the field is brought
// down without a word; higher, and the sentence is built and posted. The field
// is written on both of the last two paths and on none of the early exits
// inside the third, which all land on the same store.
//
// The second argument is the hash of the vehicle's name, and the original
// compares it against eleven names by hashing each literal again, in order,
// until one matches. That is eleven calls to 0x005CC240 in the worst case and
// one in the best, and it is written out the same way: a cached table would be
// one call where the original makes as many as the name is far down the list.
//
// "copcross" and "copsport" share an arm that asks the string table twice --
// its own key first and the fallback 0x9BB9CCC3 second -- where the other nine
// go through 0x0056BC10, which does that pair itself. "copsuv" and
// "copsuvpatrol" answer the same key; that is the original's, not a slip.
//
// The holder at 0x0092D87C is read through a barrier: 0x0092D884 clear leaves
// it null and the original dereferences it all the same, and GCC, seeing the
// null the branch proves, would otherwise be free to take the branch with it.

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

// A string constant of the game, addressed the way the original addresses it.
inline const char* Text(unsigned address) {
    return reinterpret_cast<const char*>(address);
}

// 0x005CC240 -- ours, nfs::HashString. cdecl, one stack word.
using HashFn = unsigned(const char* text);

// 0x00460BF0 -- ours, bStringHash. cdecl, one stack word.
using StringHashFn = unsigned(const char* text);

// 0x0056BB80 -- ours, nfs::frontend::FindByHash. MSVC 7.1 handed it its key in
// edx and left eax alone.
using FindByHashFn = unsigned NFS_REGPARM3(unsigned unused_eax, unsigned key);

// 0x0056BC10 -- ours, nfs::frontend::FindOrFallback. cdecl, one stack word.

// 0x004647E0 -- ours, nfs::memory::Format_4647e0. cdecl, variadic, with the
// size of the buffer as its second word.
using FormatFn = int(char* out, unsigned size, const char* format, ...);

// 0x005D59F0 -- the value a key stands for. thiscall, one stack word.
using FindValueFn = void* NFS_THISCALL(void* self, unsigned key);

// Slot 0x20 of the holder's table: this in ecx, nothing on the stack.
using SourceFn = void* NFS_THISCALL(void* holder);

// Slot 4 of what the key answered: six stack words.
using PostFn = void NFS_THISCALL(void* self, const char* sentence,
                                 unsigned zero, unsigned key, unsigned icon,
                                 unsigned where, unsigned kind);

constexpr auto kCopCross = NFS_DATA_LOCATION(copCrossName);      // "copcross"
constexpr auto kCopSport = NFS_DATA_LOCATION(rdata_008A1C00);      // "copsport"
constexpr auto kCopMidsize = NFS_DATA_LOCATION(copMidsizeName);    // "copmidsize"
constexpr auto kCopGhost = NFS_DATA_LOCATION(rdata_008A1BF4);      // "copghost"
constexpr auto kCopGto = NFS_DATA_LOCATION(rdata_008A1BEC);        // "copgto"
constexpr auto kCopGtoGhost = NFS_DATA_LOCATION(rdata_008A1BE0);   // "copgtoghost"
constexpr auto kCopSportHench = NFS_DATA_LOCATION(copSportHenchName); // "copsporthench"
constexpr auto kCopSportGhost = NFS_DATA_LOCATION(rdata_008A1BD0); // "copsportghost"
constexpr auto kCopSuv = NFS_DATA_LOCATION(copSuvName);        // "copsuv"
constexpr auto kCopSuvPatrol = NFS_DATA_LOCATION(rdata_008A1BC0);  // "copsuvpatrol"
constexpr auto kCopSuvL = NFS_DATA_LOCATION(copSuvLightName);       // "copsuvl"
constexpr auto kIcon = NFS_DATA_LOCATION(rdata_008A1BAC);          // "COPS_TAKENOUT_ICON"

constexpr auto kArmed = [] { return ::nfs::sim::RegisteredInterfaceIndices::Address(::nfs::sim::kWorldPlayerCountOffset); };
constexpr auto kHolder = [] { return ::nfs::sim::RegisteredInterfaceIndices::Address(::nfs::sim::kWorldPlayerWordsOffset); };
constexpr unsigned kFallback = 0x9bb9ccc3u;

inline unsigned Hash(unsigned address) {
    return ::nfs::Named<HashFn>(&::nfs::HashString)(Text(address));
}

inline void* VtableSlot(void* object, unsigned offset) {
    unsigned char* const table = *reinterpret_cast<unsigned char**>(object);
    return *reinterpret_cast<void**>(table + offset);
}

// The format string the vehicle's name stands for, or zero when the name is
// not one of the eleven.
unsigned WordingFor(unsigned name) {
    if (name == Hash(NFS_LOCATION_ADDRESS(kCopCross)) || name == Hash(NFS_LOCATION_ADDRESS(kCopSport))) {
        const unsigned own =
            ::nfs::Named<FindByHashFn>(&::nfs::frontend::FindByHash)(0, 0x8fe02b9fu);
        if (own != 0u) {
            return own;
        }
        return ::nfs::Named<FindByHashFn>(&::nfs::frontend::FindByHash)(0, kFallback);
    }

    unsigned key;
    if (name == Hash(NFS_LOCATION_ADDRESS(kCopMidsize))) {
        key = 0xf49a550au;
    } else if (name == Hash(NFS_LOCATION_ADDRESS(kCopGhost))) {
        key = 0x902311dau;
    } else if (name == Hash(NFS_LOCATION_ADDRESS(kCopGto))) {
        key = 0x9bfd379fu;
    } else if (name == Hash(NFS_LOCATION_ADDRESS(kCopGtoGhost))) {
        key = 0x65e97524u;
    } else if (name == Hash(NFS_LOCATION_ADDRESS(kCopSportHench))) {
        key = 0x4ee07213u;
    } else if (name == Hash(NFS_LOCATION_ADDRESS(kCopSportGhost))) {
        key = 0x4ed00512u;
    } else if (name == Hash(NFS_LOCATION_ADDRESS(kCopSuv))) {
        key = 0x9bfd6ad3u;
    } else if (name == Hash(NFS_LOCATION_ADDRESS(kCopSuvPatrol))) {
        key = 0x9bfd6ad3u;
    } else if (name == Hash(NFS_LOCATION_ADDRESS(kCopSuvL))) {
        key = 0x1baac57fu;
    } else {
        return 0u;
    }

    return ::nfs::frontend::FindOrFallback(key);
}

void Post(unsigned name, int count) {
    const unsigned wording = WordingFor(name);
    if (wording == 0u) {
        return;
    }

    char sentence[0x40];
    ::nfs::CodeAt<FormatFn>(0x004647e0u)(sentence, 0x40u, Text(wording), count);

    void* holder = nullptr;
    if (Global<unsigned>(NFS_LOCATION_ADDRESS(kArmed)) != 0u) {
        holder = *reinterpret_cast<void**>(Global<void*>(NFS_LOCATION_ADDRESS(kHolder)));
    }

    void* const owner = ::nfs::Opaque(holder);
    void* const source =
        reinterpret_cast<SourceFn*>(VtableSlot(owner, 0x20))(owner);

    void* const board = ::nfs::Named<FindValueFn>(&::nfs::stl::SortedFindValue8)(
        At<void*>(source, 0x4), CodeAddress(0x005650b0u));
    if (board == nullptr) {
        return;
    }

    reinterpret_cast<PostFn*>(VtableSlot(board, 0x4))(
        board, sentence, 0u, 0x8ab83edbu,
        ::nfs::Named<StringHashFn>(&::nfs::str::Hash)(Text(NFS_LOCATION_ADDRESS(kIcon))), 0x0013ff94u,
        2u);
}

}  // namespace

void NFS_THISCALL AnnounceTakedown_595af0(void* self, int taken, unsigned name,
                                          int each, int worth) {
    // `this` is the subobject at +0x30 whose table 0x008A2428 the
    // constructor 0x0059FC80 lays there; the fields are counted from the
    // start of the whole object.
    auto* const pursuit_board = reinterpret_cast<::nfs::frontend::PursuitBoard*>(
        static_cast<char*>(self) - 0x30);
    if (taken == pursuit_board->field_5c) {
        return;
    }

    if (taken > pursuit_board->field_5c) {
        Post(name, each * worth);
    }

    pursuit_board->field_5c = taken;
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x00595af0, nfs::frontend::AnnounceTakedown_595af0);
NFS_DIAGNOSTIC_CODE(0x00595af0, nfs::frontend::AnnounceTakedown_595af0);
