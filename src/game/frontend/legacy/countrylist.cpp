#include "core/hook.h"
#include "core/original.h"
#include "game/frontend/screens/country_selection_screen.h"

namespace nfs::frontend {
void NFS_THISCALL BuildCountryRows_5347f0(void* self) {
    static_cast<CountrySelectionScreen*>(self)->BuildCountries();
}
void NFS_THISCALL DispatchCountryMessage_534920(void* self, unsigned message,
                                                int, int, int) {
    static_cast<CountrySelectionScreen*>(self)->HandleMessage(message);
}
}  // namespace nfs::frontend

NFS_BIND_CODE(0x005347f0, nfs::frontend::BuildCountryRows_5347f0);
NFS_DIAGNOSTIC_CODE(0x005347f0, nfs::frontend::BuildCountryRows_5347f0);
NFS_BIND_CODE(0x00534920, nfs::frontend::DispatchCountryMessage_534920);
NFS_DIAGNOSTIC_CODE(0x00534920, nfs::frontend::DispatchCountryMessage_534920);
