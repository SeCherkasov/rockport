#include "core/original_data/shared/online_mixed_operands.h"
#include "game/frontend/language/package_text.h"
#include "game/frontend/widgets/fe_scroll_bar.h"
#include "game/frontend/online/selected_identity_storage.h"
#include "game/frontend/screens/online_ranking_board.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::net {
int UnpackFields_83b8a0(const char* text, void* buffer, int size, const char* format);;
using UnpackFields_83b8a0Fn = int(const char* text, void* buffer, int size, const char* format);;
}  // namespace nfs::net

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::sweep13 {
void* GetSingleton_799f50();
}  // namespace nfs::sweep13



// 0x558910: native xor EAX,EAX on every exit; one unread DWORD, RET4.
// The record name remains a variadic format, not an argument to "%s".
// Preserve the -1 sentinel after query/reset and the full seven-word scratch.

namespace nfs::frontend {
namespace {

template <class T>
inline T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

// 0x00799F50 -- cdecl, no arguments, bare `ret`.
using ServiceFn = void*();

// 0x00793620 -- thiscall, two stack arguments, `ret 0x8`.
using OpenQueryFn = unsigned NFS_THISCALL(void* service, unsigned row,
                                          unsigned flags);

// 0x007935B0 -- thiscall, three stack arguments, `ret 0xc`.
using FetchRecordFn = void* NFS_THISCALL(void* service, unsigned row,
                                         unsigned count, unsigned flags);



// 0x0083B8A0 -- cdecl, four stack arguments, bare `ret`: copy a name into a
// buffer of a given size, trimmed by a rule.
using TrimNameFn = int (const char* source, void* out, int room,
                        const char* rule);

// 0x005252D0 -- cdecl and variadic, bare `ret`.
using SetTextFn = int (const char* screen, unsigned key,
                       const char* format, ...);


const char* const kNoPlace = reinterpret_cast<const char*>(NFS_AT(rdata_0089C320, 0x8));
const char* const kNumberFormat = reinterpret_cast<const char*>(NFS_AT(rdata_0089D748, 0x1c));
const char* const kTrimRule = reinterpret_cast<const char*>(NFS_AT(longListFilterFormat));

constexpr unsigned kPlaceField = 0x502caa6du;
constexpr unsigned kNameField = 0x68be9ca9u;

}  // namespace

struct OnlineRankingBoard::SelectionRefresh {
    Class_0089F044* self;
    void* service;
    unsigned block[7];

    void OpenQuery();
    void PublishSelectedRecord();
    void PublishVisibleRows();
};

void OnlineRankingBoard::SelectionRefresh::OpenQuery() {
    At<unsigned>(self, 0x348) = ::nfs::CodeAt<OpenQueryFn>(0x00793620u)(
        service, At<unsigned>(self, 0x38), 0u);
    At<unsigned>(self, 0x33c) = 1;
    At<unsigned>(self, 0x340) = 1;

    OnlineRankingBoard::RefreshPositionPanel(self);
}

void OnlineRankingBoard::SelectionRefresh::PublishSelectedRecord() {
    reinterpret_cast<::nfs::frontend::FEScrollBar*>(reinterpret_cast<unsigned char*>(self) + 0x2e0)->Update(
        5,
        9,
        __builtin_bit_cast(int, At<unsigned>(self, 0x3c) + 1u),
        __builtin_bit_cast(int, At<unsigned>(self, 0x350) - 2u));

    void* const record = ::nfs::CodeAt<FetchRecordFn>(0x007935b0u)(
        service, At<unsigned>(self, 0x38), 1u, 0u);

    // Seven word stores, exactly as 0x00558988..0x005589A0 writes them.
    block[0] = 0;
    block[1] = 0;
    block[2] = 0;
    block[3] = 0;
    block[4] = 0;
    block[5] = 0;
    block[6] = 0;

    if (record != nullptr) {
        ::nfs::Named<::nfs::net::UnpackFields_83b8a0Fn>(&::nfs::net::UnpackFields_83b8a0)(
            static_cast<const char*>(record) + 0x1c, block, 0x1c, kTrimRule);

        ::nfs::frontend::FormatPackageText(At<const char*>(self, 0x10), kPlaceField,
                                              kNumberFormat,
                                              At<unsigned>(record, 0x4));
        ::nfs::frontend::FormatPackageText(
            At<const char*>(self, 0x10), kNameField,
            static_cast<const char*>(record) + 0xc);
    } else {
        ::nfs::frontend::FormatPackageText(At<const char*>(self, 0x10), kPlaceField,
                                              kNoPlace);

        const char* const screen = At<const char*>(self, 0x10);
        const char* const local = ::nfs::frontend::SelectedIdentityStorage(
            static_cast<unsigned char*>(
                *reinterpret_cast<void**>(NFS_AT(bss_0091CF90))) +
            0x134);
        ::nfs::frontend::FormatPackageText(screen, kNameField, local);
    }

    OnlineRankingBoard::PublishStatisticColumns(self, block, 0xb, 0u);
}

void OnlineRankingBoard::SelectionRefresh::PublishVisibleRows() {
    reinterpret_cast<::nfs::frontend::FEScrollBar*>(reinterpret_cast<unsigned char*>(self) + 0x284)->Update(
        0xa,
        __builtin_bit_cast(int, At<unsigned>(self, 0x348)),
        __builtin_bit_cast(int, At<unsigned>(self, 0x33c)),
        __builtin_bit_cast(int, At<unsigned>(self, 0x340)));

    OnlineRankingBoard::PublishRows(self);
}

int NFS_THISCALL OnlineRankingBoard::RefreshSelection(Class_0089F044* self, unsigned) {
    // No value-initialization: the seven individual stores remain after fetch.
    SelectionRefresh refresh;
    refresh.self = self;
    refresh.service = ::nfs::Named<ServiceFn>(&::nfs::sweep13::GetSingleton_799f50)();
    refresh.OpenQuery();
    if (At<unsigned>(self, 0x38) == 0xffffffffu) {
        return 0;
    }
    refresh.PublishSelectedRecord();
    refresh.PublishVisibleRows();
    return 0;
}
}  // namespace nfs::frontend

NFS_BIND_CODE(0x00558910, nfs::frontend::OnlineRankingBoard::RefreshSelection);
NFS_DIAGNOSTIC_CODE(0x00558910, nfs::frontend::OnlineRankingBoard::RefreshSelection);
