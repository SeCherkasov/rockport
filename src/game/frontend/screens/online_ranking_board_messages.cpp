#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/frontend/screens/screen_event_post.h"
#include "game/frontend/widgets/fe_scroll_bar.h"
#include "game/frontend/screens/online_ranking_board.h"
#include "game/net/accounts/persona_record_cache.h"
#include "game/frontend/screens/screen_stack.h"
#include "game/frontend/language/language_services.h"
#include "game/frontend/screens/option_row_presentation.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/frontend/legacy/class_0089f044.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
bool NFS_STDCALL FindInGrid_514530(unsigned value, int* column, int* row);
unsigned NFS_THISCALL ResetThenSubmit_5145d0(void* self);
void SelectChildByKey_524920(const char* screen, const void* key, const void* childKey, char alsoClear);
void* NFS_THISCALL Find_7935b0(void* self, int first, int second, int index);
void* SelectByName(const char* name, const void* key);
}  // namespace nfs::frontend
namespace nfs::str {
int FormatIgnoringSize(char* destination, int , const char* format, ...);
unsigned HashUpperUnsigned(const char* text);
}  // namespace nfs::str
namespace nfs::sweep13 {
void* GetSingleton_796d30();
void* GetSingleton_799f50();
}  // namespace nfs::sweep13



// 0x5625C0: board message entry, native4 thiscall4 / RET 0x10.
// Keep the two leaving-byte reads before dispatch and all raw message words.
// Providers and native cleanup policy are inherited from the whole source.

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

// Ours -- nfs::sweep13.
using SingletonFn = void*();
// 0x007935B0 -- thiscall, three stack arguments, `ret 0xc`.
using RowFn = void* NFS_THISCALL(void* self, int first, int second, int third);
// 0x00460C70 -- nfs::str::Copy.
// 0x005257F0 and 0x00525940 -- ours, thiscall, `ret 0x10`.
using OpenFn = void NFS_THISCALL(void* self, unsigned char* name, void* payload,
                                 void* extra, char quiet);
// 0x0056BC10 -- nfs::frontend::FindOrFallback. cdecl, one argument.
// 0x00598970 -- cdecl, seven arguments, and a varargs tail this caller does
// not use.
using PostFn = void(void* screen, unsigned text, int kind, unsigned first,
                    unsigned second, unsigned third, unsigned fourth);
// 0x00524850 -- nfs::frontend::SelectByName. cdecl, two arguments.
using ByNameFn = void*(const char* name, const void* key);
// 0x00514530 -- nfs::frontend::FindInGrid_514530. stdcall, no object.
using GridFn = bool NFS_STDCALL(unsigned value, int* column, int* row);
// 0x00525220 -- cdecl, three arguments.
// 0x00515E20 -- nfs::str::FormatIgnoringSize.
using FormatFn = int(char* destination, int size, const char* format, ...);
// 0x005AF1C0 -- nfs::str::HashUpperUnsigned.
using HashFn = unsigned(const char* text);
// 0x00524920 -- nfs::frontend::SelectChildByKey_524920.
using SelectFn = void(const char* screen, const void* key, const void* childKey,
                      char alsoClear);

void CopyFixedText(char* destination, const char* source, unsigned capacity) {
    unsigned index = 0;
    for (; index + 1u < capacity; ++index) {
        const char value = source[index];
        destination[index] = value;
        if (value == '\0') {
            return;
        }
    }
    destination[index] = '\0';
}

// Every plain helper below takes the screen and nothing else.
// 0x005145D0 -- the same shape with an answer nobody here reads.
using ResetFn = unsigned NFS_THISCALL(void* self);

constexpr auto kScreens = NFS_DATA_LOCATION(publishedFrontendController);
constexpr unsigned kRegistry = 0x0091cf90u;
constexpr auto kLeaving = NFS_DATA_LOCATION(bss_0091CA87);
constexpr auto kBusy = NFS_DATA_LOCATION(bss_0091CA88);
constexpr auto kToMain = NFS_DATA_LOCATION(bss_0091CA86);


}  // namespace

struct OnlineRankingBoard::MessageDispatch {
    Class_0089F044* board;

    void OpenPersonalRankings();
    void RequestPageOrConfirm();
    void PostLeaveMessage();
    void SelectGridCell(unsigned message, unsigned first);
    void TrackPointerDrags();
    void ToggleSortOrder();
    void SelectPositionRow();
    void Relayout();
};

