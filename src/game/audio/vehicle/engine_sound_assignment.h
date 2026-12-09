#pragma once

namespace nfs::audio {

// Assigns engine sounds to the racers that have not been marked yet.
class EngineSoundAssignment final {
public:
    static void Assign();

private:
    struct Assignment;
    static void Run(void* payload);
    static void Cleanup(void* payload);
    static void CleanupOne(void* payload);
};

}  // namespace nfs::audio
