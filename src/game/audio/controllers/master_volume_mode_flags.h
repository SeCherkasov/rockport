#pragma once
namespace nfs::audio {
// UpdateModeFlags4B59F0. The context owns actual publications and reacquires
// its mode/owner after the prior stores, including legacy aliasing cases.
template<class Context>
void PublishMasterVolumeModeFlags(Context& context) {
    (void)context.Mode();
    context.Publish(6,(context.Requested()&0x3483bu)!=0?32767u:0u);
    context.Publish(7,context.MovieFive()?32767u:0u);
    const bool breaker=context.Mode()==10u;
    context.Publish(8,breaker?32767u:0u);
    context.PostBreaker(breaker);
}
}
