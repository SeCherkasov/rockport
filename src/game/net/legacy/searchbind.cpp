#include "game/net/containers/filtered_list.h"
#include "core/hook.h"
#include "game/net/rooms/lobbycore.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::net {
int NFS_THISCALL InsertInBucket_78ffb0(void* self, int index, void* first, void* second);
}  // namespace nfs::net
namespace nfs::sweep49 {
void* Take_844a50(void* session, int index, void* function, void* context);
}  // namespace nfs::sweep49



// Band F: 0x0079C840 -- bind the room-search object to its handler and its two
// channels. The object is the one `net/roomsearch.cpp` sends on: +0x0C is the
// channel, +0xF0 the pool setting, and the channel is taken at slot 0x17 with
// the function at 0x007962E0 in both places.

namespace nfs::net {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

// 0x00794F80 -- ours: ::nfs::net::LobbyCore::Global. No argument.

// 0x0078FFB0 -- thiscall, three stack words, `ret 0xC`. Ours:
// nfs::net::InsertInBucket_78ffb0.
using InsertFn = int NFS_THISCALL(void* self, int index, void* first,
                                  void* second);

// 0x00844A50 -- cdecl, four stack words. Ours: nfs::sweep49::Take_844a50.
using TakeChannelFn = void*(void* session, int index, void* function,
                            void* owner);

// 0x0083E3E0 -- cdecl, four stack words. Ours: nfs::net::FilteredList::SetSort.

// 0x0083E410 -- cdecl, four stack words. Ours: nfs::net::FilteredList::SetFilter.

constexpr int kBucket = 4;
constexpr unsigned kBucketFunction = 0x0079b520u;

constexpr int kChannelSlot = 0x17;
constexpr unsigned kChannelFunction = 0x007962e0u;
constexpr int kSecondSlot = 0x18;
constexpr unsigned kSecondFunction = 0x0078c110u;

constexpr unsigned kStoreFunction = 0x0079bb20u;
constexpr unsigned kConfigureFunction = 0x0079c260u;

constexpr unsigned kSessionAt = 0x38u;  // inside the singleton

constexpr unsigned kChannel = 0x0cu;
constexpr unsigned kSecondChannel = 0x10u;
constexpr unsigned kPoolSetting = 0xf0u;
constexpr unsigned kFirstMark = 0x100u;
constexpr unsigned kSecondMark = 0x104u;
constexpr unsigned kThirdMark = 0x108u;
constexpr unsigned kFirstFlag = 0x10cu;
constexpr unsigned kSecondFlag = 0x10du;

constexpr unsigned kPoolValue = 0x80000000u;

}  // namespace

// ---------------------------------------------------------------------------
// 0x0079C840 -- thiscall, no stack word, bare `ret` at 0x0079C8EE. The object
// comes in ecx and is held in esi from 0x0079C841; neither caller
// (0x0079C96A, 0x0079E67C) looks at eax afterwards, and the -1 that happens to
// be in it at the end is the value being written into the three marks, not an
// answer -- so this is void.
//
// The first call is MSVC's stack sharing and reads wrong at a glance: the
// three words pushed at 0x0079C843..0x0079C849 are the arguments of
// 0x0078FFB0, and 0x00794F80 -- which takes nothing -- is called on top of
// them to produce the object the thiscall then uses. The same shape stands
// twice more with 0x00844A50: the three words go down, the singleton is
// fetched, its +0x38 is pushed last, and the four are cleaned by the caller's
// own `add esp,0x10`.
//
// Both channels are taken from the singleton's session at +0x38, at slots 0x17
// and 0x18. The first is the one `net/roomsearch.cpp` sends on and the one the
// two settings below are applied to; the second is stored and not touched
// again here.
//
// The pool setting is written into the object at +0xF0 and handed to
// 0x0083E3E0 as the same number, and both are skipped when the first channel
// could not be taken (`test eax,eax; je` at 0x0079C892). The configure call
// below is NOT skipped: the original makes it with whatever +0x0C holds,
// including null, and that is reproduced.
void NFS_THISCALL BindSearchChannels_79c840(void* self) {
    ::nfs::Named<InsertFn>(&::nfs::net::InsertInBucket_78ffb0)(
        ::nfs::net::LobbyCore::Global(), kBucket,
        CodeAddress<void*>(kBucketFunction), self);

    At<void*>(self, kChannel) = ::nfs::Named<TakeChannelFn>(&::nfs::sweep49::Take_844a50)(
        At<void*>(::nfs::net::LobbyCore::Global(), kSessionAt),
        kChannelSlot, CodeAddress<void*>(kChannelFunction), self);

    At<void*>(self, kSecondChannel) = ::nfs::Named<TakeChannelFn>(&::nfs::sweep49::Take_844a50)(
        At<void*>(::nfs::net::LobbyCore::Global(), kSessionAt),
        kSecondSlot, CodeAddress<void*>(kSecondFunction), self);

    if (At<void*>(self, kChannel) != nullptr) {
        At<unsigned>(self, kPoolSetting) = kPoolValue;
        ::nfs::net::FilteredList::SetSort(At<void*>(self, kChannel), nullptr,
            reinterpret_cast<void*>(kPoolValue),
            reinterpret_cast<FilteredList::ValueCompare*>(CodeAddress(kStoreFunction)));
    }

    FilteredList::SetFilter(At<void*>(self, kChannel), nullptr, nullptr,
        reinterpret_cast<FilteredList::Filter*>(CodeAddress(kConfigureFunction)));

    At<int>(self, kFirstMark) = -1;
    At<int>(self, kSecondMark) = -1;
    At<int>(self, kThirdMark) = -1;
    At<unsigned char>(self, kFirstFlag) = 0u;
    At<unsigned char>(self, kSecondFlag) = 0u;
}

}  // namespace nfs::net

NFS_BIND_CODE(0x0079c840, nfs::net::BindSearchChannels_79c840);
NFS_DIAGNOSTIC_CODE(0x0079c840, nfs::net::BindSearchChannels_79c840);