void OnlineRankingBoard::MessageDispatch::OpenPersonalRankings() {
    void* const session = ::nfs::Named<SingletonFn>(&::nfs::sweep13::GetSingleton_799f50)();
    void* const row = ::nfs::Named<RowFn>(&::nfs::frontend::Find_7935b0)(
        session, board->field_38, 0, board->field_340 - 1);
    CopyFixedText(&NFS_OBJ(data_008F3300, .text_prefix[0]),
                  reinterpret_cast<char*>(row) + 0xc,
                  sizeof(::nfs::copy::Data_008F3300::text_prefix));
    Global<unsigned char>(NFS_LOCATION_ADDRESS(kLeaving)) = 1;
    ::nfs::frontend::ScreenPackageStack::PushAs<OpenFn>(
        Global<void*>(NFS_LOCATION_ADDRESS(kScreens)),
        reinterpret_cast<unsigned char*>(NFS_AT(rdata_0089E008)), nullptr, nullptr,
        0);
}

void OnlineRankingBoard::MessageDispatch::RequestPageOrConfirm() {
    if (board->field_34c != 0) {
        void* const screen = board->field_10;
        const unsigned text =
            ::nfs::frontend::FindOrFallback(0x6cf6e689u);
        ::nfs::CodeAt<PostFn>(0x00598970u)(
            screen, NFS_AT(sharedZeroSentinel), 1, 0x417b2601u, 0x911ab364u,
            0x911ab364u, text);
        return;
    }
    void* const session = ::nfs::Named<SingletonFn>(&::nfs::sweep13::GetSingleton_796d30)();
    ::nfs::net::PersonaRecordCache::RequestSelfReply(
        static_cast<::nfs::net::PersonaRecordCache::Storage*>(session),
        reinterpret_cast<unsigned char*>(board) + 0x48, nullptr, nullptr);
    OnlineRankingBoard::StartPendingAction(board);
}

void OnlineRankingBoard::MessageDispatch::PostLeaveMessage() {
    const char* const screen = static_cast<const char*>(board->field_10);
    void* const screens = Global<void*>(NFS_LOCATION_ADDRESS(kScreens));
    void* const found = ::nfs::Named<ByNameFn>(&::nfs::frontend::SelectByName)(
        screen, reinterpret_cast<const void*>(0xf015108au));
    ScreenEventQueue::QueueWithDefaultCommand(
        reinterpret_cast<const ScreenPackageStack*>(screens), 0x587c018bu, screen,
        static_cast<int>(reinterpret_cast<unsigned>(found)));
}

void OnlineRankingBoard::MessageDispatch::SelectGridCell(unsigned message, unsigned first) {
    int column = static_cast<int>(message);
    int row = static_cast<int>(first);
    if (!::nfs::Named<GridFn>(&::nfs::frontend::FindInGrid_514530)(
            At<unsigned>(reinterpret_cast<void*>(first), 0x10), &column,
            &row)) {
        return;
    }
    board->field_40 = column;
    if (column < 2) {
        if (board->field_350 > 0) {
            board->field_3c = 0;
        }
        board->field_350 = column;
    } else {
        board->field_350 = board->field_3c + column;
    }

    if (row == 0) {
        OnlineRankingBoard::RequestColumnSort(board);
    } else {
        const int wanted = board->field_33c + row - 1;
        const int last = board->field_348;
        board->field_340 = wanted;
        if (wanted > last) {
            board->field_340 = last;
        }
    }

    OnlineRankingBoard::RetirePosition(board, board->field_40);
    OnlineRankingBoard::RefreshPositionPanel(board);
    OnlineRankingBoard::PublishRows(board);
    reinterpret_cast<::nfs::frontend::FEScrollBar*>(reinterpret_cast<unsigned char*>(board) + 0x2e0)->Update(
        5, 9, board->field_3c + 1, board->field_350 - 2);
}

void OnlineRankingBoard::MessageDispatch::TrackPointerDrags() {
    reinterpret_cast<::nfs::frontend::FEScrollBar*>(reinterpret_cast<unsigned char*>(board) + 0x284)->UpdatePointer();
    const int row = board->field_2dc;
    if (row != 0x2711) {
        OnlineRankingBoard::MoveVisibleCursor(board, row);
    }
    reinterpret_cast<::nfs::frontend::FEScrollBar*>(reinterpret_cast<unsigned char*>(board) + 0x2e0)->UpdatePointer();
    const int page = board->field_338;
    if (page == 0x2711) {
        return;
    }
    OnlineRankingBoard::AdvanceCursor(board, page);
}

