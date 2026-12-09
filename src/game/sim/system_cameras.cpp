#include "game/sim/system.h"
#include "game/math/vectors/vector_constants.h"

#include "core/field.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "game/camera/controllers/cameramover.h"
#include "core/original_data/shared/objects.h"
#include <atomic>

namespace nfs::sim {
namespace {
using camera::CameraMover;

struct CameraPosition {
    unsigned char unknown[0x40];
    float x;
    float y;
    float z;
};
struct CameraSubject {
    unsigned char unknown[0x94];
    unsigned identity;
};
struct CameraCallbacks {
    void* unknown[4];
    using Subject = CameraSubject* NFS_THISCALL(CameraMover*);
    Subject* subject;
};
static_assert(offsetof(CameraPosition, x) == 0x40);
static_assert(offsetof(CameraPosition, z) == 0x48);
static_assert(offsetof(CameraSubject, identity) == 0x94);
static_assert(offsetof(CameraCallbacks, subject) == 0x10);

class CameraView {
public:
    explicit CameraView(unsigned head) : head_(head) {}

    CameraMover* FirstMover() const {
        const unsigned node = FirstNode();
        if (node == head_ || node == 0u || node == 4u) return nullptr;
        return reinterpret_cast<CameraMover*>(node - 4u);
    }

    CameraSubject* Subject() const {
        // The head is read again after publishing the position. Unlike the
        // first lookup, native 6ecfaa/6ed024 does not test owner == nullptr.
        const unsigned node = FirstNode();
        const unsigned owner = node != head_ && node != 0u ? node - 4u : 0u;
        auto* const mover = Opaque(reinterpret_cast<CameraMover*>(owner));
        const auto* const callbacks =
            reinterpret_cast<const CameraCallbacks*>(mover->field_0);
        return callbacks->subject(mover);
    }

private:
    unsigned FirstNode() const { return *reinterpret_cast<const unsigned*>(head_); }
    unsigned head_;
};

template <class T> T ReadValue(const T* source) {
    T value;
    __builtin_memcpy(&value, source, sizeof(value));
    std::atomic_signal_fence(std::memory_order_seq_cst);
    return value;
}

template <class T> void WriteValue(unsigned* destination, unsigned offset, T value) {
    StoreWord(destination, offset, value);
    // These are compiler ordering points, not inter-thread synchronization.
    // A view or a position source may alias a destination word.
    std::atomic_signal_fence(std::memory_order_seq_cst);
}

void PublishPosition(unsigned* destination, const CameraMover* mover) {
    const auto* const source = static_cast<const CameraPosition*>(mover->field_1c);
    const float third = ReadValue(&source->z);
    const float first = ReadValue(&source->x);
    const float second = ReadValue(&source->y);
    WriteValue(destination, 0u, -second);
    WriteValue(destination, 4u, third);
    WriteValue(destination, 8u, first);
    WriteValue(destination, 12u, 0x3f800000u);
}
}  // namespace

void SimSystem::FetchCameras() {
    const auto* const zeros = ::nfs::math::vectorConstants.zeroWords;
    WriteValue(firstCamera, 0u, ReadValue(zeros));
    WriteValue(firstCamera, 4u, ReadValue(zeros + 1));
    WriteValue(firstCamera, 8u, ReadValue(zeros + 2));
    WriteValue(firstCamera, 12u, ReadValue(zeros + 3));
    WriteValue(&firstCameraSubject, 0u, 0u);
    WriteValue(&secondCameraSubject, 0u, 0u);

    const CameraView primary(NFS_AT(bss_00919650, 0x44u));
    if (CameraMover* const mover = primary.FirstMover()) {
        PublishPosition(firstCamera, mover);
        if (CameraSubject* const subject = primary.Subject())
            WriteValue(&firstCameraSubject, 0u, ReadValue(&subject->identity));
    }

    const CameraView secondary(NFS_AT(bss_009196C0, 0x44u));
    CameraMover* const mover = secondary.FirstMover();
    if (mover == nullptr) {
        const unsigned a = ReadValue(firstCamera);
        const unsigned b = ReadValue(firstCamera + 1);
        const unsigned c = ReadValue(firstCamera + 2);
        const unsigned d = ReadValue(firstCamera + 3);
        WriteValue(secondCamera, 0u, a);
        WriteValue(secondCamera, 4u, b);
        WriteValue(secondCamera, 8u, c);
        WriteValue(secondCamera, 12u, d);
        return;
    }
    PublishPosition(secondCamera, mover);
    if (CameraSubject* const subject = secondary.Subject())
        WriteValue(&secondCameraSubject, 0u, ReadValue(&subject->identity));
}

void NFS_THISCALL SimSystem_FetchCameras(void* self) {
    static_cast<SimSystem*>(self)->FetchCameras();
}
}  // namespace nfs::sim

NFS_BIND_CODE(0x006ecf20, nfs::sim::SimSystem_FetchCameras);
NFS_DIAGNOSTIC_CODE(0x006ecf20, nfs::sim::SimSystem_FetchCameras);
