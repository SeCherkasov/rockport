#pragma once

#include "core/original_data/copy.h"

namespace nfs::copy {

// Neighboring address points share their original backing; users name the
// particular scalar, token or dispatch interface they borrow.
struct PackedAngleAndServerToken {
    float packedAngleDegreesPerUnit;
    char jr2ServerToken[10];
    std::uint8_t unk_0e[2];
};
static_assert(offsetof(PackedAngleAndServerToken, jr2ServerToken) == 0x4);
static_assert(offsetof(PackedAngleAndServerToken, unk_0e) == 0xe);
static_assert(sizeof(PackedAngleAndServerToken) == 0x10);

struct CameraNoiseAndInterfaceDispatch {
    float cameraShakeNoiseScale;
    NfsCodePtr sampleStorageBaseDispatch[2];
    NfsCodePtr registeredInterfaceBaseDispatch[7];
};
static_assert(offsetof(CameraNoiseAndInterfaceDispatch, sampleStorageBaseDispatch) == 0x4);
static_assert(offsetof(CameraNoiseAndInterfaceDispatch, registeredInterfaceBaseDispatch) == 0xc);
static_assert(sizeof(CameraNoiseAndInterfaceDispatch) == 0x28);

struct SharedScaleAndMomentToken {
    float sharedFloat300;
    char gameplayMomentEventToken[16];
};
static_assert(offsetof(SharedScaleAndMomentToken, gameplayMomentEventToken) == 0x4);
static_assert(sizeof(SharedScaleAndMomentToken) == 0x14);

struct CameraAndSampleDispatch {
    NfsCodePtr cameraWordArrayPolicyDispatch[6];
    NfsCodePtr cameraSecondaryArrayPolicyDispatch[6];
    NfsCodePtr cameraSampleBufferDispatch[2];
    NfsCodePtr cameraDirectorActionDispatch[7];
    NfsCodePtr cameraMoverDispatch[18];
};
static_assert(offsetof(CameraAndSampleDispatch, cameraSecondaryArrayPolicyDispatch) == 0x18);
static_assert(offsetof(CameraAndSampleDispatch, cameraSampleBufferDispatch) == 0x30);
static_assert(offsetof(CameraAndSampleDispatch, cameraDirectorActionDispatch) == 0x38);
static_assert(offsetof(CameraAndSampleDispatch, cameraMoverDispatch) == 0x54);
static_assert(sizeof(CameraAndSampleDispatch) == 0x9c);

extern NFS_COPY_READONLY float packedAngleDegreesPerUnit __asm__("packedAngleDegreesPerUnit");
extern NFS_COPY_READONLY float cameraShakeNoiseScale __asm__("cameraShakeNoiseScale");
extern NFS_COPY_READONLY float sharedFloat300 __asm__("sharedFloat300");

namespace raw {
extern unsigned char packedAngleDegreesPerUnit[] __asm__("packedAngleDegreesPerUnit");
extern unsigned char jr2ServerToken[] __asm__("jr2ServerToken");
extern unsigned char cameraShakeNoiseScale[] __asm__("cameraShakeNoiseScale");
extern unsigned char sampleStorageBaseDispatch[] __asm__("sampleStorageBaseDispatch");
extern unsigned char registeredInterfaceBaseDispatch[] __asm__("registeredInterfaceBaseDispatch");
extern unsigned char sharedFloat300[] __asm__("sharedFloat300");
extern unsigned char gameplayMomentEventToken[] __asm__("gameplayMomentEventToken");
extern unsigned char cameraWordArrayPolicyDispatch[] __asm__("cameraWordArrayPolicyDispatch");
extern unsigned char cameraSecondaryArrayPolicyDispatch[] __asm__("cameraSecondaryArrayPolicyDispatch");
extern unsigned char cameraSampleBufferDispatch[] __asm__("cameraSampleBufferDispatch");
extern unsigned char cameraDirectorActionDispatch[] __asm__("cameraDirectorActionDispatch");
extern unsigned char cameraMoverDispatch[] __asm__("cameraMoverDispatch");
}  // namespace raw

namespace at {
inline constexpr unsigned packedAngleDegreesPerUnit = 0x00894958u;
inline constexpr unsigned jr2ServerToken = 0x0089495cu;
inline constexpr unsigned cameraShakeNoiseScale = 0x00894968u;
inline constexpr unsigned sampleStorageBaseDispatch = 0x0089496cu;
inline constexpr unsigned registeredInterfaceBaseDispatch = 0x00894974u;
inline constexpr unsigned sharedFloat300 = 0x00894ae4u;
inline constexpr unsigned gameplayMomentEventToken = 0x00894ae8u;
inline constexpr unsigned cameraWordArrayPolicyDispatch = 0x00894b74u;
inline constexpr unsigned cameraSecondaryArrayPolicyDispatch = 0x00894b8cu;
inline constexpr unsigned cameraSampleBufferDispatch = 0x00894ba4u;
inline constexpr unsigned cameraDirectorActionDispatch = 0x00894bacu;
inline constexpr unsigned cameraMoverDispatch = 0x00894bc8u;
}  // namespace at

}  // namespace nfs::copy
