#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/frontend/language/country_catalog.h"
#include "game/frontend/screens/screen_event_post.h"
#include "game/frontend/screens/screen_stack.h"
#include "game/frontend/screens/country_selection_screen.h"

#include <bit>
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {
char* CopyString_5b0ec0(char*, const char*);
void NFS_THISCALL StepListPointer_5a5540(void*);
namespace {
// Borrowed records reached through the screen setup and the profile globals.
struct __attribute__((may_alias)) CountryDestination {
    unsigned char unk_00[0xc];
    const void* name;
};
struct __attribute__((may_alias)) CountrySetup {
    unsigned char unk_00[0x3c];
    CountryDestination* destination;
};
struct __attribute__((may_alias)) CountryProfile {
    unsigned char unk_00[0x16f];
    char code[3];
};
static_assert(offsetof(CountryDestination, name) == 0xc);
static_assert(offsetof(CountrySetup, destination) == 0x3c);
static_assert(offsetof(CountryProfile, code) == 0x16f);
void* ScreenStack() { return *reinterpret_cast<void* volatile*>(NFS_AT(publishedFrontendController)); }
}
void CountrySelectionScreen::PublishCountry() {
    auto* const fields = static_cast<volatile CountrySelectionScreen*>(this);
    auto* const selected = static_cast<CountryDatum*>(fields->countries.selectedDatum);
    const unsigned ordinal = static_cast<volatile CountryDatum*>(selected)->ordinal;
    auto* const settings = *reinterpret_cast<CountrySelectionSettings* volatile*>(NFS_AT(bss_0091CA68));
    const char* const code = CountryCatalog::Code(ordinal);
    static_cast<volatile CountrySelectionSettings*>(settings)->rememberedCountry = std::bit_cast<int>(ordinal);
    auto* const profile = *reinterpret_cast<CountryProfile* volatile*>(NFS_AT(bss_0091CF90));
    CopyString_5b0ec0(profile->code, code);

    // Both the setup chain and the registry are read after the copy callback.
    auto* const setup = reinterpret_cast<CountrySetup*>(fields->base.field_18);
    auto* const destination = static_cast<volatile CountrySetup*>(setup)->destination;
    const void* const name = static_cast<volatile CountryDestination*>(destination)->name;
    ScreenEventQueue::QueueForName(
        reinterpret_cast<const ScreenPackageStack*>(ScreenStack()), 0x3bf5b345u,
        static_cast<const char*>(static_cast<const void*>(name)), -1, 0xff);
    const char* const package = fields->base.packageName;
    ScreenEventQueue::QueueForName(
        reinterpret_cast<const ScreenPackageStack*>(ScreenStack()), 0x587c018bu,
        static_cast<const char*>(static_cast<const void*>(package)), -4, 0xff);
}
void CountrySelectionScreen::HandleMessage(unsigned message) {
    switch (message) {
    case 0x72619778u:
        countries.Previous();
        return;
    case 0x5073ef13u:
        for (unsigned turn = 0; turn < 9; ++turn) countries.Previous();
        return;
    case 0x911c0a4bu:
        countries.Next();
        return;
    case 0xd9feec59u:
        for (unsigned turn = 0; turn < 9; ++turn) countries.Next();
        return;
    case 0x9803f6e2u:
        StepListPointer_5a5540(&countries);
        return;
    case 0xe1fde1d1u:
        ::nfs::frontend::ScreenPackageStack::Pop(ScreenStack(), 1);
        return;
    case 0x406415e3u:
        PublishCountry();
        return;
    default:
        return;
    }
}
}  // namespace nfs::frontend
