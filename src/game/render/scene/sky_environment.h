#pragma once

namespace nfs::render {
struct SceneModel;
struct SceneView;
struct SkyModelArguments;
struct SkyColourArguments;

struct __attribute__((may_alias)) SkyTransform {
    volatile float cells[16];
};
static_assert(sizeof(SkyTransform) == 0x40);

// Owns the sky's model registration, texture selection and colour table use.
class SkyEnvironment final {
public:
    static __attribute__((always_inline)) inline SkyTransform& ModelTransform() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
        return modelTransform_;
#else
        return *reinterpret_cast<SkyTransform*>(0x00987F10u);
#endif
    }
    static void LoadTrackModel();
    static void SeedTextureHashes();
    static void Reset();
    static int InitializeModel(SceneModel* model, void* matrix, void* key);
    static void ReleaseSceneryModels(void* key);
    static void SelectTextures(int index);
    static void BlendColour(const SceneView* view, int index, float* first,
                            float* second, float* third, float* fourth);
private:
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    alignas(16) static SkyTransform modelTransform_;
#endif

    friend struct SkyEnvironmentEntries;
    static int InitializeModelArguments(SkyModelArguments& arguments);
    static void BlendColourArguments(SkyColourArguments& arguments);
    static void PublishTrackTextures();
    static void ClearTrackTextures();
};
}  // namespace nfs::render
