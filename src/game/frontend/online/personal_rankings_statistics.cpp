#include "core/original_data/shared/text_tokens.h"
#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/online_mixed_operands.h"
#include "game/frontend/language/package_text.h"
#include "game/text/percent_text.h"
#include "game/frontend/language/language_services.h"
#include "game/frontend/online/personal_rankings_screen.h"
#include "game/frontend/online/personal_rankings_request.h"
#include "game/net/accounts/persona_record_cache.h"
#include "game/math/scalar/integer_conversion.h"
#include "core/hook.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::net {
int NFS_THISCALL GroupField50_78e720(void* self, int group);
int UnpackFields_83b8a0(const char* text, void* buffer, int size, const char* format);
}  // namespace nfs::net
namespace nfs::str {
int Compare(const char* left, const char* right);
}  // namespace nfs::str
namespace nfs::sweep13 {
void* GetSingleton_796d30();
void* GetSingleton_799f50();
}  // namespace nfs::sweep13



namespace nfs::frontend {
namespace {
template<class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}
template<class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}
const char* text(unsigned address) {
    return reinterpret_cast<const char*>(address);
}
using Printf53d1d0Fn = int(const char* package, unsigned object,
                           const char* format, ...);
using Service53d1d0Fn = void*();
using RequestNamed53d1d0Fn = int NFS_THISCALL(void* service, void* query,
                                              const char* name,
                                              void* callback, void* owner);
using Post53d1d0Fn = void(const char* package, const void* style, int kind,
                          unsigned hash, unsigned first, unsigned second,
                          const char* text);
using Suffix53d1d0Fn = const char*();
using Language53d1d0Fn = void(const char* package, unsigned object,
                              unsigned hash);
using Count53d1d0Fn = int NFS_THISCALL(void* query, int category);
using Wide53d1d0Fn = long double NFS_THISCALL(void* query, int category);
using Record53d1d0Fn = unsigned char* NFS_THISCALL(void* board, void* kind,
                                                   int flag, int index);
using Records53d1d0Fn = int NFS_THISCALL(void* board, void* kind, int flag);
using Compare53d1d0Fn = int(const char* first, const char* second);
using Unpack53d1d0Fn = int(const char* text, void* buffer, int size,
                           const char* format);

}  // namespace

// A borrowed screen/query and the values retained by the whole publication.
// Do not initialize the seven-word scratch until the original unpack point.
// Each category/package access below stays at its original callback boundary.
struct PersonalRankingsRequest::StatisticsPublication {
    PersonalRankingsRequest* const self;
    void* const query;
    const char* first_unit;
    const char* second_unit;
    const char* third_unit;
    const char* suffix;
    bool flag;
    int races;
    unsigned fields[7];

    StatisticsPublication(PersonalRankingsRequest* self, void* query)
        : self(self), query(query) {}
    void ResolveUnits();
    void PublishTotals();
    void PublishPlayerRank();
    void PublishCategoryValues();
};

