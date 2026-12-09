#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/frontend/screens/screen_stack.h"
#include "game/frontend/save/memory_card_dialog_screen.h"
#include "game/frontend/save/memcard_prompt_text.h"
#include "game/frontend/engine/fengine.h"
#include "game/frontend/packages/package_manager.h"
#include "game/string/string.h"
#include "core/original.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {
char* CopyString_56bc30(char* destination, unsigned count, unsigned key);

namespace {
template<class T>
volatile T& At(void* object, unsigned offset = 0) {
    return *reinterpret_cast<volatile T*>(
        static_cast<unsigned char*>(object) + offset);
}

void* EngineWrapper() {
    return At<void*>(reinterpret_cast<void*>(NFS_AT(publishedFrontendController)));
}
}  // namespace

// Native 543E40 keeps the prompt and formatted message in separate frames.
void MemoryCardDialogScreen::ShowOverwritePrompt() {
    constexpr unsigned messageKey = 0x253ff67au;
    ShowOK(messageKey, 0x07000000u);

    char format[0x200];
    char message[0x200];
    CopyString_56bc30(format, sizeof(format), messageKey);
    str::Format(message, format, profileName);
    MemcardPromptText::SetText(this, message);
}

// Native 527890 clears the pending pointer after any lookup and pop callback.
void MemoryCardDialogScreen::DismissPendingScreen() {
    if (At<unsigned>(this, offsetof(MemoryCardDialogScreen, recordList)) != 0) {
        const char* const name =
            reinterpret_cast<const char*>(NFS_AT(rdata_0089B810));
        FEPackage* found;
        const int packageCount =
            At<int>(reinterpret_cast<void*>(NFS_AT(bss_0091D218)));
        if (packageCount > 0) {
            found = FEPackageManager::Current()->FindPackage(name);
        } else {
            auto* const engine = At<FEngine*>(EngineWrapper());
            found = engine->activePackages.FindByName(name);
        }
        if (found != nullptr) {
            ::nfs::frontend::ScreenPackageStack::Pop(EngineWrapper(), 1);
        }
    }
    At<unsigned>(this, offsetof(MemoryCardDialogScreen, recordList)) = 0;
}
}  // namespace nfs::frontend
