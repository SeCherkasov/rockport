#include "game/sim/registered_interface.h"
#include "game/sim/interface_registry.h"
#include "game/sim/player/local_player.h"

#include "game/sim/dispatcher.h"
#include "core/original_data/shared/objects.h"
#include "game/sim/original_data/objects.h"

namespace nfs::frontend { void* AcquireSharedRecord_634370(); }
namespace nfs::stl { void* FindPairByKey_5d51f0(const void*, const void*, unsigned); }

namespace nfs::sim {
namespace {
template<class T> volatile T& Global(unsigned address) {
    return *reinterpret_cast<volatile T*>(address);
}
struct __attribute__((may_alias)) InterfaceIdentity {
    void* volatile table;
    void* volatile registry;
    volatile unsigned source;
};
template<class Fn> Fn* TableSlot(void* table, unsigned offset) {
    return *reinterpret_cast<Fn* volatile*>(reinterpret_cast<unsigned>(table) + offset);
}
template<class Fn> Fn* Slot(void* face, unsigned offset) {
    return TableSlot<Fn>(static_cast<InterfaceIdentity*>(face)->table, offset);
}
using Plain = void NFS_THISCALL(void*);
using Object = void* NFS_THISCALL(void*);
using Tell = void NFS_THISCALL(void*, void*);
void* FindInterface(void* object, const void* key) {
    void* const registry = static_cast<InterfaceIdentity*>(object)->registry;
    return static_cast<InterfaceRegistry*>(registry)->Find(reinterpret_cast<unsigned>(key));
}
void* SearchBody(unsigned key) {
    const unsigned count = Global<unsigned>(NFS_AT(bss_0092FEB0,
        offsetof(copy::Bss_0092FEB0, count_0C)));
    const unsigned begin = Global<unsigned>(NFS_AT(bss_0092FEB0,
        offsetof(copy::Bss_0092FEB0, field_04)));
    using Search = void*(const void*, const void*, unsigned);
    return Named<Search>(&stl::FindPairByKey_5d51f0)(
        reinterpret_cast<void*>(begin), reinterpret_cast<void*>(begin + count * 8u), key);
}
struct __attribute__((may_alias)) CollisionNotice {
    unsigned char unknown00[0x1c];
    volatile unsigned kind;
    unsigned char unknown20[0x1c];
    volatile unsigned other;
    unsigned char unknown40[0xc];
    volatile unsigned second;
};
static_assert(offsetof(CollisionNotice, other) == 0x3c);
static_assert(offsetof(CollisionNotice, second) == 0x4c);
struct __attribute__((may_alias)) FeedbackState {
    unsigned unknown00;
    volatile unsigned char enabled;
};
void ForgetMatching(void* volatile& held, void* object) {
    void* const captured = held;
    if (captured != nullptr) {
        void* const volatile ownRegistry = static_cast<InterfaceIdentity*>(captured)->registry;
        if (ownRegistry == static_cast<InterfaceIdentity*>(object)->registry) held = nullptr;
    }
}
}  // namespace

void LocalPlayer::SetControllerPort(int port) {
    if (port == controllerPort) return;
    void* const old = feedback;
    controllerPort = port;
    if (old != nullptr) {
        Slot<Plain>(old, 0xc)(old);
        feedback = nullptr;
    }
    const int current = controllerPort;
    steeringInput = nullptr;
    if (current >= 0) {
        using Module = void*();
        void* const module = Named<Module>(&frontend::AcquireSharedRecord_634370)();
        void* const device = *reinterpret_cast<void* volatile*>(
            reinterpret_cast<unsigned>(module) + 8u + static_cast<unsigned>(current) * 4u);
        if (device != nullptr) {
            void* const feedbackObject = Slot<Object>(device, 0x20)(device);
            feedback = feedbackObject != nullptr
                ? FindInterface(feedbackObject, CodeAddress<const void*>(0x00621e10u)) : nullptr;
            void* const inputObject = Slot<Object>(device, 0x24)(device);
            steeringInput = inputObject != nullptr
                ? FindInterface(inputObject, CodeAddress<const void*>(0x00627880u)) : nullptr;
        }
    }
    void* const fresh = feedback;
    if (fresh != nullptr) Slot<Plain>(fresh, 0xc)(fresh);
}

void LocalPlayer::OnCollision(void* info) {
    auto& notice = *static_cast<CollisionNotice*>(info);
    const unsigned other = notice.other;
    if (other == 0u) return;
    void* const node = SearchBody(other);
    if (node == nullptr) return;
    void* const body = static_cast<InterfaceIdentity*>(node)->registry;
    if (body == nullptr) return;
    if ((notice.kind & 7u) == 1u) {
        const unsigned second = notice.second;
        if (second != 0u) SearchBody(second);
    }
    void* const controls = Interface(0x4c);
    void* const state = Slot<Object>(controls, 0x14)(controls);
    void* const initialFeedback = feedback;
    if (initialFeedback == nullptr || state == nullptr) return;
    if (static_cast<FeedbackState*>(state)->enabled == 0u) return;
    if (NFS_OBJ(data_008F86E0) == 0u) return;
    void* const capturedFeedback = feedback;
    void* const entity = Interface(0x2c);
    void* const entityTable = *static_cast<void* volatile*>(entity);
    void* const feedbackTable = *static_cast<void* volatile*>(capturedFeedback);
    void* const mine = TableSlot<Object>(entityTable, 0xc)(entity);
    const unsigned same = RegisteredInterface::SharesRegistry(body, mine);
    void* const freshFeedback = feedback;
    using Hear = void NFS_THISCALL(void*, void*, unsigned);
    TableSlot<Hear>(feedbackTable, 0x38)(freshFeedback, info, same);
}

void LocalPlayer::OnDetached(void* object) {
    void* const face = FindInterface(object, CodeAddress<const void*>(0x004040e0u));
    if (face != nullptr) {
        void* const held = attachmentListener;
        if (held != nullptr) Slot<Tell>(held, 0xc)(held, face);
        const unsigned listener = reinterpret_cast<unsigned>(this) != 0u
            ? reinterpret_cast<unsigned>(Interface(0x54)) : 0u;
        auto* const events = static_cast<InterfaceIdentity*>(
            FindInterface(face, CodeAddress<const void*>(0x00402830u)));
        const unsigned source = events->source;
        SimulationDispatcher::Current()->RemoveListener(listener, source);
        SetGameBreaker(0u);
    }
    ForgetMatching(attachmentListener, object);
    ForgetMatching(heldEntity, object);
}

void LocalPlayer::OnAttached(void* object) {
    void* const face = FindInterface(object, CodeAddress<const void*>(0x004040e0u));
    if (face == nullptr) return;
    void* const held = attachmentListener;
    if (held != nullptr) Slot<Tell>(held, 8)(held, face);
    const unsigned listener = reinterpret_cast<unsigned>(this) != 0u
        ? reinterpret_cast<unsigned>(Interface(0x54)) : 0u;
    auto* const events = static_cast<InterfaceIdentity*>(
        FindInterface(face, CodeAddress<const void*>(0x00402830u)));
    const unsigned source = events->source;
    SimulationDispatcher::Current()->AddListener(listener, source, NFS_AT(rdata_008B0614));
}
}  // namespace nfs::sim
