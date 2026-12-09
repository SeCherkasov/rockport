#pragma once

namespace nfs::frontend {

// Coordinates the published movie request and the frontend package queue.
// This is an operation interface, not an overlay on the engine or movie player.
class MovieScreenTransition {
public:
    static void Request(const char* name);
    static void CompleteAndNotify();

private:
    struct Opening {
        bool replace;
        const char* package;
    };

    static void PublishMovieName(const char* name);
    static bool ReplacesActivePackage();
    static const char* SelectMoviePackage();
    static void Enqueue(Opening opening);
    static void NotifyAndPopMovie();
    static void StartFadeIn();
};

}  // namespace nfs::frontend
