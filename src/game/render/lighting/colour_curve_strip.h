#pragma once

namespace nfs::render {

// Bakes the three colour curves of a shader parameter record into its strip.
// The parameter record remains borrowed; the shared surface is read afresh.
class ColourCurveStrip final {
public:
    explicit ColourCurveStrip(const void* parameters) : parameters_(parameters) {}
    unsigned Bake() const;
    // The void frame producer discards the synchronous upload result.
    void BakeSubmitted() const;

private:
    const void* parameters_;
    void* Fill() const;
    unsigned SamplePixel(float position) const;
    static unsigned SampleChannel(float position, const void* curve);
    static long double NextPosition(float position);
    static void StorePosition(volatile float& position, long double next);
};

}  // namespace nfs::render
