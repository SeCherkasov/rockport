#pragma once

namespace nfs::render {
struct SceneModel;
struct ModelRenderArguments;

// Prepares model elements for the existing draw-record queue. The view,
// geometry, materials and textures remain borrowed from their owners.
class ModelRenderer final {
public:
    static void PrepareVisibleElements(void* view, SceneModel* model,
                                       void* transform, void* lightContext,
                                       unsigned flags, void* attachment);
    static void ResetMaterialHistograms();
private:
    friend struct ModelRendererEntries;
    static void PrepareArguments(void* view, ModelRenderArguments& arguments);
    static void PrepareArgumentsBody(void* view, ModelRenderArguments& arguments);
    static void RunPreparedArguments(void* payload);
    static void FinishPreparedArguments(void* payload);
};
}  // namespace nfs::render
