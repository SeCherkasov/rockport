#include "game/frontend/widgets/option_rows.h"

namespace nfs::frontend {
void SelectEntryByKey(void*, const void*, char);

void OptionRow::SelectScript(unsigned key) {
    auto* fields = static_cast<volatile OptionRow*>(this);
    auto holderOf = [](OptionRowLink* link) {
        return link != nullptr
            ? reinterpret_cast<OptionWidgetHolder*>(reinterpret_cast<unsigned>(link) - 4u)
            : nullptr;
    };
    OptionWidgetHolder* const end = holderOf(&widgets);
    OptionWidgetHolder* holder = holderOf(fields->widgets.next);
    const void* const script = reinterpret_cast<const void*>(key);
    while (holder != end) {
        if (holder != nullptr) {
            void* widget = static_cast<volatile OptionWidgetHolder*>(holder)->widget;
            if (widget != nullptr) SelectEntryByKey(widget, script, 1);
        }
        // Even a null holder continues through the physical link at address4.
        auto* link = reinterpret_cast<volatile OptionRowLink*>(
            reinterpret_cast<unsigned>(holder) + 4u);
        holder = holderOf(link->next);
    }
    void* mouse = fields->mouseWidget;
    if (mouse != nullptr) SelectEntryByKey(mouse, script, 1);
}
}  // namespace nfs::frontend
