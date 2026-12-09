#pragma once

namespace nfs::render { struct SceneView; }

namespace nfs::world {
struct GrandSceneryCullInfo;
struct SceneryBucketItem;

// Submits a view's scenery bucket with the request's native state/filter policy.
class SceneryRenderer {
public:
    static void Render(GrandSceneryCullInfo& scenery, render::SceneView& view,
                       unsigned request);

private:
    friend struct SceneryRendererEntry;
    struct RenderArguments;
    struct Bucket;
    struct RequestPolicy;

    static unsigned RenderBorrowed(GrandSceneryCullInfo&, RenderArguments&);
    static Bucket* SelectBucket(GrandSceneryCullInfo&, RenderArguments&,
                                unsigned& index);
    static bool DescriptorVisible(unsigned descriptor);
    static unsigned BuildState(const RequestPolicy&, unsigned request,
                               unsigned descriptor, unsigned tag);
    static void SubmitItem(volatile SceneryBucketItem&, RenderArguments&, const RequestPolicy&,
                           unsigned request);
};
}  // namespace nfs::world
