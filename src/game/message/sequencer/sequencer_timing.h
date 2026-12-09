#pragma once
namespace nfs::message {

struct TimedSpan {
    const float* times;
    void* const* lists;
    unsigned count;
    float endTime;
};
struct SequencerPlayback {
    float currentTime, progress, rate, resumeTime;
    TimedSpan* span;
};
struct SequencerDelivery {
    virtual bool Accept(SequencerPlayback&) = 0;
    virtual void Fire(void* list) = 0;
    virtual bool Terminate(SequencerPlayback&, unsigned token, unsigned timeBits) = 0;
    virtual bool Resumed(SequencerPlayback&, unsigned value) = 0;
};
float ResumedSequencerTime(float elapsed, float countdown, float current);
bool AdvanceSequencer(SequencerPlayback&, unsigned token, unsigned timeBits, SequencerDelivery&);
bool FinishSequencerResume(SequencerPlayback&, float elapsed, unsigned value, SequencerDelivery&);

}
