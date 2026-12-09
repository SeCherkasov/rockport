#pragma once

namespace nfs::anim {

struct WorldAnimationChunkEntries;

// Retail chunk headers select the record layout; records stay in the loaded
// resource image and are registered with the world animation directory.
class WorldAnimationChunks {
public:
    static int LoadEntities(void* chunk) __attribute__((noipa, force_align_arg_pointer));
    static int UnloadTree(void* chunk) __attribute__((noipa, force_align_arg_pointer));
    static int LoadTree(void* chunk) __attribute__((noipa));
    static int LoadTreeEntry(void* chunk) __attribute__((naked, noipa));
    static int LoadInstances(void* chunk);
    static int UnloadInstances(void* chunk);
    static int UnloadEntities(void* chunk);
    static int LoadDirectory(void* chunk);
    static int UnloadDirectory(void* chunk);

private:
    friend struct WorldAnimationChunkEntries;
    static int LoadTreeArgument(volatile unsigned& argument)
        __attribute__((noipa, force_align_arg_pointer));
    static int LoadDirectoryArgument(volatile unsigned& argument);
};

}  // namespace nfs::anim
