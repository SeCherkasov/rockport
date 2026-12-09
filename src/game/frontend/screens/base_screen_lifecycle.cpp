#include "core/original_data/shared/online_mixed_operands.h"
#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/frontend/screens/screen_event_post.h"
#include "game/frontend/packages/fepackage.h"
#include "game/frontend/screens/screen_presence.h"
#include "game/frontend/screens/base_screen.h"
#include "game/audio/effects/audio_system.h"

#include "core/original.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {
void SetTagged_515bb0(void*, unsigned);
void* SelectNodeOfKind1_5251a0(const char*, const void*);
}  // namespace nfs::frontend
namespace nfs::str {
int Compare(const char*, const char*);
}  // namespace nfs::str

namespace nfs::frontend {
namespace {
template<class T>
volatile T& Field(const void* object, unsigned offset) {
    return *reinterpret_cast<volatile T*>(
        reinterpret_cast<unsigned>(object) + offset);
}

template<class T>
volatile T& ReadGlobal(unsigned address) {
    return *reinterpret_cast<volatile T*>(address);
}

bool Matches(const char* name, unsigned text) {
    return str::Compare(name, reinterpret_cast<const char*>(text)) == 0;
}

bool IsOverlay(volatile BaseScreen* screen, const char* firstName) {
    return Matches(firstName, NFS_AT(rdata_0089736C)) ||
           Matches(screen->packageName, NFS_AT(rdata_0089F7B4)) ||
           Matches(screen->packageName, NFS_AT(rdata_0089CBF0)) ||
           Matches(screen->packageName, NFS_AT(rdata_0089E580)) ||
           Matches(screen->packageName, NFS_AT(rdata_00897414)) ||
           Matches(screen->packageName, NFS_AT(rdata_0089F794)) ||
           Matches(screen->packageName, NFS_AT(rdata_0089EF64)) ||
           Matches(screen->packageName, NFS_AT(rdata_0089EF48)) ||
           Matches(screen->packageName, NFS_AT(gameRoomPlayerDetailsPackageName)) ||
           Matches(screen->packageName, NFS_AT(rdata_0089DDF4));
}

void TagWidget(const char* package, unsigned key, unsigned tag) {
    void* const widget = SelectNodeOfKind1_5251a0(
        package, reinterpret_cast<const void*>(key));
    SetTagged_515bb0(widget, tag);
}
}  // namespace

void BaseScreen::Initialize(void* setup) {
    auto* const fields = static_cast<volatile BaseScreen*>(this);
    fields->table = NFS_AT(rdata_008A0B8C, 0xc);
    fields->field_8 = 0;
    fields->field_c = 0;
    fields->field_14 = Field<unsigned>(setup, 0);
    fields->field_18 = Field<unsigned>(setup, 4);
    fields->field_1c = Field<unsigned>(setup, 8);
    const char* const name = Field<const char*>(setup, 0);
    fields->packageName = name;
    fields->field_20 = 0;
    fields->textInputRecord = nullptr;
    fields->field_4 = 1;
    audio::AudioSystem::SetFrontEndScreenActive(true, name);
    fields->textInputPhase = 0;
    RefreshInputAnnouncements();

    void* const firstSettings = ReadGlobal<void*>(NFS_AT(bss_0091CF90));
    fields->field_c = static_cast<unsigned char>(
        ~(Field<unsigned>(firstSettings, 0x12c) >> 6) & 1u);
    void* const settings = ReadGlobal<void*>(NFS_AT(bss_0091CF90));
    if (((Field<unsigned>(settings, 0x12c) >> 3) & 1u) != 0 &&
        Field<int>(settings, 0x19c) >= 2) {
        const char* const package = fields->packageName;
        void* const registry = ReadGlobal<void*>(NFS_AT(publishedFrontendController));
        ScreenEventQueue::QueueWithDefaultCommand(
            reinterpret_cast<const ScreenPackageStack*>(registry), 0x41aaf577u, package, 0);
    }
    TagWidget(fields->packageName, 0x6b364f8bu, 0x5bc);
    TagWidget(fields->packageName, 0x79354351u, 0x682);
    TagWidget(fields->packageName, 0x1bb3c514u, 0x1bb3c514u);
    if (IsOverlay(fields, fields->packageName)) {
        return;
    }
    if (!NameExists_516b50(ReadGlobal<void*>(NFS_AT(publishedFrontendController)),
                          reinterpret_cast<const char*>(NFS_AT(rdata_0089DDF4)))) {
        ReadGlobal<BaseScreen*>(NFS_AT(bss_0091D268)) = this;
    }
}

unsigned BaseScreen::Destroy() {
    auto* const fields = static_cast<volatile BaseScreen*>(this);
    const char* const name = fields->packageName;
    fields->table = NFS_AT(rdata_008A0B8C, 0xc);
    audio::AudioSystem::SetFrontEndScreenActive(false, name);
    const char* const firstName = fields->packageName;
    fields->field_c = 0;
    if (IsOverlay(fields, firstName)) {
        return 0;
    }
    const unsigned reply = ReadScreenPresenceWord(
        ReadGlobal<void*>(NFS_AT(publishedFrontendController)),
        reinterpret_cast<const char*>(NFS_AT(rdata_0089DDF4)));
    if (static_cast<unsigned char>(reply) == 0) {
        ReadGlobal<BaseScreen*>(NFS_AT(bss_0091D268)) = nullptr;
    }
    return reply;
}

void BaseScreen::RefreshInputAnnouncements() {
    constexpr unsigned keys[] = {
        0xfc050956u, 0x94d342d6u, 0x7d50bd09u, 0x024c278bu};
    auto* const fields = static_cast<volatile BaseScreen*>(this);
    for (unsigned index = 0; index < 4; ++index) {
        const unsigned char bits = ReadGlobal<unsigned char>(NFS_AT(bss_0091D264));
        const char* const package = fields->packageName;
        const bool enabled = (bits & (1u << index)) != 0;
        ::nfs::frontend::FEPackage::SelectCurrentObjectScript(
            package, keys[index], enabled ? 0x4f90cf9bu : 0x00171a7du, enabled ? 0u : 1u);
    }
}
}  // namespace nfs::frontend
