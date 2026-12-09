#include "game/frontend/language/package_text.h"
#include "game/memory/runtime_memory.h"
#include "game/frontend/online/online_email_detail.h"
#include "platform/runtime_cleanup.h"

namespace nfs::frontend {
using namespace online_email_detail;
namespace {
// The option inherits the accepted 0x589600 input widget; this owner supplies
// its 50-character limit, input mode, source and derived table only.
struct __attribute__((may_alias)) EmailOption {
    unsigned table;
    unsigned char unk_04[0x180];
    unsigned limit;
    unsigned inputMode;
};
static_assert(sizeof(EmailOption) == 0x18c);
static_assert(offsetof(EmailOption, limit) == 0x184);
struct InputConstruction {
    const char* source;
    EmailOption* option = nullptr;
    volatile bool armed = false;
    static void Construct(void* payload) {
        auto& state = *static_cast<InputConstruction*>(payload);
        state.option = static_cast<EmailOption*>(memory::runtime::Allocate(0x18c));
        state.armed = true;
        if (state.option != nullptr) {
            ConstructHudPanel_589600(state.option, Pointer(0x32), state.source, Pointer(4), 1);
            static_cast<volatile EmailOption*>(state.option)->table = NFS_AT(rdata_0089C5F4);
        }
        state.armed = false;
    }
    static void Release(void* payload) {
        auto& state = *static_cast<InputConstruction*>(payload);
        if (state.armed) {
            state.armed = false;
            ::nfs::memory::runtime::Release(state.option);
        }
    }
};
}
void OnlineEmailEntryScreen::BuildInput() {
    // Native 534DF7 holds the source through allocation and construction.
    InputConstruction state{Input()->email};
    platform::RunWithRuntimeCleanup(InputConstruction::Construct, InputConstruction::Release, &state);
    AttachSample(&menu, state.option);
    menu.SetInitialOption(1);
    const char* const package = Package(this);
    const char* const help = Text(FindOrFallback(0x371b340fu));
    const unsigned key = str::HashUpperUnsigned(Text(NFS_AT(rdata_0089DC0C)));
    FormatPackageText(const_cast<char*>(package), key, help);
}
}  // namespace nfs::frontend
