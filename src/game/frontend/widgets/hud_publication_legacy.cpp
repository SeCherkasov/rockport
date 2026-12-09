#include "game/frontend/widgets/hud_numeric.h"
#if defined(__i386__)
#include "game/frontend/widgets/festring.h"
#include "game/frontend/language/package_text.h"
#include "game/race/parameters/race_parameters.h"
#include "game/race/parameters/race_type_view.h"
#include "game/race/status/race_publication.h"
#include "game/frontend/original_data/objects.h"
#include "game/frontend/original_data/split_record_addresses.h"
#include "core/original_data/shared/objects.h"
#include "core/original_data/shared/text_tokens.h"
#include "core/original.h"

namespace nfs::frontend {
unsigned NFS_REGPARM3 FindByHash(unsigned, unsigned);
void ClearSubtree(void*);
void MarkSubtree(void*);
void PublishField_515c00(void*, unsigned);
bool Matches_514da0(const void*, const void*);
void SelectEntryByKey(void*, const void*, char);
void SetField8c_514fb0(void*, unsigned);
int Printf_5252d0(void*, unsigned, const char*, ...);
namespace {
template<class T> volatile T& At(void* object, unsigned offset) {
    return *reinterpret_cast<volatile T*>(static_cast<unsigned char*>(object) + offset);
}
struct TypeAttributes final : race::RaceTypeAttributes {
    const race::RaceParameters* owner;
    const char* ReadName() override { return owner->Read<const char*>(0x0f6bcde1u); }
};
struct LegacyRuntime final : HudRuntime {
    TypeAttributes attributes;
    race::RaceTypeView view;
    const volatile unsigned char& SpeedUnits() override {
        void* const session = *reinterpret_cast<void* volatile*>(NFS_AT(bss_0091CF90));
        void* const profile = At<void*>(session, 0x10);
        return At<unsigned char>(profile, 0x3b);
    }
    const char* FindText(unsigned key) override {
        return reinterpret_cast<const char*>(FindByHash(0, key));
    }
    const race::RaceTypeView* CurrentRace(bool guardSession) override {
        void* const session = *reinterpret_cast<void* volatile*>(race::PublishedRaceStatus::Address());
        if (guardSession && !session) return nullptr;
        const auto* const parameters = static_cast<const race::RaceParameters*>(At<void*>(session, 0x1968));
        if (!parameters) return nullptr;
        attributes.owner = parameters;
        view = {parameters->record, &attributes};
        return &view;
    }
};
struct LegacyPublication final : HudPublication {
    void Integer(void* element, int value) override {
        FEString::Format(element, reinterpret_cast<const char*>(NFS_AT(rdata_0089D748, 0x1c)), value);
    }
    void Text(void* element, const char* value) override {
        FEString::Format(element, reinterpret_cast<const char*>(NFS_AT(singleStringFormat)), value);
    }
    void Format(void* element, const char* format) override {
        FEString::Format(element, format);
    }
    void Visibility(void* element, bool visible) override {
        if (visible) ClearSubtree(element); else MarkSubtree(element);
    }
    void Caption(void* element, unsigned key) override { PublishField_515c00(element, key); }
    bool Matches(void* element, unsigned key) override {
        return Matches_514da0(element, reinterpret_cast<const void*>(key));
    }
    void Select(void* element, unsigned key) override {
        SelectEntryByKey(element, reinterpret_cast<const void*>(key), 1);
    }
    void Offset(void* element, unsigned value) override { SetField8c_514fb0(element, value); }
    void Counter(const void* screen, void* element, int value) override {
        FormatObjectText(screen, element, reinterpret_cast<const char*>(NFS_AT(rdata_0089D748, 0x1c)), value);
    }
    void Fraction(const void* screen, void* element, int lap, int limit) override {
        FormatObjectText(screen, element, reinterpret_cast<const char*>(NFS_AT(rdata_0089CE80)), lap, limit);
    }
    void Percent(const void* screen, void* element, int value) override {
        FormatObjectText(screen, element, reinterpret_cast<const char*>(NFS_AT(rdata_008A0D80)), value);
    }
    void Multiplier(const void* screen, unsigned whole) override {
        Printf_5252d0(const_cast<void*>(screen), 0x7f91da62,
            reinterpret_cast<const char*>(NFS_AT(heatMultiplierLabelFormat)), whole);
    }
};
} // namespace
HudRuntime& LegacyHudRuntime() { static LegacyRuntime runtime; return runtime; }
HudPublication& LegacyHudPublication() { static LegacyPublication publication; return publication; }
} // namespace nfs::frontend
#endif