void OnlineRankingBoard::MessageDispatch::ToggleSortOrder() {
    reinterpret_cast<::nfs::frontend::OptionRowPresentation*>(board)->BlankLeaderboardRows(1, 10);
    const unsigned order = board->field_354;
    if (order == 0) {
        ::nfs::frontend::language::SetObjectTextKey(
            board->field_10, 0x001450ddu, 0xb90429eau);
        board->field_354 = 1;
    } else if (order == 1) {
        ::nfs::frontend::language::SetObjectTextKey(
            board->field_10, 0x001450ddu, 0xe9a7da00u);
        board->field_354 = 0;
    }
    board->field_270 = 0;
    OnlineRankingBoard::StartPendingAction(board);
}

void OnlineRankingBoard::MessageDispatch::SelectPositionRow() {
    OnlineRankingBoard::RetirePosition(board, board->field_40);
    char text[32];
    ::nfs::Named<FormatFn>(&::nfs::str::FormatIgnoringSize)(
        text, 0x20, reinterpret_cast<const char*>(NFS_AT(rdata_0089C32C)),
        board->field_40 + 1);
    const char* const screen = static_cast<const char*>(board->field_10);
    const unsigned key = ::nfs::Named<HashFn>(&::nfs::str::HashUpperUnsigned)(text);
    ::nfs::Named<SelectFn>(&::nfs::frontend::SelectChildByKey_524920)(
        screen, reinterpret_cast<const void*>(0x9321399cu),
        reinterpret_cast<const void*>(key), 1);
    OnlineRankingBoard::RequestColumnSort(board);
}

void OnlineRankingBoard::MessageDispatch::Relayout() {
    board->field_270 = 0;
    ::nfs::Named<ResetFn>(&::nfs::frontend::ResetThenSubmit_5145d0)(board);
    OnlineRankingBoard::StartPendingAction(board);
}

void NFS_THISCALL OnlineRankingBoard::HandleMessage(
    Class_0089F044* board, unsigned message, unsigned first,
    unsigned second, unsigned third) {
    (void)second;
    (void)third;

    if (Global<unsigned char>(NFS_LOCATION_ADDRESS(kLeaving)) != 0) {
        return;
    }
    if (Global<unsigned char>(NFS_LOCATION_ADDRESS(kBusy)) != 0) {
        return;
    }

    MessageDispatch dispatch{board};
    switch (message) {
        case 0x406415e3u:
            dispatch.OpenPersonalRankings();
            return;

        case 0x5073ef13u: {
            const int tab = board->field_30 - 1;
            board->field_35c = 0;
            board->field_30 = tab;
            if (tab < 0) {
                board->field_30 = 2;
            }
            dispatch.Relayout();
            return;
        }

        case 0xd9feec59u: {
            const int tab = board->field_30 + 1;
            board->field_35c = 0;
            board->field_30 = tab;
            if (tab >= 3) {
                board->field_30 = 0;
            }
            dispatch.Relayout();
            return;
        }

        case 0x6b7baa6fu:
            dispatch.RequestPageOrConfirm();
            return;

        case 0x72619778u:
            OnlineRankingBoard::MoveVisibleCursor(board, -1);
            return;

        case 0x911c0a4bu:
            OnlineRankingBoard::MoveVisibleCursor(board, 1);
            return;

        case 0x9120409eu:
            OnlineRankingBoard::AdvanceCursor(board, -1);
            return;

        case 0xb5971bf1u:
            OnlineRankingBoard::AdvanceCursor(board, 1);
            return;

        case 0x00ca4ce1u:
        case 0x911ab364u:
            dispatch.PostLeaveMessage();
            return;

        case 0x7eabca56u:
            dispatch.SelectGridCell(message, first);
            return;

        case 0x9803f6e2u:
            dispatch.TrackPointerDrags();
            return;

        case 0xc519bfc3u:
            dispatch.ToggleSortOrder();
            return;

        case 0xc519bfc4u:
            dispatch.SelectPositionRow();
            return;

        case 0xf1943ca3u:
            reinterpret_cast<::nfs::frontend::OptionRowPresentation*>(board)->BlankLeaderboardRows(1, 10);
            OnlineRankingBoard::RefreshSelection(board, 0u);
            return;

        case 0xe1fde1d1u:
            Global<unsigned char>(NFS_LOCATION_ADDRESS(kToMain)) = 1;
            ::nfs::frontend::ScreenPackageStack::SwitchAs<OpenFn>(
                Global<void*>(NFS_LOCATION_ADDRESS(kScreens)),
                reinterpret_cast<unsigned char*>(NFS_AT(rdata_0089B044)), nullptr, nullptr,
                0);
            return;

        default:
            return;
    }
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x005625c0, nfs::frontend::OnlineRankingBoard::HandleMessage);
NFS_DIAGNOSTIC_CODE(0x005625c0, nfs::frontend::OnlineRankingBoard::HandleMessage);
