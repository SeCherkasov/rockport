#include "core/original_data/shared/shared_numeric_constants.h"
#include "game/frontend/language/package_text.h"
#include "game/frontend/legacy/feplayercardb.h"
#include "game/frontend/career/rap_sheet_milestones_detail.h"
#include "game/frontend/career/milestone_icons.h"
#include "core/original_data/location.h"
#include "game/frontend/original_data/objects.h"
#include <bit>

namespace nfs::attrib {
float NFS_THISCALL GMilestone_GetBounty(const void*);
float NFS_THISCALL GSpeedTrap_GetBounty(const void*);
unsigned NFS_THISCALL GMilestone_GetLocalizationTag(const void*);
}
namespace nfs::shape19 { template<auto Text> unsigned NFS_STDCALL HashFormattedWith(unsigned); }
namespace nfs::frontend {
using namespace milestones_detail;
namespace {
// The native x87 boundary truncates with a temporary control word, FILDs the
// integer, then rounds to F32. FISTP's indefinite result is retained for NaN/range.
float DisplayWholeSpeed(long double value) {
    unsigned short oldControl, truncateControl;
    int integer;
    float result;
    asm volatile("fnstcw %0" : "=m"(oldControl));
    truncateControl = static_cast<unsigned short>(oldControl | 0x0c00u);
    asm volatile("fldt %[value]\n\t"
                 "fldcw %[truncate]\n\t"
                 "fistpl %[integer]\n\t"
                 "fldcw %[old]\n\t"
                 "fildl %[integer]\n\t"
                 "fstps %[result]"
        : [integer] "=m"(integer), [result] "=m"(result)
        : [value] "m"(value), [truncate] "m"(truncateControl), [old] "m"(oldControl)
        : "st", "memory");
    return result;
}
}
void RapSheetMilestonesScreen::RefreshHeader() {
    milestones.Refresh();
    auto& fields = *static_cast<volatile RapSheetMilestonesScreen*>(this);
    auto* const child = static_cast<MilestoneRow*>(fields.milestones.selected);
    const char* package = fields.base.packageName;
    const unsigned position = Count(&milestones.data, child == nullptr ? nullptr : Field(child, 4));
    FormatPackageText(const_cast<char*>(package), 0x5a856a34u, Text(NFS_AT(rdata_0089D748, 0x1c)), position);
    package = fields.base.packageName;
    const unsigned count = Count(&milestones.data);
    FormatPackageText(const_cast<char*>(package), 0x2d4d22c8u, Text(NFS_AT(rdata_0089D748, 0x1c)), count);
    void* profile = Profile();
    package = fields.base.packageName;
    const unsigned bounty = static_cast<unsigned>(::nfs::frontend::FEPlayerCarDB::TotalBounty(reinterpret_cast<::nfs::frontend::FEPlayerCarDB*>(Field(profile, 0x414))));
    const char* text = Localized(0xce6b99b1u);
    FormatPackageText(const_cast<char*>(package), 0xb514e2d8u, Text(NFS_AT(rdata_0089D6E8)), text, bounty);
    profile = Profile();
    const unsigned heat = At<unsigned>(profile, 0xb4);
    package = fields.base.packageName;
    text = Localized(0x073b79e0u);
    FormatPackageText(const_cast<char*>(package), 0xf91a59f6u, Text(NFS_AT(rdata_0089D6E8)), text, heat);
    auto* const selected = static_cast<MilestoneRow*>(fields.milestones.selected);
    if (selected == nullptr) return;
    PublishSelectionStatistics(selected);
    PublishVisibleIcons();
}
void RapSheetMilestonesScreen::PublishSelectionStatistics(MilestoneRow* row) {
    auto& fields = *static_cast<volatile RapSheetMilestonesScreen*>(this);
    char buffer[0x20];
    const MilestoneRowKind kind = row->Kind();
    const char* package = fields.base.packageName;
    if (kind == MilestoneRowKind::Milestone) {
        void* const record = At<void*>(row, 0x18);
        const unsigned token = MilestoneIconHash(At<unsigned>(record, 0), 1);
        SetKind1Field24_527ee0(package, Pointer(0xf97ec5d5u), token);
        // The immediate attribute provider loads one F32 into ST0.
        package = fields.base.packageName;
        const double bounty = static_cast<double>(attrib::GMilestone_GetBounty(record));
        FormatPackageText(const_cast<char*>(package), 0xb21d69bdu, Text(NFS_AT(rdata_0089D89C)), bounty);
        // Hold only raw bits across Matches; native performs its first FLD after the callback.
        const unsigned shownBits = At<unsigned>(record, 0xc);
        const bool matches = Matches_56dff0(Global<void*>(NFS_AT(bss_0091CF90)), At<unsigned>(record, 0));
        long double shown = std::bit_cast<float>(shownBits);
        if (matches)
            shown *= Global<const float>(NFS_AT(sharedFloatOneSixtieth));
        str::FormatIgnoringSize(buffer, 0x20, Text(NFS_AT(rdata_0089D89C)), static_cast<double>(shown));
        package = fields.base.packageName;
        const unsigned tag = attrib::GMilestone_GetLocalizationTag(record);
        const unsigned name =
            shape19::HashFormattedWith<NFS_COPY_LOCATION(rdata_008A111C)>(tag);
        const char* const label = Localized(name);
        FormatPackageText(const_cast<char*>(package), 0x028049d6u, label, buffer, buffer);
    } else {
        void* const record = At<void*>(row, 0x1c);
        const unsigned token = TokenFor_56e090(5);
        SetKind1Field24_527ee0(package, Pointer(0xf97ec5d5u), token);
        package = fields.base.packageName;
        const double bounty = static_cast<double>(attrib::GSpeedTrap_GetBounty(record));
        FormatPackageText(const_cast<char*>(package), 0xb21d69bdu, Text(NFS_AT(rdata_0089D89C)), bounty);
        unsigned measure = 0x8569ab44u;
        const long double rawSpeed = At<float>(record, 0xc);
        long double speed;
        if (At<unsigned char>(Profile(), 0x3b) == 1) {
            measure = 0x8569a25fu;
            speed = rawSpeed * Global<const float>(NFS_AT(sharedKilometresPerHourPerMetrePerSecond));
        } else {
            speed = rawSpeed * Global<const float>(NFS_AT(sharedMilesPerHourPerMetrePerSecond));
        }
        const float shown = DisplayWholeSpeed(speed);
        const char* const units = Localized(measure);
        str::FormatIgnoringSize(buffer, 0x20, Text(NFS_AT(rdata_0089D890)), static_cast<double>(shown), units);
        package = fields.base.packageName;
        const char* const label = Localized(0xb14018bdu);
        FormatPackageText(const_cast<char*>(package), 0x028049d6u, label, buffer);
    }
}
void RapSheetMilestonesScreen::PublishVisibleIcons() {
    auto& fields = *static_cast<volatile RapSheetMilestonesScreen*>(this);
    unsigned index = 0;
    while (std::bit_cast<int>(index) < std::bit_cast<int>(Count(&milestones.rows))) {
        MilestoneRow* const row = RowAt(static_cast<unsigned>(fields.milestones.firstVisible) + index);
        ++index;
        const unsigned key = str::HashFormatted(Text(NFS_AT(rdata_0089D880)), index);
        void* widget = FindWidget(key);
        if (widget != nullptr) {
            At<unsigned>(widget, 0x1c) |= 0x2400001u;
            if (At<int>(widget, 0x18) == 5) {
                int left = At<int>(widget, 0x60);
                void* entry = At<void*>(widget, 0x64);
                while (left > 0) {
                    MarkSubtree(entry);
                    entry = At<void*>(entry, 4);
                    --left;
                }
            }
        }
        unsigned picture;
        if (row != nullptr && At<unsigned char>(row, 0x16) != 0) picture = 0x0018ed48u;
        else if (row != nullptr && At<unsigned char>(row, 0x17) != 0) picture = 0x028feaddu;
        else {
            MarkSubtree(FindWidget(key));
            continue;
        }
        ClearSubtree(FindWidget(key));
        widget = FindWidget(key);
        if (widget == nullptr || At<int>(widget, 0x18) != 1 || At<unsigned>(widget, 0x24) == picture)
            continue;
        At<unsigned>(widget, 0x24) = picture;
        At<unsigned>(widget, 0x1c) |= 0x2400000u;
    }
}
}  // namespace nfs::frontend
