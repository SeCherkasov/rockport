#include "game/sim/interface_index_storage.h"
#include "game/camera/controllers/player_camera_frame.h"
#include "core/original_data/shared/objects.h"
#include "core/hook.h"

namespace nfs::math {
void PermuteMatrixAxes(float* destination, const float* source);
}

namespace nfs::camera {
namespace {
template<class T> T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

struct PlayerBody;
struct PlayerBodyCallbacks {
    unsigned char unk_00[0x20];
    const float* NFS_THISCALL (*position)(PlayerBody*);
    unsigned char unk_24[0x1c];
    void NFS_THISCALL (*matrix)(PlayerBody*, float*);
};
struct __attribute__((may_alias)) PlayerBody {
    const PlayerBodyCallbacks* volatile callbacks;
};
struct PlayerVehicle;
struct PlayerVehicleCallbacks {
    unsigned char unk_00[0x54];
    PlayerBody* NFS_THISCALL (*body)(PlayerVehicle*);
};
struct __attribute__((may_alias)) PlayerVehicle {
    const PlayerVehicleCallbacks* volatile callbacks;
};
struct PlayerCameraSource;
struct PlayerCameraSourceCallbacks {
    unsigned char unk_00[4];
    PlayerVehicle* NFS_THISCALL (*vehicle)(PlayerCameraSource*);
};
struct __attribute__((may_alias)) PlayerCameraSource {
    const PlayerCameraSourceCallbacks* volatile callbacks;
};
static_assert(__builtin_offsetof(PlayerBodyCallbacks, position) == 0x20);
static_assert(__builtin_offsetof(PlayerBodyCallbacks, matrix) == 0x40);
static_assert(__builtin_offsetof(PlayerVehicleCallbacks, body) == 0x54);
static_assert(__builtin_offsetof(PlayerCameraSourceCallbacks, vehicle) == 4);

__attribute__((noipa)) void CaptureIncoming(PlayerCameraFrame* frame) {
    frame->CapturePlayer();
}
} // namespace

void PlayerCameraFrame::InitializeIdentity() {
    for (unsigned index = 0; index != 16; ++index)
        words[index] = index % 5 == 0 ? 0x3f800000u : 0u;
}

void PlayerCameraFrame::PublishPosition(const float* position) {
    // Native47EF51..63 holds X and Y before publishing any output. Z is
    // transported raw; the negation and Y store retain their F32 rounding.
    unsigned rawZ;
    asm volatile("flds (%[point])\n\tmovl 8(%[point]),%[z]\n\t"
                 "fchs\n\tflds 4(%[point])\n\t"
                 "movl %[z],%[outZ]\n\tfxch %%st(1)\n\t"
                 "fstps %[outX]\n\tfstps %[outY]"
        : [z] "=&r"(rawZ), [outZ] "=m"(words[12]),
          [outX] "=m"(words[13]), [outY] "=m"(words[14])
        : [point] "r"(position)
        : "memory", "st", "st(1)");
}

void PlayerCameraFrame::CaptureBody(void* rawBody) {
    auto* body = static_cast<PlayerBody*>(rawBody);
    // Keep the acquired body across callbacks even if its original result
    // cell is aliased. Its table is read again for the position callback.
    asm volatile("" : "+r"(body) : : "memory");
    float physicsMatrix[16];
    body->callbacks->matrix(body, physicsMatrix);
    math::PermuteMatrixAxes(reinterpret_cast<float*>(this), physicsMatrix);
    const float* const position = body->callbacks->position(body);
    PublishPosition(position);
}

void PlayerCameraFrame::CapturePlayer() {
    InitializeIdentity();
    if (Global<unsigned>(::nfs::sim::RegisteredInterfaceIndices::Address(::nfs::sim::kWorldPlayerCountOffset)) == 0) return;
    PlayerCameraSource* const source = *Global<PlayerCameraSource**>(::nfs::sim::RegisteredInterfaceIndices::Address(::nfs::sim::kWorldPlayerWordsOffset));
    if (source == nullptr) return;
    PlayerVehicle* const vehicle = source->callbacks->vehicle(source);
    PlayerBody* const body = vehicle->callbacks->body(vehicle);
    if (body != nullptr) CaptureBody(body);
}

__attribute__((naked)) void CapturePlayerCameraFrame() {
    asm volatile("pushl %%ebp\n\t.cfi_def_cfa_offset 8\n\t"
                 ".cfi_offset %%ebp,-8\n\tmovl %%esp,%%ebp\n\t"
                 ".cfi_def_cfa_register %%ebp\n\tpushl %%esi\n\t"
                 "call %P[capture]\n\taddl $4,%%esp\n\tpopl %%ebp\n\t"
                 ".cfi_restore %%ebp\n\t.cfi_def_cfa %%esp,4\n\tret"
        : : [capture] "i"(&CaptureIncoming) : "memory");
}
} // namespace nfs::camera

NFS_BIND_CODE(0x0047eed0, nfs::camera::CapturePlayerCameraFrame);
NFS_DIAGNOSTIC_CODE(0x0047eed0, nfs::camera::CapturePlayerCameraFrame);
