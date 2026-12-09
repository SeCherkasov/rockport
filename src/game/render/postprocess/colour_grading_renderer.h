#pragma once

namespace nfs::render {

class ColourGradingRenderer final {
public:
    static void Render(float blend, unsigned char direct);

private:
    struct RenderArguments;
    friend struct ColourGradingRendererEntry;

    static void RenderBorrowed(RenderArguments& arguments);
    static void BlendSettings(RenderArguments& arguments);
    static void RefreshTables();
    static void RenderPasses(unsigned char direct);
};

}  // namespace nfs::render
