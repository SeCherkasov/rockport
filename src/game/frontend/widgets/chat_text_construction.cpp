#include "game/frontend/packages/fepackage.h"
#include "game/frontend/widgets/fe_scroll_bar.h"
#include "game/frontend/screens/screen_stack.h"
#include "game/frontend/widgets/chat_text_scroller.h"
#include "core/hook.h"
#include "game/frontend/widgets/festring.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::str {
unsigned HashUpperUnsigned(const char* text);
}

namespace nfs::frontend {
namespace {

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

using HashFn = unsigned(const char* text);
using FindKeyedFn = void*(void* value);

void* Widget(void* named, unsigned key) {
    if (named == nullptr) {
        return nullptr;
    }
    void* const node = ScreenPackageStack::FindCurrentPackage(static_cast<const char*>(named));
    if (node == nullptr) {
        return nullptr;
    }
    return static_cast<FEPackage*>(node)->FindObjectByHash(key);
}

}  // namespace

__attribute__((noipa, force_align_arg_pointer))
void* ChatTextScroller::ResolveChatWidgets(const char* packageName) {
    // The original package word is held across all lookups and the slider call.
    void* const named = const_cast<char*>(packageName);
    const unsigned first =
        ::nfs::Named<HashFn>(&::nfs::str::HashUpperUnsigned)(Text(NFS_AT(rdata_0089DDCC)));
    forwardSelection = Widget(named, first);

    const unsigned second =
        ::nfs::Named<HashFn>(&::nfs::str::HashUpperUnsigned)(Text(NFS_AT(rdata_0089DDB4)));
    backSelection = Widget(named, second);

    reinterpret_cast<::nfs::frontend::FEScrollBar*>(unk_08)->Initialize(
        named, Text(NFS_AT(rdata_0089DDA4)), 1, 0, 0);

    void* bar = Widget(named, 0x4162454cu);
    if (bar != nullptr && At<int>(bar, 0x18) != 2) {
        bar = nullptr;
    }
    // The next stage deliberately dereferences the resolved word unchecked.
    bar = ::nfs::Opaque(bar);
    textWidget = bar;
    return bar;
}

__attribute__((noipa, force_align_arg_pointer))
void ChatTextScroller::InitializeTextWidget(void* widget) {
    font = ::nfs::CodeAt<FindKeyedFn>(0x00585b50u)(At<void*>(widget, 0x24));

    // FindKeyed can replace textWidget, so load it after that callback.
    void* const settled = textWidget;
    textFlags = 0u;
    lineWidthBits = At<unsigned>(settled, 0x74);
    lineOffset = 2;
    totalLines = 0;
    text[0] = 0;
    At<unsigned>(settled, 0x1c) |= 0x200u;

    void* const again = textWidget;
    textFlags = At<unsigned>(again, 0x1c);
    ::nfs::frontend::FEString::Format(
        again, reinterpret_cast<const void*>(NFS_AT(sharedZeroSentinel)));
}

// 0x00539810: thiscall1/RET4, full self pointer reply. The caller embeds this
// owner at +0xE4; construction only initializes the fields written originally.
__attribute__((noipa, force_align_arg_pointer))
ChatTextScroller* NFS_THISCALL ChatTextScroller::Construct(
    ChatTextScroller* self, const char* packageName) {
    void* const widget = self->ResolveChatWidgets(packageName);
    self->InitializeTextWidget(widget);
    Reflow(self);
    return self;
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x00539810, nfs::frontend::ChatTextScroller::Construct);
NFS_DIAGNOSTIC_CODE(0x00539810, nfs::frontend::ChatTextScroller::Construct);
