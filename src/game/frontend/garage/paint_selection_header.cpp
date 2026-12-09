#include "core/original_data/shared/text_tokens.h"
#include "core/original_data/shared/shared_numeric_constants.h"
#include "game/time/published_clock_ticks.h"
#include "game/frontend/language/package_text.h"
#include "game/frontend/language/language_services.h"
#include "game/frontend/garage/carcustomizemanager.h"
#include "game/frontend/garage/paint_selection_detail.h"
#include "game/frontend/garage/selection_timing.h"

namespace nfs::frontend {
void PaintSelectionScreen::PublishPartTitle() {
    if (At<void*>(SelectedRow(this),0xc)!=nullptr) {
        void* const part=At<void*>(SelectedRow(this),0xc);
        void* const package=Package(this);
        const char* const name=CodeAt<const char* NFS_THISCALL(void*)>(0x00739850u)(part);
        FormatPackageText(package,0x5e7b09c9u,reinterpret_cast<const char*>(NFS_AT(singleStringFormat)),name);
    } else {
        const unsigned name=At<unsigned>(View(this)->parts.menu.field_38,0x2c);
        ::nfs::frontend::language::SetObjectTextKey(Package(this),0x5e7b09c9u,name);
    }
    const unsigned group=View(this)->namedPalette!=0 ? 0x41f0a3a5u : 0x436a98e9u;
    ::nfs::frontend::language::SetObjectTextKey(Package(this),0x889bacb6u,group);
}
void PaintSelectionScreen::PublishPreviewWhenDue() {
    const unsigned previous=View(this)->parts.closeTick;
    const unsigned current=Global<unsigned>(NFS_AT(publishedWallClockTicks));
    const auto seconds=SelectionElapsed(current,previous,Global<float>(NFS_AT(sharedQuarterMillisecond)));
    if (seconds>static_cast<long double>(Global<float>(NFS_AT(sharedFloat0p3)))) {
        void* const part=At<void*>(SelectedRow(this),0xc);
        const unsigned slot=sweep51::Slot_7a7030(this);
        static_cast<CarCustomizeManager*>(Menu())->PublishPart(slot, part);
    } else View(this)->parts.closePending=1;
}
void PaintSelectionScreen::RefreshHeader() {
    parts.Rebuild();
    PublishPartTitle();
    PublishPreviewWhenDue();
}
} // namespace nfs::frontend
