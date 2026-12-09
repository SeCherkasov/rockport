#include "game/frontend/packages/fepackage.h"
#include "game/frontend/widgets/array_scroller.h"
#include "game/frontend/flow/content_mode.h"
#include "game/frontend/race/challenge_series_detail.h"
#include "game/frontend/career/milestone_icons.h"

namespace nfs::frontend {
namespace {
struct IconConstruction {
    volatile unsigned* nodeWord;
    void* image;
    void* result=nullptr;
    bool armed=true;
    static void Construct(void* payload) {
        auto& state=*static_cast<IconConstruction*>(payload);
        state.result=Construct_588120(reinterpret_cast<void*>(*state.nodeWord),state.image);
        state.armed=false;
    }
    static void Release(void* payload) {
        auto& state=*static_cast<IconConstruction*>(payload);
        if (!state.armed) return;
        state.armed=false;
        ::nfs::memory::runtime::Release(reinterpret_cast<void*>(*state.nodeWord));
    }
};
struct RaceConstruction {
    volatile unsigned* raceWord;
    race::RaceParameters* race;
    ChallengeRaceRow* block;
    unsigned icon;
    ChallengeRaceRow* result=nullptr;
    bool armed=true;
    static void Construct(void* payload) {
        auto& state=*static_cast<RaceConstruction*>(payload);
        const int word=static_cast<int>(state.race->RecordInteger());
        const unsigned text=CodeAt<unsigned NFS_THISCALL(void*,int)>(0x0057fdc0u)(Profile(),word);
        auto* const row=state.block;
        CodeAt<void NFS_THISCALL(void*,unsigned,unsigned)>(0x005881c0u)(row,state.icon,text);
        At<unsigned>(row,0)=NFS_AT(rdata_008B79C0,0x14);
        At<race::RaceParameters*>(row,0x18)=state.race;
        state.result=row;
        state.armed=false;
    }
    static void Release(void* payload) {
        auto& state=*static_cast<RaceConstruction*>(payload);
        if (!state.armed) return;
        state.armed=false;
        ::nfs::memory::runtime::Release(reinterpret_cast<void*>(*state.raceWord));
    }
};
}
void ChallengeSeriesScreen::BuildIconRows(volatile unsigned& nodeWord) {
    unsigned index=0;
    while (__builtin_bit_cast(int,index)<__builtin_bit_cast(int,
            static_cast<unsigned>(View(this)->scroller.visibleCount)*static_cast<unsigned>(View(this)->scroller.columnStride))) {
        void* const package=Package(this);
        ++index;
        const unsigned hash=str::HashFormatted(reinterpret_cast<const char*>(NFS_AT(rdata_0089D7FC)),index);
        void* const image=FEPackage::FindCurrentObjectByHash(
            static_cast<const char*>(package), hash, FEObjectKind::Image);
        if (image==nullptr) continue;
        nodeWord=reinterpret_cast<unsigned>(memory::runtime::Allocate(0x14));
        void* node=nullptr;
        if (nodeWord!=0) {
            IconConstruction construction{&nodeWord,image};
            platform::RunWithRuntimeCleanup(IconConstruction::Construct,IconConstruction::Release,&construction);
            node=construction.result;
        }
        Link_5881f0(&scroller,node);
    }
}
void ChallengeSeriesScreen::BindMapWidget() {
    void* const package=Package(this);
    const unsigned hash=str::HashFormatted(reinterpret_cast<const char*>(NFS_AT(rdata_0089B148)));
    View(this)->mapWidget=FEPackage::FindCurrentObjectByHash(static_cast<const char*>(package), hash);
}
void ChallengeSeriesScreen::AddRace(volatile unsigned& raceWord) {
    auto* const heldRace=reinterpret_cast<race::RaceParameters*>(raceWord);
    const unsigned hash=heldRace->NameHash();
    unsigned icon=0x65818ee8u;
    if (hash!=0) {
        (void)Profile();
        icon=MilestoneIconHash(hash,1);
    }
    raceWord=reinterpret_cast<unsigned>(memory::runtime::Allocate(sizeof(ChallengeRaceRow)));
    ChallengeRaceRow* row=nullptr;
    if (raceWord!=0) {
        RaceConstruction construction{&raceWord,heldRace,reinterpret_cast<ChallengeRaceRow*>(raceWord),icon};
        platform::RunWithRuntimeCleanup(RaceConstruction::Construct,RaceConstruction::Release,&construction);
        row=construction.result;
    }
    scroller.AppendDatum(row);
}
void ChallengeSeriesScreen::FillRaces() {
    scroller.ClearData();
    auto* const bin=Database()->FindBin(0x13);
    for (unsigned index=0;index<CodeAt<unsigned NFS_THISCALL(void*)>(0x005dcf70u)(bin);++index) {
        const unsigned hash=bin->EventHash(0xa7ef40efu,index);
        auto* const race=Database()->FindByEventHash(hash);
        if (::nfs::frontend::ContentMode::Current()!=0) {
            if (Allowed_7a4590(race)) {
                volatile unsigned raceWord=reinterpret_cast<unsigned>(race);
                AddRace(raceWord);
            }
            continue;
        }
        if (Allowed_576a20(race->EventHash())==0) continue;
        const unsigned char unlocked=CodeAt<unsigned char(int,unsigned,int)>(0x00576790u)(1,race->EventHash(),0);
        volatile unsigned raceWord=reinterpret_cast<unsigned>(race);
        AddRace(raceWord);
        auto* row=static_cast<ChallengeRaceRow*>(scroller.DatumAt(__builtin_bit_cast(int,static_cast<unsigned>(Count(&scroller.data))-1u)));
        At<unsigned char>(row,0x16)=unlocked==0 ? 1 : 0;
        if (CodeAt<unsigned char NFS_THISCALL(void*,unsigned,int)>(0x005dca70u)(Database(),hash,1)!=0) {
            row=static_cast<ChallengeRaceRow*>(scroller.DatumAt(__builtin_bit_cast(int,static_cast<unsigned>(Count(&scroller.data))-1u)));
            At<unsigned char>(row,0x17)=1;
        }
    }
    View(this)->scroller.languageHash=0x0790ce49u;
    scroller.ScrollToIndex(0);
    using Refresh=void NFS_THISCALL(void*);
    At<Refresh*>(reinterpret_cast<void*>(View(this)->scroller.table),8)(&scroller);
}
} // namespace nfs::frontend
