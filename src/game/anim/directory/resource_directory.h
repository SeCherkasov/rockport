#pragma once

namespace nfs::anim {

// Chunk identifiers are file-format tags. The two table layouts are retained
// by their existing consumers; this owner publishes and unpublishes their data.
class AnimationResources {
public:
    enum class Table { Chunk37070, Chunk37060 };
    static void* PublishTable(Table table, void* chunk);
    static int LoadDirectory(void* chunk);
    static int UnloadDirectory(void* chunk);
    static void InitializeEngine();
};

}  // namespace nfs::anim
