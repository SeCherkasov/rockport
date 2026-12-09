#pragma once

namespace nfs::lua {

// Cinematic script commands own their event credits and immediate notifications.
class ScriptCinematicRequests final {
public:
    static void __attribute__((naked, noipa)) SetCamera(
        const char* first, const char* second);
    static void __attribute__((naked, noipa)) PlaySequence(
        void* marker, const char* scene, const char* type, int track,
        const char* before, const char* after);

private:
    struct CameraRequest;
    struct SequenceRequest;
    static void ConstructCamera(void* payload);
    static void UnwindCamera(void* payload);
    static void DeliverGameplayMoment();
    static void ConstructSequence(void* payload);
    static void UnwindSequence(void* payload);
    static void NotifySequenceCompleted(unsigned volatile* actual, const char* name);
    static void __attribute__((noipa)) SetCameraIncoming(unsigned volatile* actual);
    static void __attribute__((noipa)) PlaySequenceIncoming(unsigned volatile* actual);
};

} // namespace nfs::lua
