#include "game/frontend/screens/arrayscrollermenu.h"
#include "game/frontend/legacy/uitrackmapstreamer.h"
#include "game/frontend/race/challenge_selection.h"
#include "game/frontend/race/challenge_series_detail.h"

namespace nfs::frontend {
struct ChallengeSeriesScreen::Lifetime {
    ChallengeSeriesScreen* screen;
    volatile unsigned* setup;
    Credit credit = Credit::None;
    unsigned reply = 0;
};
void ChallengeSeriesScreen::ReleaseStage(void* payload) {
    auto& state=*static_cast<Lifetime*>(payload);
    if (state.credit==Credit::None) return;
    const auto releaseOne=[](void* payload) {
        auto& state=*static_cast<Lifetime*>(payload);
        if (state.credit==Credit::Streamer) {
            state.credit=Credit::Base;
            Destroy_510a40(state.screen->mapStreamer);
        } else {
            state.credit=Credit::None;
            ::nfs::frontend::ArrayScrollerMenu::Destroy(state.screen);
        }
    };
    platform::RunWithRuntimeCleanup(releaseOne,ReleaseStage,payload);
}
void ChallengeSeriesScreen::ConstructBody(void* payload) {
    auto& state=*static_cast<Lifetime*>(payload);
    auto* const screen=state.screen;
    // Hold setup before the base can overwrite the physical incoming word.
    void* const setup=reinterpret_cast<void*>(*state.setup);
    ArrayScrollerMenu::Initialize(screen, setup, 4, 3, 1);
    state.credit=Credit::Base;
    View(screen)->base.table=NFS_AT(rdata_008B7B3C,0xc);
    View(screen)->scroller.table=NFS_AT(rdata_008B7B3C);
    View(screen)->currentEvent=0;
    ::nfs::frontend::UITrackMapStreamer::Construct(
        reinterpret_cast<::nfs::frontend::UITrackMapStreamer*>(screen->mapStreamer));
    state.credit=Credit::Streamer;
    View(screen)->trailingWord=0;
    challenge_selection::PendingEvent() = nullptr;
    screen->BuildIconRows(*state.setup);
    screen->BindMapWidget();
    screen->FillRaces();
    state.credit=Credit::None;
}
ChallengeSeriesScreen* ChallengeSeriesScreen::Initialize(volatile unsigned& setupWord) {
    Lifetime state{this,&setupWord};
    platform::RunWithRuntimeCleanup(ConstructBody,ReleaseStage,&state);
    return this;
}
void ChallengeSeriesScreen::DestroyBody(void* payload) {
    auto& state=*static_cast<Lifetime*>(payload);
    View(state.screen)->base.table=NFS_AT(rdata_008B7B3C,0xc);
    View(state.screen)->scroller.table=NFS_AT(rdata_008B7B3C);
    state.credit=Credit::Base;
    Destroy_510a40(state.screen->mapStreamer);
    state.credit=Credit::None;
    state.reply=::nfs::frontend::ArrayScrollerMenu::Destroy(state.screen);
}
unsigned ChallengeSeriesScreen::Destroy() {
    Lifetime state{this,nullptr};
    platform::RunWithRuntimeCleanup(DestroyBody,ReleaseStage,&state);
    return state.reply;
}
ChallengeSeriesScreen* ChallengeSeriesScreen::Delete(const volatile unsigned& flags) {
    Destroy();
    if ((*reinterpret_cast<const volatile unsigned char*>(&flags)&1u)!=0) memory::runtime::Release(this);
    return this;
}
struct ChallengeSeriesScreen::Allocation {
    void* const volatile* setup;
    ChallengeSeriesScreen* block=nullptr;
    ChallengeSeriesScreen* result=nullptr;
    bool armed=false;
};
void ChallengeSeriesScreen::AllocateBody(void* payload) {
    auto& state=*static_cast<Allocation*>(payload);
    state.block=static_cast<ChallengeSeriesScreen*>(memory::runtime::Allocate(sizeof(ChallengeSeriesScreen)));
    state.armed=true;
    if (state.block!=nullptr) {
        volatile unsigned setupWord=reinterpret_cast<unsigned>(*state.setup);
        state.result=state.block->Initialize(setupWord);
    }
    state.armed=false;
}
void ChallengeSeriesScreen::ReleaseAllocation(void* payload) {
    auto& state=*static_cast<Allocation*>(payload);
    if (!state.armed) return;
    state.armed=false;
    ::nfs::memory::runtime::Release(state.block);
}
ChallengeSeriesScreen* ChallengeSeriesScreen::Create(void* const volatile& setup) {
    Allocation state{&setup};
    platform::RunWithRuntimeCleanup(AllocateBody,ReleaseAllocation,&state);
    return state.result;
}
} // namespace nfs::frontend
