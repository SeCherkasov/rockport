#include "game/frontend/screens/screen_stack.h"
#include "game/frontend/packages/fepackage.h"
#include "game/frontend/screens/edit_game_details.h"

#include "core/fill.h"
#include "game/frontend/widgets/feobject.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {
void NFS_THISCALL ApplySettings_513980(void*);
}
namespace nfs::str {
unsigned HashUpperUnsigned(const char*);
int FormatIgnoringSize(char*, int, const char*, ...);
}

namespace nfs::frontend {
namespace {
constexpr unsigned kSelected = 0x249db7b7u;
constexpr unsigned kReleased = 0x7ab5521au;
}

void EditGameDetails::CloseAndAnnounce() {
    ::nfs::frontend::ScreenPackageStack::Pop(CurrentOptionScreenStack(), 1);
    // The destination is read after PopScreens, which can replace it.
    void* destination = *reinterpret_cast<void* volatile*>(NFS_AT(data_008F32B0));
    ::nfs::frontend::FEPackage::SelectCurrentObjectScript(
        static_cast<const char*>(destination), 0x5d974277u, 0x001ca7c0u, 1);
}

void EditGameDetails::SelectMousePosition(void* widget) {
    unsigned code = static_cast<volatile FEObject*>(widget)->field_10;
    const int index = TakeMouseArrow(code);
    if (index < 0 || index >= 10) return;
    OptionRow* previous = static_cast<volatile EditGameDetails*>(this)->options.selectedRow;
    if (previous != nullptr) previous->SelectScript(kReleased);
    options.SelectIndex(index);
    PublishPositionSelection();
}

void EditGameDetails::HandleMessage(unsigned message, void* widget) {
    switch (message) {
        case 0x35f8620bu:
            options.ScriptSelected(kSelected);
            break;
        case 0x0c407210u:
        case 0x406415e3u:
            ApplySettings_513980(this);
            CloseAndAnnounce();
            break;
        case 0x911ab364u:
            CloseAndAnnounce();
            break;
        case 0x72619778u:
            options.Previous();
            PublishPositionSelection();
            break;
        case 0x911c0a4bu:
            options.Next();
            PublishPositionSelection();
            break;
        case 0x9120409eu: {
            int forward = 0;
            StepSelectedOption(forward);
            break;
        }
        case 0xb5971bf1u: {
            int forward = 1;
            StepSelectedOption(forward);
            break;
        }
        case 0x7eabca56u:
            SelectMousePosition(widget);
            break;
    }
}

void EditGameDetails::PublishPositionSelection() {
    char name[0x20];
    ZeroWordsBlock(name, 8);
    auto* fields = static_cast<volatile EditGameDetails*>(this);
    OptionRow* selected = fields->options.selectedRow;
    if (selected != nullptr) selected->SelectScript(kSelected);
    // The selected datum is read after its row's script callback.
    const unsigned ordinal = options.IndexOfDatum(fields->options.selectedDatum);
    str::FormatIgnoringSize(name, 0x20, reinterpret_cast<const char*>(NFS_AT(rdata_0089C32C)), ordinal);
    const char* const package = fields->base.packageName;
    const unsigned key = str::HashUpperUnsigned(name);
    auto* group = static_cast<FEObject*>(FindPackageWidget(package, 0xa808e057u));
    if (group != nullptr) {
        void* script = group->FindScript(reinterpret_cast<const void*>(key));
        if (script != nullptr) {
            group->MakeScriptCurrent(script, 0);
            static_cast<volatile OptionWidgetEntry*>(script)->elapsed = 0;
        }
    }
    options.Relayout();
}
}  // namespace nfs::frontend