void PersonalRankingsRequest::StatisticsPublication::ResolveUnits() {
    first_unit =
        ::nfs::frontend::language::LookupText(0x58968929u);
    flag =
        At<unsigned char>(At<void*>(NFS_OBJ(bss_0091CF90, .field_00), 0x10),
                          0x3b) == 1;
    if (flag) {
        second_unit = ::nfs::frontend::language::LookupText(0x8569a25fu);
        third_unit = ::nfs::frontend::language::LookupText(0xc173de1fu);
    } else {
        second_unit = ::nfs::frontend::language::LookupText(0x8569ab44u);
        third_unit = ::nfs::frontend::language::LookupText(0xc173e1bbu);
    }
    suffix = ::nfs::CodeAt<Suffix53d1d0Fn>(0x0057e680u)();
    ::nfs::CodeAt<Language53d1d0Fn>(0x00525220u)(
        At<const char*>(self, 0x10), 0x116d2d5cu,
        At<unsigned>(self, self->category * 4 + 0x34));

}
void PersonalRankingsRequest::StatisticsPublication::PublishTotals() {
    ::nfs::frontend::FormatPackageText(
        At<const char*>(self, 0x10), 0xc354e4cfu, text(NFS_AT(rdata_0089D748, 0x1c)),
        ::nfs::CodeAt<Count53d1d0Fn>(0x00791b00u)(query, 3));
    ::nfs::frontend::FormatPackageText(
        At<const char*>(self, 0x10), 0x89d52d43u, text(NFS_AT(rdata_0089D748, 0x1c)),
        CodeAt<Count53d1d0Fn>(0x0078e5d0u)(query, 3));
    ::nfs::frontend::FormatPackageText(
        At<const char*>(self, 0x10), 0x3a9c253bu, text(NFS_AT(rdata_0089D748, 0x1c)),
        CodeAt<Count53d1d0Fn>(0x0078e630u)(query, 3));
    {
        const char* const package = At<const char*>(self, 0x10);
        const int value =
            ::nfs::math::IntegerConversion::ToInt32(::nfs::CodeAt<Wide53d1d0Fn>(0x00791b70u)(query, 3));
        ::nfs::frontend::FormatPackageText(package, 0xab46130au,
                                            ::nfs::text::IntegerWithSuffixFormat(), value, suffix);
    }
    {
        const int category = self->category;
        const char* const package = At<const char*>(self, 0x10);
        const int value = ::nfs::math::IntegerConversion::ToInt32(
            ::nfs::CodeAt<Wide53d1d0Fn>(0x00791d50u)(query, category));
        ::nfs::frontend::FormatPackageText(package, 0x134dac12u,
                                            ::nfs::text::IntegerWithSuffixFormat(), value, suffix);
    }
    races =
        ::nfs::CodeAt<Count53d1d0Fn>(0x00791b00u)(query, self->category);

}
void PersonalRankingsRequest::StatisticsPublication::PublishPlayerRank() {
    unsigned char* record = nullptr;
    if (NFS_OBJ(bss_0091CA87) == 0 &&
        NFS_OBJ(bss_0091CA88, .field_00) == 0) {
        record = ::nfs::CodeAt<Record53d1d0Fn>(0x007935b0u)(
            ::nfs::Named<Service53d1d0Fn>(&::nfs::sweep13::GetSingleton_799f50)(), At<void*>(self, 0x278),
            1, 0);
    } else {
        const int count = ::nfs::CodeAt<Records53d1d0Fn>(0x00793620u)(
            ::nfs::Named<Service53d1d0Fn>(&::nfs::sweep13::GetSingleton_799f50)(), At<void*>(self, 0x278),
            0);
        for (int index = 0; index < count; ++index) {
            unsigned char* const entry = ::nfs::CodeAt<Record53d1d0Fn>(0x007935b0u)(
                ::nfs::Named<Service53d1d0Fn>(&::nfs::sweep13::GetSingleton_799f50)(),
                At<void*>(self, 0x278), 0, index);
            if (::nfs::Named<Compare53d1d0Fn>(&::nfs::str::Compare)(
                    reinterpret_cast<const char*>(entry + 0xc),
                    &NFS_OBJ(data_008F3300, .text_prefix[0])) == 0) {
                record = entry;
                break;
            }
        }
    }
    fields[0] = 0u;
    fields[1] = 0u;
    fields[2] = 0u;
    fields[3] = 0u;
    fields[4] = 0u;
    fields[5] = 0u;
    fields[6] = 0u;
    if (record != nullptr) {
        ::nfs::Named<Unpack53d1d0Fn>(&::nfs::net::UnpackFields_83b8a0)(
            reinterpret_cast<const char*>(record + 0x1c), fields, 0x1c,
            text(NFS_AT(longListFilterFormat)));
        ::nfs::frontend::FormatPackageText(
            At<const char*>(self, 0x10), 0x7ab7102bu, text(NFS_AT(rdata_0089D748, 0x1c)),
            At<int>(record, 0x4));
    } else {
        ::nfs::frontend::FormatPackageText(At<const char*>(self, 0x10),
                                            0x7ab7102bu, text(NFS_AT(singleStringFormat)),
                                            text(NFS_AT(rdata_0089E08C, 0x8)));
    }
}
// Category wide arithmetic, explicit binary32 total-slot stores and binary64
// vararg conversion remain within this phase; no floating state crosses phases.
void PersonalRankingsRequest::StatisticsPublication::PublishCategoryValues() {
    ::nfs::frontend::FormatPackageText(
        At<const char*>(self, 0x10), 0xd19915bdu, text(NFS_AT(rdata_0089D748, 0x1c)),
        At<int>(self, self->category * 0x30 + 0x78));
    ::nfs::frontend::FormatPackageText(At<const char*>(self, 0x10),
                                        0x7ab7102cu, text(NFS_AT(rdata_0089D748, 0x1c)),
                                        races);
    {
        const int category = self->category;
        const char* const package = At<const char*>(self, 0x10);
        ::nfs::frontend::FormatPackageText(
            package, 0x7ab7102du, text(NFS_AT(rdata_0089D748, 0x1c)),
            CodeAt<Count53d1d0Fn>(0x0078e5d0u)(query, category));
    }
    {
        const int category = self->category;
        const char* const package = At<const char*>(self, 0x10);
        ::nfs::frontend::FormatPackageText(
            package, 0x7ab7102eu, text(NFS_AT(rdata_0089D748, 0x1c)),
            CodeAt<Count53d1d0Fn>(0x0078e630u)(query, category));
    }
    {
        const int category = self->category;
        const char* const package = At<const char*>(self, 0x10);
        const int value = ::nfs::math::IntegerConversion::ToInt32(
            ::nfs::CodeAt<Wide53d1d0Fn>(0x00791b70u)(query, category));
        ::nfs::frontend::FormatPackageText(package, 0x7ab7102fu,
                                            ::nfs::text::IntegerWithSuffixFormat(), value, suffix);
    }
    {
        const long double wide =
            CodeAt<Wide53d1d0Fn>(0x0078e6d0u)(query, self->category) *
            (flag ? NFS_OBJ(sharedKilometresPerHourPerMetrePerSecond) : NFS_OBJ(rdata_0089B06C));
        const int value = ::nfs::math::IntegerConversion::ToInt32(wide);
        ::nfs::frontend::FormatPackageText(At<const char*>(self, 0x10),
                                            0x7ab71030u, text(NFS_AT(rdata_0089E08C)),
                                            value, second_unit);
    }
    {
        const int category = self->category;
        const char* const package = At<const char*>(self, 0x10);
        const double value = static_cast<double>(
            CodeAt<Wide53d1d0Fn>(0x0078e740u)(query, category));
        ::nfs::frontend::FormatPackageText(package, 0x7ab71031u,
                                            text(NFS_AT(rdata_0089E084)), value,
                                            first_unit);
    }
    const unsigned wins = static_cast<unsigned>(
        ::nfs::Named<Count53d1d0Fn>(&::nfs::net::GroupField50_78e720)(query, self->category));
    volatile float total_slot =
        static_cast<float>(static_cast<long double>(wins));
    if (flag) {
        const long double scaled = static_cast<long double>(total_slot) *
                                   NFS_OBJ(rdata_0089B058);
        total_slot = static_cast<float>(scaled);
    }
    long double average;
    if (races == 0) {
        average = NFS_OBJ(sharedFloatZero);
    } else {
        average = static_cast<long double>(total_slot) /
                  static_cast<long double>(static_cast<unsigned>(races));
    }
    {
        const int value = ::nfs::math::IntegerConversion::ToInt32(average);
        ::nfs::frontend::FormatPackageText(At<const char*>(self, 0x10),
                                            0x7ab71032u, text(NFS_AT(rdata_0089E08C)),
                                            value, third_unit);
    }
    {
        const int value =
            ::nfs::math::IntegerConversion::ToInt32(static_cast<long double>(total_slot));
        ::nfs::frontend::FormatPackageText(At<const char*>(self, 0x10),
                                            0x7ab71033u, text(NFS_AT(rdata_0089E08C)),
                                            value, third_unit);
    }
    ::nfs::frontend::FormatPackageText(At<const char*>(self, 0x10),
                                        0x9beafc08u, text(NFS_AT(sharedZeroSentinel)));
    ::nfs::frontend::FormatPackageText(At<const char*>(self, 0x10),
                                        0xd19915bbu, text(NFS_AT(sharedZeroSentinel)));
}

