#include "game/frontend/widgets/icon_panel_item.h"
#include "game/frontend/language/language_services.h"
#include "game/file/archives/stream_entry_requests.h"
#include "game/frontend/career/rap_sheet_main_detail.h"
#include "game/memory/runtime_memory.h"
#include "platform/runtime_cleanup.h"

namespace nfs::frontend {
using namespace rap_sheet_detail;
void* RapSheetMainScreen::Widget(unsigned key) {
    const char* const name = Package(this);
    if (name == nullptr) return nullptr;
    void* const owner = LookupName(Engine(), name);
    return owner != nullptr ? FindByMatcher(owner, Key(key)) : nullptr;
}
void* RapSheetMainScreen::SettledWidget(unsigned key) {
    void* const widget = Widget(key);
    return widget != nullptr && At<int>(widget, 0x18) == 1 ? widget : nullptr;
}
struct RapSheetMainScreen::Listener {
    RapSheetMainScreen* screen;
    unsigned key;
    unsigned tag;
    unsigned page;
    void* block = nullptr;
    bool credited = false;
};
void RapSheetMainScreen::ReleaseListener(void* payload) {
    auto& state = *static_cast<Listener*>(payload);
    if (!state.credited) return;
    state.credited = false;
    ::nfs::memory::runtime::Release(state.block);
}
void RapSheetMainScreen::ConstructListener(void* payload) {
    auto& state = *static_cast<Listener*>(payload);
    state.block = memory::runtime::Allocate(0x50);
    state.credited = true;
    if (state.block != nullptr) {
        static_cast<::nfs::frontend::IconPanelItem*>(state.block)->Initialize(state.key, reinterpret_cast<void*>(state.tag), nullptr);
        At<unsigned>(state.block, 0) = NFS_AT(rdata_0089C334);
        At<unsigned>(state.block, 0x4c) = state.page;
    }
    // Append takes over even a null result; its throw does not free this credit.
    state.credited = false;
    state.screen->menu.AppendOption(state.block);
}
void RapSheetMainScreen::AddListener(unsigned key, unsigned tag, unsigned page) {
    Listener state{this, key, tag, page};
    platform::RunWithRuntimeCleanup(ConstructListener, ReleaseListener, &state);
}
void RapSheetMainScreen::BindRivalWidgets() {
    auto& fields = Fields(this);
    fields.rivalWidget = SettledWidget(0xc1f62308u);
    fields.descriptionWidget = SettledWidget(0xf5a2a087u);
    void* const first = fields.rivalWidget;
    void* const second = fields.descriptionWidget;
    const unsigned index = RivalIndex();
    fields.rival.rivalIndex = index;
    fields.rival.portrait = first;
    fields.rival.description = second;
    fields.rival.extra = nullptr;
    MarkSubtree(first);
    MarkSubtree(fields.rival.description);
    MarkSubtree(fields.rival.extra);
    if (fields.rival.busy == 0) rival.LoadTextures();
}
void RapSheetMainScreen::TextureReadyCallback(void* screen) {
    static_cast<RapSheetMainScreen*>(screen)->TextureReady();
}
void RapSheetMainScreen::Prepare() {
    if (At<unsigned char>(Profile(), 0xb0) == 0x0f) {
        MarkSubtree(Widget(0x47b22fcau));
        MarkSubtree(Widget(0x72ad598cu));
    }
    AddListener(0xefc9662eu, 0x84e4a54cu, 0);
    AddListener(0xd807e9b3u, 0x216f1b81u, 1);
    AddListener(0x021a4b0cu, 0xe451941eu, 2);
    AddListener(0xe97e4e83u, 0x2d159737u, 4);
    const char* const package = Package(this);
    Global<unsigned>(NFS_AT(bss_0091CA38)) = 0;
    const int mode = ButtonByte_571e80(package);
    auto& fields = Fields(this);
    if (fields.menu.active != 0) {
        At<unsigned char>(this, 0x11c) = 0;
        fields.menu.selectionPending = 1;
        fields.menu.selectionRestored = 0;
        fields.menu.selectionWord = 0;
    }
    using SetMode = void NFS_THISCALL(void*, int);
    void* const table = At<void*>(&menu.scroller, 0);
    At<SetMode*>(table, 0x40)(&menu.scroller, mode);
    menu.Refresh();
    const unsigned title = fields.inRace != 0 ? 0x2e3919e9u : 0xcace5999u;
    ::nfs::frontend::language::SetObjectTextKey(const_cast<char*>(Package(this)), 0xb71b576du, title);
    BindRivalWidgets();
    MarkSubtree(Widget(0x7fe4020fu));
    const unsigned chosen = Choose_511570();
    fields.textureHash = chosen;
    void* const widget = SettledWidget(0x7fe4020fu);
    if (widget != nullptr && At<unsigned>(widget, 0x24) != chosen) {
        const unsigned flags = At<unsigned>(widget, 0x1c);
        At<unsigned>(widget, 0x24) = chosen;
        At<unsigned>(widget, 0x1c) = flags | 0x02400000u;
    }
    const unsigned hash = fields.textureHash;
    file::StreamEntryRequests::LoadTextures(&hash, 1, TextureReadyCallback, this, 0);
    RefreshRival();
}
void RapSheetMainScreen::TextureReady() {
    ClearSubtree(Widget(0x7fe4020fu));
}
}  // namespace nfs::frontend
