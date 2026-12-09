#pragma once

namespace nfs::car {
struct CarModelRenderArguments;

// Submits one tagged car model slot to the shared model renderer.
class CarModelRenderer final {
public:
    static void RenderPart(void* view, void* part, void* transform,
                           void* lightContext, unsigned flags);
private:
    friend struct CarModelRendererEntries;
    static void RenderArguments(CarModelRenderArguments& arguments);
};
}  // namespace nfs::car
