#include "game/memory/runtime_memory.h"
#include "game/frontend/screens/postracepursuitscreen.h"

#include "core/hook.h"
#include "game/race/infractions/infraction_tracker.h"


namespace nfs::frontend {

void PostRacePursuitScreen::AddInfraction(PostRacePursuitScreen* self,
                                         unsigned mask, unsigned name) {
    auto* const tracker = race::InfractionTracker::Current();
    const unsigned state = tracker->HasAny(mask) ? 1u : 0u;
    void* const storage = ::nfs::memory::runtime::Allocate(0x2c);
    void* datum = nullptr;
    if (storage != nullptr) datum = ConstructDatum(storage, 5, name, 0, 0, state);
    AppendDatum(&self->scroller, datum);
}

void NFS_THISCALL PostRacePursuitScreen::SetupInfractions(PostRacePursuitScreen* self) {
    // The first two masks are deliberately reversed: this is display order.
    AddInfraction(self, 0x02u, 0x4b0ff103u);
    AddInfraction(self, 0x01u, 0x8ec1a6ecu);
    AddInfraction(self, 0x04u, 0x370f331du);
    AddInfraction(self, 0x08u, 0x8462a784u);
    AddInfraction(self, 0x10u, 0xdff254bau);
    AddInfraction(self, 0x20u, 0x7dbd5b34u);
    AddInfraction(self, 0x40u, 0x2b1de2a9u);
    AddInfraction(self, 0x80u, 0xb0ef5c12u);
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x005a2050, nfs::frontend::PostRacePursuitScreen::SetupInfractions);
NFS_DIAGNOSTIC_CODE(0x005a2050, nfs::frontend::PostRacePursuitScreen::SetupInfractions);
