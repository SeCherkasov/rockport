#include "game/frontend/engine/frontend_controller_slot.h"
#include "core/hook.h"
#include "core/original.h"

#include "game/string/string.h"
#include "game/frontend/online/game_room_ping_rows.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include "core/original_data/location.h"

// 0x005363B0 and five copies: the three ping circles of one row of the session
// list, asked whether they already show what they should and told to if they
// do not, and then the row's own icon asked the same question.
//
// The six differ in three constants and nothing else. Read as disassembly with
// every absolute operand blanked they are 241 instructions in the same order,
// and what varies is two keys and the base of one table -- three keys by two
// tables, which is exactly six. Everything else, the format string included,
// is shared: all six build their names from "Ping_Circle_%d_%d" and all six
// are called from 0x0054AB00.
//
// Most of what they do is already ours and is called by name. The lookup by
// name is `frontend::SelectByName` (0x00524850), which the original inlined at
// four of the six places it appears here; `frontend::LookupName` (0x00516AF0)
// is its first half, and the original calls that one outright at the other
// two. The pair at the end -- find the entry with this key, make it current,
// then clear its counter -- is `frontend::SelectEntryByKey` (0x00514D10) with
// its flag set.
//
// One thing is transcribed as it stands rather than repaired. After the widget
// is looked up by hash, its +0x10 is loaded whether or not the lookup found
// anything: the original issues that load above the branch that would have
// skipped it, so a miss reads address 0x10 and the game would fault. It does
// not fault, which says the miss does not happen; a guard here would hide that
// if it ever started to. The same reasoning, and the same decision, as in
// frontend/nodewalk.cpp.

namespace nfs::str {
// string/format.cpp. The bound is in the signature and is not a bound: the
// original steps over it. It is here because dropping it would change how much
// the caller leaves on the stack.
int FormatIgnoringSize(char* destination, int size, const char* format, ...);
}  // namespace nfs::str

namespace nfs::frontend {
// frontend/nodewalk.cpp, all four. Reached by name rather than by address --
// every one of those addresses is ours, and `OriginalAt` on them would come
// straight back.
void* NFS_THISCALL LookupName(void* self, const char* name);
void* NFS_THISCALL FindByMatcher(void* self, const void* key);
void* SelectByName(const char* name, const void* key);
void SelectEntryByKey(void* self, const void* key, char alsoClear);
}  // namespace nfs::frontend

