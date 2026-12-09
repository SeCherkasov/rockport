#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/frontend/packages/fepackage.h"
#include "core/hook.h"
#include "game/frontend/screens/screen_stack.h"
#include "game/containers/intrusive_list_disposal.h"
#include "game/frontend/widgets/feobject.h"
#include "game/memory/runtime_memory.h"
#include "game/frontend/widgets/option_rows.h"

#include "core/opaque.h"
#include "game/frontend/engine/fengine.h"
#include "game/frontend/packages/package_manager.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::str {
int FormatIgnoringSize(char*, int, const char*, ...);
unsigned HashUpperUnsigned(const char*);
}
namespace nfs::frontend {
namespace {
using Entry = void* NFS_THISCALL(void*, const void*);

// This common row prefix stores the base dispatch table before destroying widgets.
template <unsigned TableOffset>
OptionRow* NFS_THISCALL DeleteWidgetRow(OptionRow* row, unsigned flags) {
    static_cast<volatile OptionRow*>(row)->table = NFS_AT(rdata_0089D344, TableOffset);
    reinterpret_cast<containers::IntrusiveObjectList*>(&row->widgets)->Clear();
    if ((flags & 1u) != 0) memory::runtime::Release(row);
    return row;
}
}  // namespace

void* CurrentOptionScreenStack() {
    return *reinterpret_cast<void* volatile*>(NFS_AT(publishedFrontendController));
}

OptionRow* OptionRow::Allocate() {
    auto* row = static_cast<OptionRow*>(memory::runtime::Allocate(sizeof(OptionRow)));
    if (row != nullptr) {
        volatile OptionRow* fields = row;
        fields->table = NFS_AT(rdata_0089D344, 4);
        fields->widgets.next = &row->widgets;
        fields->widgets.previous = &row->widgets;
        fields->mouseWidget = nullptr;
        fields->unk_24 = 0;
        fields->unk_20 = 0;
        fields->unk_1c = 0;
        fields->unk_18 = 0;
        fields->enabled = 1;
    }
    // Native callers continue with the null row; do not infer it cannot occur.
    return Opaque(row);
}

void OptionRow::AppendWidget(OptionRow* row, void* widget, bool previousFirst) {
    auto* holder = static_cast<OptionWidgetHolder*>(memory::runtime::Allocate(sizeof(OptionWidgetHolder)));
    OptionRowLink* link = nullptr;
    if (holder != nullptr) {
        volatile OptionWidgetHolder* fields = holder;
        fields->table = NFS_AT(rdata_0089C2BC);
        fields->widget = widget;
        link = &holder->link;
    }
    link = Opaque(link);
    row = Opaque(row);
    OptionRowLink* head = &row->widgets;
    OptionRowLink* tail = static_cast<volatile OptionRow*>(row)->widgets.previous;
    static_cast<volatile OptionRowLink*>(tail)->next = link;
    static_cast<volatile OptionRowLink*>(head)->previous = link;
    if (previousFirst) {
        static_cast<volatile OptionRowLink*>(link)->previous = tail;
        static_cast<volatile OptionRowLink*>(link)->next = head;
    } else {
        static_cast<volatile OptionRowLink*>(link)->next = head;
        static_cast<volatile OptionRowLink*>(link)->previous = tail;
    }
}

const char* OptionRows::PackageName() const {
    return static_cast<volatile BaseScreen*>(screen_)->packageName;
}

void* OptionRows::OwnerOfName(const char* name) {
    if (name == nullptr) return nullptr;
    auto* stack = static_cast<FEngine* volatile*>(CurrentOptionScreenStack());
    const char* walk = name;
    while (*walk != '\0') {
        ++walk;
        asm("" : "+r"(walk));
    }
    if (walk == name) return nullptr;
    if (*reinterpret_cast<volatile int*>(NFS_AT(bss_0091D218)) > 0) {
        return FEPackageManager::Current()->FindPackage(name);
    }
    void* found = (*stack)->activePackages.FindByName(name);
    return found != nullptr ? found : (*stack)->FindIdlePackage(name);
}

void* OptionRows::FindNumberedWidget(const char* format, int number, unsigned bufferSize) {
    char name[0x24];
    str::FormatIgnoringSize(name, static_cast<int>(bufferSize), format, number);
    const char* screen = PackageName();
    unsigned key = str::HashUpperUnsigned(name);
    void* owner = bufferSize == 0x24 ? OwnerOfName(screen) :
        (screen != nullptr ? ScreenPackageStack::FindCurrentPackage(screen) : nullptr);
    if (owner == nullptr) return nullptr;
    return static_cast<FEPackage*>(owner)->FindObjectByHash(key);
}

void OptionRows::SelectAndClear(unsigned widgetKey) {
    const char* screen = PackageName();
    if (screen == nullptr) return;
    void* owner = ScreenPackageStack::FindCurrentPackage(screen);
    if (owner == nullptr) return;
    void* widget = static_cast<FEPackage*>(owner)->FindObjectByHash(widgetKey);
    if (widget == nullptr) return;
    auto* entry = static_cast<OptionWidgetEntry*>(static_cast<::nfs::frontend::FEObject*>(widget)->FindScript(reinterpret_cast<const void*>(0x16a259u)));
    if (entry == nullptr) return;
    static_cast<::nfs::frontend::FEObject*>(widget)->MakeScriptCurrent(entry, 0);
    static_cast<volatile OptionWidgetEntry*>(entry)->elapsed = 0;
}
void* OptionRows::MatchInlineWidget(const char* package, unsigned key) {
    void* owner = OwnerOfName(package);
    return owner != nullptr ? static_cast<FEPackage*>(owner)->FindObjectByHash(key) : nullptr;
}
void* OptionRows::FindInlineWidget(unsigned key) {
    return MatchInlineWidget(PackageName(), key);
}
void* OptionRows::FindInlineNumberedWidget(const char* format, unsigned number, unsigned bufferSize) {
    char text[0x24];
    str::FormatIgnoringSize(text, bufferSize, format, number);
    const char* package = PackageName();
    unsigned key = str::HashUpperUnsigned(text);
    return MatchInlineWidget(package, key);
}
void* OptionRows::FindCalledWidget(unsigned key) {
    const char* package = PackageName();
    if (package == nullptr) return nullptr;
    void* owner = ScreenPackageStack::FindCurrentPackage(package);
    return owner != nullptr ? static_cast<FEPackage*>(owner)->FindObjectByHash(key) : nullptr;
}
}  // namespace nfs::frontend

