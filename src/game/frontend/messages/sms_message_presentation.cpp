#include "game/frontend/language/language_services.h"
#include "game/frontend/messages/sms_message_detail.h"
#include "core/opaque.h"

namespace nfs::frontend {
using namespace sms_message_detail;
void* SMSMessageScreen::FindWidget(const char* package, unsigned key) {
    if (package == nullptr) return nullptr;
    void* const owner = LookupName(Engine(), package);
    return owner == nullptr ? nullptr : FindByMatcher(owner, Pointer(key));
}
void SMSMessageScreen::StopSpeech() {
    void* const speech = audio::Slot_6ff2d0(1);
    if (speech == nullptr) return;
    using Finish = void NFS_THISCALL(void*);
    void* const table = At<void*>(speech, 0);
    At<Finish*>(table, 0x48)(speech);
    audio::ReleaseVectorTable_70e570();
}
void SMSMessageScreen::RefreshText() {
    const char* const package = Package(this);
    const unsigned key = str::HashUpperUnsigned(reinterpret_cast<const char*>(NFS_AT(rdata_0089E740)));
    void* widget = FindWidget(package, key);
    if (widget != nullptr && At<int>(widget, 0x18) != 2) widget = nullptr;
    // Native deliberately dereferences null when the required text widget is absent.
    widget = Opaque(widget);
    void* const font = FindKeyed_585b50(At<unsigned>(widget, 0x24));
    const unsigned width = At<unsigned>(widget, 0x74);
    text.Configure(this, __builtin_bit_cast(int, width), 10,
        reinterpret_cast<const char*>(NFS_AT(rdata_0089D960)), font);
    SMSMessageRecord* const source = View(this)->message;
    View(this)->text.scrollBar = &scrollBar;
    const unsigned textHash = str::HashFormatted(reinterpret_cast<const char*>(NFS_AT(rdata_0089B0D0)),
        static_cast<unsigned>(At<unsigned char>(source, 0)));
    text.ShowByHash(textHash);
    if (Classify_56d750(View(this)->message) == 0) {
        MarkSubtree(FindWidget(Package(this), 0x2a631207u));
        MarkSubtree(FindWidget(Package(this), 0x914614e5u));
    }
    StopSpeech();
    PublishHeader();
}
void SMSMessageScreen::PublishHeader() {
    const unsigned caller = At<unsigned char>(View(this)->message, 0);
    const char* const senderPackage = Package(this);
    const unsigned sender = str::HashFormatted(reinterpret_cast<const char*>(NFS_AT(rdata_0089B0E0)), caller);
    ::nfs::frontend::language::SetObjectTextKey(const_cast<char*>(senderPackage), 0xfeced617u, sender);
    const unsigned freshCaller = At<unsigned char>(View(this)->message, 0);
    const char* const subjectPackage = Package(this);
    const unsigned subject = str::HashFormatted(reinterpret_cast<const char*>(NFS_AT(rdata_0089B0F4)), freshCaller);
    ::nfs::frontend::language::SetObjectTextKey(const_cast<char*>(subjectPackage), 0x2c167533u, subject);
}
} // namespace nfs::frontend