// Native 0x53D1D0: whole personal-rankings screen ECX, int status, RET0.
// Keep initial labels, completed guard, self/named query and negative return
// before creating the publication context. Callback523BE0/provider ABIs remain.
int NFS_THISCALL PersonalRankingsRequest::RefreshStatistics(PersonalRankingsRequest* self) {
    ::nfs::frontend::FormatPackageText(At<const char*>(self, 0x10),
                                        0xd19915bcu, text(NFS_AT(sharedZeroSentinel)));
    ::nfs::frontend::FormatPackageText(At<const char*>(self, 0x10),
                                        0x9beafc09u, text(NFS_AT(sharedZeroSentinel)));
    if (self->requestCompleted != 0) {
        return 0;
    }
    void* const query = self->rankingsStorage;
    int status;
    if (NFS_OBJ(bss_0091CA87) == 0 &&
        NFS_OBJ(bss_0091CA88, .field_00) == 0) {
        status = ::nfs::net::PersonaRecordCache::RequestSelfReply(
            static_cast<::nfs::net::PersonaRecordCache::Storage*>(
                ::nfs::Named<Service53d1d0Fn>(&::nfs::sweep13::GetSingleton_796d30)()),
            query,
            reinterpret_cast<void*>(&OnlinePersonalRankingsScreen::ReceiveStatistics), self);
    } else {
        status = ::nfs::CodeAt<RequestNamed53d1d0Fn>(0x00796da0u)(
            ::nfs::Named<Service53d1d0Fn>(&::nfs::sweep13::GetSingleton_796d30)(), query,
            &NFS_OBJ(data_008F3300, .text_prefix[0]),
            reinterpret_cast<void*>(&OnlinePersonalRankingsScreen::ReceiveStatistics), self);
    }
    if (status < 0) {
        const char* const package = At<const char*>(self, 0x10);
        ::nfs::CodeAt<Post53d1d0Fn>(0x00598970u)(
            package, reinterpret_cast<const void*>(NFS_AT(sharedZeroSentinel)), 1,
            0x417b2601u, 0x911ab364u, 0x911ab364u,
            ::nfs::frontend::language::LookupText(0xb6aae6a6u));
        return status;
    }

    StatisticsPublication publication(self, query);
    publication.ResolveUnits();
    publication.PublishTotals();
    publication.PublishPlayerRank();
    publication.PublishCategoryValues();
    return status;
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x0053d1d0, nfs::frontend::PersonalRankingsRequest::RefreshStatistics);
NFS_DIAGNOSTIC_CODE(0x0053d1d0, nfs::frontend::PersonalRankingsRequest::RefreshStatistics);