NFS_BIND_CODE(0x0052c3d0, nfs::frontend::DeleteWidgetRow<0u>);
NFS_DIAGNOSTIC_CODE(0x0052c3d0, nfs::frontend::DeleteWidgetRow<0u>);
NFS_BIND_CODE(0x0052c430, nfs::frontend::DeleteWidgetRow<4u>);
NFS_DIAGNOSTIC_CODE(0x0052c430, nfs::frontend::DeleteWidgetRow<4u>);
NFS_BIND_CODE(0x00533b10, nfs::frontend::DeleteWidgetRow<0u>);
NFS_DIAGNOSTIC_CODE(0x00533b10, nfs::frontend::DeleteWidgetRow<0u>);
NFS_BIND_CODE(0x00534570, nfs::frontend::DeleteWidgetRow<0u>);
NFS_DIAGNOSTIC_CODE(0x00534570, nfs::frontend::DeleteWidgetRow<0u>);
NFS_BIND_CODE(0x00535cf0, nfs::frontend::DeleteWidgetRow<0u>);
NFS_DIAGNOSTIC_CODE(0x00535cf0, nfs::frontend::DeleteWidgetRow<0u>);
NFS_BIND_CODE(0x005378d0, nfs::frontend::DeleteWidgetRow<0u>);
NFS_DIAGNOSTIC_CODE(0x005378d0, nfs::frontend::DeleteWidgetRow<0u>);
NFS_BIND_CODE(0x0053aa50, nfs::frontend::DeleteWidgetRow<0u>);
NFS_DIAGNOSTIC_CODE(0x0053aa50, nfs::frontend::DeleteWidgetRow<0u>);
NFS_BIND_CODE(0x0053e1b0, nfs::frontend::DeleteWidgetRow<4u>);
NFS_DIAGNOSTIC_CODE(0x0053e1b0, nfs::frontend::DeleteWidgetRow<4u>);
NFS_BIND_CODE(0x0053e1e0, nfs::frontend::DeleteWidgetRow<0u>);
NFS_DIAGNOSTIC_CODE(0x0053e1e0, nfs::frontend::DeleteWidgetRow<0u>);
NFS_BIND_CODE(0x0053f530, nfs::frontend::DeleteWidgetRow<0u>);
NFS_DIAGNOSTIC_CODE(0x0053f530, nfs::frontend::DeleteWidgetRow<0u>);
NFS_BIND_CODE(0x005405c0, nfs::frontend::DeleteWidgetRow<0u>);
NFS_DIAGNOSTIC_CODE(0x005405c0, nfs::frontend::DeleteWidgetRow<0u>);
NFS_BIND_CODE(0x00543770, nfs::frontend::DeleteWidgetRow<0u>);
NFS_DIAGNOSTIC_CODE(0x00543770, nfs::frontend::DeleteWidgetRow<0u>);
NFS_BIND_CODE(0x00546490, nfs::frontend::DeleteWidgetRow<0u>);
NFS_DIAGNOSTIC_CODE(0x00546490, nfs::frontend::DeleteWidgetRow<0u>);
NFS_BIND_CODE(0x005464c0, nfs::frontend::DeleteWidgetRow<4u>);
NFS_DIAGNOSTIC_CODE(0x005464c0, nfs::frontend::DeleteWidgetRow<4u>);
NFS_BIND_CODE(0x0054e530, nfs::frontend::DeleteWidgetRow<0u>);
NFS_DIAGNOSTIC_CODE(0x0054e530, nfs::frontend::DeleteWidgetRow<0u>);
