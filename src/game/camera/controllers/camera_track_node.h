#pragma once
#include <cstddef>
#include "core/original.h"

namespace nfs::camera {
struct CameraTrackSampleIncoming;

// One 0x84-byte ICE track row. Only fields used by the three native methods
// are named; the remaining payload belongs to the track format.
struct CameraTrackNode {
    unsigned char active;
    unsigned char unk_01[3];
    unsigned char eyeKind;
    unsigned char lookKind;
    unsigned char unk_06[0x0e];
    float span[2];
    float eye[2][3];
    float look[2][3];
    float width[2];
    float height[2];
    unsigned char unk_5c[0x28];

    void ReadEye(unsigned index, void* output);
    void ReadLook(unsigned index, void* output);
    void ReadWorldEye(unsigned index, void* output);
    void ReadWorldLook(unsigned index, void* output);
    float Span(unsigned index) const;
    static void SampleSide(CameraTrackSampleIncoming& incoming);
    static void SampleWorldSide(CameraTrackSampleIncoming& incoming);
private:
    void ReadPoint(unsigned offset, unsigned kindOffset, unsigned index, void* output);
};
static_assert(sizeof(CameraTrackNode) == 0x84);
static_assert(offsetof(CameraTrackNode, eye) == 0x1c);
static_assert(offsetof(CameraTrackNode, look) == 0x34);
static_assert(offsetof(CameraTrackNode, width) == 0x4c);
static_assert(offsetof(CameraTrackNode, height) == 0x54);
#if defined(__x86_64__)
struct __attribute__((may_alias)) CameraTrackSampleIncoming {
    void* volatile eyeDelta;
    void* volatile lookDelta;
    void* volatile width;
    void* volatile height;
    CameraTrackNode* volatile node;
    volatile unsigned side;
    const void* volatile table;
};
#endif

void NFS_THISCALL ReadCameraTrackEye(CameraTrackNode*, unsigned, void*);
void NFS_THISCALL ReadCameraTrackLook(CameraTrackNode*, unsigned, void*);
void NFS_THISCALL SampleCameraTrackSide(void* context, void* eyeDelta, void* lookDelta,
                                      void* width, void* height, CameraTrackNode*,
                                      unsigned side, const void* table);
} // namespace nfs::camera
