#pragma once

namespace nfs::init {

// Startup sequencing for the existing resource loader. ResourceFile retains
// ownership of the bundle; this service does not introduce a second lifetime.
class GlobalResourceLoad {
public:
    static unsigned LoadStartupBundle();
    // Physical EAX is retained for address-bound startup callers.
    static unsigned LoadGlobalChunks();

private:
    static void LoadMemoryFile();
    static void LoadMainAttributes(unsigned& sizeScratch);
    static void QueueGlobalBundles();
    static void QueueLanguageAndScreen(unsigned& requestScratch);
    static void RenderStartupAndQueueTextures();
    static void InitializeStreamingAndSound();
    static void ReleaseMemoryFile();
    static void CheckMediaAvailability();
    static unsigned LoadFrontendAttributes(unsigned (&scratch)[2]);
    static void RequestBundle();
    static unsigned WaitForIdle();
    static void YieldOnce();
};

}  // namespace nfs::init
