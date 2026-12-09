#include "game/frontend/language/country_catalog.h"
#include "game/frontend/language/language_services.h"
#include "game/containers/intrusive_list_disposal.h"
#include "game/memory/runtime_memory.h"
#include "game/frontend/screens/country_selection_screen.h"

#include "core/opaque.h"
#include "platform/runtime_cleanup.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::str { unsigned HashFormatted(const char*, ...); }
namespace nfs::frontend {
bool NFS_THISCALL ResetToFirst_59b710(void*, unsigned char);
namespace {
struct alignas(4) CountryCodeTable {
    char codes[CountryCatalog::Count][3];
    char padding[5];
};
constexpr CountryCodeTable kCountryCodes{
    {
        "CA", "CL", "FR", "FI", "GR", "DE", "KR", "ES", "GB", "US", "  ", "AF",
        "AL", "DZ", "AS", "AD", "AO", "AI", "AQ", "AG", "AR", "AM", "AW", "AU",
        "AT", "AZ", "BS", "BH", "BD", "BB", "BY", "BE", "BZ", "BJ", "BM", "BT",
        "BO", "BA", "BW", "BV", "BR", "IO", "VG", "BN", "BG", "BF", "BI", "KH",
        "CM", "CA", "CV", "KY", "CF", "TD", "CL", "CN", "CX", "CC", "CO", "KM",
        "CD", "CG", "CK", "CR", "HR", "CY", "CZ", "DK", "DJ", "DM", "DO", "TL",
        "EC", "EG", "SV", "GQ", "ER", "EE", "ET", "FO", "FK", "FJ", "FI", "FR",
        "GF", "PF", "TF", "GA", "GM", "GE", "DE", "GH", "GI", "GR", "GL", "GD",
        "GP", "GU", "GT", "GN", "GW", "GY", "HT", "HM", "HN", "HU", "IS", "IN",
        "ID", "IE", "IL", "IT", "CI", "JM", "JP", "JO", "KZ", "KE", "KI", "KR",
        "KW", "KG", "LA", "LV", "LB", "LS", "LR", "LI", "LT", "LU", "MK", "MG",
        "MW", "MY", "MV", "ML", "MT", "MH", "MQ", "MR", "MU", "YT", "MX", "FM",
        "MD", "MC", "MN", "MS", "MA", "MZ", "MM", "NA", "NR", "NP", "NL", "AN",
        "NC", "NZ", "NI", "NE", "NG", "NU", "NF", "MP", "NO", "OM", "PK", "PW",
        "PS", "PA", "PG", "PY", "PE", "PH", "PN", "PL", "PT", "PR", "QA", "RE",
        "RO", "RU", "RW", "WS", "SM", "ST", "SA", "SN", "CS", "SC", "SL", "SG",
        "SK", "SI", "SB", "SO", "ZA", "GS", "ES", "LK", "SH", "KN", "LC", "PM",
        "VC", "SR", "SJ", "SZ", "SE", "CH", "TW", "TJ", "TZ", "TH", "TG", "TK",
        "TO", "TT", "TN", "TR", "TM", "TC", "TV", "UG", "UA", "AE", "GB", "UM",
        "US", "UY", "VI", "UZ", "VU", "VA", "VE", "VN", "WF", "EH", "YE", "ZM",
        "ZW",
    },
    {},
};
static_assert(sizeof(kCountryCodes) == 0x2d8);
constexpr char kCountryTextFormat[] = "ON_CNTRY_%s";

using ConstructText = void NFS_THISCALL(void*, const char*, int);
struct DatumConstruction {
    unsigned ordinal;
    CountryDatum* volatile block = nullptr;
    volatile int stage = -1;
};
void ReleaseDatumPart(void* payload) {
    auto& state = *static_cast<DatumConstruction*>(payload);
    const int stage = state.stage;
    state.stage = stage == 1 ? 0 : -1;
    if (stage == 1) reinterpret_cast<::nfs::containers::IntrusiveObjectList*>(&state.block->text.columns)->Clear();
    else ::nfs::memory::runtime::Release(state.block);
}
void UnwindDatum(void* payload) {
    auto& state = *static_cast<DatumConstruction*>(payload);
    while (state.stage >= 0)
        platform::RunWithRuntimeCleanup(ReleaseDatumPart, UnwindDatum, payload);
}
void ConstructSeparator(DatumConstruction& state) {
    CountryDatum* const block = state.block;
    // Credit 0 releases the allocation; credit 1 first clears its columns.
    state.stage = 0;
    if (block != nullptr) {
        auto* const fields = static_cast<volatile CountryDatum*>(block);
        fields->text.table = NFS_AT(rdata_0089D344);
        fields->text.columns.next = &block->text.columns;
        fields->text.columns.previous = &block->text.columns;
        state.stage = 1;
        fields->text.enabled = 1;
        OptionTextDatum::AppendColumn(block,
            reinterpret_cast<const char*>(NFS_AT(sharedZeroSentinel)));
        fields->text.table = NFS_AT(rdata_0089DBB0, 0x14);
        fields->ordinal = state.ordinal;
    }
    // 534867 also writes null+14 on allocation refusal. Keep that physical
    // continuation, without allowing C++ null UB to discard later code.
    static_cast<volatile CountryDatum*>(Opaque(block))->text.enabled = 0;
}
void ConstructCountry(DatumConstruction& state) {
    CountryDatum* const block = state.block;
    state.stage = 2;
    if (block != nullptr) {
        const unsigned key = CountryCatalog::TextKey(state.ordinal);
        const char* const caption = ::nfs::frontend::language::LookupText(key);
        CodeAt<ConstructText>(0x0052c360u)(block, caption, 0);
        // The native caller ignores the constructor's returned pointer.
        auto* const fields = static_cast<volatile CountryDatum*>(block);
        fields->text.table = NFS_AT(rdata_0089DBB0, 0x14);
        fields->ordinal = state.ordinal;
    }
}
void ConstructDatum(void* payload) {
    auto& state = *static_cast<DatumConstruction*>(payload);
    state.block = static_cast<CountryDatum*>(
        ::nfs::memory::runtime::Allocate(sizeof(CountryDatum)));
    if (state.ordinal == CountryCatalog::Separator) ConstructSeparator(state);
    else ConstructCountry(state);
    state.stage = -1;  // Ownership passes to the list before AppendDatum.
}
}
const char* CountryCatalog::Code(unsigned ordinal) {
    const unsigned base = reinterpret_cast<unsigned>(kCountryCodes.codes);
    // The UI checks its sentinel before lookup; the original address arithmetic is unchecked.
    return reinterpret_cast<const char*>(base + ordinal * 3u);
}

unsigned CountryCatalog::TextKey(unsigned ordinal) {
    const char* const format = kCountryTextFormat;
    return str::HashFormatted(format, Code(ordinal));
}
CountryDatum* CountryDatum::Create(unsigned ordinal) {
    DatumConstruction state{ordinal};
    platform::RunWithRuntimeCleanup(ConstructDatum, UnwindDatum, &state);
    return state.block;
}
void CountrySelectionScreen::BuildCountries() {
    for (unsigned ordinal = 0; ordinal < CountryCatalog::Count; ++ordinal)
        countries.AppendDatum(CountryDatum::Create(ordinal));
    RestoreCountrySelection();
}
void CountrySelectionScreen::RestoreCountrySelection() {
    auto* const settings = *reinterpret_cast<CountrySelectionSettings* volatile*>(NFS_AT(bss_0091CA68));
    const int wanted = static_cast<volatile CountrySelectionSettings*>(settings)->rememberedCountry;
    if (wanted > 0) countries.AdvanceFromStart(static_cast<unsigned>(wanted));
    else ResetToFirst_59b710(&countries, 1);
    OptionRow* const row = static_cast<volatile CountrySelectionScreen*>(this)->countries.selectedRow;
    if (row != nullptr) row->SelectScript(0x249db7b7u);
}
}  // namespace nfs::frontend
