#pragma once

namespace nfs::render {

class ColourTreatmentRenderer final {
public:
    static bool Enabled();
    static void Render(void* parameters, unsigned char direct, unsigned char enabled);

private:
    struct RenderArguments;
    friend struct ColourTreatmentRendererEntry;
    static void RenderBorrowed(void* parameters, RenderArguments& arguments);
    static unsigned BuildColour(void* parameters, RenderArguments& arguments);
    static void PublishColour(unsigned colour, unsigned char direct);
};

}  // namespace nfs::render
