#pragma once

namespace nfs::audio {
// Library callbacks share a signed-byte count and may change the registry
// while a dispatch is in progress. Entries are cdecl and consume no words.
class SoundCallbackRegistry final {
public:
    using Callback = void();
    static int Append(Callback*) __attribute__((naked, noipa));
    static int Remove(Callback*) __attribute__((naked, noipa));
    // Disabled/empty dispatch retains incoming EAX; a completed iteration
    // leaves the freshly sign-extended count in EAX.
    static unsigned Dispatch() __attribute__((naked, noipa));
    // CooperativeTimers supplies two words; the native relay ignores both.
    static void Pump(unsigned argument, int lateness) __attribute__((naked, noipa));
private:
    static int AppendIncoming(Callback* const volatile*)
        __attribute__((noipa, force_align_arg_pointer));
    static int RemoveIncoming(Callback* const volatile*)
        __attribute__((noipa, force_align_arg_pointer));
};
} // namespace nfs::audio
