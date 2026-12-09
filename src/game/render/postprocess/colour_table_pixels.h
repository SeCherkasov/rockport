#pragma once

namespace nfs::render {
struct ColourTableTarget {
    virtual volatile unsigned* Map(void* texture) = 0;
    virtual unsigned Unmap(void* texture, bool submitted) = 0;
};

struct ColourTableSettings {
    void* square;
    void* ramp;
    int squareSize;
    int rampCount;
    unsigned strength[4];
    float pivot;
    float bend;
    unsigned cachedStrength[4];
    unsigned cachedBend;
};
struct ColourGradeFrame {
    ColourTableSettings tables;
    float low[5], high[5];
    float scale, blend;
    unsigned cachedPivot;
    bool pivotInitialized, tablesReady;
    int current;
};
struct ColourGradePasses : ColourTableTarget {
    virtual void SetColourMask(unsigned mask) = 0;
    virtual bool Split() const = 0;
    virtual void Draw(int target, int source, unsigned pass) = 0;
    // The display target is separate from the indexed intermediate surfaces.
    virtual void DrawToDisplay(int source, unsigned pass) = 0;
};
void RenderColourGrade(ColourGradeFrame&, float blend, const volatile unsigned char& direct, ColourGradePasses&);
void BakeColourGrading(ColourTableSettings&, ColourTableTarget&);
unsigned BakeColourStrip(const float* parameters, void* const volatile& texture,
                         const volatile unsigned& count, ColourTableTarget&, bool submitted);
}
