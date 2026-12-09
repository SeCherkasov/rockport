#pragma once

namespace nfs::lua {

// Chooses the post-race UI and owns construction of its queued events.
class PostRacePresentation {
public:
    static void Show(bool won);
    static void ShowWinning();
    static void ShowLosing();
    static bool ShowOnline();

private:
    enum class Screen { Milestones, Pause, Results };
    struct Construction;
    static void ShowIncoming(const volatile unsigned char* won)
        __attribute__((noinline, noipa));
    static void ShowPursuit(bool won, bool music);
    static void SendPursuitControl(unsigned kind);
    static void ShowPhotoFinish();
    static void Queue(Screen screen);
    static void Construct(void* context);
    static void Rollback(void* context);
};

} // namespace nfs::lua
