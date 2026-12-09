#pragma once

#include "game/frontend/screens/base_screen.h"
#include "game/frontend/widgets/option_text_datum.h"
#include "game/frontend/widgets/slider_row_list.h"

namespace nfs::frontend {

// The list owns the localized text; the ordinal borrows a fixed-width code.
struct __attribute__((may_alias)) CountryDatum {
    OptionTextDatum text;
    unsigned ordinal;

    static CountryDatum* Create(unsigned ordinal);
};

// Borrowed settings prefix, shared by restoration and country publication.
struct __attribute__((may_alias)) CountrySelectionSettings {
    unsigned char unk_00[0x13c];
    int rememberedCountry;
};

// Observed screen prefix, not an inferred allocation size.
struct __attribute__((may_alias)) CountrySelectionScreen {
    union {
        BaseScreen base;
        struct {
            unsigned field_0;
            unsigned char unk_04[0xc];
            void* field_10;
            unsigned char unk_14[4];
            void* field_18;
            unsigned char unk_1c[0x10];
        };
    };
    union {
        SliderRowList countries;
        struct {
            unsigned char unk_2c[0x24];
            void* field_50;
            unsigned char unk_54[0x84];
            unsigned char field_d8;
            unsigned char unk_d9[7];
        };
    };

    static CountrySelectionScreen* __attribute__((force_align_arg_pointer, noipa))
        Create(void* setup);
    CountrySelectionScreen* Initialize(void* setup);
    void Destroy();
    void BuildCountries();
    void HandleMessage(unsigned message);

private:
    void RestoreCountrySelection();
    void PublishCountry();
};

static_assert(sizeof(CountryDatum) == 0x1c);
static_assert(offsetof(CountryDatum, ordinal) == 0x18);
static_assert(offsetof(CountrySelectionSettings, rememberedCountry) == 0x13c);
static_assert(offsetof(CountrySelectionScreen, base) == 0);
static_assert(offsetof(CountrySelectionScreen, field_0) == 0);
static_assert(offsetof(CountrySelectionScreen, field_10) == 0x10);
static_assert(offsetof(CountrySelectionScreen, field_18) == 0x18);
static_assert(offsetof(CountrySelectionScreen, countries) == 0x2c);
static_assert(offsetof(CountrySelectionScreen, field_50) == 0x50);
static_assert(offsetof(CountrySelectionScreen, field_d8) == 0xd8);
}  // namespace nfs::frontend
