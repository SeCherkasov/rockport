#include "game/runtime/flow/manager.h"
#include "game/race/status/race_publication.h"
#include "game/containers/intrusive_list_disposal.h"
#include "game/frontend/language/language_services.h"
#include "game/frontend/screens/postracepursuitscreen.h"

#include "core/hook.h"
#include "game/race/parameters/race_parameters.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {
bool VersionMatches_56dc00();
}

namespace nfs::frontend {
namespace {
template<class T> T Read(void* base, unsigned offset) {
    return *reinterpret_cast<volatile T*>(static_cast<unsigned char*>(base) + offset);
}
void* CurrentSession() {
    return *reinterpret_cast<void* volatile*>(::nfs::race::PublishedRaceStatus::Address());
}
bool HasAdditionalMilestones() {
    void* const session = CurrentSession();
    if (session == nullptr) return false;
    const auto* const parameters = static_cast<const race::RaceParameters*>(
        Read<void*>(session, 0x1968));
    if (parameters == nullptr || parameters->ReadFlag(0x2b1f54f6u, 7u) == 0) return false;
    return !VersionMatches_56dc00();
}
}

void NFS_THISCALL PostRacePursuitScreen::RefreshContent(PostRacePursuitScreen* self) {
    auto* const fields = static_cast<volatile PostRacePursuitScreen*>(self);
    reinterpret_cast<::nfs::containers::IntrusiveObjectList*>(&self->scroller.data)->Clear();
    fields->scroller.selected = nullptr;
    fields->scroller.firstVisible = 0;
    const unsigned page = fields->page;
    if (page == 1u) {
        ::nfs::frontend::language::SetObjectTextKey(const_cast<char*>(fields->base.packageName), 0x2d691760u, 0xfb415e78u);
        if (*reinterpret_cast<volatile unsigned*>(NFS_AT(publishedGameFlow, 0x20)) == 3u) {
            ::nfs::frontend::language::SetObjectTextKey(const_cast<char*>(fields->base.packageName), fields->titleHash, 0x7448870bu);
            SetupInfractions(self);
        } else {
            ::nfs::frontend::language::SetObjectTextKey(const_cast<char*>(fields->base.packageName), fields->titleHash, 0x74413352u);
            if (HasAdditionalMilestones()) {
                ::nfs::frontend::language::SetObjectTextKey(const_cast<char*>(fields->base.packageName), fields->titleHash, 0x9145a5f2u);
            }
            SetupInfractions(self);
        }
    } else if (page == 2u) {
        ::nfs::frontend::language::SetObjectTextKey(const_cast<char*>(fields->base.packageName), 0x2d691760u, 0x578b767bu);
        if (HasAdditionalMilestones()) {
            ::nfs::frontend::language::SetObjectTextKey(const_cast<char*>(fields->base.packageName), 0x2d691760u, 0x334fa7fbu);
        }
        ::nfs::frontend::language::SetObjectTextKey(const_cast<char*>(fields->base.packageName), fields->titleHash, 0x7448870bu);
        SetupMilestones(self);
    } else {
        ::nfs::frontend::language::SetObjectTextKey(const_cast<char*>(fields->base.packageName), 0x2d691760u, 0xfea872d4u);
        ::nfs::frontend::language::SetObjectTextKey(const_cast<char*>(fields->base.packageName), fields->titleHash, 0xaeaeb62fu);
        SetupPursuit(self);
    }
    self->scroller.ScrollToIndex(0);
    self->scroller.Refresh();
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x005a7910, nfs::frontend::PostRacePursuitScreen::RefreshContent);
NFS_DIAGNOSTIC_CODE(0x005a7910, nfs::frontend::PostRacePursuitScreen::RefreshContent);
