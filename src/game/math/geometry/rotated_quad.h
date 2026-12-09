#pragma once
namespace nfs::math {
    // The flare resource is the original 0x24-byte scalar record. Output is the
    // existing 0x94-byte quad packet; only the fields written by 0x6C0160 change.
    void BuildRotatedFlareQuad(void* output,const void* record,float opacityScale,     float span,float across,float down,float opacity,float viewportWidth);
}
