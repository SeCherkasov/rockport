#pragma once

namespace nfs::render {

class FrontendTextures final {
public:
    static void ResolveDefaults();
    static void QueueCubeMap();
    static void UnloadCubeMap();
    static void OnCubeFaceLoaded();

    // Prepare all authored garage variants before publishing the Xbox profile.
    // The baseline managed cube and its asynchronous loader remain independent.
    static bool PrepareProfileCubes(void* device);
    static void ReleaseProfileCubes();
    static void* EnvironmentCube(void* baseline);

private:
    static unsigned TaggedHash(int variant, const char* name);
    static void FormatName(char* destination, int variant, const char* name);
    static void UnloadIfPresent(unsigned key);
    static void CopyCubeFace(unsigned face, const char* name);
};

}  // namespace nfs::render
