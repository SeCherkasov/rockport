#if defined(__i386__)
#include "game/audio/state/listener_vectors.h"
#include "game/audio/controllers/object_position_sound_detail.h"
#include "game/memory/allocation/heap.h"
namespace nfs::audio {
using namespace objectpositiondetail;
ObjectPositionSoundController* ObjectPositionSoundController::Construct() {
    base.Initialize();
    unk_24 = 0; position = nullptr; unk_2c = nullptr; referencePosition = nullptr;
    unk_48 = 0; unk_49 = 0; unk_4a = 0; segment = 0;
    StoreWord(&firstDistance, 0, 0u); StoreWord(&previousFirstDistance, 0, 0u);
    StoreWord(&secondDistance, 0, 0u); StoreWord(&previousSecondDistance, 0, 0u);
    base.vtable = NFS_AT_INT(rdata_008970F8);
    return this;
}
void ObjectPositionSoundController::Destroy() {
    static_cast<volatile ObjectPositionSoundController*>(this)->base.vtable =
        NFS_AT_INT(rdata_00896AF0);
    base.Destroy();
}
ObjectPositionSoundController* ObjectPositionSoundController::Delete(const volatile unsigned& flags) {
    Destroy();
    const auto& byte = reinterpret_cast<const volatile unsigned char&>(flags);
    if ((byte & 1) != 0 && this != nullptr) memory::HeapFree(this);
    return this;
}
unsigned ObjectPositionSoundController::ClearSources() {
    position = nullptr; unk_2c = nullptr; return 0;
}
void ObjectPositionSoundController::SelectNearer(volatile unsigned& tagWord) {
    auto* self = this; Hold(self);
    if (self->position == nullptr) return;
    self->segment = tagWord;
    if (At<int>(NFS_OBJ(bss_00911FA8, .field_00), 0x64) == 0) {
        Global<unsigned>(NFS_AT_INT(bss_009121CC)) = 0;
        self->segment = 0;
    } else {
        Global<unsigned>(NFS_AT_INT(bss_009121CC)) = 1;
        // Native reload follows the global publication; its alias is observable.
        const float* place = reinterpret_cast<const float*>(RawWord(self, 0x28));
        const float x = place[0], y = place[1];
        volatile float nearX = Wide(x) - Constant(NFS_ADDR(ListenerCarPlanarPositions()[0].x));
        volatile float nearY = Wide(y) - Constant(NFS_ADDR(ListenerCarPlanarPositions()[0].y));
        // Native4B6094 overwrites the actual incoming tag cell with nearY.
        tagWord = std::bit_cast<unsigned>(static_cast<float>(nearY));
        // Raw loads carry a memory boundary: neither coordinate may be fetched
        // before the physical incoming-cell publication above (native4B6094).
        volatile float farX = Wide(x) - ReadFloat(&ListenerCarPlanarPositions()[1].x, 0);
        const long double farY = Wide(y) - ReadFloat(&ListenerCarPlanarPositions()[1].y, 0);
        const long double near = Root(Wide(nearY) * nearY + Wide(nearX) * nearX);
        const long double far = Root(farY * farY + Wide(farX) * farX);
        self->segment = far > near ? 0 : 1;
    }
    UpdateDistances(self);
}
}  // namespace nfs::audio

#endif
