#include "core/original_data/shared/installation_registry_keys.h"
#include "game/frontend/settings/installation_settings.h"
#include "game/frontend/original_data/split_record_addresses.h"
#include "game/file/filesystem/data_location.h"
#include "platform/imports.h"
#include "game/string/numbers/integer_parser.h"
#include "game/string/locale/text.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/frontend/original_data/objects.h"
#include "game/runtime/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include <cstddef>

namespace nfs::frontend {
namespace {

struct InstallationLanguageRow {
    const unsigned char* name;
    unsigned language;
    unsigned region;
};
static_assert(sizeof(InstallationLanguageRow) == 0xc);
static_assert(offsetof(InstallationLanguageRow, language) == 0x4);
static_assert(offsetof(InstallationLanguageRow, region) == 0x8);

constinit const InstallationLanguageRow installationLanguages[] = {
    {::nfs::copy::raw::rdata_008ADF48, 0u, 0u},
    {::nfs::copy::raw::rdata_008ADF3C, 0u, 5u},
    {::nfs::copy::raw::rdata_008ADF34, 1u, 6u},
    {::nfs::copy::raw::rdata_008ADF2C, 2u, 7u},
    {::nfs::copy::raw::rdata_008ADF24, 3u, 8u},
    {::nfs::copy::raw::rdata_008ADF1C, 4u, 9u},
    {::nfs::copy::raw::rdata_008ADF14, 6u, 1u},
    {::nfs::copy::raw::rdata_008ADF0C, 7u, 1u},
    {::nfs::copy::raw::rdata_008ADF04, 5u, 1u},
    {::nfs::copy::raw::rdata_008ADEFC, 8u, 2u},
    {::nfs::copy::raw::rdata_008ADEE4, 9u, 4u},
    {::nfs::copy::raw::rdata_008ADECC, 9u, 11u},
    {::nfs::copy::raw::rdata_008ADEC0, 10u, 3u},
    {::nfs::copy::raw::rdata_008ADEB8, 11u, 12u},
    {::nfs::copy::raw::rdata_008ADEB0, 12u, 1u},
    {::nfs::copy::raw::rdata_008ADEA8, 13u, 1u},
    {nullptr, 0u, 0u},
};
static_assert(sizeof(installationLanguages) == 0xcc);

const volatile InstallationLanguageRow* InstallationLanguages() {
    return installationLanguages;
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

using RegOpenFn = int NFS_STDCALL(void* key, const char* name, unsigned reserved,
                                  unsigned access, void** result);
using RegQueryFn = int NFS_STDCALL(void* key, const char* name,
                                   unsigned* reserved, unsigned* type,
                                   void* data, unsigned* size);
using RegSetFn = int NFS_STDCALL(void* key, const char* name, unsigned reserved,
                                 unsigned type, const void* data,
                                 unsigned size);
using RegCloseFn = int NFS_STDCALL(void* key);
using LongPathFn = unsigned NFS_STDCALL(const char* shortPath, char* longPath,
                                        unsigned room);
using LastErrorFn = unsigned NFS_STDCALL();

// 0x007E6630 -- text comparison, cdecl, two words, zero when the two match.
// 0x007C6380 -- cdecl, one word, a signed number out of text.

// Every address below is an import slot in `.rdata`, not the entry point of
// the function it names: the original loads the cell and calls what it holds
// (`mov esi,DWORD PTR ds:0x890004` at 0x006CB68F, then `call esi`). They are
// therefore read with `Global<Fn*>` and never called with `CodeAt`, which
// would send control into the table's own bytes.
constexpr unsigned kRegOpen = 0x00890004u;
constexpr unsigned kRegClose = 0x00890008u;
constexpr unsigned kRegSet = 0x0089000cu;
constexpr unsigned kRegQuery = 0x00890010u;
constexpr unsigned kLongPath = 0x00890070u;
constexpr unsigned kLastError = 0x00890188u;

void* const kLocalMachine = reinterpret_cast<void*>(0x80000002u);

const char* Text(unsigned address) {
    return reinterpret_cast<const char*>(address);
}

// A byte-for-byte copy that ends on the terminator, in the shape the original
// has it: `mov cl,[esp+eax+0x28]; mov [eax+DEST],cl; inc eax; test cl,cl; jne`.
void CopyTextInline(unsigned char* destination, const unsigned char* source) {
    for (;;) {
        destination = ::nfs::Opaque(destination);
        source = ::nfs::Opaque(source);
        const unsigned char value = *source;
        *destination = value;
        if (value == 0) {
            return;
        }
        ++destination;
        ++source;
    }
}


// One read keeps the registry's mutable type/size and text buffer across all
// queries. Failed opens and failed queries deliberately retain that context.
class InstallationSettingsReader final {
public:
    unsigned char Read() {
        ReadRegistration();
        OpenSettings();
        ReadInstallDirectory();
        ReadDiscDirectory();
        PublishFirstRun();
        ReadAllocationSize(NFS_AT(rdata_008AF604), NFS_AT(bss_0093DE10),
                           NFS_AT(bss_0093DE14));
        ReadAllocationSize(NFS_AT(rdata_008AF5F8), NFS_AT(bss_0093DE18),
                           NFS_AT(bss_0093DE1C));
        ReadLanguage();
        ReadStreaming();
        Global<RegCloseFn*>(NFS_IMPORT_AT(RegCloseKey))(key);
        return 1u;
    }

private:
    int QueryText(unsigned name) {
        return Global<RegQueryFn*>(NFS_IMPORT_AT(RegQueryValueExA))(
            key, Text(name), nullptr, &type, text, &size);
    }

    void ReadRegistration() {
        if (Global<RegOpenFn*>(NFS_IMPORT_AT(RegOpenKeyExA))(kLocalMachine, Text(NFS_AT(rdata_008AF628)), 0u,
                                        0x20019u, &key) == 0) {
            firstType = 1u;
            firstSize = 0x15u;
            if (Global<RegQueryFn*>(NFS_IMPORT_AT(RegQueryValueExA))(key, nullptr, nullptr, &firstType,
                                              reinterpret_cast<void*>(NFS_AT(bss_00982974)),
                                              &firstSize) == 0) {
                Global<unsigned char>(NFS_AT(bss_00982988)) = 0u;
            } else {
                Global<unsigned char>(NFS_AT(bss_00982974)) = 0u;
            }
        }
        Global<RegCloseFn*>(NFS_IMPORT_AT(RegCloseKey))(key);
    }

    void OpenSettings() {
        if (Global<RegOpenFn*>(NFS_IMPORT_AT(RegOpenKeyExA))(kLocalMachine, Text(NFS_AT(installationRegistrySubkey)), 0u,
                                        0x2001fu, &key) != 0) {
            Global<RegOpenFn*>(NFS_IMPORT_AT(RegOpenKeyExA))(kLocalMachine, Text(NFS_AT(installationRegistrySubkey)), 0u,
                                        0x20019u, &key);
        }
    }

    void ReadInstallDirectory() {
        ::nfs::FillWords(text, 0u, 0x41u);
        size = 0x104u;
        type = 1u;
        if (QueryText(NFS_AT(rdata_008AF61C)) == 0) {
            if (Global<LongPathFn*>(NFS_IMPORT_AT(GetLongPathNameA))(text, text, 0x104u) != 0u) {
                CopyTextInline(reinterpret_cast<unsigned char*>(NFS_AT(bss_0093DD0C)),
                               reinterpret_cast<const unsigned char*>(text));
            }
        }
    }

    void ReadDiscDirectory() {
        ::nfs::FillWords(text, 0u, 0x41u);
        size = 0x104u;
        if (QueryText(NFS_AT(rdata_008AF610)) == 0) {
            const unsigned length = Global<LongPathFn*>(NFS_IMPORT_AT(GetLongPathNameA))(text, text, 0x104u);
            Global<LastErrorFn*>(NFS_IMPORT_AT(GetLastError))();
            if (length != 0u) {
                CopyTextInline(reinterpret_cast<unsigned char*>(::nfs::file::GameDataLocation::Root()),
                               reinterpret_cast<const unsigned char*>(text));
            }
        }
    }

    void PublishFirstRun() {
        size = 0x104u;
        const int asked = QueryText(NFS_AT(rdata_008AEBAC));
        NFS_OBJ(data_00901820) = asked != 0 ? 1u : 0u;
        firstTime = 1u;
        Global<RegSetFn*>(NFS_IMPORT_AT(RegSetValueExA))(key, Text(NFS_AT(rdata_008AEBAC)), 1u, 4u, &firstTime, 4u);
    }

    void ReadAllocationSize(unsigned name, unsigned low, unsigned high) {
        size = 0x104u;
        if (QueryText(name) == 0) {
            const int value = ::nfs::str::numbers::IntegerParser::Decimal32(text);
            Global<int>(low) = value;
            Global<int>(high) = value < 0 ? -1 : 0;
        }
    }

    void ReadLanguage() {
        size = 0x104u;
        if (QueryText(NFS_AT(rdata_008AF5EC)) != 0) {
            NFS_OBJ(data_008FB574) = 0u;
        } else {
            auto* entry = InstallationLanguages();
            if (entry->name == nullptr) {
                return;
            }
            for (;;) {
                if (::nfs::str::LocaleText::CompareIgnoringCase(
                        text, reinterpret_cast<const char*>(entry->name)) == 0) {
                    const unsigned language = entry->language;
                    const auto* const name = entry->name;
                    NFS_OBJ(data_008FB574) = language;
                    const unsigned region = entry->region;
                    NFS_OBJ(bss_00982D20) = reinterpret_cast<unsigned>(name);
                    NFS_OBJ(bss_00982D24) = region;
                    return;
                }
                ++entry;
                if (entry->name == nullptr) {
                    return;
                }
            }
        }
    }

    void ReadStreaming() {
        size = 0x104u;
        if (QueryText(NFS_AT(rdata_008AF5D8)) != 0) {
            NFS_OBJ(bss_00982C30) = 1u;
        } else {
            NFS_OBJ(bss_00982C30) =
                ::nfs::str::LocaleText::CompareIgnoringCase(text, Text(NFS_AT(installationSettingOffText))) != 0 ? 1u
                                                                            : 0u;
        }
    }

    void* key = nullptr;
    unsigned size = 0;
    unsigned type = 0;
    unsigned firstSize = 0;
    unsigned firstType = 0;
    unsigned firstTime = 0;
    char text[0x104];
};

}  // namespace

unsigned char InstallationSettings::Read() {
    InstallationSettingsReader reader;
    return reader.Read();
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x006cb680, nfs::frontend::InstallationSettings::Read);
NFS_DIAGNOSTIC_CODE(0x006cb680, nfs::frontend::InstallationSettings::Read);
