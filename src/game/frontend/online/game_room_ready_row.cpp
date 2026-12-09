#include "game/frontend/online/game_room_members_detail.h"
#include "game/frontend/widgets/feobject.h"
#include "game/memory/runtime_memory.h"
#include "core/hook.h"
#include "core/opaque.h"

namespace nfs::frontend {
void* NFS_THISCALL PushEntry_5868e0(void* list, void* datum);
void NFS_THISCALL Unmark_5a5790(void* list, void* datum);
void* NFS_THISCALL LookupName(void* registry, const char* name);
void* NFS_THISCALL FindByMatcher(void* owner, const void* key);
}
namespace nfs::str {
int FormatIgnoringSize(char* destination, int bound, const char* format, ...);
unsigned HashFormatted(const char* format, ...);
}

namespace nfs::frontend::game_room_members {
MemberRow* CreateMemberRow() {
    auto* const row = static_cast<MemberRow*>(memory::runtime::Allocate(sizeof(MemberRow)));
    if (row == nullptr)
        return Opaque<MemberRow*>(nullptr);
    auto* const fields = static_cast<volatile MemberRow*>(row);
    fields->next = &row->next;
    fields->previous = &row->next;
    fields->enabled = 1;
    fields->table = NFS_AT_INT(rdata_0089DD1C, 0x10);
    fields->firstPeerValue = 0;
    fields->secondPeerValue = 0;
    fields->thirdPeerValue = 0;
    fields->fourthPeerValue = 0;
    fields->selected = 0;
    fields->forcedReady = 0;
    fields->latency = -1;
    fields->peerDataReady = 0;
    fields->name[0] = 0;
    return row;
}
} // namespace nfs::frontend::game_room_members

namespace nfs::frontend {
namespace {
using namespace game_room_members;
using AppendCaption = void NFS_THISCALL(void* row, const char* format, unsigned value);

void AppendEmptyMemberRow(OnlineGameRoomScreen* screen) {
    MemberRow* const row = CreateMemberRow();
    const char* const empty = EmptyText();
    CodeAt<AppendCaption>(0x0051dcf0u)(row, empty, 0u);
    // The native refusal path still passes null+0x2a onward; no new recovery policy.
    char* const name = reinterpret_cast<char*>(reinterpret_cast<unsigned>(row) + 0x2au);
    str::FormatIgnoringSize(name, 16, empty);
    void* const list = &screen->rows;
    PushEntry_5868e0(list, row);
    Unmark_5a5790(list, row);
}

// The first three widgets use the caller's original index word as hash/script
// scratch. Both providers can publish a replacement into that same public cell.
void ResetBorrowedReadyWidget(OnlineGameRoomScreen* screen, volatile unsigned* scratch,
                              const char* format, unsigned number, unsigned scriptKey) {
    const char* const package = static_cast<volatile OnlineGameRoomScreen*>(screen)->base.packageName;
    const unsigned hash = str::HashFormatted(format, number);
    *scratch = hash;
    if (package == nullptr)
        return;
    void* const owner = LookupName(MessageHub(), package);
    if (owner == nullptr)
        return;
    const unsigned freshHash = *scratch;
    auto* const widget = static_cast<FEObject*>(
        FindByMatcher(owner, reinterpret_cast<const void*>(freshHash)));
    if (widget == nullptr)
        return;
    void* const script = widget->FindScript(reinterpret_cast<const void*>(scriptKey));
    *scratch = reinterpret_cast<unsigned>(script);
    if (script == nullptr)
        return;
    widget->MakeScriptCurrent(script, 0);
    void* const freshScript = reinterpret_cast<void*>(*scratch);
    At<unsigned>(freshScript, 0x10) = 0;
}

// The final widget holds its hash and script instead of overwriting original S4.
void ResetHeldReadyWidget(OnlineGameRoomScreen* screen, const char* format,
                          unsigned number, unsigned scriptKey) {
    const char* const package = static_cast<volatile OnlineGameRoomScreen*>(screen)->base.packageName;
    const unsigned hash = str::HashFormatted(format, number);
    if (package == nullptr)
        return;
    void* const owner = LookupName(MessageHub(), package);
    if (owner == nullptr)
        return;
    auto* const widget = static_cast<FEObject*>(
        FindByMatcher(owner, reinterpret_cast<const void*>(hash)));
    if (widget == nullptr)
        return;
    void* const script = widget->FindScript(reinterpret_cast<const void*>(scriptKey));
    if (script == nullptr)
        return;
    widget->MakeScriptCurrent(script, 0);
    At<unsigned>(script, 0x10) = 0;
}
} // namespace

extern "C" void __attribute__((noipa, force_align_arg_pointer))
OnlineGameRoomAppendReadyRow(OnlineGameRoomScreen* screen, volatile unsigned* indexCell) {
    AppendEmptyMemberRow(screen);
    // Row allocation, caption and list callbacks precede the native index read.
    const unsigned number = *indexCell + 1u;
    ResetBorrowedReadyWidget(screen, indexCell,
        reinterpret_cast<const char*>(NFS_AT_INT(rdata_0089DD6C)), number, 0x0016a259u);
    ResetBorrowedReadyWidget(screen, indexCell,
        reinterpret_cast<const char*>(NFS_AT_INT(rdata_0089DD60)), number, 0x0016a259u);
    ResetBorrowedReadyWidget(screen, indexCell,
        reinterpret_cast<const char*>(NFS_AT_INT(rdata_0089DD50)), number, 0x7ab5521au);
    ResetHeldReadyWidget(screen,
        reinterpret_cast<const char*>(NFS_AT_INT(rdata_0089DD40)), number, 0x0016a259u);
}

// Thiscall1 public boundary: borrow original S4, with no private saved-home copy.
__attribute__((naked)) void NFS_THISCALL
OnlineGameRoomScreen::AppendReadyRow(OnlineGameRoomScreen*, int) {
    asm volatile(
        "leal 4(%%esp), %%eax\n\t"
        "pushl %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "pushl %%ecx\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "call %P0\n\t"
        "addl $8, %%esp\n\t"
        ".cfi_adjust_cfa_offset -8\n\t"
        "ret $4\n\t"
        : : "i"(&OnlineGameRoomAppendReadyRow) : "memory");
}
} // namespace nfs::frontend
NFS_BIND_CODE(0x00537d60, nfs::frontend::OnlineGameRoomScreen::AppendReadyRow);
NFS_DIAGNOSTIC_CODE(0x00537d60, nfs::frontend::OnlineGameRoomScreen::AppendReadyRow);
