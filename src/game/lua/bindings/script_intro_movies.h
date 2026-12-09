#pragma once

namespace nfs::lua {

// Script requests select an intro and transfer constructed events to the arena.
class ScriptIntroMovies final {
public:
    static void __attribute__((naked, noipa)) BeginSafehouseIntro(void* activity);
    static void PlayTutorial();

private:
    struct MovieRequest;
    static void PublishSafehouseActivity(void* activity);
    static const char* SelectTutorial();
    static void NotifyMovieFinished();
    static void ConstructMovie(void* payload);
    static void UnwindMovie(void* payload);
    static void __attribute__((noipa)) BeginSafehouseIncoming(
        unsigned volatile* actualActivity);
};

} // namespace nfs::lua
