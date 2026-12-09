#pragma once
namespace nfs::race {
// RaceStatus602C80/FinishFrameLoading: preserve query order and conditional
// LoadPending consumption. The caller owns registration and event draining.
template<class Services>
void PollRaceLoading(unsigned char& armed,Services& services) {
    if(armed==0)return;
    const bool held=services.HasUnreadyAudible()||services.HasUnreadyRenderable()||
                    !services.StockCarsStopped();
    const bool loading=services.LoadingInProgress();
    const bool busy=services.ListenerBusy();
    if(held||busy||(loading&&services.LoadPending()))return;
    services.PostLoadingComplete();
    armed=0;
}
}
