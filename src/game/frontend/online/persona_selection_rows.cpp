#include "game/frontend/language/language_services.h"
#include "game/memory/runtime_memory.h"
#include "game/frontend/online/persona_selection_detail.h"
#include "platform/runtime_cleanup.h"

namespace nfs::frontend {
using namespace persona_detail;
struct PersonaSelectionScreen::RowConstruction {
    bool existing;
    const char* name;
    void* result = nullptr;
    volatile bool armed = false;
};
void PersonaSelectionScreen::ConstructRow(void* payload) {
    auto& state = *static_cast<RowConstruction*>(payload);
    state.result = memory::runtime::Allocate(0x190);
    state.armed = true;
    if (state.result != nullptr)
        state.result = sweep52::Construct_520430(
            state.result, state.existing ? 1 : 0, Pointer(1), state.name, 2);
    state.armed = false;
}
void PersonaSelectionScreen::ReleaseRow(void* payload) {
    auto& state = *static_cast<RowConstruction*>(payload);
    if (state.armed) {
        state.armed = false;
        ::nfs::memory::runtime::Release(state.result);
    }
}
unsigned PersonaSelectionScreen::AppendPersona(bool existing, const char* name) {
    RowConstruction state{existing, name};
    platform::RunWithRuntimeCleanup(ConstructRow, ReleaseRow, &state);
    return AttachSample(this, state.result);
}
void PersonaSelectionScreen::BuildPersonaRows() {
    auto* const directory = PersonaDirectory::Borrow(net::OnceObject_794790());
    for (unsigned index = 0; index < 4; ++index) {
        const char* const name = directory->names[index];
        if (str::Length(name) != 0) {
            AppendPersona(true, name);
            break;
        }
        if (index != 0 || View(this)->naming != 0) continue;
        const unsigned rowIndex = AppendPersona(false, nullptr);
        const char* const caption = Text(FindOrFallback(0x72bb728e));
        void* const row = ItemAt_588280(this, rowIndex);
        shape18::CopyNameInto<0xe8, 0x9b>(row, caption);
    }
    menu.SetInitialOption(0);
    const unsigned caption = View(this)->naming != 0 ? 0x50eac1e3u : 0x5dc29751u;
    ::nfs::frontend::language::SetObjectTextKey(const_cast<char*>(Package(this)), 0x03c458c1, caption);
}
}  // namespace nfs::frontend
