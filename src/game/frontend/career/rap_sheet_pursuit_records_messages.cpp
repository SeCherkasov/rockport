#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/frontend/screens/screen_event_post.h"
#include "game/frontend/screens/screen_stack.h"
#include "game/frontend/career/rap_sheet_pursuit_records.h"

#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::str {
unsigned HashFormatted(const char* format, ...);
}
namespace nfs::frontend {
unsigned Get8c_515ef0(void* package);
unsigned char ButtonByte_571e80(const char* package);
void SetLastButton_571eb0(const char* package, unsigned char button);
void SelectAttachedByKey_515e90(const char* package, const void* key);


namespace {
template<class T> volatile T& At(void* base, unsigned offset) {
    return *reinterpret_cast<volatile T*>(static_cast<unsigned char*>(base) + offset);
}
void* Engine() {
    return *reinterpret_cast<void* volatile*>(NFS_AT(publishedFrontendController));
}
const char* Package(const volatile RapSheetPursuitRecordsScreen* screen) {
    return static_cast<const char*>(screen->menu.package);
}
unsigned ButtonKey(unsigned number) {
    return str::HashFormatted(reinterpret_cast<const char*>(NFS_AT(rdata_0089D408)), number);
}
void Select(const char* package, unsigned key) {
    SelectAttachedByKey_515e90(package, reinterpret_cast<const void*>(key));
}
enum class Message : unsigned {
    RestoreSelection = 0x08b84a5cu,
    Activate = 0x0c407210u,
    RestoreLastButton = 0x35f8620bu,
    RequestRecord = 0x406415e3u,
    SelectionChanged = 0x72619778u,
    PreviewSelection = 0x7eabca56u,
    SelectionMoved = 0x911c0a4bu,
    RememberFocus = 0xabc08912u,
    SelectionComplete = 0xe1fde1d1u,
};
constexpr unsigned kFirstButton = 0xcda0a66bu;
}

void RapSheetPursuitRecordsScreen::RestoreLastSelection() {
    unsigned char button = ButtonByte_571e80(Package(this));
    if (button == 0) button = 1;
    // 52DEC4 reloads the package after ButtonByte's callbacks, before hashing.
    const char* const package = Package(this);
    const unsigned key = ButtonKey(button);
    Select(package, key);
}

void RapSheetPursuitRecordsScreen::OpenSelectedRecord() {
    const unsigned index = static_cast<volatile RapSheetPursuitRecordsScreen*>(this)->actionKey +
                           0x325f5995u;
    if (index > 4) {
        ::nfs::frontend::ScreenPackageStack::Switch(Engine(), reinterpret_cast<unsigned char*>(NFS_AT(rdata_0089D370)),
                          nullptr, nullptr, 0);
        SetLastButton_571eb0(Package(this), 1);
    } else {
        ::nfs::frontend::ScreenPackageStack::Switch(Engine(), reinterpret_cast<unsigned char*>(NFS_AT(rdata_0089D510)),
                          reinterpret_cast<void*>(index), nullptr, 0);
        SetLastButton_571eb0(Package(this), static_cast<unsigned char>(index + 1u));
    }
}

void RapSheetPursuitRecordsScreen::HandleMessage(
    unsigned message, const volatile unsigned& payloadCell) {
    auto* const fields = static_cast<volatile RapSheetPursuitRecordsScreen*>(this);
    switch (static_cast<Message>(message)) {
    case Message::Activate: {
        void* const payload = reinterpret_cast<void*>(payloadCell);
        fields->actionKey = At<unsigned>(payload, 0x10);
        return;
    }
    case Message::RestoreSelection: {
        void* const selected = reinterpret_cast<void*>(
            Get8c_515ef0(const_cast<char*>(Package(this))));
        fields->actionKey = At<unsigned>(selected, 0x10);
        return;
    }
    case Message::RestoreLastButton:
        if (fields->recordCount != 0) RestoreLastSelection();
        return;
    case Message::RequestRecord:
        if (fields->recordCount != 0) {
            const char* const package = Package(this);
            void* const engine = Engine();
            ScreenEventQueue::QueueForName(
                reinterpret_cast<const ScreenPackageStack*>(engine), 0x587c018bu, package, -4, 0xff);
        }
        return;
    case Message::SelectionChanged: {
        void* const payload = reinterpret_cast<void*>(payloadCell);
        if (payload == nullptr || At<unsigned>(payload, 0x10) != kFirstButton) return;
        const unsigned count = fields->recordCount;
        const char* const package = Package(this);
        const unsigned key = ButtonKey(count);
        Select(package, key);
        return;
    }
    case Message::SelectionMoved: {
        void* const payload = reinterpret_cast<void*>(payloadCell);
        if (payload == nullptr) return;
        const unsigned key = ButtonKey(fields->recordCount);
        // The payload is held, but its key is read after the formatting call.
        if (At<unsigned>(payload, 0x10) == key) Select(Package(this), kFirstButton);
        return;
    }
    case Message::PreviewSelection: {
        void* const payload = reinterpret_cast<void*>(payloadCell);
        const unsigned key = At<unsigned>(payload, 0x10);
        if (fields->focusedKey != key) {
            Select(Package(this), key);
        } else {
            const char* const package = Package(this);
            ScreenEventQueue::QueueWithDefaultCommand(
                reinterpret_cast<const ScreenPackageStack*>(Engine()),
                reinterpret_cast<void*>(static_cast<unsigned>(Message::Activate)), package,
                reinterpret_cast<int>(payload));
        }
        return;
    }
    case Message::RememberFocus: {
        void* const payload = reinterpret_cast<void*>(payloadCell);
        fields->focusedKey = At<unsigned>(payload, 0x10);
        return;
    }
    case Message::SelectionComplete:
        OpenSelectedRecord();
        return;
    }
}
}  // namespace nfs::frontend
