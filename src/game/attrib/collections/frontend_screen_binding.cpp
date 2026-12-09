#include "game/string/string.h"
// 0x007A8C70 -- the collection key of a front-end screen, for the mode the
// game is in right now.
//
// The caller hands over a screen's name and an optional variant number. The
// body strips the last four characters of the name -- every screen name in
// the front end carries a four-character suffix the database does not --
// prefixes whatever the current mode calls for, hashes the result lowercase
// and asks the database whether such a collection exists. When it does not,
// the answer is the hash of 'screens' (0x3B5AEA62, named in
// data/hash_names.txt), the collection every screen falls back on.
//
// The mode comes out of one flags word, `[0x0091CF90]->[0x12C]`, and the
// order the bits are tested in is the order the prefixes are tried; a screen
// in customize mode is the only one that also takes the variant number, and
// the only one that retries. Bits, in the order 0x007A8CF5 onwards tests
// them:
//
//   5    'customize_'      and, with a variant, '<name>_<n>'
//   15   'carlot_'
//   0    'career_'         -- re-read from memory as a byte at 0x007A8DE2
//   2+10 'quickrace_'
//   2    'quickracemain_'
//   3    'online_'
//   6    'online_'         -- a second bit onto the same prefix
//   4    'options_'
//   8    'career_' + 'manager'   -- the only case whose tail is not the name
//   else no prefix at all
//
// Convention: both exits are a bare `ret` (0x007A8DA7, 0x007A8F13) and the
// two arguments are read off a real frame pointer (`push ebp; mov ebp,esp;
// and esp,-8`, so `[ebp+0x8]` and `[ebp+0xC]` are arguments and not fields)
// -- cdecl with two stack arguments. The answer is a hash in eax.
//
// The SEH frame (0x007A8C76..0x007A8C84, the state word at 0x007A8D5E,
// 0x007A8D7D, 0x007A8DAC and 0x007A8EE4, the unregistration at 0x007A8D9A
// and 0x007A8F08) releases the handle when a throw crosses this frame. It
// has no source form; the module is built -fno-exceptions, and every
// ordinary path releases the handle itself.

#include "game/attrib/collections/collection_handle.h"

#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/attrib/instances/attrib.h"
#include "game/attrib/original_data/objects.h"
#include "core/original_data/shared/objects.h"

#include "game/attrib/instances/attrib.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs {
unsigned HashStringLower(const char* text);
}  // namespace nfs
namespace nfs::attrib {
void NFS_THISCALL HandleRelease(CollectionHandle* self);
}  // namespace nfs::attrib
namespace nfs::str {
char* Concat(char* dst, const char* head, const char* tail);
int Format(char* destination, const char* format, ...);
}  // namespace nfs::str



namespace nfs::attrib {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

const char* Text(unsigned address) {
    return reinterpret_cast<const char*>(address);
}

// The prefixes, in the order the flags word is tested.
constexpr auto kCustomize = NFS_DATA_LOCATION(rdata_008B7494);  // 'customize_'
constexpr auto kNameAndNumber = NFS_DATA_LOCATION(rdata_008B748C);  // '%s_%d'
constexpr auto kCarlot = NFS_DATA_LOCATION(rdata_008B7484);  // 'carlot_'
constexpr auto kCareer = NFS_DATA_LOCATION(rdata_008B747C);  // 'career_'
constexpr auto kQuickRace = NFS_DATA_LOCATION(rdata_008B7470);  // 'quickrace_'
constexpr auto kQuickRaceMain = NFS_DATA_LOCATION(rdata_008B7460);  // 'quickracemain_'
constexpr auto kOptions = NFS_DATA_LOCATION(rdata_008B7454);  // 'options_'
constexpr auto kManager = NFS_DATA_LOCATION(rdata_008B744C);  // 'manager'
constexpr auto kOnline = NFS_DATA_LOCATION(rdata_008B7444);  // 'online_'
constexpr auto kEmpty = NFS_DATA_LOCATION(sharedZeroSentinel);  // the empty string

// The flags word: a pointer at 0x0091CF90, the word at +0x12C behind it.
constexpr auto kStateHolder = NFS_DATA_LOCATION(bss_0091CF90);
constexpr unsigned kModeFlagsAt = 0x12cu;

// 0x3B5AEA62 is bStringHash('screens'), the collection a screen without one
// of its own reads through.
constexpr unsigned kScreensKey = 0x3b5aea62u;

// Both buffers live in the frame the prologue reserves: the built name is
// 128 bytes (`rep stos` of 0x20 words at 0x007A8CE7), the copied one the
// 132 that follow it.
constexpr unsigned kBuiltWords = 0x20u;

using ConcatFn    = char*(char*, const char*, const char*);
using FormatFn    = int(char*, const char*, ...);
using HashLowerFn = unsigned(const char*);
using ReleaseFn   = void NFS_THISCALL(CollectionHandle*);
// The body's own address: the original reaches its retry with `call rel32`
// to 0x007A8C70, so the retry has to land on whatever stands there -- which
// is this replacement, or a neighbouring plugin's. It recurses at most once:
// the retry always passes -1, and only a variant above -1 retries.
using SelfFn      = unsigned(const char*, int);

unsigned HashLower(const char* text) {
    return ::nfs::Named<HashLowerFn>(&::nfs::HashStringLower)(text);
}

}  // namespace

