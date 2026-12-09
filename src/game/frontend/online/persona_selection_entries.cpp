#include "game/frontend/online/persona_selection_screen.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::frontend::persona_selection_entries {
PersonaSelectionScreen* NFS_THISCALL Initialize(PersonaSelectionScreen* self, void* setup) {
    return self->Initialize(setup);
}
void NFS_THISCALL Destroy(PersonaSelectionScreen* self) { self->Destroy(); }
__attribute__((noipa)) PersonaSelectionScreen* NFS_THISCALL Delete(PersonaSelectionScreen* self, unsigned flags) {
    return self->Delete(flags);
}
__attribute__((noipa)) PersonaSelectionScreen* Create(void* setup) {
    return PersonaSelectionScreen::Create(setup);
}
void NFS_THISCALL Build(PersonaSelectionScreen* self) { self->BuildPersonaRows(); }
__attribute__((noipa)) void NFS_THISCALL Notify(PersonaSelectionScreen* self, unsigned message,
                                             unsigned first, unsigned second, unsigned third) {
    self->HandleMessage(message, first, second, third);
}
}
#define PERSONA_SELECTION_ENTRY(address, name) \
    NFS_BIND_CODE(address, nfs::frontend::persona_selection_entries::name); \
    NFS_DIAGNOSTIC_CODE(address, nfs::frontend::persona_selection_entries::name)
PERSONA_SELECTION_ENTRY(0x00549af0, Initialize);
PERSONA_SELECTION_ENTRY(0x00549b80, Delete);
PERSONA_SELECTION_ENTRY(0x00534170, Destroy);
PERSONA_SELECTION_ENTRY(0x00549ba0, Notify);
PERSONA_SELECTION_ENTRY(0x00534260, Build);
PERSONA_SELECTION_ENTRY(0x005540d0, Create);
#undef PERSONA_SELECTION_ENTRY
