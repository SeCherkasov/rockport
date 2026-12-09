#pragma once

namespace nfs::render {

struct SceneResourceLink;

// Three streamed scene-resource families share load/unload registrations.
class SceneResourceChunks final {
public:
    static int Load(void* chunk);
    static int Unload(void* chunk);
    static SceneResourceLink* MaterialAnchor();

private:
    static void LoadMaterial(void* payload);
    static void LoadEntryList(void* chunk);
    static void LoadTable(void* chunk);
    static void UnloadMaterial(void* payload);
    static void UnloadEntryList(void* chunk);
    static void UnloadTable(void* chunk);
};

}  // namespace nfs::render