bool CollectionHandle::CopyScreenStem(char* name, const char* screen) {
    ::nfs::str::Copy(name, screen != nullptr ? screen
                                                              : Text(NFS_LOCATION_ADDRESS(kEmpty)));

    // 0x007A8CCB. Signed, and a name of three characters or fewer has no
    // database name at all.
    const unsigned length = ::nfs::str::Length(name);
    if (static_cast<int>(length) < 4) {
        return false;
    }
    name[length - 4] = '\0';  // 0x007A8CD4
    return true;
}

void CollectionHandle::BuildModeScreenName(
    char* built, const char* name, void* state, unsigned flags) {
    if (((flags >> 15) & 1u) != 0) {  // 0x007A8DC3
        ::nfs::Named<ConcatFn>(&::nfs::str::Concat)(built, Text(NFS_LOCATION_ADDRESS(kCarlot)), name);
    } else if ((At<unsigned char>(state, kModeFlagsAt) & 1u) != 0) {
        // 0x007A8DE2 asks the same word again, as a byte.
        ::nfs::Named<ConcatFn>(&::nfs::str::Concat)(built, Text(NFS_LOCATION_ADDRESS(kCareer)), name);
    } else if (((flags >> 2) & 1u) != 0 && ((flags >> 10) & 1u) != 0) {
        // 0x007A8E04 and 0x007A8E0E.
        ::nfs::Named<ConcatFn>(&::nfs::str::Concat)(built, Text(NFS_LOCATION_ADDRESS(kQuickRace)), name);
    } else if (((flags >> 2) & 1u) != 0) {  // 0x007A8E2D
        ::nfs::Named<ConcatFn>(&::nfs::str::Concat)(built, Text(NFS_LOCATION_ADDRESS(kQuickRaceMain)), name);
    } else if (((flags >> 3) & 1u) != 0 || ((flags >> 6) & 1u) != 0) {
        // 0x007A8E4A and 0x007A8E54, two bits onto one prefix.
        ::nfs::Named<ConcatFn>(&::nfs::str::Concat)(built, Text(NFS_LOCATION_ADDRESS(kOnline)), name);
    } else if (((flags >> 4) & 1u) != 0) {  // 0x007A8E5E
        ::nfs::Named<ConcatFn>(&::nfs::str::Concat)(built, Text(NFS_LOCATION_ADDRESS(kOptions)), name);
    } else if (((flags >> 8) & 1u) != 0) {  // 0x007A8E7A
        // The one case whose tail is a literal and not the screen's name.
        ::nfs::Named<ConcatFn>(&::nfs::str::Concat)(built, Text(NFS_LOCATION_ADDRESS(kCareer)),
                                             Text(NFS_LOCATION_ADDRESS(kManager)));
    } else {  // 0x007A8E8F
        ::nfs::Named<ConcatFn>(&::nfs::str::Concat)(built, Text(NFS_LOCATION_ADDRESS(kEmpty)), name);
    }
}

unsigned CollectionHandle::FrontendScreenCollectionKey(const char* screen, int variant) {
    // 0x007A8C95. A null name copies the empty string rather than being
    // refused, and then falls out on the length test below.
    char name[132];
    if (!CopyScreenStem(name, screen)) {
        return kScreensKey;
    }

    char built[128];
    ::nfs::ZeroWordsBlock(built, kBuiltWords);  // 0x007A8CE7

    void* const state = Global<void*>(NFS_LOCATION_ADDRESS(kStateHolder));
    const unsigned flags = At<unsigned>(state, kModeFlagsAt);

    if (((flags >> 5) & 1u) != 0) {  // 0x007A8CFA
        ::nfs::Named<ConcatFn>(&::nfs::str::Concat)(built, Text(NFS_LOCATION_ADDRESS(kCustomize)), name);

        // 0x007A8D20. The destination and the '%s' source are the same
        // buffer, as the original writes it.
        if (variant > -1) {
            ::nfs::Named<FormatFn>(&::nfs::str::Format)(built, Text(NFS_LOCATION_ADDRESS(kNameAndNumber)),
                                                 built, variant);
        }

        unsigned key = HashLower(built);
        CollectionHandle handle;
        CollectionHandle::BindFrontend(&handle, key);

        if (handle.collection != nullptr) {  // 0x007A8D5C
            ::nfs::Named<ReleaseFn>(&::nfs::attrib::HandleRelease)(&handle);
            return key;
        }
        if (variant > -1) {  // 0x007A8D6B
            key = ::nfs::Named<SelfFn>(
                &CollectionHandle::FrontendScreenCollectionKey)(screen, -1);
            ::nfs::Named<ReleaseFn>(&::nfs::attrib::HandleRelease)(&handle);
            return key;
        }
        // 0x007A8DA8. Released here and then asked once more below, on the
        // string that is already built -- the original re-hashes and re-binds
        // it rather than answering straight away.
        ::nfs::Named<ReleaseFn>(&::nfs::attrib::HandleRelease)(&handle);
    } else {
        BuildModeScreenName(built, name, state, flags);
    }

    // 0x007A8EBD.
    const unsigned key = HashLower(built);
    CollectionHandle handle;
    CollectionHandle::BindFrontend(&handle, key);
    const bool present = handle.collection != nullptr;  // 0x007A8EDE
    ::nfs::Named<ReleaseFn>(&::nfs::attrib::HandleRelease)(&handle);
    return present ? key : kScreensKey;
}

}  // namespace nfs::attrib

NFS_BIND_CODE(0x007a8c70, nfs::attrib::CollectionHandle::FrontendScreenCollectionKey);
NFS_DIAGNOSTIC_CODE(0x007a8c70, nfs::attrib::CollectionHandle::FrontendScreenCollectionKey);
