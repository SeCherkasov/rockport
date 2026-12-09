#include "game/car/legacy/class_008aa638.h"
#include "game/sim/object_lists.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/sim/object.h"
#include "game/car/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::car {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(*static_cast<void**>(object), offset);
}

using ThisArg67b650Fn = void NFS_THISCALL(void* self, void* arg);
using Void67b650Fn = void NFS_THISCALL(void* self);
using Pair67b650Fn = void NFS_THISCALL(void* self, unsigned a, unsigned b);

// This component is the +2C interface of its Sim::Object. The context borrows
// both views and performs only the old normal shutdown sequence.
class ComponentShutdown {
public:
    explicit ComponentShutdown(void* input)
        : self(input), obj(static_cast<Class_008AA638*>(input)),
          object(static_cast<unsigned char*>(input) - 0x2c) {}

    void RemoveTaskAndReleaseHeld() {
        if (void* const task = obj->field_e0) {
            reinterpret_cast<::nfs::sim::SimObject*>(object)->RemoveTask(task);
            obj->field_e0 = nullptr;
        }
        if (void* const held = At<void*>(self, 0xd8)) {
            if (obj->field_e5 == 0) {
                Slot<Void67b650Fn>(held, 0x60)(held);
                At<void*>(self, 0xd8) = nullptr;
            }
        }
    }

    void NotifyInterfaces() {
        if (void* const first = obj->field_e8) {
            Slot<Void67b650Fn>(first, 0x20)(first);
            void* const again = obj->field_e8;
            Slot<Void67b650Fn>(again, 0x2c)(again);
        }
        if (void* const other = obj->field_ec) {
            Slot<Pair67b650Fn>(other, 0x04)(other, 0x308u, 0);
        }
    }

    void UnregisterAndCloseService() {
        obj->field_1c = 1;
        ::nfs::CodeAt<ThisArg67b650Fn>(0x00676540u)(
            &::nfs::sim::VehicleListStorage(), object);
        if (void* const service = obj->field_5c) {
            reinterpret_cast<::nfs::sim::SimObject*>(object)->CloseService(service);
            obj->field_5c = nullptr;
        }
    }

private:
    void* self;
    Class_008AA638* obj;
    void* object;
};

}  // namespace

// 0x0067B650, table 008AA638 slot +8: existing thiscall0/void, plain RET.
// The class literal remains unknown; its proven table identity is retained.
void NFS_THISCALL Class_008AA638::Shutdown(void* self) {
    ComponentShutdown shutdown{self};
    shutdown.RemoveTaskAndReleaseHeld();
    shutdown.NotifyInterfaces();
    shutdown.UnregisterAndCloseService();
}

}  // namespace nfs::car

NFS_BIND_CODE(0x0067b650, nfs::car::Class_008AA638::Shutdown);
NFS_DIAGNOSTIC_CODE(0x0067b650, nfs::car::Class_008AA638::Shutdown);
