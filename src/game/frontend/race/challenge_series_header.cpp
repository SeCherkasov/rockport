#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "game/frontend/packages/fepackage.h"
#include "game/frontend/language/package_text.h"
#include "game/frontend/language/language_services.h"
#include "game/frontend/legacy/uitrackmapstreamer.h"
#include "game/frontend/race/challenge_series_detail.h"
#include "game/frontend/career/milestone_icons.h"

namespace nfs::frontend {
namespace {
void* UntilSelected(ChallengeSeriesScreen* screen) {
    auto* const row=Selected(screen);
    return row!=nullptr ? reinterpret_cast<unsigned char*>(row)+4 : nullptr;
}
void* FindWidget(ChallengeSeriesScreen* screen,unsigned key,bool image=false) {
    if (image) return FEPackage::FindCurrentObjectByHash(
        static_cast<const char*>(Package(screen)), key, FEObjectKind::Image);
    return FEPackage::FindCurrentObjectByHash(static_cast<const char*>(Package(screen)), key);
}
void SetIcon(ChallengeSeriesScreen* screen,unsigned key,unsigned texture) {
    SetField24_515b90(FindWidget(screen,key,true),texture);
}
}
void ChallengeSeriesScreen::RefreshHeader() {
    scroller.Refresh();
    if (Selected(this)==nullptr) return;
    const char* const number=reinterpret_cast<const char*>(NFS_AT(rdata_0089D748,0x1c));
    void* const selectedPackage=Package(this);
    const int selected=Count(&scroller.data,UntilSelected(this));
    FormatPackageText(selectedPackage,0x5a856a34u,number,selected);
    void* const totalPackage=Package(this);
    const int total=Count(&scroller.data);
    FormatPackageText(totalPackage,0x2d4d22c8u,number,total);
    auto* const race=At<race::RaceParameters*>(Selected(this),0x18);
    if (race!=nullptr) {
        const unsigned event=race->EventHash();
        if (View(this)->currentEvent==event) return;
    }
    View(this)->currentEvent=race->EventHash();
    PublishRaceSummary(race);
    PublishGoal(race);
    PublishLockReason();
    RefreshVisibleIcons();
    ::nfs::frontend::UITrackMapStreamer::Attach(
        reinterpret_cast<::nfs::frontend::UITrackMapStreamer*>(mapStreamer),
        race,
        View(this)->mapWidget,
        nullptr,
        nullptr);
}
void ChallengeSeriesScreen::PublishRaceSummary(race::RaceParameters* race) {
    void* const cashPackage=Package(this);
    const long double cash=race->CashValue();
    FormatPackageText(cashPackage,0x0013c45eu,reinterpret_cast<const char*>(NFS_AT(rdata_0089E71C)),static_cast<double>(cash));
    const bool metric=At<unsigned char>(At<void*>(Profile(),0x10),0x3b)==1;
    const char* const unit=::nfs::frontend::language::LookupText(metric ? 0x8569a26au : 0x867dcfd9u);
    void* const lengthPackage=Package(this);
    const unsigned laps=static_cast<unsigned>(race->LapCount());
    const long double length=static_cast<long double>(race->RaceLengthMeters())*Global<float>(NFS_AT(earlySharedFloat0p001));
    FormatPackageText(lengthPackage,0x080c9daau,reinterpret_cast<const char*>(NFS_AT(rdata_008B72D8)),static_cast<double>(length),unit,laps);
    MarkSubtree(FindWidget(this,0xbbf970cdu));
    const unsigned stone=race->NameHash();
    unsigned icon;
    if (stone==0) {
        icon=0x65818ee8u;
        Queue(this,0xb295482eu);
    } else {
        (void)Profile();
        icon=MilestoneIconHash(stone,1);
        Queue(this,0x0f7b54c7u);
    }
    SetIcon(this,0xa018de49u,icon);
}
void ChallengeSeriesScreen::PublishGoal(race::RaceParameters* race) {
    // Native FSTP F32 precedes Matches; its FLD follows the callback.
    volatile float storedGoal=static_cast<float>(race->RecordScalar());
    const unsigned raceName=race->NameHash();
    const bool scaled=CodeAt<unsigned char NFS_THISCALL(void*,unsigned)>(0x0056dff0u)(Profile(),raceName)!=0;
    long double goal=storedGoal;
    if (scaled) goal*=Global<float>(NFS_AT(sharedFloatOneSixtieth));
    char buffer[0x20];
    memory::Format_4647e0(buffer,0x20,reinterpret_cast<const char*>(NFS_AT(rdata_0089D89C)),static_cast<double>(goal));
    void* const goalPackage=Package(this);
    const unsigned record=race->RecordInteger();
    const unsigned desc=CodeAt<unsigned NFS_THISCALL(void*,unsigned)>(0x0057fde0u)(Profile(),record);
    const char* const text=::nfs::frontend::language::LookupText(desc);
    FormatPackageText(goalPackage,0x7b230d64u,text,buffer,buffer);
}
void ChallengeSeriesScreen::PublishLockReason() {
    if (At<unsigned char>(Selected(this),0x16)==0) {
        Queue(this,0x38091fa1u);
        return;
    }
    Queue(this,0xc5dd9d68u);
    const int count=Count(&scroller.data,UntilSelected(this));
    const int group=count/5;
    const int place=count%5;
    void* const package=Package(this);
    if (count>60) {
        const char* const text=::nfs::frontend::language::LookupText(0xced8931eu);
        FormatPackageText(package,0x68215623u,text,count-1);
    } else if (place==1 || place==2) {
        const char* const text=::nfs::frontend::language::LookupText(0xced8931eu);
        FormatPackageText(package,0x68215623u,text,group*5);
    } else {
        const char* const text=::nfs::frontend::language::LookupText(0xced8931du);
        const int first=place==3 || place==4 ? group*5+1 : group*5-2;
        const int second=place==3 || place==4 ? group*5+2 : group*5-1;
        FormatPackageText(package,0x68215623u,text,first,second);
    }
}
void ChallengeSeriesScreen::RefreshVisibleIcons() {
    int index=0;
    while (index<Count(&scroller.rows)) {
        auto* const row=static_cast<ChallengeRaceRow*>(scroller.DatumAt(
            __builtin_bit_cast(int,static_cast<unsigned>(View(this)->scroller.firstVisible)+static_cast<unsigned>(index))));
        const unsigned name=str::HashFormatted(reinterpret_cast<const char*>(NFS_AT(rdata_0089D8A4)),index+1);
        const auto script=[this,name](unsigned which) {
            ::nfs::frontend::FEPackage::SelectCurrentObjectScript(
                static_cast<const char*>(Package(this)), name, which, 1);
        };
        if (row==nullptr) script(0x0016a259u);
        else if (At<unsigned char>(row,0x16)!=0) {
            script(0x5079c8f8u);
            SetIcon(this,name,0x0018ed48u);
        } else if (At<unsigned char>(row,0x17)!=0) {
            script(0x5079c8f8u);
            SetIcon(this,name,0x028feaddu);
        } else script(0x0016a259u);
        index=__builtin_bit_cast(int,static_cast<unsigned>(index)+1u);
    }
}
} // namespace nfs::frontend