namespace nfs::frontend {
namespace {


// The original pushes the address of its own string in .rdata; a literal of
// ours would put a second copy in the module, and a string edited in the image
// would then never reach us.
const char* Text(unsigned address) {
    return reinterpret_cast<const char*>(address);
}

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// The object every lookup here starts from.
constexpr auto kRegistry = NFS_DATA_LOCATION(publishedFrontendController);

// The half that repeats: the widget named by `self` is searched for `key`, and
// what it answers is accepted only when the entry it carries is the wanted one
// and its counter has not run past its limit. Anything else -- no widget, no
// entry, the wrong entry, the counter past the limit -- makes the entry
// current again and puts the counter back to zero.
//
// The original writes this out twice per copy, and both times it re-reads the
// name from `self` on the way into the second half rather than keeping it.
// Whether that matters cannot be told from here, so it is kept.
void RefreshEntry(void* self, const void* key, unsigned wanted) {
    const char* const name = At<const char*>(self, 0x10);
    if (name != nullptr) {
        void* const found = ::nfs::frontend::SelectByName(name, key);
        if (found != nullptr) {
            void* const state = At<void*>(found, 0x54);
            if (state != nullptr && At<unsigned>(state, 0x30) == wanted &&
                At<int>(state, 0x10) <= At<int>(state, 0x0c)) {
                return;
            }
        }
    }

    const char* const again = At<const char*>(self, 0x10);
    if (again == nullptr) {
        return;
    }
    void* const owner =
        ::nfs::frontend::LookupName(Global<void*>(NFS_LOCATION_ADDRESS(kRegistry)), again);
    if (owner == nullptr) {
        return;
    }
    ::nfs::frontend::SelectEntryByKey(
        ::nfs::frontend::FindByMatcher(owner, key),
        reinterpret_cast<const void*>(wanted), 1);
}

}  // namespace

// `index` is the row. The three circles are named for it and for their own
// place in the row; the fourth widget is named by a table entry instead.
template <unsigned CircleKey, unsigned RowKey, auto Table>
void NFS_THISCALL RefreshPingCircles(void* self, int index) {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    if constexpr (usesGameRoomPingRows<Table>) {
        if (static_cast<unsigned>(index) > gameRoomPingRowCount) return;
    }
#endif
    // Thirty-two bytes, and the original clears every one of them before the
    // first format -- a byte, seven dwords, a word and a byte, in that order.
    char name[0x20] = {};

    for (int circle = 1; circle <= 3; ++circle) {
        ::nfs::str::FormatIgnoringSize(name, 0x20, Text(NFS_AT(rdata_0089DCE8)), index,
                                       circle);
        const unsigned hash = ::nfs::str::HashUpperUnsigned(name);

        void* const widget = ::nfs::frontend::SelectByName(
            At<const char*>(self, 0x10), reinterpret_cast<const void*>(hash));

        // Loaded whether or not the widget was found; see the head of the file.
        RefreshEntry(self, At<const void*>(widget, 0x10), CircleKey);
    }

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    if constexpr (usesGameRoomPingRows<Table>) {
        const auto key = GameRoomPingRowKey(static_cast<unsigned>(index));
        RefreshEntry(self, reinterpret_cast<const void*>(key), RowKey);
        return;
    }
#endif
    RefreshEntry(self, Global<const void*>(Table.Address() + index * 4u), RowKey);
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x005363b0,
            nfs::frontend::RefreshPingCircles<0xe8ee5b38u, 0x0016a259u,
                                              NFS_COPY_LOCATION(data_008F3288)>);
NFS_DIAGNOSTIC_CODE(0x005363b0,
            nfs::frontend::RefreshPingCircles<0xe8ee5b38u, 0x0016a259u,
                                              NFS_COPY_LOCATION(data_008F3288)>);
NFS_BIND_CODE(0x00536e60,
            nfs::frontend::RefreshPingCircles<0x5e40072fu, 0x001ca7c0u,
                                              NFS_COPY_LOCATION(data_008F3288)>);
NFS_DIAGNOSTIC_CODE(0x00536e60,
            nfs::frontend::RefreshPingCircles<0x5e40072fu, 0x001ca7c0u,
                                              NFS_COPY_LOCATION(data_008F3288)>);
NFS_BIND_CODE(0x00537120,
            nfs::frontend::RefreshPingCircles<0x0000ccfau, 0x0016a259u,
                                              NFS_COPY_LOCATION(data_008F3288)>);
NFS_DIAGNOSTIC_CODE(0x00537120,
            nfs::frontend::RefreshPingCircles<0x0000ccfau, 0x0016a259u,
                                              NFS_COPY_LOCATION(data_008F3288)>);
NFS_BIND_CODE(0x00538280,
            nfs::frontend::RefreshPingCircles<0xe8ee5b38u, 0x0016a259u,
                                              NFS_COPY_LOCATION(data_008F32FC)>);
NFS_DIAGNOSTIC_CODE(0x00538280,
            nfs::frontend::RefreshPingCircles<0xe8ee5b38u, 0x0016a259u,
                                              NFS_COPY_LOCATION(data_008F32FC)>);
NFS_BIND_CODE(0x00538d30,
            nfs::frontend::RefreshPingCircles<0x5e40072fu, 0x001ca7c0u,
                                              NFS_COPY_LOCATION(data_008F32FC)>);
NFS_DIAGNOSTIC_CODE(0x00538d30,
            nfs::frontend::RefreshPingCircles<0x5e40072fu, 0x001ca7c0u,
                                              NFS_COPY_LOCATION(data_008F32FC)>);
NFS_BIND_CODE(0x00538ff0,
            nfs::frontend::RefreshPingCircles<0x0000ccfau, 0x0016a259u,
                                              NFS_COPY_LOCATION(data_008F32FC)>);
NFS_DIAGNOSTIC_CODE(0x00538ff0,
            nfs::frontend::RefreshPingCircles<0x0000ccfau, 0x0016a259u,
                                              NFS_COPY_LOCATION(data_008F32FC)>);
