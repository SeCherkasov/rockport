#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/frontend/screens/screen_event_post.h"
#include "game/frontend/language/language_services.h"
#include "game/frontend/screens/screen_stack.h"
#include "game/frontend/screens/uieatraxscreen.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs { unsigned HashString(const char*); }
namespace nfs::frontend {
void NFS_THISCALL Hermes_Message_Deliver(void*);
namespace {
// 550C5B's localisation key stays on the caller stack through Localise and
// becomes AskDialog's real eleventh argument, including its varargs address.
__attribute__((naked, noinline)) void AskDiscard(const char*) {
    asm volatile(
        "pushl %esi\n\tmovl 8(%esp), %esi\n\tpushl $0xe9cb802f\n\t"
        "call " NFS_ASM_LOCALIZATION_LOOKUP "\n\tpushl %eax\n\tpushl $1\n\t"
        "pushl $0x34dc1bcf\n\tpushl $0x34dc1bcf\n\tpushl $0x775dba97\n\t"
        "pushl $0x417b25e4\n\tpushl $0x70e01038\n\tpushl $1\n\t"
        "pushl $" NFS_ASM_AT(rdata_0089E580, +0x0, 0x0089e580) "\n\tpushl %esi\n\t"
        "call " NFS_ASM_CODE(5868464) "\n\taddl $44, %esp\n\tpopl %esi\n\tret\n\t");
}
void* PackageRegistry() {
    return *reinterpret_cast<void* volatile*>(NFS_AT(publishedFrontendController));
}
}
void UIEATraxScreen::PreviewSong() {
    auto* const row = static_cast<volatile EATraxRow*>(
        static_cast<volatile UIEATraxScreen*>(this)->tracks.selectedDatum);
    const unsigned value = static_cast<volatile EATraxSong*>(Song(row->track))->previewValue;
    // This value was held in ESI, not pending on the stack at HashString.
    const unsigned hash = HashString(reinterpret_cast<const char*>(NFS_AT(rdata_008969BC, 4)));
    unsigned storage[8];
    using Make = void* NFS_THISCALL(void*, int, unsigned, int, int);
    void* const message = CodeAt<Make>(0x00405da0u)(storage, 1, value, 0, 0);
    *reinterpret_cast<unsigned*>(static_cast<unsigned char*>(message) + 4) = hash;
    Hermes_Message_Deliver(message);
}
void UIEATraxScreen::ClosePackage() {
    const char* const package = static_cast<volatile UIEATraxScreen*>(this)->base.packageName;
    ScreenEventQueue::QueueForName(
        reinterpret_cast<const ScreenPackageStack*>(PackageRegistry()), 0x587c018bu, package, -4, 0xff);
}
void UIEATraxScreen::RequestLeave() {
    const unsigned unchanged = OptionsUnchangedWord();
    // 550C3C captures the screen name only after the comparison.
    const char* const package = static_cast<volatile UIEATraxScreen*>(this)->base.packageName;
    if ((unchanged & 0xffu) != 0) {
        ScreenEventQueue::QueueForName(
            reinterpret_cast<const ScreenPackageStack*>(PackageRegistry()), 0x587c018bu, package, -4, 0xff);
    } else AskDiscard(package);
    DeliverRefresh();
}
void UIEATraxScreen::ApplyAndLeave() {
    DeliverRefresh(-1);
    auto* const database = *reinterpret_cast<unsigned char* volatile*>(NFS_AT(bss_0091CF90));
    auto& dirty = *reinterpret_cast<volatile unsigned char*>(database + 4);
    const unsigned char value = dirty != 0 || (OptionsUnchangedWord() & 0xffu) == 0 ? 1 : 0;
    // Keep this original database through OptionsUnchanged; registry loads later.
    dirty = value;
    using Open = void NFS_THISCALL(void*, const char*, unsigned, int, int);
    ::nfs::frontend::ScreenPackageStack::SwitchAs<Open>(PackageRegistry(),
        reinterpret_cast<const char*>(NFS_AT(rdata_0089D1F0)), 0, 0, 0);
}
void UIEATraxScreen::HandleMessage(unsigned message) {
    auto* const fields = static_cast<volatile UIEATraxScreen*>(this);
    switch (message) {
    case 0x35f8620bu:
        CodeAt<void NFS_THISCALL(void*)>(0x005110d0u)(&tracks);
        return;
    case 0x775dba97u:
        RestoreOriginals();
        ClosePackage();
        return;
    case 0x5073ef13u:
    case 0xd9feec59u:
        ChangePlaybackOrder(message);
        return;
    case 0x72619778u:
    case 0x911c0a4bu:
        if (fields->reordering != 0) {
            // Native notification pushes its held message as a new own word.
            unsigned outgoingMessage = message;
            MoveTrack(outgoingMessage);
        } else ScrollTracks(message);
        return;
    case 0x911ab364u:
        RequestLeave();
        return;
    case 0x9120409eu:
    case 0xb5971bf1u:
        ChangePlayability(message);
        return;
    case 0x9803f6e2u:
        AdvanceSelectionUnlessReordering();
        return;
    case 0xc519bfc3u:
        PreviewSong();
        return;
    case 0xc519bfc4u:
        fields->reordering = fields->reordering == 0;
        return;
    case 0xe1fde1d1u:
        ApplyAndLeave();
        return;
    default:
        return;
    }
}
}  // namespace nfs::frontend
