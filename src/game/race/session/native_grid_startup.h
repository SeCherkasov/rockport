#pragma once
#include <deque>
namespace nfs::race::native {
// Narrow owned delivery of the two actual startup notifications. Collection,
// readiness polling and drain are distinct Scheduler service boundaries.
class NativeGridStartup {
public:
    enum class Event {NISComplete,LoadingComplete};
    void WaitForNis() {waiting_=true;}
    void NisFinished() {collectPending_=true;}
    void Collect() {
        if(collectPending_) {collectPending_=false;events_.push_back(Event::NISComplete);}
    }
    void ArmLoading() {loadingArmed_=1;}
    unsigned char& LoadingArmed() {return loadingArmed_;}
    void PostLoadingComplete() {events_.push_back(Event::LoadingComplete);}
    bool Waiting() const {return waiting_;}
    void Started() {waiting_=false;}
    template<class Consumer> bool Drain(Consumer&& consume) {
        while(!events_.empty()) {
            const auto event=events_.front();events_.pop_front();
            if(!consume(event))return false;
        }
        return true;
    }
private:
    bool waiting_=false,collectPending_=false;
    unsigned char loadingArmed_=0;
    std::deque<Event> events_;
};
}
