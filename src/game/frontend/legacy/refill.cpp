#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/race/status/race_publication.h"
#include "game/frontend/language/package_text.h"
#include "game/frontend/screens/screen_event_post.h"
#include "game/frontend/language/language_services.h"
#include "game/frontend/legacy/feplayercardb.h"
#include "game/race/parameters/race_parameters.h"
#include "game/race/database/race_bin.h"
#include "game/race/database/race_database.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/frontend/legacy/uirepsheetrival.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
void NFS_THISCALL PublishEventRow_52f910(void* self, unsigned row, void* record);
}  // namespace nfs::frontend
namespace nfs::race {
}  // namespace nfs::race
namespace nfs::str {
unsigned HashUpperUnsigned(const char* text);
}  // namespace nfs::str
namespace nfs::sweep09 {
}  // namespace nfs::sweep09
namespace nfs::sweep48 {
}  // namespace nfs::sweep48

namespace nfs::frontend {

namespace {

template <class T>
inline T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
inline T& Global(unsigned address) {
    return *::nfs::OpaqueAt<T>(address);
}

inline void* Byte(void* base, unsigned offset) {
    return static_cast<unsigned char*>(base) + offset;
}

inline const char* Text(unsigned address) {
    return reinterpret_cast<const char*>(address);
}

// 0x00515E20 and 0x004647E0 -- cdecl over a buffer, a size and a format;
// each takes the address of the word behind the format, so both are
// variadic.
using FormatLimitFn = int (char*, unsigned, const char*, ...);

// 0x0056BC10 -- cdecl, one stack word: the text for a hash.

// 0x005252D0 -- cdecl over a screen, a hash and a format; it takes the
// address of the word behind the format, so it is variadic.
using SetFieldFn = int(void*, unsigned, const char*, ...);

// 0x0053D810, 0x00588C90, 0x00593880, 0x00529310, 0x005295F0, 0x00529C10,
// 0x00529F10, 0x0052A290, 0x005968E0, 0x005969A0, 0x00596A60, 0x00596B20,
// 0x00596BC0, 0x00596C50, 0x00596CD0, 0x00596D60, 0x00596DF0, 0x00596E80,
// 0x00596F30, 0x00597020, 0x005B7C30, 0x005EED90, 0x005EBF90, 0x0077CE50,
// 0x005E5A00 and 0x005F5D40 -- thiscall, nothing on the stack, bare `ret`.
using OnSelfFn = void NFS_THISCALL(void*);

// 0x005E3980 -- thiscall, one stack word, `ret 0x4`; answers a bucket or
// nothing.
using AskBucketFn = void* NFS_THISCALL(void*, unsigned);

// 0x005DCF70, 0x005DC950, 0x005DCF60 and 0x00590500 -- thiscall, nothing on
// the stack, bare `ret`; each answers a count.
using AskCountFn = unsigned NFS_THISCALL(void*);

// 0x00601060 and 0x00601020 -- one stack word, `ret 0x4`; every call site
// puts the object in ecx, so they are written thiscall. Each answers the key
// of the entry.
using AskKeyFn = unsigned NFS_THISCALL(void*, unsigned);

// 0x005FB710 -- thiscall, one stack word, `ret 0x4`; answers a record.
using AskRecordFn = void* NFS_THISCALL(void*, unsigned);

// 0x005DCA70 -- thiscall, two stack words, `ret 0x8`; answers a byte.
using AskKeyFlagFn = unsigned char NFS_THISCALL(void*, unsigned, int);


// 0x005AF1C0 -- cdecl, one stack word, bare `ret`; answers the hash of the
// text. Both of its call sites leave the cleaning to the single `add esp`
// that closes the run of calls around them.
using HashTextFn = unsigned(const char*);

// 0x0052F910 -- thiscall, two stack words, `ret 0x8`.
using PostEntryWordFn = void NFS_THISCALL(void*, unsigned, void*);

// 0x005FAB40 -- thiscall, nothing on the stack, bare `ret`; answers the mark
// of the record.

}  // namespace

// 0x00548020. thiscall, nothing on the stack, bare `ret`.
//
// The screen names itself after how many entries the bucket holds and then
// walks the bucket, publishing one row per entry. Nothing is computed for an
// answer, but the last call's own answer is what the original leaves in eax,
// and 0x00551C70 returns on the next instruction -- so it is carried on.
int NFS_THISCALL Publish_548020(void* self) {
    auto* const uirepsheetrival = static_cast<::nfs::frontend::uiRepSheetRival*>(self);
    void* const bucket = reinterpret_cast<const ::nfs::race::RaceDatabase*>(Global<void*>(::nfs::race::PublishedRaceDatabase::Address()))->FindBin(Global<unsigned>(NFS_AT(bss_0091CA3C)));

    const unsigned held = ::nfs::CodeAt<AskCountFn>(0x005dcf60u)(bucket);
    unsigned name = 0x0028c0beu;
    if (held >= 5) {
        name = 0xe7177701u;
    } else if (held == 4) {
        name = 0x9a1d3a40u;
    } else if (held == 3) {
        name = 0x4d22fd7fu;
    }
    ScreenEventQueue::QueueForName(
        reinterpret_cast<const ScreenPackageStack*>(Global<void*>(NFS_AT(publishedFrontendController))), name,
        static_cast<const char*>(At<void*>(self, 0x10)), -4, 0xff);

    for (unsigned index = 0;
         index < ::nfs::CodeAt<AskCountFn>(0x005dcf60u)(bucket); ++index) {
        const unsigned key =
            static_cast<::nfs::race::RaceBin*>(bucket)->EventHash(0xd5a174aau, index);
        void* const record = reinterpret_cast<::nfs::race::RaceDatabase*>(Global<void*>(::nfs::race::PublishedRaceDatabase::Address()))->FindByEventHash(__builtin_bit_cast(unsigned, key));
        if (uirepsheetrival->field_30 == nullptr) {
            uirepsheetrival->field_30 = record;
        }
        void* const world = Global<void*>(::nfs::race::PublishedRaceDatabase::Address());
        const unsigned mark = static_cast<unsigned>(reinterpret_cast<const ::nfs::race::RaceParameters*>(record)->EventHash());
        if (::nfs::CodeAt<AskKeyFlagFn>(0x005dca70u)(world, mark, 2) != 0) {
            // 0x40 bytes of the frame, and the hash below is taken off the
            // same buffer the format filled.
            char row[0x40];
            ::nfs::CodeAt<FormatLimitFn>(0x004647e0u)(row, 0x40,
                                                      Text(NFS_AT(rdata_0089E724)),
                                                      index + 1);
            void* const screen = At<void*>(self, 0x10);
            void* const gui = Global<void*>(NFS_AT(publishedFrontendController));
            const unsigned named =
                ::nfs::Named<HashTextFn>(&::nfs::str::HashUpperUnsigned)(row);
            ScreenEventQueue::QueueForName(
                reinterpret_cast<const ScreenPackageStack*>(gui), named,
                static_cast<const char*>(static_cast<const void*>(screen)), -4, 0xff);
        }
        ::nfs::Named<PostEntryWordFn>(&::nfs::frontend::PublishEventRow_52f910)(self, index + 1, record);
    }

    void* const shared = At<void*>(Global<void*>(NFS_AT(bss_0091CF90)), 0x10);
    void* const screen = At<void*>(self, 0x10);
    const unsigned total =
        static_cast<unsigned>(::nfs::frontend::FEPlayerCarDB::TotalBounty(reinterpret_cast<::nfs::frontend::FEPlayerCarDB*>(Byte(shared, 0x414))));
    const char* const first =
        ::nfs::frontend::language::LookupText(0xce6b99b1u);
    ::nfs::frontend::FormatPackageText(screen, 0xb514e2d8u,
                                           Text(NFS_AT(rdata_0089D6E8)), first, total);

    void* const later = At<void*>(Global<void*>(NFS_AT(bss_0091CF90)), 0x10);
    const int reached = At<int>(later, 0xb4);
    void* const board = At<void*>(self, 0x10);
    const char* const second =
        ::nfs::frontend::language::LookupText(0x073b79e0u);
    return ::nfs::frontend::FormatPackageText(
        board, 0xf91a59f6u, Text(NFS_AT(rdata_0089D6E8)), second, reached);
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x00548020, nfs::frontend::Publish_548020);
NFS_DIAGNOSTIC_CODE(0x00548020, nfs::frontend::Publish_548020);
