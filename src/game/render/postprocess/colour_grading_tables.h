#pragma once

namespace nfs::render {

class ColourGradingTables final {
public:
    static void Rebuild();
    static unsigned AdjustPackedColour(unsigned colour);

    static const volatile float& RampBend() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
        return rampBend_;
#else
        return *reinterpret_cast<const volatile float*>(0x008f94f0u);
#endif
    }

private:
    struct Workspace;
    static void BuildSquare(Workspace& work);
    static unsigned SampleSquare(Workspace& work);
    static void* PublishSquareCache();
    static void BuildRamp(Workspace& work, void* texture);
    static long double ShapeRamp(long double sample);
    static void PublishRampCache();
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    static const volatile float rampBend_;
#endif
};

}  // namespace nfs::render
