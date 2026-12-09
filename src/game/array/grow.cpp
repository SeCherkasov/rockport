#include "core/original_data/shared/simulation_dispatch_tables.h"
#include "game/car/physics/vehicle_registries.h"
#include "game/sim/interface_list_storage.h"
#include "game/memory/pools/fast_memory.h"
#include "game/array/original_data/impact_object_registry.h"
#include "game/audio/state/sound_dispatch_tables.h"
#include "game/camera/controllers/camera_registry_storage.h"
#include "game/audio/state/vehicle_sound_registries.h"
#include "game/audio/state/engine_sound_registries.h"
#include "game/message/queues/registry.h"
#include "game/audio/voices/sample_registry.h"
#include "game/message/sequencer/event_client_decompression_storage.h"
#include "game/ai/navigation/traffic_observer_registry.h"
#include "game/sim/interface_index_storage.h"
#include "game/sim/bound_interface_registry.h"
#include "game/sim/smackable_physics_registry.h"
#include "core/original_data/location.h"
#include "game/world/render/view_listener_registry.h"
#include "game/world/collision/collider_registry.h"
#include "game/ai/navigation/aivehicletraffic.h"
#include "game/runtime/exit_registry.h"
#include "game/car/render/draw_heli_resources.h"
#include "game/car/physics/spike_strip.h"
#include "game/car/powertrain/enginetraffic.h"
#include "game/car/powertrain/enginespline.h"
#include "game/car/powertrain/engineracer.h"
#include "game/car/powertrain/enginedragster.h"
#include "game/ai/pursuit/pursuit_vehicle_construction.h"
#include "game/world/render/vehicle_fragment_connection.h"
#include "game/world/vehicles/world_body_connection.h"
#include "game/world/render/smackable_render_connection.h"
#include "game/ai/goals/goal.h"
#include "game/containers/policy_array.h"
#include "game/containers/pair_array.h"
#include "game/array/wordvector.h"
#include "game/car/legacy/vehiclefactory.h"
#include "game/car/legacy/resetcar.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/memory/legacy/memory.h"
#include "game/array/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include "platform/native_frame_unwind.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.

namespace nfs::world {
}  // namespace nfs::world



// The growable array the game uses everywhere the STL is not used, and the
// four members that make it grow.
//
// The container is the same one release.cpp and destroy.cpp take apart: a
// vtable, a pointer to the elements, the number the block can hold, and the
// number in it. What is new here is that the vtable is not decoration. Four of
// its slots are the container's policy, and every one of them is dispatched
// through the object rather than being baked into the code, which is why one
// implementation can stand for all of the instantiations below:
//
//   slot 1  allocate(count, 0x10)      -> the new block
//   slot 2  deallocate(block, count)
//   slot 3  grow(count + 1)            -> the capacity to ask for next
//   slot 5  called with the new capacity before anything is allocated, and its
//           answer is dropped. What it is for is not established.
//
// The element is four bytes wide in every one of these — the scaling is a
// shift by two in the addressing and the copy is a single dword move — so the
// element type is not a parameter of the code, only of the type the original
// was compiled from.
//
// Reserve and Add call each other. Reserve moves the old elements into the new
// block by adding them one at a time, and Add reserves when it runs out of
// room; the recursion terminates because Add only reserves when the count has
// reached the capacity, and Reserve has already raised the capacity before it
// starts adding. That mutual call is why the traits below are declared before
// they are defined: each names the other.
//
// Three things in Reserve look like mistakes and are not. The elements are
// moved by Add rather than by a copy, so every one of them goes through the
// capacity test again — harmless, because the capacity has already been
// raised. The count is zeroed before the moving starts, and it is Add that
// counts them back up. And when the allocator answers with the block that was
// already there, the function returns immediately and the old block is neither
// moved nor freed, which is what makes an allocator that grows in place work.
//
// The original's inlined construct() skipped a null slot but still raised
// count. Here a failed reserve leaves both the allocation and count unchanged.




namespace nfs::array {

using GrowToFn = Array::GrowToFn;

// The two that are reached by address when the instantiation they belong to is
// not ours yet.
using AddFn = void NFS_THISCALL(Array*, const unsigned*);
using ReserveFn = void NFS_THISCALL(Array*, unsigned);
using ConstructFn = void* NFS_THISCALL(void*, unsigned);

inline void ReserveWords(Array* self, unsigned capacity) {
    WordVecReserve(reinterpret_cast<wordvecdetail::WordVec*>(self), capacity);
}

inline void ReservePairs(Array* self, unsigned capacity) {
    reinterpret_cast<pairs::PairVec*>(self)->Reserve(capacity);
}

struct Reserve_4c0140;
struct Reserve_74cb50;
template <class T>
constexpr unsigned kCapacityLimit = 0x3fffffffu;
// These policies return the fixed inline storage rather than allocating.
// 0x009B37C8: the listener registry has twenty words after its header.
template <>
constexpr unsigned kCapacityLimit<Reserve_4c0140> = audio::SampleRegistry::inlineCapacity;
template <>
constexpr unsigned kCapacityLimit<Reserve_74cb50> =
    ::nfs::world::RenderViewListenerRegistry::InlineCapacity;

template <class T>
void NFS_THISCALL Reserve(Array* self, unsigned capacity) {
    self->Reserve<T>(capacity, kCapacityLimit<T>);
}

template <class T>
void NFS_THISCALL Add(Array* self, const unsigned* value) {
    // The legacy null-input guard also precedes any access to self.
    if (value == nullptr) {
        return;
    }
    self->Add<T>(value);
}

// The constructor. It empties the three fields before it writes the vtable,
// and it reserves a fixed amount straight away — the amount is the one thing
// besides the vtable that separates one instantiation from another, and it
// runs from two to two thousand two hundred and ninety-six.
//
// The exception frame is not reproduced: its only job is destroying the
// half-built container if the reserve throws.
template <class T>
Array* NFS_THISCALL Construct(Array* self) {
    return self->Construct<T>();
}

// Putting an object into the global list it belongs to — the mirror of
// Unregister in unregister.cpp, down to the same guarded step back over the
// offset of the registered base subobject. What follows is Add, inlined on a
// container that is a fixed address rather than an argument.
//
// Failed growth leaves the registry unchanged; its count describes only
// entries actually stored in its allocation.
template <class T>
void* NFS_THISCALL Register(void* self) {
    Array* const container = [] {
        if constexpr (requires { T::Container(); }) {
            return T::Container();
        } else {
            return reinterpret_cast<Array*>(T::kContainer.Address());
        }
    }();
    const unsigned entry =
        self != nullptr ? reinterpret_cast<unsigned>(
                              static_cast<unsigned char*>(self) - T::kOffset)
                        : 0u;

    if (container->count < 0 ||
        static_cast<unsigned>(container->count) >= 0x3fffffffu) {
        return self;
    }

    if (static_cast<unsigned>(container->count) >= container->capacity) {
        const unsigned wanted =
            reinterpret_cast<GrowToFn*>(container->vtable[3])(
                container, static_cast<unsigned>(container->count) + 1);
        T::Reserve(container, wanted);
    }
    if (container->data == nullptr ||
        static_cast<unsigned>(container->count) >= container->capacity) {
        return self;
    }
    unsigned* const dest = container->data + container->count;
    *dest = entry;
    ++container->count;
    return self;
}

// new T(argument), with the allocation and the constructor spelled out.
//
// The pool answers null when it is out, and the original tests for it: a
// failed allocation returns null and the constructor is not run. That is the
// one place in this module where a null from the pool is handled rather than
// walked into, and it is handled because the original handles it.
//
// The constructor's answer is what comes back, not the pointer the pool gave —
// they are the same value, but the original returns whatever the constructor
// left in eax and so does this.
template <class T>
void* Create(unsigned argument) {
    void* const object = memory::PoolAlloc(T::kSize, nullptr);
    if (object == nullptr) {
        return nullptr;
    }
    return T::Construct(object, argument);
}

// The traits: each carries nothing but the other half of the pair it calls.
// They are declared first because Reserve names its Add and Add names its
// Reserve, and for most of them both are here.
struct Reserve_41b250;
struct Reserve_478e50;
struct Reserve_4bff50;
struct Reserve_4bffc0;
struct Reserve_4c0140;
struct Reserve_4c0320;
struct Reserve_4c0420;
struct Reserve_4ea920;
struct Reserve_635080;
struct Reserve_674060;
struct Reserve_6745f0;
struct Reserve_674660;
struct Reserve_6746d0;
struct Reserve_674740;
struct Reserve_6747b0;
struct Reserve_674820;
struct Reserve_674890;
struct Reserve_674900;
struct Reserve_674970;
struct Reserve_6749e0;
struct Reserve_674d90;
struct Reserve_6ef850;
struct Reserve_6ef960;
struct Reserve_6efa70;
struct Reserve_74cb50;
struct Reserve_771480;
struct Add_41b350;
struct Add_41bbb0;
struct Add_41d710;
struct Add_41d750;
struct Add_41d790;
struct Add_46f950;
struct Add_478f60;
struct Add_479260;
struct Add_4c0540;
struct Add_4c05c0;
struct Add_4c06a0;
struct Add_4c0720;
struct Add_4c0890;
struct Add_4eaf30;
struct Add_58b8c0;
struct Add_6352f0;
struct Add_674f90;
struct Add_675010;
struct Add_675090;
struct Add_675150;
struct Add_6751d0;
struct Add_675250;
struct Add_675390;
struct Add_675410;
struct Add_675490;
struct Add_6757e0;
struct Add_74cca0;
struct Add_771840;

struct Reserve_41b250 {
    static void NFS_THISCALL Add(Array* self, const unsigned* value);
};
struct Reserve_478e50 {
    static void NFS_THISCALL Add(Array* self, const unsigned* value);
};
struct Reserve_4bff50 {
    static void NFS_THISCALL Add(Array* self, const unsigned* value);
};
struct Reserve_4bffc0 {
    static void NFS_THISCALL Add(Array* self, const unsigned* value);
};
struct Reserve_4c0140 {
    static void NFS_THISCALL Add(Array* self, const unsigned* value);
};
struct Reserve_4c0320 {
    static void NFS_THISCALL Add(Array* self, const unsigned* value);
};
struct Reserve_4c0420 {
    static void NFS_THISCALL Add(Array* self, const unsigned* value);
};
struct Reserve_4ea920 {
    static void NFS_THISCALL Add(Array* self, const unsigned* value);
};
struct Reserve_635080 {
    static void NFS_THISCALL Add(Array* self, const unsigned* value);
};
struct Reserve_674060 {
    static void NFS_THISCALL Add(Array* self, const unsigned* value);
};
struct Reserve_6745f0 {
    static void NFS_THISCALL Add(Array* self, const unsigned* value);
};
struct Reserve_674660 {
    static void NFS_THISCALL Add(Array* self, const unsigned* value);
};
struct Reserve_6746d0 {
    static void NFS_THISCALL Add(Array* self, const unsigned* value);
};
struct Reserve_674740 {
    static void NFS_THISCALL Add(Array* self, const unsigned* value);
};
struct Reserve_6747b0 {
    static void NFS_THISCALL Add(Array* self, const unsigned* value);
};
struct Reserve_674820 {
    static void NFS_THISCALL Add(Array* self, const unsigned* value);
};
struct Reserve_674890 {
    static void NFS_THISCALL Add(Array* self, const unsigned* value);
};
struct Reserve_674900 {
    static void NFS_THISCALL Add(Array* self, const unsigned* value);
};
struct Reserve_674970 {
    static void NFS_THISCALL Add(Array* self, const unsigned* value);
};
template<>
void NFS_THISCALL Reserve<Reserve_6749e0>(Array* self, unsigned capacity);
struct Reserve_674d90 {
    static void NFS_THISCALL Add(Array* self, const unsigned* value);
};
template<>
void NFS_THISCALL Reserve<Reserve_6ef850>(Array* self, unsigned capacity);
template<>
void NFS_THISCALL Reserve<Reserve_6ef960>(Array* self, unsigned capacity);
template<>
void NFS_THISCALL Reserve<Reserve_6efa70>(Array* self, unsigned capacity);
struct Reserve_74cb50 {
    static void NFS_THISCALL Add(Array* self, const unsigned* value);
};
struct Reserve_771480 {
    static void NFS_THISCALL Add(Array* self, const unsigned* value);
};
struct Add_41b350 {
    static void NFS_THISCALL Reserve(Array* self, unsigned capacity);
};
struct Add_41bbb0 {
    static void NFS_THISCALL Reserve(Array* self, unsigned capacity);
};
struct Add_41d710 {
    static void NFS_THISCALL Reserve(Array* self, unsigned capacity);
};
struct Add_41d750 {
    static void NFS_THISCALL Reserve(Array* self, unsigned capacity);
};
struct Add_41d790 {
    static void NFS_THISCALL Reserve(Array* self, unsigned capacity);
};
struct Add_46f950 {
    static void NFS_THISCALL Reserve(Array* self, unsigned capacity);
};
struct Add_478f60 {
    static void NFS_THISCALL Reserve(Array* self, unsigned capacity);
};
struct Add_479260 {
    static void NFS_THISCALL Reserve(Array* self, unsigned capacity);
};
struct Add_4c0540 {
    static void NFS_THISCALL Reserve(Array* self, unsigned capacity);
};
struct Add_4c05c0 {
    static void NFS_THISCALL Reserve(Array* self, unsigned capacity);
};
struct Add_4c06a0 {
    static void NFS_THISCALL Reserve(Array* self, unsigned capacity);
};
struct Add_4c0720 {
    static void NFS_THISCALL Reserve(Array* self, unsigned capacity);
};
struct Add_4c0890 {
    static void NFS_THISCALL Reserve(Array* self, unsigned capacity);
};
struct Add_4eaf30 {
    static void NFS_THISCALL Reserve(Array* self, unsigned capacity);
};
struct Add_58b8c0 {
    static void NFS_THISCALL Reserve(Array* self, unsigned capacity);
};
struct Add_6352f0 {
    static void NFS_THISCALL Reserve(Array* self, unsigned capacity);
};
struct Add_674f90 {
    static void NFS_THISCALL Reserve(Array* self, unsigned capacity);
};
struct Add_675010 {
    static void NFS_THISCALL Reserve(Array* self, unsigned capacity);
};
struct Add_675090 {
    static void NFS_THISCALL Reserve(Array* self, unsigned capacity);
};
struct Add_675150 {
    static void NFS_THISCALL Reserve(Array* self, unsigned capacity);
};
struct Add_6751d0 {
    static void NFS_THISCALL Reserve(Array* self, unsigned capacity);
};
struct Add_675250 {
    static void NFS_THISCALL Reserve(Array* self, unsigned capacity);
};
struct Add_675390 {
    static void NFS_THISCALL Reserve(Array* self, unsigned capacity);
};
struct Add_675410 {
    static void NFS_THISCALL Reserve(Array* self, unsigned capacity);
};
struct Add_675490 {
    static void NFS_THISCALL Reserve(Array* self, unsigned capacity);
};
struct Add_6757e0 {
    static void NFS_THISCALL Reserve(Array* self, unsigned capacity);
};
struct Add_74cca0 {
    static void NFS_THISCALL Reserve(Array* self, unsigned capacity);
};
struct Add_771840 {
    static void NFS_THISCALL Reserve(Array* self, unsigned capacity);
};

// 0x0041B250 -> add 0x0041BBB0
void NFS_THISCALL Reserve_41b250::Add(Array* self, const unsigned* value) {
    nfs::array::Add<Add_41bbb0>(self, value);
}
// 0x00478E50 -> add 0x00478F60
void NFS_THISCALL Reserve_478e50::Add(Array* self, const unsigned* value) {
    nfs::array::Add<Add_478f60>(self, value);
}
// 0x004BFF50 -> add 0x004C0540
void NFS_THISCALL Reserve_4bff50::Add(Array* self, const unsigned* value) {
    nfs::array::Add<Add_4c0540>(self, value);
}
// 0x004BFFC0 -> add 0x004C05C0
void NFS_THISCALL Reserve_4bffc0::Add(Array* self, const unsigned* value) {
    nfs::array::Add<Add_4c05c0>(self, value);
}
// 0x004C0140 -> add 0x004C06A0
void NFS_THISCALL Reserve_4c0140::Add(Array* self, const unsigned* value) {
    nfs::array::Add<Add_4c06a0>(self, value);
}
// 0x004C0320 -> add 0x004C0720
void NFS_THISCALL Reserve_4c0320::Add(Array* self, const unsigned* value) {
    nfs::array::Add<Add_4c0720>(self, value);
}
// 0x004C0420 -> add 0x004C0890
void NFS_THISCALL Reserve_4c0420::Add(Array* self, const unsigned* value) {
    nfs::array::Add<Add_4c0890>(self, value);
}
// 0x004EA920 -> add 0x004EAF30
void NFS_THISCALL Reserve_4ea920::Add(Array* self, const unsigned* value) {
    nfs::array::Add<Add_4eaf30>(self, value);
}
// 0x00635080 -> add 0x006352F0
void NFS_THISCALL Reserve_635080::Add(Array* self, const unsigned* value) {
    nfs::array::Add<Add_6352f0>(self, value);
}
// 0x00674060 -> add 0x00674000
void NFS_THISCALL Reserve_674060::Add(Array* self, const unsigned* value) {
    ::nfs::CodeAt<AddFn>(0x00674000u)(self, value);
}
// 0x006745F0 -> add 0x00674F90
void NFS_THISCALL Reserve_6745f0::Add(Array* self, const unsigned* value) {
    nfs::array::Add<Add_674f90>(self, value);
}
// 0x00674660 -> add 0x00675010
void NFS_THISCALL Reserve_674660::Add(Array* self, const unsigned* value) {
    nfs::array::Add<Add_675010>(self, value);
}
// 0x006746D0 -> add 0x00675090
void NFS_THISCALL Reserve_6746d0::Add(Array* self, const unsigned* value) {
    nfs::array::Add<Add_675090>(self, value);
}
// 0x00674740 -> add 0x00675150
void NFS_THISCALL Reserve_674740::Add(Array* self, const unsigned* value) {
    nfs::array::Add<Add_675150>(self, value);
}
// 0x006747B0 -> add 0x006751D0
void NFS_THISCALL Reserve_6747b0::Add(Array* self, const unsigned* value) {
    nfs::array::Add<Add_6751d0>(self, value);
}
// 0x00674820 -> add 0x00675250
void NFS_THISCALL Reserve_674820::Add(Array* self, const unsigned* value) {
    nfs::array::Add<Add_675250>(self, value);
}
// 0x00674890 -> add 0x00675390
void NFS_THISCALL Reserve_674890::Add(Array* self, const unsigned* value) {
    nfs::array::Add<Add_675390>(self, value);
}
// 0x00674900 -> add 0x00675410
void NFS_THISCALL Reserve_674900::Add(Array* self, const unsigned* value) {
    nfs::array::Add<Add_675410>(self, value);
}
// 0x00674970 -> add 0x00675490
void NFS_THISCALL Reserve_674970::Add(Array* self, const unsigned* value) {
    nfs::array::Add<Add_675490>(self, value);
}
// 0x00674D90 -> add 0x006757E0
void NFS_THISCALL Reserve_674d90::Add(Array* self, const unsigned* value) {
    nfs::array::Add<Add_6757e0>(self, value);
}
// 0x0074CB50 -> add 0x0074CCA0
void NFS_THISCALL Reserve_74cb50::Add(Array* self, const unsigned* value) {
    nfs::array::Add<Add_74cca0>(self, value);
}
// 0x00771480 -> add 0x00771840
void NFS_THISCALL Reserve_771480::Add(Array* self, const unsigned* value) {
    nfs::array::Add<Add_771840>(self, value);
}
// 0x0041B350 -> reserve 0x0041BC70, a copy of WordVecReserve
void NFS_THISCALL Add_41b350::Reserve(Array* self, unsigned capacity) {
    ReserveWords(self, capacity);
}
// 0x0041BBB0 -> reserve 0x0041B250
void NFS_THISCALL Add_41bbb0::Reserve(Array* self, unsigned capacity) {
    nfs::array::Reserve<Reserve_41b250>(self, capacity);
}
// 0x0041D710 -> reserve 0x0041D820, a copy of WordVecReserve
void NFS_THISCALL Add_41d710::Reserve(Array* self, unsigned capacity) {
    ReserveWords(self, capacity);
}
// 0x0041D750 -> reserve 0x0041D8C0, a copy of WordVecReserve
void NFS_THISCALL Add_41d750::Reserve(Array* self, unsigned capacity) {
    ReserveWords(self, capacity);
}
// 0x0041D790 -> reserve 0x0041D960, a copy of WordVecReserve
void NFS_THISCALL Add_41d790::Reserve(Array* self, unsigned capacity) {
    ReserveWords(self, capacity);
}
// 0x0046F950 -> reserve 0x00478DB0
void NFS_THISCALL Add_46f950::Reserve(Array* self, unsigned capacity) {
    ReserveWords(self, capacity);
}
// 0x00478F60 -> reserve 0x00478E50
void NFS_THISCALL Add_478f60::Reserve(Array* self, unsigned capacity) {
    nfs::array::Reserve<Reserve_478e50>(self, capacity);
}
// 0x00479260 -> reserve 0x004792A0
void NFS_THISCALL Add_479260::Reserve(Array* self, unsigned capacity) {
    ReserveWords(self, capacity);
}
// 0x004C0540 -> reserve 0x004BFF50
void NFS_THISCALL Add_4c0540::Reserve(Array* self, unsigned capacity) {
    nfs::array::Reserve<Reserve_4bff50>(self, capacity);
}
// 0x004C05C0 -> reserve 0x004BFFC0
void NFS_THISCALL Add_4c05c0::Reserve(Array* self, unsigned capacity) {
    nfs::array::Reserve<Reserve_4bffc0>(self, capacity);
}
void ReserveSampleRegistry(void* storage, unsigned capacity) {
    Reserve<Reserve_4c0140>(static_cast<Array*>(storage), capacity);
}

// 0x004C06A0 -> reserve 0x004C0140
void NFS_THISCALL Add_4c06a0::Reserve(Array* self, unsigned capacity) {
    nfs::array::Reserve<Reserve_4c0140>(self, capacity);
}
// 0x004C0720 -> reserve 0x004C0320
void NFS_THISCALL Add_4c0720::Reserve(Array* self, unsigned capacity) {
    nfs::array::Reserve<Reserve_4c0320>(self, capacity);
}
// 0x004C0890 -> reserve 0x004C0420
void NFS_THISCALL Add_4c0890::Reserve(Array* self, unsigned capacity) {
    nfs::array::Reserve<Reserve_4c0420>(self, capacity);
}
// 0x004EAF30 -> reserve 0x004EA920
void NFS_THISCALL Add_4eaf30::Reserve(Array* self, unsigned capacity) {
    nfs::array::Reserve<Reserve_4ea920>(self, capacity);
}
// 0x0058B8C0 -> reserve 0x0058B900
void NFS_THISCALL Add_58b8c0::Reserve(Array* self, unsigned capacity) {
    ReserveWords(self, capacity);
}
// 0x006352F0 -> reserve 0x00635080
void NFS_THISCALL Add_6352f0::Reserve(Array* self, unsigned capacity) {
    nfs::array::Reserve<Reserve_635080>(self, capacity);
}
// 0x00674F90 -> reserve 0x006745F0
void NFS_THISCALL Add_674f90::Reserve(Array* self, unsigned capacity) {
    nfs::array::Reserve<Reserve_6745f0>(self, capacity);
}
// 0x00675010 -> reserve 0x00674660
void NFS_THISCALL Add_675010::Reserve(Array* self, unsigned capacity) {
    nfs::array::Reserve<Reserve_674660>(self, capacity);
}
// 0x00675090 -> reserve 0x006746D0
void NFS_THISCALL Add_675090::Reserve(Array* self, unsigned capacity) {
    nfs::array::Reserve<Reserve_6746d0>(self, capacity);
}
// 0x00675150 -> reserve 0x00674740
void NFS_THISCALL Add_675150::Reserve(Array* self, unsigned capacity) {
    nfs::array::Reserve<Reserve_674740>(self, capacity);
}
// 0x006751D0 -> reserve 0x006747B0
void NFS_THISCALL Add_6751d0::Reserve(Array* self, unsigned capacity) {
    nfs::array::Reserve<Reserve_6747b0>(self, capacity);
}
// 0x00675250 -> reserve 0x00674820
void NFS_THISCALL Add_675250::Reserve(Array* self, unsigned capacity) {
    nfs::array::Reserve<Reserve_674820>(self, capacity);
}
// 0x00675390 -> reserve 0x00674890
void NFS_THISCALL Add_675390::Reserve(Array* self, unsigned capacity) {
    nfs::array::Reserve<Reserve_674890>(self, capacity);
}
// 0x00675410 -> reserve 0x00674900
void NFS_THISCALL Add_675410::Reserve(Array* self, unsigned capacity) {
    nfs::array::Reserve<Reserve_674900>(self, capacity);
}
// 0x00675490 -> reserve 0x00674970
void NFS_THISCALL Add_675490::Reserve(Array* self, unsigned capacity) {
    nfs::array::Reserve<Reserve_674970>(self, capacity);
}
// 0x006757E0 -> reserve 0x00674D90
void NFS_THISCALL Add_6757e0::Reserve(Array* self, unsigned capacity) {
    nfs::array::Reserve<Reserve_674d90>(self, capacity);
}
// 0x0074CCA0 -> reserve 0x0074CB50
void NFS_THISCALL Add_74cca0::Reserve(Array* self, unsigned capacity) {
    nfs::array::Reserve<Reserve_74cb50>(self, capacity);
}
// 0x00771840 -> reserve 0x00771480
void NFS_THISCALL Add_771840::Reserve(Array* self, unsigned capacity) {
    nfs::array::Reserve<Reserve_771480>(self, capacity);
}

// 0x00483EE0 -> reserve 0x00478DB0
struct Ctor_483ee0 {
    static constexpr auto kVtable = NFS_COPY_LOCATION(rdata_00895298, 0x4);
    static constexpr unsigned kInitial = 2;
    static void NFS_THISCALL Reserve(Array* self, unsigned capacity) {
        ReserveWords(self, capacity);
    }
};
// 0x00483F30 -> reserve 0x00478E50
struct Ctor_483f30 {
    static constexpr auto kVtable = NFS_COPY_LOCATION(rdata_00895298, 0x1c);
    static constexpr unsigned kInitial = 2;
    static void NFS_THISCALL Reserve(Array* self, unsigned capacity) {
        nfs::array::Reserve<Reserve_478e50>(self, capacity);
    }
};
// 0x004CB630 -> reserve 0x004BFF50
struct Ctor_4cb630 {
    static constexpr auto kVtable = ::nfs::audio::kPlayerCarSoundDispatch;
    static constexpr unsigned kInitial = ::nfs::audio::VehicleSoundRegistry::kInlineCapacity;
    static void NFS_THISCALL Reserve(Array* self, unsigned capacity) {
        nfs::array::Reserve<Reserve_4bff50>(self, capacity);
    }
};
// 0x004CB680 -> reserve 0x004BFFC0
struct Ctor_4cb680 {
    static constexpr auto kVtable = ::nfs::audio::kHelicopterSoundDispatch;
    static constexpr unsigned kInitial = ::nfs::audio::VehicleSoundRegistry::kInlineCapacity;
    static void NFS_THISCALL Reserve(Array* self, unsigned capacity) {
        nfs::array::Reserve<Reserve_4bffc0>(self, capacity);
    }
};
// 0x004CB810 -> reserve 0x004C0320
struct Ctor_4cb810 {
    static constexpr auto kVtable = ::nfs::audio::kCarSoundConnectionDispatch;
    static constexpr unsigned kInitial = ::nfs::audio::VehicleSoundRegistry::kInlineCapacity;
    static void NFS_THISCALL Reserve(Array* self, unsigned capacity) {
        nfs::array::Reserve<Reserve_4c0320>(self, capacity);
    }
};
// 0x004CB900 -> reserve 0x004C0420
struct Ctor_4cb900 {
    static constexpr auto kVtable = ::nfs::audio::kHelicopterArrayDispatch;
    static constexpr unsigned kInitial = 20;
    static void NFS_THISCALL Reserve(Array* self, unsigned capacity) {
        nfs::array::Reserve<Reserve_4c0420>(self, capacity);
    }
};
// 0x004F5020 -> reserve 0x004EA920
struct Ctor_4f5020 {
    static constexpr auto kVtable = ::nfs::audio::kProximitySourceArrayDispatch;
    static constexpr unsigned kInitial = 15;
    static void NFS_THISCALL Reserve(Array* self, unsigned capacity) {
        nfs::array::Reserve<Reserve_4ea920>(self, capacity);
    }
};
// 0x006445E0 -> reserve 0x00635080
struct Ctor_6445e0 {
    static constexpr auto kVtable = NFS_COPY_LOCATION(rdata_008A7E80);
    static constexpr unsigned kInitial = ::nfs::message::ActionQueueRegistry::kInlineCapacity;
    static void NFS_THISCALL Reserve(Array* self, unsigned capacity) {
        nfs::array::Reserve<Reserve_635080>(self, capacity);
    }
};
// 0x00644630 -> reserve 0x0041C080
struct Ctor_644630 {
    static constexpr auto kVtable = NFS_COPY_LOCATION(rdata_008A7E80, 0x18);
    static constexpr unsigned kInitial =
        ::nfs::message::EventClientDecompressionStorage::kClientCapacity;
    static void NFS_THISCALL Reserve(Array* self, unsigned capacity) {
        ReservePairs(self, capacity);
    }
};
// 0x0067F9B0 -> reserve 0x0041C080
struct Ctor_67f9b0 {
    static constexpr auto kVtable = NFS_COPY_LOCATION(rdata_008AA2D4);
    static constexpr unsigned kInitial = ::nfs::sim::BoundInterfaceRegistryStorage::kCapacity;
    static void NFS_THISCALL Reserve(Array* self, unsigned capacity) {
        ReservePairs(self, capacity);
    }
};
// 0x0067FA00 -> reserve 0x0041C080
struct Ctor_67fa00 {
    static constexpr auto kVtable = NFS_COPY_LOCATION(rdata_008AA2D4, 0x18);
    static constexpr unsigned kInitial = 40;
    static void NFS_THISCALL Reserve(Array* self, unsigned capacity) {
        ReservePairs(self, capacity);
    }
};
// 0x0067FA50 -> reserve 0x0041C080
struct Ctor_67fa50 {
    static constexpr auto kVtable = NFS_COPY_LOCATION(rdata_008AA2D4, 0x30);
    static constexpr unsigned kInitial = 2296;
    static void NFS_THISCALL Reserve(Array* self, unsigned capacity) {
        ReservePairs(self, capacity);
    }
};
// 0x0067FAA0 -> reserve 0x006745F0
struct Ctor_67faa0 {
    static constexpr auto kVtable = NFS_COPY_LOCATION(rdata_008AA2D4, 0x48);
    static constexpr unsigned kInitial = 2296;
    static void NFS_THISCALL Reserve(Array* self, unsigned capacity) {
        nfs::array::Reserve<Reserve_6745f0>(self, capacity);
    }
};
// 0x0067FAF0 -> reserve 0x00674660
struct Ctor_67faf0 {
    static constexpr auto kVtable = NFS_COPY_LOCATION(rdata_008AA2D4, 0x60);
    static constexpr unsigned kInitial = 96;
    static void NFS_THISCALL Reserve(Array* self, unsigned capacity) {
        nfs::array::Reserve<Reserve_674660>(self, capacity);
    }
};
// 0x0067FB40 -> reserve 0x006746D0
struct Ctor_67fb40 {
    static constexpr auto kVtable = NFS_COPY_LOCATION(rdata_008AA2D4, 0x78);
    static constexpr unsigned kInitial = 8;
    static void NFS_THISCALL Reserve(Array* self, unsigned capacity) {
        nfs::array::Reserve<Reserve_6746d0>(self, capacity);
    }
};
// 0x0067FB90 -> reserve 0x0041D960
struct Ctor_67fb90 {
    static constexpr auto kVtable = NFS_COPY_LOCATION(rdata_008AA2D4, 0x90);
    static constexpr unsigned kInitial = 28;
    static void NFS_THISCALL Reserve(Array* self, unsigned capacity) {
        ReserveWords(self, capacity);
    }
};
// 0x0067FBE0 -> reserve 0x00674740
struct Ctor_67fbe0 {
    static constexpr auto kVtable = NFS_COPY_LOCATION(rdata_008AA2D4, 0xa8);
    static constexpr unsigned kInitial = 160;
    static void NFS_THISCALL Reserve(Array* self, unsigned capacity) {
        nfs::array::Reserve<Reserve_674740>(self, capacity);
    }
};
// 0x0067FC30 -> reserve 0x006747B0
struct Ctor_67fc30 {
    static constexpr auto kVtable = NFS_COPY_LOCATION(rdata_008AA2D4, 0xc0);
    static constexpr unsigned kInitial = 96;
    static void NFS_THISCALL Reserve(Array* self, unsigned capacity) {
        nfs::array::Reserve<Reserve_6747b0>(self, capacity);
    }
};
// 0x0067FC80 -> reserve 0x00674820
struct Ctor_67fc80 {
    static constexpr auto kVtable = NFS_COPY_LOCATION(rdata_008AA2D4, 0xd8);
    static constexpr unsigned kInitial = 160;
    static void NFS_THISCALL Reserve(Array* self, unsigned capacity) {
        nfs::array::Reserve<Reserve_674820>(self, capacity);
    }
};
// 0x0067FCD0 -> reserve 0x0041C080
struct Ctor_67fcd0 {
    static constexpr auto kVtable = NFS_COPY_LOCATION(rdata_008AA2D4, 0xf0);
    static constexpr unsigned kInitial = 20;
    static void NFS_THISCALL Reserve(Array* self, unsigned capacity) {
        ReservePairs(self, capacity);
    }
};
// 0x0067FD20 -> reserve 0x0041D820
struct Ctor_67fd20 {
    static constexpr auto kVtable = NFS_COPY_LOCATION(rdata_008AA2D4, 0x108);
    static constexpr unsigned kInitial = 8;
    static void NFS_THISCALL Reserve(Array* self, unsigned capacity) {
        ReserveWords(self, capacity);
    }
};
// 0x0067FD70 -> reserve 0x0041D8C0
struct Ctor_67fd70 {
    static constexpr auto kVtable = NFS_COPY_LOCATION(rdata_008AA2D4, 0x120);
    static constexpr unsigned kInitial = 8;
    static void NFS_THISCALL Reserve(Array* self, unsigned capacity) {
        ReserveWords(self, capacity);
    }
};
// 0x0067FDC0 -> reserve 0x004792A0
struct Ctor_67fdc0 {
    static constexpr auto kVtable = NFS_COPY_LOCATION(rdata_008AA2D4, 0x138);
    static constexpr unsigned kInitial = 8;
    static void NFS_THISCALL Reserve(Array* self, unsigned capacity) {
        ReserveWords(self, capacity);
    }
};
// 0x0067FE10 -> reserve 0x00674890
struct Ctor_67fe10 {
    static constexpr auto kVtable = NFS_COPY_LOCATION(rdata_008AA2D4, 0x150);
    static constexpr unsigned kInitial = ::nfs::sim::kSmackablePhysicsCapacity;
    static void NFS_THISCALL Reserve(Array* self, unsigned capacity) {
        nfs::array::Reserve<Reserve_674890>(self, capacity);
    }
};
// 0x0067FE60 -> reserve 0x00674900
struct Ctor_67fe60 {
    static constexpr auto kVtable = NFS_COPY_LOCATION(rdata_008AA2D4, 0x168);
    static constexpr unsigned kInitial = 8;
    static void NFS_THISCALL Reserve(Array* self, unsigned capacity) {
        nfs::array::Reserve<Reserve_674900>(self, capacity);
    }
};
// 0x0067FEB0 -> reserve 0x00674970
struct Ctor_67feb0 {
    static constexpr auto kVtable = NFS_COPY_LOCATION(rdata_008AA2D4, 0x180);
    static constexpr unsigned kInitial = 20;
    static void NFS_THISCALL Reserve(Array* self, unsigned capacity) {
        nfs::array::Reserve<Reserve_674970>(self, capacity);
    }
};
// 0x0067FF00 -> reserve 0x0058B900
struct Ctor_67ff00 {
    static constexpr auto kVtable = NFS_COPY_LOCATION(rdata_008AA2D4, 0x198);
    static constexpr unsigned kInitial = 2;
    static void NFS_THISCALL Reserve(Array* self, unsigned capacity) {
        ReserveWords(self, capacity);
    }
};
// 0x006800C0 -> reserve 0x00674D90
struct Ctor_6800c0 {
    static constexpr auto kVtable = NFS_COPY_LOCATION(rdata_008AA2D4, 0x1b0);
    static constexpr unsigned kInitial = 160;
    static void NFS_THISCALL Reserve(Array* self, unsigned capacity) {
        nfs::array::Reserve<Reserve_674d90>(self, capacity);
    }
};
// 0x0075A970 -> reserve 0x0074CB50
struct Ctor_75a970 {
    static constexpr auto kVtable = NFS_COPY_LOCATION(renderViewListenerArrayDispatch);
    static constexpr unsigned kInitial = ::nfs::world::RenderViewListenerRegistry::InlineCapacity;
    static void NFS_THISCALL Reserve(Array* self, unsigned capacity) {
        nfs::array::Reserve<Reserve_74cb50>(self, capacity);
    }
};
// 0x0077CEB0 -> reserve 0x00771480
struct Ctor_77ceb0 {
    static constexpr auto kVtable = NFS_COPY_LOCATION(worldColliderArrayDispatch);
    static constexpr unsigned kInitial = ::nfs::world::ColliderRegistry::kEmbeddedCapacity;
    static void NFS_THISCALL Reserve(Array* self, unsigned capacity) {
        nfs::array::Reserve<Reserve_771480>(self, capacity);
    }
};

// 0x0046FB00 -> reserve 0x00478DB0
struct Reg_46fb00 {
    static constexpr auto kContainer = ::nfs::camera::kCameraDirectorRegistry;
    static constexpr unsigned kOffset = 0x8u;
    static void NFS_THISCALL Reserve(Array* self, unsigned capacity) {
        ReserveWords(self, capacity);
    }
};
// 0x00479070 -> reserve 0x00478E50
struct Reg_479070 {
    static constexpr auto kContainer = NFS_COPY_LOCATION(bss_00911314);
    static constexpr unsigned kOffset = 0x8u;
    static void NFS_THISCALL Reserve(Array* self, unsigned capacity) {
        nfs::array::Reserve<Reserve_478e50>(self, capacity);
    }
};
// 0x0047B980 -> reserve 0x004792A0
struct Reg_47b980 {
    static Array* Container() { return &::nfs::ai::TrafficObservers(); }
    static constexpr unsigned kOffset = 0x4u;
    static void NFS_THISCALL Reserve(Array* self, unsigned capacity) {
        ReserveWords(self, capacity);
    }
};
// 0x004C0B30 -> reserve 0x004C0320
struct Reg_4c0b30 {
    static Array* Container() { return &::nfs::audio::CarSoundConnectionRegistry(); }
    static constexpr unsigned kOffset = 0x11u;
    static void NFS_THISCALL Reserve(Array* self, unsigned capacity) {
        nfs::array::Reserve<Reserve_4c0320>(self, capacity);
    }
};
// 0x004C0C70 -> reserve 0x004C0420
struct Reg_4c0c70 {
    static constexpr auto kContainer = NFS_COPY_LOCATION(bss_00913ED0);
    static constexpr unsigned kOffset = 0x11u;
    static void NFS_THISCALL Reserve(Array* self, unsigned capacity) {
        nfs::array::Reserve<Reserve_4c0420>(self, capacity);
    }
};
// 0x004EAFF0 -> reserve 0x004EA920
struct Reg_4eaff0 {
    static Array* Container() { return &::nfs::audio::ProximitySoundSources(); }
    static constexpr unsigned kOffset = 0x4u;
    static void NFS_THISCALL Reserve(Array* self, unsigned capacity) {
        nfs::array::Reserve<Reserve_4ea920>(self, capacity);
    }
};
// 0x005947F0 -> reserve 0x0058B900
struct Reg_5947f0 {
    static constexpr auto kContainer = NFS_COPY_LOCATION(loadReceiverRegistry);
    static constexpr unsigned kOffset = 0x8u;
    static void NFS_THISCALL Reserve(Array* self, unsigned capacity) {
        ReserveWords(self, capacity);
    }
};
// 0x00675E10 -> reserve 0x00674660
struct Reg_675e10 {
    static constexpr auto kContainer = NFS_COPY_LOCATION(impactObjectRegistry);
    static constexpr unsigned kOffset = 0x8u;
    static void NFS_THISCALL Reserve(Array* self, unsigned capacity) {
        nfs::array::Reserve<Reserve_674660>(self, capacity);
    }
};
// 0x00675EB0 -> reserve 0x00674890
struct Reg_675eb0 {
    static Array* Container() { return &::nfs::sim::SmackablePhysicsBindings(); }
    static constexpr unsigned kOffset = 0x8u;
    static void NFS_THISCALL Reserve(Array* self, unsigned capacity) {
        nfs::array::Reserve<Reserve_674890>(self, capacity);
    }
};
// 0x00675FF0 -> reserve 0x00674D90
struct Reg_675ff0 {
    static constexpr auto kContainer = NFS_COPY_LOCATION(vehicleBroadphaseRegistry);
    static constexpr unsigned kOffset = 0xd0u;
    static void NFS_THISCALL Reserve(Array* self, unsigned capacity) {
        nfs::array::Reserve<Reserve_674d90>(self, capacity);
    }
};
// 0x006B1190 -> reserve 0x00674740
struct Reg_6b1190 {
    static constexpr auto kContainer = NFS_COPY_LOCATION(bss_0092D368);
    static constexpr unsigned kOffset = 0x8u;
    static void NFS_THISCALL Reserve(Array* self, unsigned capacity) {
        nfs::array::Reserve<Reserve_674740>(self, capacity);
    }
};
// 0x006B1200 -> reserve 0x006747B0
struct Reg_6b1200 {
    static constexpr auto kContainer = NFS_COPY_LOCATION(bss_0092D5F8);
    static constexpr unsigned kOffset = 0x8u;
    static void NFS_THISCALL Reserve(Array* self, unsigned capacity) {
        nfs::array::Reserve<Reserve_6747b0>(self, capacity);
    }
};
// 0x006B1270 -> reserve 0x00674820
struct Reg_6b1270 {
    static constexpr auto kContainer = NFS_COPY_LOCATION(triggerBodyRegistry);
    static constexpr unsigned kOffset = 0x8u;
    static void NFS_THISCALL Reserve(Array* self, unsigned capacity) {
        nfs::array::Reserve<Reserve_674820>(self, capacity);
    }
};
// 0x006B12E0 -> reserve 0x006745F0
struct Reg_6b12e0 {
    static constexpr auto kContainer = NFS_COPY_LOCATION(worldModelRegistry);
    static constexpr unsigned kOffset = 0xcu;
    static void NFS_THISCALL Reserve(Array* self, unsigned capacity) {
        nfs::array::Reserve<Reserve_6745f0>(self, capacity);
    }
};
// 0x006B1350 -> reserve 0x00674970
struct Reg_6b1350 {
    static constexpr auto kContainer = NFS_COPY_LOCATION(bss_0092FE50);
    static constexpr unsigned kOffset = 0x8u;
    static void NFS_THISCALL Reserve(Array* self, unsigned capacity) {
        nfs::array::Reserve<Reserve_674970>(self, capacity);
    }
};
// 0x0074CDE0 -> reserve 0x0074CB50
struct Reg_74cde0 {
    static Array* Container() { return &::nfs::world::RenderViewListeners().descriptor; }
    static constexpr unsigned kOffset = 0x11u;
    static void NFS_THISCALL Reserve(Array* self, unsigned capacity) {
        nfs::array::Reserve<Reserve_74cb50>(self, capacity);
    }
};

// 0x006A7ED0 -> ctor 0x0069BD80
struct EffectsCar_Construct {
    static constexpr unsigned kSize = 0xf0u;
    static void* NFS_THISCALL Construct(void* self, unsigned argument) {
        return ::nfs::CodeAt<ConstructFn>(0x0069bd80u)(self, argument);
    }
};
// 0x006A87E0 -> ctor 0x0069CAD0
struct PInput_Construct {
    static constexpr unsigned kSize = 0x74u;
    static void* NFS_THISCALL Construct(void* self, unsigned argument) {
        return ::nfs::CodeAt<ConstructFn>(0x0069cad0u)(self, argument);
    }
};
// 0x006B0630 -> ctor 0x006A41E0
struct ResetCar_Construct {
    static constexpr unsigned kSize = 0xf8u;
    static void* NFS_THISCALL Construct(void* self, unsigned argument) {
        return ::nfs::car::ResetCar::ConstructEntry(self, reinterpret_cast<void*>(argument));
    }
};
// 0x006B0A50 -> ctor 0x006A4BA0
struct SpikeStrip_Construct {
    static constexpr unsigned kSize = 0x4cu;
    static void* NFS_THISCALL Construct(void* self, unsigned argument) {
        return ::nfs::car::SpikeStrip::ConstructEntry(
            self, reinterpret_cast<void*>(argument));
    }
};
// 0x006B3E80 -> ctor 0x006B3B30
struct EngineDragster_Construct {
    static constexpr unsigned kSize = 0x1d4u;
    static void* NFS_THISCALL Construct(void* self, unsigned argument) {
        return ::nfs::Named<ConstructFn>(&::nfs::car::EngineDragster::ConstructEntry)(self, argument);
    }
};
// 0x006B6D30 -> ctor 0x006B37B0
struct EngineRacer_Construct {
    static constexpr unsigned kSize = 0x1acu;
    static void* NFS_THISCALL Construct(void* self, unsigned argument) {
        return ::nfs::car::EngineRacer::ConstructEntry(self, argument);
    }
};
// 0x006B6DA0 constructs the complete EngineSpline behavior.
struct EngineSpline_Construct {
    static constexpr unsigned kSize = 0x160u;
    static void* NFS_THISCALL Construct(void* self, unsigned argument) {
        return ::nfs::car::EngineSpline::ConstructEntry(self, argument);
    }
};
// 0x006B6EB0 constructs the complete EngineTraffic behavior.
struct EngineTraffic_Construct {
    static constexpr unsigned kSize = 0x120u;
    static void* NFS_THISCALL Construct(void* self, unsigned argument) {
        return ::nfs::Named<ConstructFn>(&::nfs::car::EngineTraffic::ConstructEntry)(self, argument);
    }
};
// 0x006BAFE0 -> ctor 0x006BA0B0
struct DrawHeli_Construct {
    static constexpr unsigned kSize = 0x10cu;
    static void* NFS_THISCALL Construct(void* self, unsigned argument) {
        return ::nfs::car::DrawHeliResources::Initialize(self, reinterpret_cast<void*>(argument));
    }
};
// 0x0074D6A0 -> ctor 0x00742170
struct SmackableRenderConn_Construct {
    static constexpr unsigned kSize = 0xa0u;
    static void* NFS_THISCALL Construct(void* self, unsigned argument) {
        return world::SmackableRenderConnection::Initialize(self, reinterpret_cast<const void*>(argument));
    }
};
// 0x0074D710 -> ctor 0x007475C0
struct VehicleFragmentConn_Construct {
    static constexpr unsigned kSize = 0xd0u;
    static void* NFS_THISCALL Construct(void* self, unsigned argument) {
        return world::VehicleFragmentConnection::Initialize(self, reinterpret_cast<const void*>(argument));
    }
};
// 0x00786A30 -> ctor 0x00784FC0
struct New_786a30 {
    static constexpr unsigned kSize = 0x20u;
    static void* NFS_THISCALL Construct(void* self, unsigned argument) {
        return ::nfs::world::WorldBodyConnection::Initialize(self, reinterpret_cast<const void*>(argument));
    }
};

// 0x0043BBB0 -> ctor 0x0043B9B0
struct New_43bbb0 {
    static constexpr unsigned kSize = 0x18u;
    static void* NFS_THISCALL Construct(void* self, unsigned argument) {
        return ::nfs::ai::Goal::Initialize(self, reinterpret_cast<void*>(argument), ::nfs::ai::GoalProfile::Pursuit);
    }
};
// 0x0043D4E0 -> ctor 0x0043B5C0
struct AIGoalNone_Construct {
    static constexpr unsigned kSize = 0x18u;
    static void* NFS_THISCALL Construct(void* self, unsigned argument) {
        return ::nfs::ai::Goal::Initialize(self, reinterpret_cast<void*>(argument), ::nfs::ai::GoalProfile::Idle);
    }
};
// 0x0043D540 -> ctor 0x0043B670
struct AIGoalTraffic_Construct {
    static constexpr unsigned kSize = 0x18u;
    static void* NFS_THISCALL Construct(void* self, unsigned argument) {
        return ::nfs::ai::Goal::Initialize(self, reinterpret_cast<void*>(argument), ::nfs::ai::GoalProfile::Traffic);
    }
};
// 0x0043D5A0 -> ctor 0x0043B730
struct New_43d5a0 {
    static constexpr unsigned kSize = 0x18u;
    static void* NFS_THISCALL Construct(void* self, unsigned argument) {
        return ::nfs::ai::Goal::Initialize(self, reinterpret_cast<void*>(argument), ::nfs::ai::GoalProfile::TrafficDamage);
    }
};
// 0x0043D600 -> ctor 0x0043B800
struct New_43d600 {
    static constexpr unsigned kSize = 0x1cu;
    static void* NFS_THISCALL Construct(void* self, unsigned argument) {
        return ::nfs::ai::Goal::Initialize(self, reinterpret_cast<void*>(argument), ::nfs::ai::GoalProfile::ConditionalTraffic);
    }
};
// 0x0043D660 -> ctor 0x0043B8C0
struct New_43d660 {
    static constexpr unsigned kSize = 0x18u;
    static void* NFS_THISCALL Construct(void* self, unsigned argument) {
        return ::nfs::ai::Goal::Initialize(self, reinterpret_cast<void*>(argument), ::nfs::ai::GoalProfile::Recovery);
    }
};
// 0x0043D6C0 -> ctor 0x0043B9B0
struct New_43d6c0 {
    static constexpr unsigned kSize = 0x18u;
    static void* NFS_THISCALL Construct(void* self, unsigned argument) {
        return ::nfs::ai::Goal::Initialize(self, reinterpret_cast<void*>(argument), ::nfs::ai::GoalProfile::Pursuit);
    }
};
// 0x0043D720 -> ctor 0x0043BAB0
struct New_43d720 {
    static constexpr unsigned kSize = 0x18u;
    static void* NFS_THISCALL Construct(void* self, unsigned argument) {
        return ::nfs::ai::Goal::Initialize(self, reinterpret_cast<void*>(argument), ::nfs::ai::GoalProfile::PursuitVariant2);
    }
};
// 0x0043D780 -> ctor 0x0043BD10
struct New_43d780 {
    static constexpr unsigned kSize = 0x18u;
    static void* NFS_THISCALL Construct(void* self, unsigned argument) {
        return ::nfs::ai::Goal::Initialize(self, reinterpret_cast<void*>(argument), ::nfs::ai::GoalProfile::OffsetRace);
    }
};
// 0x0043D7E0 -> ctor 0x0043BE50
struct New_43d7e0 {
    static constexpr unsigned kSize = 0x18u;
    static void* NFS_THISCALL Construct(void* self, unsigned argument) {
        return ::nfs::ai::Goal::Initialize(self, reinterpret_cast<void*>(argument), ::nfs::ai::GoalProfile::Stop);
    }
};
// 0x0043D840 -> ctor 0x0043BED0
struct New_43d840 {
    static constexpr unsigned kSize = 0x18u;
    static void* NFS_THISCALL Construct(void* self, unsigned argument) {
        return ::nfs::ai::Goal::Initialize(self, reinterpret_cast<void*>(argument), ::nfs::ai::GoalProfile::Race);
    }
};
// 0x0043D8A0 -> ctor 0x0043BFC0
struct New_43d8a0 {
    static constexpr unsigned kSize = 0x18u;
    static void* NFS_THISCALL Construct(void* self, unsigned argument) {
        return ::nfs::ai::Goal::Initialize(self, reinterpret_cast<void*>(argument), ::nfs::ai::GoalProfile::HelicopterPursuit);
    }
};
// 0x0043D900 -> ctor 0x0043C090
struct New_43d900 {
    static constexpr unsigned kSize = 0x18u;
    static void* NFS_THISCALL Construct(void* self, unsigned argument) {
        return ::nfs::ai::Goal::Initialize(self, reinterpret_cast<void*>(argument), ::nfs::ai::GoalProfile::HelicopterExit);
    }
};
// 0x0043D960 -> ctor 0x0043C160
struct New_43d960 {
    static constexpr unsigned kSize = 0x18u;
    static void* NFS_THISCALL Construct(void* self, unsigned argument) {
        return ::nfs::ai::Goal::Initialize(self, reinterpret_cast<void*>(argument), ::nfs::ai::GoalProfile::RaceRecovery);
    }
};
// 0x0043F040 -> ctor 0x0043EF70
struct AIVehicleHuman_Construct {
    static constexpr unsigned kSize = 0x7ecu;
    static void* NFS_THISCALL Construct(void* self, unsigned argument) {
        return ::nfs::CodeAt<ConstructFn>(0x0043ef70u)(self, argument);
    }
};

// Existing 0x006A7ED0: native one-word factory and allocation unwind frame.
template <>
void* Create<nfs::array::EffectsCar_Construct>([[maybe_unused]] unsigned argument) {
    asm volatile(
        ".intel_syntax noprefix\n\t"
        // 0x006A7ED0: push -1
        ".byte 0x6a,0xff\n\t"
        // 0x006A7ED2: push 0x87cda2
        ".byte 0x68\n\t"
        ".long " NFS_ASM_CODE(8900002) "\n\t"
        // 0x006A7ED7: mov eax, dword ptr fs:[0]
        ".byte 0x64,0xa1,0x00,0x00,0x00,0x00\n\t"
        // 0x006A7EDD: push eax
        ".byte 0x50\n\t"
        // 0x006A7EDE: mov dword ptr fs:[0], esp
        ".byte 0x64,0x89,0x25,0x00,0x00,0x00,0x00\n\t"
        // 0x006A7EE5: push ecx
        ".byte 0x51\n\t"
        // 0x006A7EE6: push 0
        ".byte 0x6a,0x00\n\t"
        // 0x006A7EE8: push 0xf0
        ".byte 0x68,0xf0,0x00,0x00,0x00\n\t"
        // 0x006A7EED: mov ecx, 0x925b30
        ".byte 0xb9\n\t"
        ".long " NFS_ASM_AT(fastMemoryPool, +0x0, 0x00925b30) "\n\t"
        // 0x006A7EF2: call 0x5d29d0
        "call " NFS_ASM_CODE(6105552) "\n\t"
        // 0x006A7EF7: mov dword ptr [esp], eax
        ".byte 0x89,0x04,0x24\n\t"
        // 0x006A7EFA: test eax, eax
        ".byte 0x85,0xc0\n\t"
        // 0x006A7EFC: mov dword ptr [esp + 0xc], 0
        ".byte 0xc7,0x44,0x24,0x0c,0x00,0x00,0x00,0x00\n\t"
        // 0x006A7F04: je 0x6a7f21
        "je L_factory_006a7ed0_006a7f21_%=\n\t"
        // 0x006A7F06: mov ecx, dword ptr [esp + 0x14]
        ".byte 0x8b,0x4c,0x24,0x14\n\t"
        // 0x006A7F0A: push ecx
        ".byte 0x51\n\t"
        // 0x006A7F0B: mov ecx, eax
        ".byte 0x8b,0xc8\n\t"
        // 0x006A7F0D: call 0x69bd80
        "call " NFS_ASM_CODE(6929792) "\n\t"
        // 0x006A7F12: mov ecx, dword ptr [esp + 4]
        ".byte 0x8b,0x4c,0x24,0x04\n\t"
        // 0x006A7F16: mov dword ptr fs:[0], ecx
        ".byte 0x64,0x89,0x0d,0x00,0x00,0x00,0x00\n\t"
        // 0x006A7F1D: add esp, 0x10
        ".byte 0x83,0xc4,0x10\n\t"
        // 0x006A7F20: ret
        ".byte 0xc3\n\t"
        "L_factory_006a7ed0_006a7f21_%=:\n\t"
        // 0x006A7F21: mov ecx, dword ptr [esp + 4]
        ".byte 0x8b,0x4c,0x24,0x04\n\t"
        // 0x006A7F25: xor eax, eax
        ".byte 0x33,0xc0\n\t"
        // 0x006A7F27: mov dword ptr fs:[0], ecx
        ".byte 0x64,0x89,0x0d,0x00,0x00,0x00,0x00\n\t"
        // 0x006A7F2E: add esp, 0x10
        ".byte 0x83,0xc4,0x10\n\t"
        // 0x006A7F31: ret
        ".byte 0xc3\n\t"
        NFS_ASM_ENTRY(8899984)  // Original action: parent EBP, allocation at [EBP-0x10].
        // 0x0087CD90: push 0xf0
        ".byte 0x68,0xf0,0x00,0x00,0x00\n\t"
        // 0x0087CD95: mov eax, dword ptr [ebp - 0x10]
        ".byte 0x8b,0x45,0xf0\n\t"
        // 0x0087CD98: push eax
        ".byte 0x50\n\t"
        // 0x0087CD99: call 0x6681b0
        "call " NFS_ASM_CODE(6717872) "\n\t"
        // 0x0087CD9E: add esp, 8
        ".byte 0x83,0xc4,0x08\n\t"
        // 0x0087CDA1: ret
        ".byte 0xc3\n\t"
        NFS_ASM_ENTRY(8900002)  // Original handler: publish FuncInfo in EAX for 0x007C4CD0.
        // 0x0087CDA2: mov eax, 0x8e027c
        ".byte 0xb8\n\t"
        ".long " NFS_ASM_AT(rdata_008E027C, +0x0, 0x008e027c) "\n\t"
        // 0x0087CDA7: jmp 0x7c4cd0
        "jmp " NFS_ENTER_CXX_EXCEPTION_FRAME_SYMBOL "\n\t"
        ".att_syntax prefix"
        :
        :
        : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    __builtin_unreachable();
}

// Existing 0x006A87E0: native one-word factory and allocation unwind frame.
template <>
void* Create<nfs::array::PInput_Construct>([[maybe_unused]] unsigned argument) {
    asm volatile(
        ".intel_syntax noprefix\n\t"
        // 0x006A87E0: push -1
        ".byte 0x6a,0xff\n\t"
        // 0x006A87E2: push 0x87ce5f
        ".byte 0x68\n\t"
        ".long " NFS_ASM_CODE(8900191) "\n\t"
        // 0x006A87E7: mov eax, dword ptr fs:[0]
        ".byte 0x64,0xa1,0x00,0x00,0x00,0x00\n\t"
        // 0x006A87ED: push eax
        ".byte 0x50\n\t"
        // 0x006A87EE: mov dword ptr fs:[0], esp
        ".byte 0x64,0x89,0x25,0x00,0x00,0x00,0x00\n\t"
        // 0x006A87F5: push ecx
        ".byte 0x51\n\t"
        // 0x006A87F6: push 0
        ".byte 0x6a,0x00\n\t"
        // 0x006A87F8: push 0x74
        ".byte 0x6a,0x74\n\t"
        // 0x006A87FA: mov ecx, 0x925b30
        ".byte 0xb9\n\t"
        ".long " NFS_ASM_AT(fastMemoryPool, +0x0, 0x00925b30) "\n\t"
        // 0x006A87FF: call 0x5d29d0
        "call " NFS_ASM_CODE(6105552) "\n\t"
        // 0x006A8804: mov dword ptr [esp], eax
        ".byte 0x89,0x04,0x24\n\t"
        // 0x006A8807: test eax, eax
        ".byte 0x85,0xc0\n\t"
        // 0x006A8809: mov dword ptr [esp + 0xc], 0
        ".byte 0xc7,0x44,0x24,0x0c,0x00,0x00,0x00,0x00\n\t"
        // 0x006A8811: je 0x6a882e
        "je L_factory_006a87e0_006a882e_%=\n\t"
        // 0x006A8813: mov ecx, dword ptr [esp + 0x14]
        ".byte 0x8b,0x4c,0x24,0x14\n\t"
        // 0x006A8817: push ecx
        ".byte 0x51\n\t"
        // 0x006A8818: mov ecx, eax
        ".byte 0x8b,0xc8\n\t"
        // 0x006A881A: call 0x69cad0
        "call " NFS_ASM_CODE(6933200) "\n\t"
        // 0x006A881F: mov ecx, dword ptr [esp + 4]
        ".byte 0x8b,0x4c,0x24,0x04\n\t"
        // 0x006A8823: mov dword ptr fs:[0], ecx
        ".byte 0x64,0x89,0x0d,0x00,0x00,0x00,0x00\n\t"
        // 0x006A882A: add esp, 0x10
        ".byte 0x83,0xc4,0x10\n\t"
        // 0x006A882D: ret
        ".byte 0xc3\n\t"
        "L_factory_006a87e0_006a882e_%=:\n\t"
        // 0x006A882E: mov ecx, dword ptr [esp + 4]
        ".byte 0x8b,0x4c,0x24,0x04\n\t"
        // 0x006A8832: xor eax, eax
        ".byte 0x33,0xc0\n\t"
        // 0x006A8834: mov dword ptr fs:[0], ecx
        ".byte 0x64,0x89,0x0d,0x00,0x00,0x00,0x00\n\t"
        // 0x006A883B: add esp, 0x10
        ".byte 0x83,0xc4,0x10\n\t"
        // 0x006A883E: ret
        ".byte 0xc3\n\t"
        NFS_ASM_ENTRY(8900176)  // Original action: parent EBP, allocation at [EBP-0x10].
        // 0x0087CE50: push 0x74
        ".byte 0x6a,0x74\n\t"
        // 0x0087CE52: mov eax, dword ptr [ebp - 0x10]
        ".byte 0x8b,0x45,0xf0\n\t"
        // 0x0087CE55: push eax
        ".byte 0x50\n\t"
        // 0x0087CE56: call 0x6681b0
        "call " NFS_ASM_CODE(6717872) "\n\t"
        // 0x0087CE5B: add esp, 8
        ".byte 0x83,0xc4,0x08\n\t"
        // 0x0087CE5E: ret
        ".byte 0xc3\n\t"
        NFS_ASM_ENTRY(8900191)  // Original handler: publish FuncInfo in EAX for 0x007C4CD0.
        // 0x0087CE5F: mov eax, 0x8e0364
        ".byte 0xb8\n\t"
        ".long " NFS_ASM_AT(rdata_008E0364, +0x0, 0x008e0364) "\n\t"
        // 0x0087CE64: jmp 0x7c4cd0
        "jmp " NFS_ENTER_CXX_EXCEPTION_FRAME_SYMBOL "\n\t"
        ".att_syntax prefix"
        :
        :
        : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    __builtin_unreachable();
}


// Existing 0x006B6D30: native one-word factory and allocation unwind frame.
template <>
void* Create<nfs::array::EngineRacer_Construct>([[maybe_unused]] unsigned argument) {
    asm volatile(
        ".intel_syntax noprefix\n\t"
        // 0x006B6D30: push -1
        ".byte 0x6a,0xff\n\t"
        // 0x006B6D32: push 0x87d982
        ".byte 0x68\n\t"
        ".long " NFS_ASM_CODE(8903042) "\n\t"
        // 0x006B6D37: mov eax, dword ptr fs:[0]
        ".byte 0x64,0xa1,0x00,0x00,0x00,0x00\n\t"
        // 0x006B6D3D: push eax
        ".byte 0x50\n\t"
        // 0x006B6D3E: mov dword ptr fs:[0], esp
        ".byte 0x64,0x89,0x25,0x00,0x00,0x00,0x00\n\t"
        // 0x006B6D45: push ecx
        ".byte 0x51\n\t"
        // 0x006B6D46: push 0
        ".byte 0x6a,0x00\n\t"
        // 0x006B6D48: push 0x1ac
        ".byte 0x68,0xac,0x01,0x00,0x00\n\t"
        // 0x006B6D4D: mov ecx, 0x925b30
        ".byte 0xb9\n\t"
        ".long " NFS_ASM_AT(fastMemoryPool, +0x0, 0x00925b30) "\n\t"
        // 0x006B6D52: call 0x5d29d0
        "call " NFS_ASM_CODE(6105552) "\n\t"
        // 0x006B6D57: mov dword ptr [esp], eax
        ".byte 0x89,0x04,0x24\n\t"
        // 0x006B6D5A: test eax, eax
        ".byte 0x85,0xc0\n\t"
        // 0x006B6D5C: mov dword ptr [esp + 0xc], 0
        ".byte 0xc7,0x44,0x24,0x0c,0x00,0x00,0x00,0x00\n\t"
        // 0x006B6D64: je 0x6b6d81
        "je L_factory_006b6d30_006b6d81_%=\n\t"
        // 0x006B6D66: mov ecx, dword ptr [esp + 0x14]
        ".byte 0x8b,0x4c,0x24,0x14\n\t"
        // 0x006B6D6A: push ecx
        ".byte 0x51\n\t"
        // 0x006B6D6B: mov ecx, eax
        ".byte 0x8b,0xc8\n\t"
        // 0x006B6D6D: call 0x6b37b0
        "call %c[constructRacer]\n\t"
        // 0x006B6D72: mov ecx, dword ptr [esp + 4]
        ".byte 0x8b,0x4c,0x24,0x04\n\t"
        // 0x006B6D76: mov dword ptr fs:[0], ecx
        ".byte 0x64,0x89,0x0d,0x00,0x00,0x00,0x00\n\t"
        // 0x006B6D7D: add esp, 0x10
        ".byte 0x83,0xc4,0x10\n\t"
        // 0x006B6D80: ret
        ".byte 0xc3\n\t"
        "L_factory_006b6d30_006b6d81_%=:\n\t"
        // 0x006B6D81: mov ecx, dword ptr [esp + 4]
        ".byte 0x8b,0x4c,0x24,0x04\n\t"
        // 0x006B6D85: xor eax, eax
        ".byte 0x33,0xc0\n\t"
        // 0x006B6D87: mov dword ptr fs:[0], ecx
        ".byte 0x64,0x89,0x0d,0x00,0x00,0x00,0x00\n\t"
        // 0x006B6D8E: add esp, 0x10
        ".byte 0x83,0xc4,0x10\n\t"
        // 0x006B6D91: ret
        ".byte 0xc3\n\t"
        NFS_ASM_ENTRY(8903024)  // Original action: parent EBP, allocation at [EBP-0x10].
        // 0x0087D970: push 0x1ac
        ".byte 0x68,0xac,0x01,0x00,0x00\n\t"
        // 0x0087D975: mov eax, dword ptr [ebp - 0x10]
        ".byte 0x8b,0x45,0xf0\n\t"
        // 0x0087D978: push eax
        ".byte 0x50\n\t"
        // 0x0087D979: call 0x6681b0
        "call " NFS_ASM_CODE(6717872) "\n\t"
        // 0x0087D97E: add esp, 8
        ".byte 0x83,0xc4,0x08\n\t"
        // 0x0087D981: ret
        ".byte 0xc3\n\t"
        NFS_ASM_ENTRY(8903042)  // Original handler: publish FuncInfo in EAX for 0x007C4CD0.
        // 0x0087D982: mov eax, 0x8e0d84
        ".byte 0xb8\n\t"
        ".long " NFS_ASM_AT(rdata_008E0D84, +0x0, 0x008e0d84) "\n\t"
        // 0x0087D987: jmp 0x7c4cd0
        "jmp " NFS_ENTER_CXX_EXCEPTION_FRAME_SYMBOL "\n\t"
        ".att_syntax prefix"
        :
        : [constructRacer] "i"(&::nfs::car::EngineRacer::ConstructEntry)
        : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    __builtin_unreachable();
}

// Existing 0x006B3E80: native one-word factory and allocation unwind frame.
template <>
void* Create<nfs::array::EngineDragster_Construct>([[maybe_unused]] unsigned argument) {
    asm volatile(
        ".intel_syntax noprefix\n\t"
        // 0x006B3E80: push -1
        ".byte 0x6a,0xff\n\t"
        // 0x006B3E82: push 0x87d452
        ".byte 0x68\n\t"
        ".long " NFS_ASM_CODE(8901714) "\n\t"
        // 0x006B3E87: mov eax, dword ptr fs:[0]
        ".byte 0x64,0xa1,0x00,0x00,0x00,0x00\n\t"
        // 0x006B3E8D: push eax
        ".byte 0x50\n\t"
        // 0x006B3E8E: mov dword ptr fs:[0], esp
        ".byte 0x64,0x89,0x25,0x00,0x00,0x00,0x00\n\t"
        // 0x006B3E95: push ecx
        ".byte 0x51\n\t"
        // 0x006B3E96: push 0
        ".byte 0x6a,0x00\n\t"
        // 0x006B3E98: push 0x1d4
        ".byte 0x68,0xd4,0x01,0x00,0x00\n\t"
        // 0x006B3E9D: mov ecx, 0x925b30
        ".byte 0xb9\n\t"
        ".long " NFS_ASM_AT(fastMemoryPool, +0x0, 0x00925b30) "\n\t"
        // 0x006B3EA2: call 0x5d29d0
        "call " NFS_ASM_CODE(6105552) "\n\t"
        // 0x006B3EA7: mov dword ptr [esp], eax
        ".byte 0x89,0x04,0x24\n\t"
        // 0x006B3EAA: test eax, eax
        ".byte 0x85,0xc0\n\t"
        // 0x006B3EAC: mov dword ptr [esp + 0xc], 0
        ".byte 0xc7,0x44,0x24,0x0c,0x00,0x00,0x00,0x00\n\t"
        // 0x006B3EB4: je 0x6b3ed1
        "je L_factory_006b3e80_006b3ed1_%=\n\t"
        // 0x006B3EB6: mov ecx, dword ptr [esp + 0x14]
        ".byte 0x8b,0x4c,0x24,0x14\n\t"
        // 0x006B3EBA: push ecx
        ".byte 0x51\n\t"
        // 0x006B3EBB: mov ecx, eax
        ".byte 0x8b,0xc8\n\t"
        // 0x006B3EBD: call 0x6b3b30
        "call " NFS_ASM_CODE(7027504) "\n\t"
        // 0x006B3EC2: mov ecx, dword ptr [esp + 4]
        ".byte 0x8b,0x4c,0x24,0x04\n\t"
        // 0x006B3EC6: mov dword ptr fs:[0], ecx
        ".byte 0x64,0x89,0x0d,0x00,0x00,0x00,0x00\n\t"
        // 0x006B3ECD: add esp, 0x10
        ".byte 0x83,0xc4,0x10\n\t"
        // 0x006B3ED0: ret
        ".byte 0xc3\n\t"
        "L_factory_006b3e80_006b3ed1_%=:\n\t"
        // 0x006B3ED1: mov ecx, dword ptr [esp + 4]
        ".byte 0x8b,0x4c,0x24,0x04\n\t"
        // 0x006B3ED5: xor eax, eax
        ".byte 0x33,0xc0\n\t"
        // 0x006B3ED7: mov dword ptr fs:[0], ecx
        ".byte 0x64,0x89,0x0d,0x00,0x00,0x00,0x00\n\t"
        // 0x006B3EDE: add esp, 0x10
        ".byte 0x83,0xc4,0x10\n\t"
        // 0x006B3EE1: ret
        ".byte 0xc3\n\t"
        NFS_ASM_ENTRY(8901696)  // Original action: parent EBP, allocation at [EBP-0x10].
        // 0x0087D440: push 0x1d4
        ".byte 0x68,0xd4,0x01,0x00,0x00\n\t"
        // 0x0087D445: mov eax, dword ptr [ebp - 0x10]
        ".byte 0x8b,0x45,0xf0\n\t"
        // 0x0087D448: push eax
        ".byte 0x50\n\t"
        // 0x0087D449: call 0x6681b0
        "call " NFS_ASM_CODE(6717872) "\n\t"
        // 0x0087D44E: add esp, 8
        ".byte 0x83,0xc4,0x08\n\t"
        // 0x0087D451: ret
        ".byte 0xc3\n\t"
        NFS_ASM_ENTRY(8901714)  // Original handler: publish FuncInfo in EAX for 0x007C4CD0.
        // 0x0087D452: mov eax, 0x8e086c
        ".byte 0xb8\n\t"
        ".long " NFS_ASM_AT(rdata_008E086C, +0x0, 0x008e086c) "\n\t"
        // 0x0087D457: jmp 0x7c4cd0
        "jmp " NFS_ENTER_CXX_EXCEPTION_FRAME_SYMBOL "\n\t"
        ".att_syntax prefix"
        :
        :
        : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    __builtin_unreachable();
}

// Existing 0x006B6DA0: native one-word factory and allocation unwind frame.
template <>
void* Create<nfs::array::EngineSpline_Construct>([[maybe_unused]] unsigned argument) {
    asm volatile(
        ".intel_syntax noprefix\n\t"
        // 0x006B6DA0: push -1
        ".byte 0x6a,0xff\n\t"
        // 0x006B6DA2: push 0x87d9a2
        ".byte 0x68\n\t"
        ".long " NFS_ASM_CODE(8903074) "\n\t"
        // 0x006B6DA7: mov eax, dword ptr fs:[0]
        ".byte 0x64,0xa1,0x00,0x00,0x00,0x00\n\t"
        // 0x006B6DAD: push eax
        ".byte 0x50\n\t"
        // 0x006B6DAE: mov dword ptr fs:[0], esp
        ".byte 0x64,0x89,0x25,0x00,0x00,0x00,0x00\n\t"
        // 0x006B6DB5: push ecx
        ".byte 0x51\n\t"
        // 0x006B6DB6: push 0
        ".byte 0x6a,0x00\n\t"
        // 0x006B6DB8: push 0x160
        ".byte 0x68,0x60,0x01,0x00,0x00\n\t"
        // 0x006B6DBD: mov ecx, 0x925b30
        ".byte 0xb9\n\t"
        ".long " NFS_ASM_AT(fastMemoryPool, +0x0, 0x00925b30) "\n\t"
        // 0x006B6DC2: call 0x5d29d0
        "call " NFS_ASM_CODE(6105552) "\n\t"
        // 0x006B6DC7: mov dword ptr [esp], eax
        ".byte 0x89,0x04,0x24\n\t"
        // 0x006B6DCA: test eax, eax
        ".byte 0x85,0xc0\n\t"
        // 0x006B6DCC: mov dword ptr [esp + 0xc], 0
        ".byte 0xc7,0x44,0x24,0x0c,0x00,0x00,0x00,0x00\n\t"
        // 0x006B6DD4: je 0x6b6df1
        "je L_factory_006b6da0_006b6df1_%=\n\t"
        // 0x006B6DD6: mov ecx, dword ptr [esp + 0x14]
        ".byte 0x8b,0x4c,0x24,0x14\n\t"
        // 0x006B6DDA: push ecx
        ".byte 0x51\n\t"
        // 0x006B6DDB: mov ecx, eax
        ".byte 0x8b,0xc8\n\t"
        // 0x006B6DDD: call 0x6b3ef0
        "call %c[constructSpline]\n\t"
        // 0x006B6DE2: mov ecx, dword ptr [esp + 4]
        ".byte 0x8b,0x4c,0x24,0x04\n\t"
        // 0x006B6DE6: mov dword ptr fs:[0], ecx
        ".byte 0x64,0x89,0x0d,0x00,0x00,0x00,0x00\n\t"
        // 0x006B6DED: add esp, 0x10
        ".byte 0x83,0xc4,0x10\n\t"
        // 0x006B6DF0: ret
        ".byte 0xc3\n\t"
        "L_factory_006b6da0_006b6df1_%=:\n\t"
        // 0x006B6DF1: mov ecx, dword ptr [esp + 4]
        ".byte 0x8b,0x4c,0x24,0x04\n\t"
        // 0x006B6DF5: xor eax, eax
        ".byte 0x33,0xc0\n\t"
        // 0x006B6DF7: mov dword ptr fs:[0], ecx
        ".byte 0x64,0x89,0x0d,0x00,0x00,0x00,0x00\n\t"
        // 0x006B6DFE: add esp, 0x10
        ".byte 0x83,0xc4,0x10\n\t"
        // 0x006B6E01: ret
        ".byte 0xc3\n\t"
        NFS_ASM_ENTRY(8903056)  // Original action: parent EBP, allocation at [EBP-0x10].
        // 0x0087D990: push 0x160
        ".byte 0x68,0x60,0x01,0x00,0x00\n\t"
        // 0x0087D995: mov eax, dword ptr [ebp - 0x10]
        ".byte 0x8b,0x45,0xf0\n\t"
        // 0x0087D998: push eax
        ".byte 0x50\n\t"
        // 0x0087D999: call 0x6681b0
        "call " NFS_ASM_CODE(6717872) "\n\t"
        // 0x0087D99E: add esp, 8
        ".byte 0x83,0xc4,0x08\n\t"
        // 0x0087D9A1: ret
        ".byte 0xc3\n\t"
        NFS_ASM_ENTRY(8903074)  // Original handler: publish FuncInfo in EAX for 0x007C4CD0.
        // 0x0087D9A2: mov eax, 0x8e0da8
        ".byte 0xb8\n\t"
        ".long " NFS_ASM_AT(rdata_008E0DA8, +0x0, 0x008e0da8) "\n\t"
        // 0x0087D9A7: jmp 0x7c4cd0
        "jmp " NFS_ENTER_CXX_EXCEPTION_FRAME_SYMBOL "\n\t"
        ".att_syntax prefix"
        :
        : [constructSpline] "i"(&::nfs::car::EngineSpline::ConstructEntry)
        : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    __builtin_unreachable();
}

// Existing 0x006B6EB0: native one-word factory and allocation unwind frame.
template <>
void* Create<nfs::array::EngineTraffic_Construct>([[maybe_unused]] unsigned argument) {
    asm volatile(
        ".intel_syntax noprefix\n\t"
        // 0x006B6EB0: push -1
        ".byte 0x6a,0xff\n\t"
        // 0x006B6EB2: push 0x87d9e2
        ".byte 0x68\n\t"
        ".long " NFS_ASM_CODE(8903138) "\n\t"
        // 0x006B6EB7: mov eax, dword ptr fs:[0]
        ".byte 0x64,0xa1,0x00,0x00,0x00,0x00\n\t"
        // 0x006B6EBD: push eax
        ".byte 0x50\n\t"
        // 0x006B6EBE: mov dword ptr fs:[0], esp
        ".byte 0x64,0x89,0x25,0x00,0x00,0x00,0x00\n\t"
        // 0x006B6EC5: push ecx
        ".byte 0x51\n\t"
        // 0x006B6EC6: push 0
        ".byte 0x6a,0x00\n\t"
        // 0x006B6EC8: push 0x120
        ".byte 0x68,0x20,0x01,0x00,0x00\n\t"
        // 0x006B6ECD: mov ecx, 0x925b30
        ".byte 0xb9\n\t"
        ".long " NFS_ASM_AT(fastMemoryPool, +0x0, 0x00925b30) "\n\t"
        // 0x006B6ED2: call 0x5d29d0
        "call " NFS_ASM_CODE(6105552) "\n\t"
        // 0x006B6ED7: mov dword ptr [esp], eax
        ".byte 0x89,0x04,0x24\n\t"
        // 0x006B6EDA: test eax, eax
        ".byte 0x85,0xc0\n\t"
        // 0x006B6EDC: mov dword ptr [esp + 0xc], 0
        ".byte 0xc7,0x44,0x24,0x0c,0x00,0x00,0x00,0x00\n\t"
        // 0x006B6EE4: je 0x6b6f01
        "je L_factory_006b6eb0_006b6f01_%=\n\t"
        // 0x006B6EE6: mov ecx, dword ptr [esp + 0x14]
        ".byte 0x8b,0x4c,0x24,0x14\n\t"
        // 0x006B6EEA: push ecx
        ".byte 0x51\n\t"
        // 0x006B6EEB: mov ecx, eax
        ".byte 0x8b,0xc8\n\t"
        // 0x006B6EED: call 0x6b4340
        "call " NFS_ASM_CODE(7029568) "\n\t"
        // 0x006B6EF2: mov ecx, dword ptr [esp + 4]
        ".byte 0x8b,0x4c,0x24,0x04\n\t"
        // 0x006B6EF6: mov dword ptr fs:[0], ecx
        ".byte 0x64,0x89,0x0d,0x00,0x00,0x00,0x00\n\t"
        // 0x006B6EFD: add esp, 0x10
        ".byte 0x83,0xc4,0x10\n\t"
        // 0x006B6F00: ret
        ".byte 0xc3\n\t"
        "L_factory_006b6eb0_006b6f01_%=:\n\t"
        // 0x006B6F01: mov ecx, dword ptr [esp + 4]
        ".byte 0x8b,0x4c,0x24,0x04\n\t"
        // 0x006B6F05: xor eax, eax
        ".byte 0x33,0xc0\n\t"
        // 0x006B6F07: mov dword ptr fs:[0], ecx
        ".byte 0x64,0x89,0x0d,0x00,0x00,0x00,0x00\n\t"
        // 0x006B6F0E: add esp, 0x10
        ".byte 0x83,0xc4,0x10\n\t"
        // 0x006B6F11: ret
        ".byte 0xc3\n\t"
        NFS_ASM_ENTRY(8903120)  // Original action: parent EBP, allocation at [EBP-0x10].
        // 0x0087D9D0: push 0x120
        ".byte 0x68,0x20,0x01,0x00,0x00\n\t"
        // 0x0087D9D5: mov eax, dword ptr [ebp - 0x10]
        ".byte 0x8b,0x45,0xf0\n\t"
        // 0x0087D9D8: push eax
        ".byte 0x50\n\t"
        // 0x0087D9D9: call 0x6681b0
        "call " NFS_ASM_CODE(6717872) "\n\t"
        // 0x0087D9DE: add esp, 8
        ".byte 0x83,0xc4,0x08\n\t"
        // 0x0087D9E1: ret
        ".byte 0xc3\n\t"
        NFS_ASM_ENTRY(8903138)  // Original handler: publish FuncInfo in EAX for 0x007C4CD0.
        // 0x0087D9E2: mov eax, 0x8e0df0
        ".byte 0xb8\n\t"
        ".long " NFS_ASM_AT(rdata_008E0DF0, +0x0, 0x008e0df0) "\n\t"
        // 0x0087D9E7: jmp 0x7c4cd0
        "jmp " NFS_ENTER_CXX_EXCEPTION_FRAME_SYMBOL "\n\t"
        ".att_syntax prefix"
        :
        :
        : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    __builtin_unreachable();
}

// Existing 0x006BAFE0: native one-word factory and allocation unwind frame.
template <>
void* Create<nfs::array::DrawHeli_Construct>([[maybe_unused]] unsigned argument) {
    asm volatile(
        ".intel_syntax noprefix\n\t"
        // 0x006BAFE0: push -1
        ".byte 0x6a,0xff\n\t"
        // 0x006BAFE2: push 0x87e102
        ".byte 0x68\n\t"
        ".long " NFS_ASM_CODE(8904962) "\n\t"
        // 0x006BAFE7: mov eax, dword ptr fs:[0]
        ".byte 0x64,0xa1,0x00,0x00,0x00,0x00\n\t"
        // 0x006BAFED: push eax
        ".byte 0x50\n\t"
        // 0x006BAFEE: mov dword ptr fs:[0], esp
        ".byte 0x64,0x89,0x25,0x00,0x00,0x00,0x00\n\t"
        // 0x006BAFF5: push ecx
        ".byte 0x51\n\t"
        // 0x006BAFF6: push 0
        ".byte 0x6a,0x00\n\t"
        // 0x006BAFF8: push 0x10c
        ".byte 0x68,0x0c,0x01,0x00,0x00\n\t"
        // 0x006BAFFD: mov ecx, 0x925b30
        ".byte 0xb9\n\t"
        ".long " NFS_ASM_AT(fastMemoryPool, +0x0, 0x00925b30) "\n\t"
        // 0x006BB002: call 0x5d29d0
        "call " NFS_ASM_CODE(6105552) "\n\t"
        // 0x006BB007: mov dword ptr [esp], eax
        ".byte 0x89,0x04,0x24\n\t"
        // 0x006BB00A: test eax, eax
        ".byte 0x85,0xc0\n\t"
        // 0x006BB00C: mov dword ptr [esp + 0xc], 0
        ".byte 0xc7,0x44,0x24,0x0c,0x00,0x00,0x00,0x00\n\t"
        // 0x006BB014: je 0x6bb031
        "je L_factory_006bafe0_006bb031_%=\n\t"
        // 0x006BB016: mov ecx, dword ptr [esp + 0x14]
        ".byte 0x8b,0x4c,0x24,0x14\n\t"
        // 0x006BB01A: push ecx
        ".byte 0x51\n\t"
        // 0x006BB01B: mov ecx, eax
        ".byte 0x8b,0xc8\n\t"
        // 0x006BB01D: call 0x6ba0b0
        "call %c[construct]\n\t"
        // 0x006BB022: mov ecx, dword ptr [esp + 4]
        ".byte 0x8b,0x4c,0x24,0x04\n\t"
        // 0x006BB026: mov dword ptr fs:[0], ecx
        ".byte 0x64,0x89,0x0d,0x00,0x00,0x00,0x00\n\t"
        // 0x006BB02D: add esp, 0x10
        ".byte 0x83,0xc4,0x10\n\t"
        // 0x006BB030: ret
        ".byte 0xc3\n\t"
        "L_factory_006bafe0_006bb031_%=:\n\t"
        // 0x006BB031: mov ecx, dword ptr [esp + 4]
        ".byte 0x8b,0x4c,0x24,0x04\n\t"
        // 0x006BB035: xor eax, eax
        ".byte 0x33,0xc0\n\t"
        // 0x006BB037: mov dword ptr fs:[0], ecx
        ".byte 0x64,0x89,0x0d,0x00,0x00,0x00,0x00\n\t"
        // 0x006BB03E: add esp, 0x10
        ".byte 0x83,0xc4,0x10\n\t"
        // 0x006BB041: ret
        ".byte 0xc3\n\t"
        NFS_ASM_ENTRY(8904944)  // Original action: parent EBP, allocation at [EBP-0x10].
        // 0x0087E0F0: push 0x10c
        ".byte 0x68,0x0c,0x01,0x00,0x00\n\t"
        // 0x0087E0F5: mov eax, dword ptr [ebp - 0x10]
        ".byte 0x8b,0x45,0xf0\n\t"
        // 0x0087E0F8: push eax
        ".byte 0x50\n\t"
        // 0x0087E0F9: call 0x6681b0
        "call " NFS_ASM_CODE(6717872) "\n\t"
        // 0x0087E0FE: add esp, 8
        ".byte 0x83,0xc4,0x08\n\t"
        // 0x0087E101: ret
        ".byte 0xc3\n\t"
        NFS_ASM_ENTRY(8904962)  // Original handler: publish FuncInfo in EAX for 0x007C4CD0.
        // 0x0087E102: mov eax, 0x8e13e4
        ".byte 0xb8\n\t"
        ".long " NFS_ASM_AT(rdata_008E13E4, +0x0, 0x008e13e4) "\n\t"
        // 0x0087E107: jmp 0x7c4cd0
        "jmp " NFS_ENTER_CXX_EXCEPTION_FRAME_SYMBOL "\n\t"
        ".att_syntax prefix"
        :
        : [construct] "i"(&::nfs::car::DrawHeliResources::Initialize)
        : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    __builtin_unreachable();
}

// Existing 0x006B0630: native one-word factory and allocation unwind frame.
template <>
void* Create<nfs::array::ResetCar_Construct>([[maybe_unused]] unsigned argument) {
    asm volatile(
        ".intel_syntax noprefix\n\t"
        // 0x006B0630: push -1
        ".byte 0x6a,0xff\n\t"
        // 0x006B0632: push 0x87d0f2
        ".byte 0x68\n\t"
        ".long " NFS_ASM_CODE(8900850) "\n\t"
        // 0x006B0637: mov eax, dword ptr fs:[0]
        ".byte 0x64,0xa1,0x00,0x00,0x00,0x00\n\t"
        // 0x006B063D: push eax
        ".byte 0x50\n\t"
        // 0x006B063E: mov dword ptr fs:[0], esp
        ".byte 0x64,0x89,0x25,0x00,0x00,0x00,0x00\n\t"
        // 0x006B0645: push ecx
        ".byte 0x51\n\t"
        // 0x006B0646: push 0
        ".byte 0x6a,0x00\n\t"
        // 0x006B0648: push 0xf8
        ".byte 0x68,0xf8,0x00,0x00,0x00\n\t"
        // 0x006B064D: mov ecx, 0x925b30
        ".byte 0xb9\n\t"
        ".long " NFS_ASM_AT(fastMemoryPool, +0x0, 0x00925b30) "\n\t"
        // 0x006B0652: call 0x5d29d0
        "call " NFS_ASM_CODE(6105552) "\n\t"
        // 0x006B0657: mov dword ptr [esp], eax
        ".byte 0x89,0x04,0x24\n\t"
        // 0x006B065A: test eax, eax
        ".byte 0x85,0xc0\n\t"
        // 0x006B065C: mov dword ptr [esp + 0xc], 0
        ".byte 0xc7,0x44,0x24,0x0c,0x00,0x00,0x00,0x00\n\t"
        // 0x006B0664: je 0x6b0681
        "je L_factory_006b0630_006b0681_%=\n\t"
        // 0x006B0666: mov ecx, dword ptr [esp + 0x14]
        ".byte 0x8b,0x4c,0x24,0x14\n\t"
        // 0x006B066A: push ecx
        ".byte 0x51\n\t"
        // 0x006B066B: mov ecx, eax
        ".byte 0x8b,0xc8\n\t"
        // 0x006B066D: call 0x6a41e0
        "call %P[construct]\n\t"
        // 0x006B0672: mov ecx, dword ptr [esp + 4]
        ".byte 0x8b,0x4c,0x24,0x04\n\t"
        // 0x006B0676: mov dword ptr fs:[0], ecx
        ".byte 0x64,0x89,0x0d,0x00,0x00,0x00,0x00\n\t"
        // 0x006B067D: add esp, 0x10
        ".byte 0x83,0xc4,0x10\n\t"
        // 0x006B0680: ret
        ".byte 0xc3\n\t"
        "L_factory_006b0630_006b0681_%=:\n\t"
        // 0x006B0681: mov ecx, dword ptr [esp + 4]
        ".byte 0x8b,0x4c,0x24,0x04\n\t"
        // 0x006B0685: xor eax, eax
        ".byte 0x33,0xc0\n\t"
        // 0x006B0687: mov dword ptr fs:[0], ecx
        ".byte 0x64,0x89,0x0d,0x00,0x00,0x00,0x00\n\t"
        // 0x006B068E: add esp, 0x10
        ".byte 0x83,0xc4,0x10\n\t"
        // 0x006B0691: ret
        ".byte 0xc3\n\t"
        NFS_ASM_ENTRY(8900832)  // Original action: parent EBP, allocation at [EBP-0x10].
        // 0x0087D0E0: push 0xf8
        ".byte 0x68,0xf8,0x00,0x00,0x00\n\t"
        // 0x0087D0E5: mov eax, dword ptr [ebp - 0x10]
        ".byte 0x8b,0x45,0xf0\n\t"
        // 0x0087D0E8: push eax
        ".byte 0x50\n\t"
        // 0x0087D0E9: call 0x6681b0
        "call " NFS_ASM_CODE(6717872) "\n\t"
        // 0x0087D0EE: add esp, 8
        ".byte 0x83,0xc4,0x08\n\t"
        // 0x0087D0F1: ret
        ".byte 0xc3\n\t"
        NFS_ASM_ENTRY(8900850)  // Original handler: publish FuncInfo in EAX for 0x007C4CD0.
        // 0x0087D0F2: mov eax, 0x8e0584
        ".byte 0xb8\n\t"
        ".long " NFS_ASM_AT(rdata_008E0584, +0x0, 0x008e0584) "\n\t"
        // 0x0087D0F7: jmp 0x7c4cd0
        "jmp " NFS_ENTER_CXX_EXCEPTION_FRAME_SYMBOL "\n\t"
        ".att_syntax prefix"
        :
        : [construct] "i"(&::nfs::car::ResetCar::ConstructEntry)
        : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    __builtin_unreachable();
}

// Existing 0x006B0A50: native one-word factory and allocation unwind frame.
template <>
void* Create<nfs::array::SpikeStrip_Construct>([[maybe_unused]] unsigned argument) {
    asm volatile(
        ".intel_syntax noprefix\n\t"
        // 0x006B0A50: push -1
        ".byte 0x6a,0xff\n\t"
        // 0x006B0A52: push 0x87d12f
        ".byte 0x68\n\t"
        ".long " NFS_ASM_CODE(8900911) "\n\t"
        // 0x006B0A57: mov eax, dword ptr fs:[0]
        ".byte 0x64,0xa1,0x00,0x00,0x00,0x00\n\t"
        // 0x006B0A5D: push eax
        ".byte 0x50\n\t"
        // 0x006B0A5E: mov dword ptr fs:[0], esp
        ".byte 0x64,0x89,0x25,0x00,0x00,0x00,0x00\n\t"
        // 0x006B0A65: push ecx
        ".byte 0x51\n\t"
        // 0x006B0A66: push 0
        ".byte 0x6a,0x00\n\t"
        // 0x006B0A68: push 0x4c
        ".byte 0x6a,0x4c\n\t"
        // 0x006B0A6A: mov ecx, 0x925b30
        ".byte 0xb9\n\t"
        ".long " NFS_ASM_AT(fastMemoryPool, +0x0, 0x00925b30) "\n\t"
        // 0x006B0A6F: call 0x5d29d0
        "call " NFS_ASM_CODE(6105552) "\n\t"
        // 0x006B0A74: mov dword ptr [esp], eax
        ".byte 0x89,0x04,0x24\n\t"
        // 0x006B0A77: test eax, eax
        ".byte 0x85,0xc0\n\t"
        // 0x006B0A79: mov dword ptr [esp + 0xc], 0
        ".byte 0xc7,0x44,0x24,0x0c,0x00,0x00,0x00,0x00\n\t"
        // 0x006B0A81: je 0x6b0a9e
        "je L_factory_006b0a50_006b0a9e_%=\n\t"
        // 0x006B0A83: mov ecx, dword ptr [esp + 0x14]
        ".byte 0x8b,0x4c,0x24,0x14\n\t"
        // 0x006B0A87: push ecx
        ".byte 0x51\n\t"
        // 0x006B0A88: mov ecx, eax
        ".byte 0x8b,0xc8\n\t"
        // 0x006B0A8A: call 0x6a4ba0
        "call " NFS_ASM_CODE(6966176) "\n\t"
        // 0x006B0A8F: mov ecx, dword ptr [esp + 4]
        ".byte 0x8b,0x4c,0x24,0x04\n\t"
        // 0x006B0A93: mov dword ptr fs:[0], ecx
        ".byte 0x64,0x89,0x0d,0x00,0x00,0x00,0x00\n\t"
        // 0x006B0A9A: add esp, 0x10
        ".byte 0x83,0xc4,0x10\n\t"
        // 0x006B0A9D: ret
        ".byte 0xc3\n\t"
        "L_factory_006b0a50_006b0a9e_%=:\n\t"
        // 0x006B0A9E: mov ecx, dword ptr [esp + 4]
        ".byte 0x8b,0x4c,0x24,0x04\n\t"
        // 0x006B0AA2: xor eax, eax
        ".byte 0x33,0xc0\n\t"
        // 0x006B0AA4: mov dword ptr fs:[0], ecx
        ".byte 0x64,0x89,0x0d,0x00,0x00,0x00,0x00\n\t"
        // 0x006B0AAB: add esp, 0x10
        ".byte 0x83,0xc4,0x10\n\t"
        // 0x006B0AAE: ret
        ".byte 0xc3\n\t"
        NFS_ASM_ENTRY(8900896)  // Original action: parent EBP, allocation at [EBP-0x10].
        // 0x0087D120: push 0x4c
        ".byte 0x6a,0x4c\n\t"
        // 0x0087D122: mov eax, dword ptr [ebp - 0x10]
        ".byte 0x8b,0x45,0xf0\n\t"
        // 0x0087D125: push eax
        ".byte 0x50\n\t"
        // 0x0087D126: call 0x6949c0
        "call " NFS_ASM_CODE(6900160) "\n\t"
        // 0x0087D12B: add esp, 8
        ".byte 0x83,0xc4,0x08\n\t"
        // 0x0087D12E: ret
        ".byte 0xc3\n\t"
        NFS_ASM_ENTRY(8900911)  // Original handler: publish FuncInfo in EAX for 0x007C4CD0.
        // 0x0087D12F: mov eax, 0x8e05cc
        ".byte 0xb8\n\t"
        ".long " NFS_ASM_AT(rdata_008E05CC, +0x0, 0x008e05cc) "\n\t"
        // 0x0087D134: jmp 0x7c4cd0
        "jmp " NFS_ENTER_CXX_EXCEPTION_FRAME_SYMBOL "\n\t"
        ".att_syntax prefix"
        :
        :
        : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    __builtin_unreachable();
}

// Existing 0x0043F040 factory: retain the original FS/state-0 allocation cleanup.
// NULL allocation returns NULL; the readonly true ownerE+4 is loaded after allocation.
template <>
void* Create<AIVehicleHuman_Construct>([[maybe_unused]] unsigned argument) {
    asm volatile(
        ".intel_syntax noprefix\n\t"
        ".byte 0x6a,0xff\n\t"  // 0x0043F040: push   0xffffffff
        "push offset " NFS_ASM_CODE(8820082) "\n\t"  // 0x0043F042: push   0x869572
        ".byte 0x64,0xa1,0x00,0x00,0x00,0x00\n\t"  // 0x0043F047: mov    eax,fs:0x0
        ".byte 0x50\n\t"  // 0x0043F04D: push   eax
        ".byte 0x64,0x89,0x25,0x00,0x00,0x00,0x00\n\t"  // 0x0043F04E: mov    DWORD PTR fs:0x0,esp
        ".byte 0x51\n\t"  // 0x0043F055: push   ecx
        ".byte 0x6a,0x00\n\t"  // 0x0043F056: push   0x0
        ".byte 0x68,0xec,0x07,0x00,0x00\n\t"  // 0x0043F058: push   0x7ec
        "mov ecx,offset " NFS_ASM_AT(fastMemoryPool, +0x0, 0x00925b30) "\n\t"  // 0x0043F05D: mov    ecx,0x925b30
        "call " NFS_ASM_CODE(6105552) "\n\t"  // 0x0043F062: call   0x5d29d0
        ".byte 0x89,0x04,0x24\n\t"  // 0x0043F067: mov    DWORD PTR [esp],eax
        ".byte 0x85,0xc0\n\t"  // 0x0043F06A: test   eax,eax
        ".byte 0xc7,0x44,0x24,0x0c,0x00,0x00,0x00,0x00\n\t"  // 0x0043F06C: mov    DWORD PTR [esp+0xc],0x0
        "je L_maker_0043f040_null_%=\n\t"  // 0x0043F074: je     0x43f091
        ".byte 0x8b,0x4c,0x24,0x14\n\t"  // 0x0043F076: mov    ecx,DWORD PTR [esp+0x14]
        ".byte 0x51\n\t"  // 0x0043F07A: push   ecx
        ".byte 0x8b,0xc8\n\t"  // 0x0043F07B: mov    ecx,eax
        "call " NFS_ASM_CODE(4452208) "\n\t"  // 0x0043F07D: call   0x43ef70
        ".byte 0x8b,0x4c,0x24,0x04\n\t"  // 0x0043F082: mov    ecx,DWORD PTR [esp+0x4]
        ".byte 0x64,0x89,0x0d,0x00,0x00,0x00,0x00\n\t"  // 0x0043F086: mov    DWORD PTR fs:0x0,ecx
        ".byte 0x83,0xc4,0x10\n\t"  // 0x0043F08D: add    esp,0x10
        ".byte 0xc3\n\t"  // 0x0043F090: ret
        "L_maker_0043f040_null_%=:\n\t"
        ".byte 0x8b,0x4c,0x24,0x04\n\t"  // 0x0043F091: mov    ecx,DWORD PTR [esp+0x4]
        ".byte 0x33,0xc0\n\t"  // 0x0043F095: xor    eax,eax
        ".byte 0x64,0x89,0x0d,0x00,0x00,0x00,0x00\n\t"  // 0x0043F097: mov    DWORD PTR fs:0x0,ecx
        ".byte 0x83,0xc4,0x10\n\t"  // 0x0043F09E: add    esp,0x10
        ".byte 0xc3\n\t"  // 0x0043F0A1: ret
        NFS_ASM_ENTRY(8820064)  // Existing action entry.
        ".byte 0x68,0xec,0x07,0x00,0x00\n\t"  // 0x00869560: push   0x7ec
        ".byte 0x8b,0x45,0xf0\n\t"  // 0x00869565: mov    eax,DWORD PTR [ebp-0x10]
        ".byte 0x50\n\t"  // 0x00869568: push   eax
        "call " NFS_ASM_CODE(4215504) "\n\t"  // 0x00869569: call   0x4052d0
        ".byte 0x83,0xc4,0x08\n\t"  // 0x0086956E: add    esp,0x8
        ".byte 0xc3\n\t"  // 0x00869571: ret
        NFS_ASM_ENTRY(8820082)  // Existing handler entry.
        "mov eax,offset " NFS_ASM_AT(rdata_008CB3BC, +0x0, 0x008cb3bc) "\n\t"  // 0x00869572: mov    eax,0x8cb3bc
        "jmp " NFS_ENTER_CXX_EXCEPTION_FRAME_SYMBOL "\n\t"  // 0x00869577: jmp    0x7c4cd0
        ".att_syntax prefix"
        :
        :
        : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    __builtin_unreachable();
}



// Called by array/constructbound.cpp. Those constructors build one of these
// arrays in place at +0x08, and the addresses below are already ours, so they
// are reached by name rather than through OriginalAt — which would land on our
// own detour instead of on the original.
void* NFS_THISCALL Register_479070(void* self) {
    return Register<Reg_479070>(self);
}
void* NFS_THISCALL Register_5947f0(void* self) {
    return Register<Reg_5947f0>(self);
}
void* NFS_THISCALL Register_675e10(void* self) {
    return Register<Reg_675e10>(self);
}
void* NFS_THISCALL Register_675eb0(void* self) {
    return Register<Reg_675eb0>(self);
}
void* NFS_THISCALL Register_6b1190(void* self) {
    return Register<Reg_6b1190>(self);
}
void* NFS_THISCALL Register_6b1200(void* self) {
    return Register<Reg_6b1200>(self);
}
void* NFS_THISCALL Register_6b1270(void* self) {
    return Register<Reg_6b1270>(self);
}
void* NFS_THISCALL Register_6b1350(void* self) {
    return Register<Reg_6b1350>(self);
}


// The object is at an address baked into the instruction stream. MSVC put it
// in ecx and let the constructor address the fields off that register, so the
// only address the original names is the base. Written plainly here, GCC folds
// the base into each store and names base+4, +8 and +0xc as well -- addresses
// the original never names, which is what `make consts` reads as a shifted
// base. The barrier keeps the base in a register on this side too.
inline Array* AtAddress(unsigned address) {
    auto* self = reinterpret_cast<Array*>(address);
    asm("" : "+r"(self));
    return self;
}

// The static initialisers of the containers above.
//
// Thirty of the family msvc/staticinit.cpp had to leave alone: their
// constructor is one of the instantiations in this file, and the type it is
// instantiated on is declared here, so it can only be named from here. The
// shape is the same twenty-two bytes -- build the object at a baked-in
// address, then register the thunk that will destroy it -- and the answer in
// eax is atexit's, which is why these return it rather than nothing.
// 0x00884CE0
int Initialise_884ce0() {
    Construct<Ctor_483ee0>(AtAddress(::nfs::camera::CameraDirectorRegistryAddress()));
    return ::nfs::runtime::ExitRegistry::RegisterAtExit(
        CodeAddress<void (*)()>(0x0088e050u));
}
// 0x00884E80
int Initialise_884e80() {
    Construct<Ctor_483f30>(AtAddress(NFS_AT(bss_00911314)));
    return ::nfs::runtime::ExitRegistry::RegisterAtExit(
        CodeAddress<void (*)()>(0x0088e070u));
}
// 0x00885730
int Initialise_885730() {
    Construct<Ctor_4cb630>(AtAddress(NFS_ADDR(::nfs::audio::PlayerCarSoundRegistry())));
    return ::nfs::runtime::ExitRegistry::RegisterAtExit(
        CodeAddress<void (*)()>(0x0088e1b0u));
}
// 0x00885750
int Initialise_885750() {
    Construct<Ctor_4cb680>(AtAddress(NFS_ADDR(::nfs::audio::HelicopterSoundRegistry())));
    return ::nfs::runtime::ExitRegistry::RegisterAtExit(
        CodeAddress<void (*)()>(0x0088e1c0u));
}
// 0x008857B0
int Initialise_8857b0() {
    Construct<Ctor_4cb810>(AtAddress(NFS_ADDR(::nfs::audio::CarSoundConnectionRegistry())));
    return ::nfs::runtime::ExitRegistry::RegisterAtExit(
        CodeAddress<void (*)()>(0x0088e1d0u));
}
// 0x00885810
int Initialise_885810() {
    Construct<Ctor_4cb900>(AtAddress(NFS_AT(bss_00913ED0)));
    return ::nfs::runtime::ExitRegistry::RegisterAtExit(
        CodeAddress<void (*)()>(0x0088e1e0u));
}
// 0x00885A10
int Initialise_885a10() {
    Construct<Ctor_4f5020>(&::nfs::audio::ProximitySoundSources());
    return ::nfs::runtime::ExitRegistry::RegisterAtExit(
        CodeAddress<void (*)()>(0x0088e330u));
}
// 0x00886960
int Initialise_886960() {
    Construct<Ctor_6445e0>(reinterpret_cast<Array*>(&::nfs::message::ActionQueueRegistry::Current()));
    return ::nfs::runtime::ExitRegistry::RegisterAtExit(
        CodeAddress<void (*)()>(0x0088e5f0u));
}
// 0x00886980
int Initialise_886980() {
    Construct<Ctor_644630>(reinterpret_cast<Array*>(&::nfs::message::EventClientRegistry()));
    return ::nfs::runtime::ExitRegistry::RegisterAtExit(
        CodeAddress<void (*)()>(0x0088e600u));
}
// 0x00887070
int Initialise_887070() {
    Construct<Ctor_67faf0>(AtAddress(NFS_AT(impactObjectRegistry)));
    return ::nfs::runtime::ExitRegistry::RegisterAtExit(
        CodeAddress<void (*)()>(0x0088e830u));
}
// 0x00887090
int Initialise_887090() {
    Construct<Ctor_67fe10>(&::nfs::sim::SmackablePhysicsBindings());
    return ::nfs::runtime::ExitRegistry::RegisterAtExit(
        CodeAddress<void (*)()>(0x0088e840u));
}
// 0x008870D0
int Initialise_8870d0() {
    Construct<Ctor_67fc80>(AtAddress(NFS_AT(triggerBodyRegistry)));
    return ::nfs::runtime::ExitRegistry::RegisterAtExit(
        CodeAddress<void (*)()>(0x0088e850u));
}
// 0x008870F0
int Initialise_8870f0() {
    Construct<Ctor_67fbe0>(AtAddress(NFS_AT(bss_0092D368)));
    return ::nfs::runtime::ExitRegistry::RegisterAtExit(
        CodeAddress<void (*)()>(0x0088e860u));
}
// 0x00887110
int Initialise_887110() {
    Construct<Ctor_67fc30>(AtAddress(NFS_AT(bss_0092D5F8)));
    return ::nfs::runtime::ExitRegistry::RegisterAtExit(
        CodeAddress<void (*)()>(0x0088e870u));
}
// 0x00887170
int Initialise_887170() {
    Construct<Ctor_67fe60>(AtAddress(::nfs::sim::RegisteredInterfaceIndices::Address(3u * ::nfs::sim::kInterfaceIndexStride)));
    return ::nfs::runtime::ExitRegistry::RegisterAtExit(
        CodeAddress<void (*)()>(0x0088e880u));
}
// 0x00887190
int Initialise_887190() {
    Construct<Ctor_67fb40>(AtAddress(::nfs::sim::RegisteredInterfaceIndices::Address(::nfs::sim::kFrontendPlayerIndexOffset)));
    return ::nfs::runtime::ExitRegistry::RegisterAtExit(
        CodeAddress<void (*)()>(0x0088e890u));
}
// 0x008871B0
int Initialise_8871b0() {
    Construct<Ctor_67faa0>(AtAddress(NFS_AT(worldModelRegistry)));
    return ::nfs::runtime::ExitRegistry::RegisterAtExit(
        CodeAddress<void (*)()>(0x0088e8a0u));
}
// 0x008871D0
int Initialise_8871d0() {
    Construct<Ctor_67fd20>(AtAddress(NFS_AT(pursuitParticipantRegistry)));
    return ::nfs::runtime::ExitRegistry::RegisterAtExit(
        CodeAddress<void (*)()>(0x0088e8b0u));
}
// 0x008871F0
int Initialise_8871f0() {
    Construct<Ctor_67fd70>(AtAddress(NFS_AT(roadBlockRegistry)));
    return ::nfs::runtime::ExitRegistry::RegisterAtExit(
        CodeAddress<void (*)()>(0x0088e8c0u));
}
// 0x00887210
int Initialise_887210() {
    Construct<Ctor_67ff00>(AtAddress(NFS_AT(loadReceiverRegistry)));
    return ::nfs::runtime::ExitRegistry::RegisterAtExit(
        CodeAddress<void (*)()>(0x0088e8d0u));
}
// 0x00887230
int Initialise_887230() {
    Construct<Ctor_67fb90>(AtAddress(NFS_AT(vehicleCacheMembershipRegistry)));
    return ::nfs::runtime::ExitRegistry::RegisterAtExit(
        CodeAddress<void (*)()>(0x0088e8e0u));
}
// 0x00887250
int Initialise_887250() {
    Construct<Ctor_67fdc0>(&::nfs::ai::TrafficObservers());
    return ::nfs::runtime::ExitRegistry::RegisterAtExit(
        CodeAddress<void (*)()>(0x0088e8f0u));
}
// 0x00887270
int Initialise_887270() {
    Construct<Ctor_67feb0>(AtAddress(NFS_AT(bss_0092FE50)));
    return ::nfs::runtime::ExitRegistry::RegisterAtExit(
        CodeAddress<void (*)()>(0x0088e900u));
}
// 0x00887290
int Initialise_887290() {
    Construct<Ctor_67f9b0>(AtAddress(::nfs::sim::kBoundInterfaceRegistryHeader.Address()));
    return ::nfs::runtime::ExitRegistry::RegisterAtExit(
        CodeAddress<void (*)()>(0x0088e910u));
}
// 0x008872B0
int Initialise_8872b0() {
    Construct<Ctor_67fa00>(AtAddress(NFS_AT(activityIdRegistry)));
    return ::nfs::runtime::ExitRegistry::RegisterAtExit(
        CodeAddress<void (*)()>(0x0088e920u));
}
// 0x008872D0
int Initialise_8872d0() {
    Construct<Ctor_67fa50>(AtAddress(NFS_AT(carModelIdRegistry)));
    return ::nfs::runtime::ExitRegistry::RegisterAtExit(
        CodeAddress<void (*)()>(0x0088e930u));
}
// 0x008872F0
int Initialise_8872f0() {
    Construct<Ctor_67fcd0>(AtAddress(NFS_AT(pursuitCauseIdRegistry)));
    return ::nfs::runtime::ExitRegistry::RegisterAtExit(
        CodeAddress<void (*)()>(0x0088e940u));
}
// 0x00887870
int Initialise_887870() {
    Construct<Ctor_6800c0>(AtAddress(NFS_AT(vehicleBroadphaseRegistry)));
    return ::nfs::runtime::ExitRegistry::RegisterAtExit(
        CodeAddress<void (*)()>(0x0088e960u));
}
// 0x0088B7E0
int Initialise_88b7e0() {
    Construct<Ctor_75a970>(
        AtAddress(reinterpret_cast<unsigned>(&::nfs::world::RenderViewListeners().descriptor)));
    return ::nfs::runtime::ExitRegistry::RegisterAtExit(
        CodeAddress<void (*)()>(0x0088ee90u));
}
// 0x0088D4A0
int Initialise_88d4a0() {
    Construct<Ctor_77ceb0>(&::nfs::world::WorldColliderRegistry().descriptor);
    return ::nfs::runtime::ExitRegistry::RegisterAtExit(
        CodeAddress<void (*)()>(0x0088ef20u));
}
}  // namespace nfs::array

NFS_BIND_CODE(0x0041b250, nfs::array::Reserve<nfs::array::Reserve_41b250>);
NFS_DIAGNOSTIC_CODE(0x0041b250, nfs::array::Reserve<nfs::array::Reserve_41b250>);
NFS_BIND_CODE(0x00478e50, nfs::array::Reserve<nfs::array::Reserve_478e50>);
NFS_DIAGNOSTIC_CODE(0x00478e50, nfs::array::Reserve<nfs::array::Reserve_478e50>);
NFS_BIND_CODE(0x004bff50, nfs::array::Reserve<nfs::array::Reserve_4bff50>);
NFS_DIAGNOSTIC_CODE(0x004bff50, nfs::array::Reserve<nfs::array::Reserve_4bff50>);
NFS_BIND_CODE(0x004bffc0, nfs::array::Reserve<nfs::array::Reserve_4bffc0>);
NFS_DIAGNOSTIC_CODE(0x004bffc0, nfs::array::Reserve<nfs::array::Reserve_4bffc0>);
NFS_BIND_CODE(0x004c0140, nfs::array::Reserve<nfs::array::Reserve_4c0140>);
NFS_DIAGNOSTIC_CODE(0x004c0140, nfs::array::Reserve<nfs::array::Reserve_4c0140>);
NFS_BIND_CODE(0x004c0320, nfs::array::Reserve<nfs::array::Reserve_4c0320>);
NFS_DIAGNOSTIC_CODE(0x004c0320, nfs::array::Reserve<nfs::array::Reserve_4c0320>);
NFS_BIND_CODE(0x004c0420, nfs::array::Reserve<nfs::array::Reserve_4c0420>);
NFS_DIAGNOSTIC_CODE(0x004c0420, nfs::array::Reserve<nfs::array::Reserve_4c0420>);
NFS_BIND_CODE(0x004ea920, nfs::array::Reserve<nfs::array::Reserve_4ea920>);
NFS_DIAGNOSTIC_CODE(0x004ea920, nfs::array::Reserve<nfs::array::Reserve_4ea920>);
NFS_BIND_CODE(0x00635080, nfs::array::Reserve<nfs::array::Reserve_635080>);
NFS_DIAGNOSTIC_CODE(0x00635080, nfs::array::Reserve<nfs::array::Reserve_635080>);
NFS_BIND_CODE(0x00674060, nfs::array::Reserve<nfs::array::Reserve_674060>);
NFS_DIAGNOSTIC_CODE(0x00674060, nfs::array::Reserve<nfs::array::Reserve_674060>);
NFS_BIND_CODE(0x006745f0, nfs::array::Reserve<nfs::array::Reserve_6745f0>);
NFS_DIAGNOSTIC_CODE(0x006745f0, nfs::array::Reserve<nfs::array::Reserve_6745f0>);
NFS_BIND_CODE(0x00674660, nfs::array::Reserve<nfs::array::Reserve_674660>);
NFS_DIAGNOSTIC_CODE(0x00674660, nfs::array::Reserve<nfs::array::Reserve_674660>);
NFS_BIND_CODE(0x006746d0, nfs::array::Reserve<nfs::array::Reserve_6746d0>);
NFS_DIAGNOSTIC_CODE(0x006746d0, nfs::array::Reserve<nfs::array::Reserve_6746d0>);
NFS_BIND_CODE(0x00674740, nfs::array::Reserve<nfs::array::Reserve_674740>);
NFS_DIAGNOSTIC_CODE(0x00674740, nfs::array::Reserve<nfs::array::Reserve_674740>);
NFS_BIND_CODE(0x006747b0, nfs::array::Reserve<nfs::array::Reserve_6747b0>);
NFS_DIAGNOSTIC_CODE(0x006747b0, nfs::array::Reserve<nfs::array::Reserve_6747b0>);
NFS_BIND_CODE(0x00674820, nfs::array::Reserve<nfs::array::Reserve_674820>);
NFS_DIAGNOSTIC_CODE(0x00674820, nfs::array::Reserve<nfs::array::Reserve_674820>);
NFS_BIND_CODE(0x00674890, nfs::array::Reserve<nfs::array::Reserve_674890>);
NFS_DIAGNOSTIC_CODE(0x00674890, nfs::array::Reserve<nfs::array::Reserve_674890>);
NFS_BIND_CODE(0x00674900, nfs::array::Reserve<nfs::array::Reserve_674900>);
NFS_DIAGNOSTIC_CODE(0x00674900, nfs::array::Reserve<nfs::array::Reserve_674900>);
NFS_BIND_CODE(0x00674970, nfs::array::Reserve<nfs::array::Reserve_674970>);
NFS_DIAGNOSTIC_CODE(0x00674970, nfs::array::Reserve<nfs::array::Reserve_674970>);
NFS_BIND_CODE(0x00674d90, nfs::array::Reserve<nfs::array::Reserve_674d90>);
NFS_DIAGNOSTIC_CODE(0x00674d90, nfs::array::Reserve<nfs::array::Reserve_674d90>);
NFS_BIND_CODE(0x0074cb50, nfs::array::Reserve<nfs::array::Reserve_74cb50>);
NFS_DIAGNOSTIC_CODE(0x0074cb50, nfs::array::Reserve<nfs::array::Reserve_74cb50>);
NFS_BIND_CODE(0x00771480, nfs::array::Reserve<nfs::array::Reserve_771480>);
NFS_DIAGNOSTIC_CODE(0x00771480, nfs::array::Reserve<nfs::array::Reserve_771480>);
NFS_BIND_CODE(0x0046f950, nfs::array::Add<nfs::array::Add_46f950>);
NFS_DIAGNOSTIC_CODE(0x0046f950, nfs::array::Add<nfs::array::Add_46f950>);
NFS_BIND_CODE(0x0041b350, nfs::array::Add<nfs::array::Add_41b350>);
NFS_DIAGNOSTIC_CODE(0x0041b350, nfs::array::Add<nfs::array::Add_41b350>);
NFS_BIND_CODE(0x0041bbb0, nfs::array::Add<nfs::array::Add_41bbb0>);
NFS_DIAGNOSTIC_CODE(0x0041bbb0, nfs::array::Add<nfs::array::Add_41bbb0>);
NFS_BIND_CODE(0x0041d710, nfs::array::Add<nfs::array::Add_41d710>);
NFS_DIAGNOSTIC_CODE(0x0041d710, nfs::array::Add<nfs::array::Add_41d710>);
NFS_BIND_CODE(0x0041d750, nfs::array::Add<nfs::array::Add_41d750>);
NFS_DIAGNOSTIC_CODE(0x0041d750, nfs::array::Add<nfs::array::Add_41d750>);
NFS_BIND_CODE(0x0041d790, nfs::array::Add<nfs::array::Add_41d790>);
NFS_DIAGNOSTIC_CODE(0x0041d790, nfs::array::Add<nfs::array::Add_41d790>);
NFS_BIND_CODE(0x00478f60, nfs::array::Add<nfs::array::Add_478f60>);
NFS_DIAGNOSTIC_CODE(0x00478f60, nfs::array::Add<nfs::array::Add_478f60>);
NFS_BIND_CODE(0x00479260, nfs::array::Add<nfs::array::Add_479260>);
NFS_DIAGNOSTIC_CODE(0x00479260, nfs::array::Add<nfs::array::Add_479260>);
NFS_BIND_CODE(0x004c0540, nfs::array::Add<nfs::array::Add_4c0540>);
NFS_DIAGNOSTIC_CODE(0x004c0540, nfs::array::Add<nfs::array::Add_4c0540>);
NFS_BIND_CODE(0x004c05c0, nfs::array::Add<nfs::array::Add_4c05c0>);
NFS_DIAGNOSTIC_CODE(0x004c05c0, nfs::array::Add<nfs::array::Add_4c05c0>);
NFS_BIND_CODE(0x004c06a0, nfs::array::Add<nfs::array::Add_4c06a0>);
NFS_DIAGNOSTIC_CODE(0x004c06a0, nfs::array::Add<nfs::array::Add_4c06a0>);
NFS_BIND_CODE(0x004c0720, nfs::array::Add<nfs::array::Add_4c0720>);
NFS_DIAGNOSTIC_CODE(0x004c0720, nfs::array::Add<nfs::array::Add_4c0720>);
NFS_BIND_CODE(0x004c0890, nfs::array::Add<nfs::array::Add_4c0890>);
NFS_DIAGNOSTIC_CODE(0x004c0890, nfs::array::Add<nfs::array::Add_4c0890>);
NFS_BIND_CODE(0x004eaf30, nfs::array::Add<nfs::array::Add_4eaf30>);
NFS_DIAGNOSTIC_CODE(0x004eaf30, nfs::array::Add<nfs::array::Add_4eaf30>);
NFS_BIND_CODE(0x0058b8c0, nfs::array::Add<nfs::array::Add_58b8c0>);
NFS_DIAGNOSTIC_CODE(0x0058b8c0, nfs::array::Add<nfs::array::Add_58b8c0>);
NFS_BIND_CODE(0x006352f0, nfs::array::Add<nfs::array::Add_6352f0>);
NFS_DIAGNOSTIC_CODE(0x006352f0, nfs::array::Add<nfs::array::Add_6352f0>);
NFS_BIND_CODE(0x00674f90, nfs::array::Add<nfs::array::Add_674f90>);
NFS_DIAGNOSTIC_CODE(0x00674f90, nfs::array::Add<nfs::array::Add_674f90>);
NFS_BIND_CODE(0x00675010, nfs::array::Add<nfs::array::Add_675010>);
NFS_DIAGNOSTIC_CODE(0x00675010, nfs::array::Add<nfs::array::Add_675010>);
NFS_BIND_CODE(0x00675090, nfs::array::Add<nfs::array::Add_675090>);
NFS_DIAGNOSTIC_CODE(0x00675090, nfs::array::Add<nfs::array::Add_675090>);
NFS_BIND_CODE(0x00675150, nfs::array::Add<nfs::array::Add_675150>);
NFS_DIAGNOSTIC_CODE(0x00675150, nfs::array::Add<nfs::array::Add_675150>);
NFS_BIND_CODE(0x006751d0, nfs::array::Add<nfs::array::Add_6751d0>);
NFS_DIAGNOSTIC_CODE(0x006751d0, nfs::array::Add<nfs::array::Add_6751d0>);
NFS_BIND_CODE(0x00675250, nfs::array::Add<nfs::array::Add_675250>);
NFS_DIAGNOSTIC_CODE(0x00675250, nfs::array::Add<nfs::array::Add_675250>);
NFS_BIND_CODE(0x00675390, nfs::array::Add<nfs::array::Add_675390>);
NFS_DIAGNOSTIC_CODE(0x00675390, nfs::array::Add<nfs::array::Add_675390>);
NFS_BIND_CODE(0x00675410, nfs::array::Add<nfs::array::Add_675410>);
NFS_DIAGNOSTIC_CODE(0x00675410, nfs::array::Add<nfs::array::Add_675410>);
NFS_BIND_CODE(0x00675490, nfs::array::Add<nfs::array::Add_675490>);
NFS_DIAGNOSTIC_CODE(0x00675490, nfs::array::Add<nfs::array::Add_675490>);
NFS_BIND_CODE(0x006757e0, nfs::array::Add<nfs::array::Add_6757e0>);
NFS_DIAGNOSTIC_CODE(0x006757e0, nfs::array::Add<nfs::array::Add_6757e0>);
NFS_BIND_CODE(0x0074cca0, nfs::array::Add<nfs::array::Add_74cca0>);
NFS_DIAGNOSTIC_CODE(0x0074cca0, nfs::array::Add<nfs::array::Add_74cca0>);
NFS_BIND_CODE(0x00771840, nfs::array::Add<nfs::array::Add_771840>);
NFS_DIAGNOSTIC_CODE(0x00771840, nfs::array::Add<nfs::array::Add_771840>);
NFS_BIND_CODE(0x00483ee0, nfs::array::Construct<nfs::array::Ctor_483ee0>);
NFS_DIAGNOSTIC_CODE(0x00483ee0, nfs::array::Construct<nfs::array::Ctor_483ee0>);
NFS_BIND_CODE(0x00483f30, nfs::array::Construct<nfs::array::Ctor_483f30>);
NFS_DIAGNOSTIC_CODE(0x00483f30, nfs::array::Construct<nfs::array::Ctor_483f30>);
NFS_BIND_CODE(0x004cb630, nfs::array::Construct<nfs::array::Ctor_4cb630>);
NFS_DIAGNOSTIC_CODE(0x004cb630, nfs::array::Construct<nfs::array::Ctor_4cb630>);
NFS_BIND_CODE(0x004cb680, nfs::array::Construct<nfs::array::Ctor_4cb680>);
NFS_DIAGNOSTIC_CODE(0x004cb680, nfs::array::Construct<nfs::array::Ctor_4cb680>);
NFS_BIND_CODE(0x004cb810, nfs::array::Construct<nfs::array::Ctor_4cb810>);
NFS_DIAGNOSTIC_CODE(0x004cb810, nfs::array::Construct<nfs::array::Ctor_4cb810>);
NFS_BIND_CODE(0x004cb900, nfs::array::Construct<nfs::array::Ctor_4cb900>);
NFS_DIAGNOSTIC_CODE(0x004cb900, nfs::array::Construct<nfs::array::Ctor_4cb900>);
NFS_BIND_CODE(0x004f5020, nfs::array::Construct<nfs::array::Ctor_4f5020>);
NFS_DIAGNOSTIC_CODE(0x004f5020, nfs::array::Construct<nfs::array::Ctor_4f5020>);
NFS_BIND_CODE(0x006445e0, nfs::array::Construct<nfs::array::Ctor_6445e0>);
NFS_DIAGNOSTIC_CODE(0x006445e0, nfs::array::Construct<nfs::array::Ctor_6445e0>);
NFS_BIND_CODE(0x00644630, nfs::array::Construct<nfs::array::Ctor_644630>);
NFS_DIAGNOSTIC_CODE(0x00644630, nfs::array::Construct<nfs::array::Ctor_644630>);
NFS_BIND_CODE(0x0067f9b0, nfs::array::Construct<nfs::array::Ctor_67f9b0>);
NFS_DIAGNOSTIC_CODE(0x0067f9b0, nfs::array::Construct<nfs::array::Ctor_67f9b0>);
NFS_BIND_CODE(0x0067fa00, nfs::array::Construct<nfs::array::Ctor_67fa00>);
NFS_DIAGNOSTIC_CODE(0x0067fa00, nfs::array::Construct<nfs::array::Ctor_67fa00>);
NFS_BIND_CODE(0x0067fa50, nfs::array::Construct<nfs::array::Ctor_67fa50>);
NFS_DIAGNOSTIC_CODE(0x0067fa50, nfs::array::Construct<nfs::array::Ctor_67fa50>);
NFS_BIND_CODE(0x0067faa0, nfs::array::Construct<nfs::array::Ctor_67faa0>);
NFS_DIAGNOSTIC_CODE(0x0067faa0, nfs::array::Construct<nfs::array::Ctor_67faa0>);
NFS_BIND_CODE(0x0067faf0, nfs::array::Construct<nfs::array::Ctor_67faf0>);
NFS_DIAGNOSTIC_CODE(0x0067faf0, nfs::array::Construct<nfs::array::Ctor_67faf0>);
NFS_BIND_CODE(0x0067fb40, nfs::array::Construct<nfs::array::Ctor_67fb40>);
NFS_DIAGNOSTIC_CODE(0x0067fb40, nfs::array::Construct<nfs::array::Ctor_67fb40>);
NFS_BIND_CODE(0x0067fb90, nfs::array::Construct<nfs::array::Ctor_67fb90>);
NFS_DIAGNOSTIC_CODE(0x0067fb90, nfs::array::Construct<nfs::array::Ctor_67fb90>);
NFS_BIND_CODE(0x0067fbe0, nfs::array::Construct<nfs::array::Ctor_67fbe0>);
NFS_DIAGNOSTIC_CODE(0x0067fbe0, nfs::array::Construct<nfs::array::Ctor_67fbe0>);
NFS_BIND_CODE(0x0067fc30, nfs::array::Construct<nfs::array::Ctor_67fc30>);
NFS_DIAGNOSTIC_CODE(0x0067fc30, nfs::array::Construct<nfs::array::Ctor_67fc30>);
NFS_BIND_CODE(0x0067fc80, nfs::array::Construct<nfs::array::Ctor_67fc80>);
NFS_DIAGNOSTIC_CODE(0x0067fc80, nfs::array::Construct<nfs::array::Ctor_67fc80>);
NFS_BIND_CODE(0x0067fcd0, nfs::array::Construct<nfs::array::Ctor_67fcd0>);
NFS_DIAGNOSTIC_CODE(0x0067fcd0, nfs::array::Construct<nfs::array::Ctor_67fcd0>);
NFS_BIND_CODE(0x0067fd20, nfs::array::Construct<nfs::array::Ctor_67fd20>);
NFS_DIAGNOSTIC_CODE(0x0067fd20, nfs::array::Construct<nfs::array::Ctor_67fd20>);
NFS_BIND_CODE(0x0067fd70, nfs::array::Construct<nfs::array::Ctor_67fd70>);
NFS_DIAGNOSTIC_CODE(0x0067fd70, nfs::array::Construct<nfs::array::Ctor_67fd70>);
NFS_BIND_CODE(0x0067fdc0, nfs::array::Construct<nfs::array::Ctor_67fdc0>);
NFS_DIAGNOSTIC_CODE(0x0067fdc0, nfs::array::Construct<nfs::array::Ctor_67fdc0>);
NFS_BIND_CODE(0x0067fe10, nfs::array::Construct<nfs::array::Ctor_67fe10>);
NFS_DIAGNOSTIC_CODE(0x0067fe10, nfs::array::Construct<nfs::array::Ctor_67fe10>);
NFS_BIND_CODE(0x0067fe60, nfs::array::Construct<nfs::array::Ctor_67fe60>);
NFS_DIAGNOSTIC_CODE(0x0067fe60, nfs::array::Construct<nfs::array::Ctor_67fe60>);
NFS_BIND_CODE(0x0067feb0, nfs::array::Construct<nfs::array::Ctor_67feb0>);
NFS_DIAGNOSTIC_CODE(0x0067feb0, nfs::array::Construct<nfs::array::Ctor_67feb0>);
NFS_BIND_CODE(0x0067ff00, nfs::array::Construct<nfs::array::Ctor_67ff00>);
NFS_DIAGNOSTIC_CODE(0x0067ff00, nfs::array::Construct<nfs::array::Ctor_67ff00>);
NFS_BIND_CODE(0x006800c0, nfs::array::Construct<nfs::array::Ctor_6800c0>);
NFS_DIAGNOSTIC_CODE(0x006800c0, nfs::array::Construct<nfs::array::Ctor_6800c0>);
NFS_BIND_CODE(0x0075a970, nfs::array::Construct<nfs::array::Ctor_75a970>);
NFS_DIAGNOSTIC_CODE(0x0075a970, nfs::array::Construct<nfs::array::Ctor_75a970>);
NFS_BIND_CODE(0x0077ceb0, nfs::array::Construct<nfs::array::Ctor_77ceb0>);
NFS_DIAGNOSTIC_CODE(0x0077ceb0, nfs::array::Construct<nfs::array::Ctor_77ceb0>);
NFS_BIND_CODE(0x0046fb00, nfs::array::Register<nfs::array::Reg_46fb00>);
NFS_DIAGNOSTIC_CODE(0x0046fb00, nfs::array::Register<nfs::array::Reg_46fb00>);
NFS_BIND_CODE(0x00479070, nfs::array::Register<nfs::array::Reg_479070>);
NFS_DIAGNOSTIC_CODE(0x00479070, nfs::array::Register<nfs::array::Reg_479070>);
NFS_BIND_CODE(0x0047b980, nfs::array::Register<nfs::array::Reg_47b980>);
NFS_DIAGNOSTIC_CODE(0x0047b980, nfs::array::Register<nfs::array::Reg_47b980>);
NFS_BIND_CODE(0x004c0b30, nfs::array::Register<nfs::array::Reg_4c0b30>);
NFS_DIAGNOSTIC_CODE(0x004c0b30, nfs::array::Register<nfs::array::Reg_4c0b30>);
NFS_BIND_CODE(0x004c0c70, nfs::array::Register<nfs::array::Reg_4c0c70>);
NFS_DIAGNOSTIC_CODE(0x004c0c70, nfs::array::Register<nfs::array::Reg_4c0c70>);
NFS_BIND_CODE(0x004eaff0, nfs::array::Register<nfs::array::Reg_4eaff0>);
NFS_DIAGNOSTIC_CODE(0x004eaff0, nfs::array::Register<nfs::array::Reg_4eaff0>);
NFS_BIND_CODE(0x005947f0, nfs::array::Register<nfs::array::Reg_5947f0>);
NFS_DIAGNOSTIC_CODE(0x005947f0, nfs::array::Register<nfs::array::Reg_5947f0>);
NFS_BIND_CODE(0x00675e10, nfs::array::Register<nfs::array::Reg_675e10>);
NFS_DIAGNOSTIC_CODE(0x00675e10, nfs::array::Register<nfs::array::Reg_675e10>);
NFS_BIND_CODE(0x00675eb0, nfs::array::Register<nfs::array::Reg_675eb0>);
NFS_DIAGNOSTIC_CODE(0x00675eb0, nfs::array::Register<nfs::array::Reg_675eb0>);
NFS_BIND_CODE(0x00675ff0, nfs::array::Register<nfs::array::Reg_675ff0>);
NFS_DIAGNOSTIC_CODE(0x00675ff0, nfs::array::Register<nfs::array::Reg_675ff0>);
NFS_BIND_CODE(0x006b1190, nfs::array::Register<nfs::array::Reg_6b1190>);
NFS_DIAGNOSTIC_CODE(0x006b1190, nfs::array::Register<nfs::array::Reg_6b1190>);
NFS_BIND_CODE(0x006b1200, nfs::array::Register<nfs::array::Reg_6b1200>);
NFS_DIAGNOSTIC_CODE(0x006b1200, nfs::array::Register<nfs::array::Reg_6b1200>);
NFS_BIND_CODE(0x006b1270, nfs::array::Register<nfs::array::Reg_6b1270>);
NFS_DIAGNOSTIC_CODE(0x006b1270, nfs::array::Register<nfs::array::Reg_6b1270>);
NFS_BIND_CODE(0x006b12e0, nfs::array::Register<nfs::array::Reg_6b12e0>);
NFS_DIAGNOSTIC_CODE(0x006b12e0, nfs::array::Register<nfs::array::Reg_6b12e0>);
NFS_BIND_CODE(0x006b1350, nfs::array::Register<nfs::array::Reg_6b1350>);
NFS_DIAGNOSTIC_CODE(0x006b1350, nfs::array::Register<nfs::array::Reg_6b1350>);
NFS_BIND_CODE(0x0074cde0, nfs::array::Register<nfs::array::Reg_74cde0>);
NFS_DIAGNOSTIC_CODE(0x0074cde0, nfs::array::Register<nfs::array::Reg_74cde0>);
NFS_BIND_CODE(0x006a7ed0, nfs::array::Create<nfs::array::EffectsCar_Construct>);
NFS_DIAGNOSTIC_CODE(0x006a7ed0, nfs::array::Create<nfs::array::EffectsCar_Construct>);
NFS_BIND_CODE(0x006a87e0, nfs::array::Create<nfs::array::PInput_Construct>);
NFS_DIAGNOSTIC_CODE(0x006a87e0, nfs::array::Create<nfs::array::PInput_Construct>);
NFS_BIND_CODE(0x006b0630, nfs::array::Create<nfs::array::ResetCar_Construct>);
NFS_DIAGNOSTIC_CODE(0x006b0630, nfs::array::Create<nfs::array::ResetCar_Construct>);
NFS_BIND_CODE(0x006b0a50, nfs::array::Create<nfs::array::SpikeStrip_Construct>);
NFS_DIAGNOSTIC_CODE(0x006b0a50, nfs::array::Create<nfs::array::SpikeStrip_Construct>);
NFS_BIND_CODE(0x006b3e80, nfs::array::Create<nfs::array::EngineDragster_Construct>);
NFS_DIAGNOSTIC_CODE(0x006b3e80, nfs::array::Create<nfs::array::EngineDragster_Construct>);
NFS_BIND_CODE(0x006b6d30, nfs::array::Create<nfs::array::EngineRacer_Construct>);
NFS_DIAGNOSTIC_CODE(0x006b6d30, nfs::array::Create<nfs::array::EngineRacer_Construct>);
NFS_BIND_CODE(0x006b6da0, nfs::array::Create<nfs::array::EngineSpline_Construct>);
NFS_DIAGNOSTIC_CODE(0x006b6da0, nfs::array::Create<nfs::array::EngineSpline_Construct>);
NFS_BIND_CODE(0x006b6eb0, nfs::array::Create<nfs::array::EngineTraffic_Construct>);
NFS_DIAGNOSTIC_CODE(0x006b6eb0, nfs::array::Create<nfs::array::EngineTraffic_Construct>);
NFS_BIND_CODE(0x006bafe0, nfs::array::Create<nfs::array::DrawHeli_Construct>);
NFS_DIAGNOSTIC_CODE(0x006bafe0, nfs::array::Create<nfs::array::DrawHeli_Construct>);
NFS_BIND_CODE(0x0074d6a0, nfs::array::Create<nfs::array::SmackableRenderConn_Construct>);
NFS_DIAGNOSTIC_CODE(0x0074d6a0, nfs::array::Create<nfs::array::SmackableRenderConn_Construct>);
NFS_BIND_CODE(0x0074d710, nfs::array::Create<nfs::array::VehicleFragmentConn_Construct>);
NFS_DIAGNOSTIC_CODE(0x0074d710, nfs::array::Create<nfs::array::VehicleFragmentConn_Construct>);
NFS_BIND_CODE(0x00786a30, nfs::array::Create<nfs::array::New_786a30>);
NFS_DIAGNOSTIC_CODE(0x00786a30, nfs::array::Create<nfs::array::New_786a30>);

NFS_BIND_CODE(0x00884ce0, nfs::array::Initialise_884ce0);
NFS_DIAGNOSTIC_CODE(0x00884ce0, nfs::array::Initialise_884ce0);
NFS_BIND_CODE(0x00884e80, nfs::array::Initialise_884e80);
NFS_DIAGNOSTIC_CODE(0x00884e80, nfs::array::Initialise_884e80);
NFS_BIND_CODE(0x00885730, nfs::array::Initialise_885730);
NFS_DIAGNOSTIC_CODE(0x00885730, nfs::array::Initialise_885730);
NFS_BIND_CODE(0x00885750, nfs::array::Initialise_885750);
NFS_DIAGNOSTIC_CODE(0x00885750, nfs::array::Initialise_885750);
NFS_BIND_CODE(0x008857b0, nfs::array::Initialise_8857b0);
NFS_DIAGNOSTIC_CODE(0x008857b0, nfs::array::Initialise_8857b0);
NFS_BIND_CODE(0x00885810, nfs::array::Initialise_885810);
NFS_DIAGNOSTIC_CODE(0x00885810, nfs::array::Initialise_885810);
NFS_BIND_CODE(0x00885a10, nfs::array::Initialise_885a10);
NFS_DIAGNOSTIC_CODE(0x00885a10, nfs::array::Initialise_885a10);
NFS_BIND_CODE(0x00886960, nfs::array::Initialise_886960);
NFS_DIAGNOSTIC_CODE(0x00886960, nfs::array::Initialise_886960);
NFS_BIND_CODE(0x00886980, nfs::array::Initialise_886980);
NFS_DIAGNOSTIC_CODE(0x00886980, nfs::array::Initialise_886980);
NFS_BIND_CODE(0x00887070, nfs::array::Initialise_887070);
NFS_DIAGNOSTIC_CODE(0x00887070, nfs::array::Initialise_887070);
NFS_BIND_CODE(0x00887090, nfs::array::Initialise_887090);
NFS_DIAGNOSTIC_CODE(0x00887090, nfs::array::Initialise_887090);
NFS_BIND_CODE(0x008870d0, nfs::array::Initialise_8870d0);
NFS_DIAGNOSTIC_CODE(0x008870d0, nfs::array::Initialise_8870d0);
NFS_BIND_CODE(0x008870f0, nfs::array::Initialise_8870f0);
NFS_DIAGNOSTIC_CODE(0x008870f0, nfs::array::Initialise_8870f0);
NFS_BIND_CODE(0x00887110, nfs::array::Initialise_887110);
NFS_DIAGNOSTIC_CODE(0x00887110, nfs::array::Initialise_887110);
NFS_BIND_CODE(0x00887170, nfs::array::Initialise_887170);
NFS_DIAGNOSTIC_CODE(0x00887170, nfs::array::Initialise_887170);
NFS_BIND_CODE(0x00887190, nfs::array::Initialise_887190);
NFS_DIAGNOSTIC_CODE(0x00887190, nfs::array::Initialise_887190);
NFS_BIND_CODE(0x008871b0, nfs::array::Initialise_8871b0);
NFS_DIAGNOSTIC_CODE(0x008871b0, nfs::array::Initialise_8871b0);
NFS_BIND_CODE(0x008871d0, nfs::array::Initialise_8871d0);
NFS_DIAGNOSTIC_CODE(0x008871d0, nfs::array::Initialise_8871d0);
NFS_BIND_CODE(0x008871f0, nfs::array::Initialise_8871f0);
NFS_DIAGNOSTIC_CODE(0x008871f0, nfs::array::Initialise_8871f0);
NFS_BIND_CODE(0x00887210, nfs::array::Initialise_887210);
NFS_DIAGNOSTIC_CODE(0x00887210, nfs::array::Initialise_887210);
NFS_BIND_CODE(0x00887230, nfs::array::Initialise_887230);
NFS_DIAGNOSTIC_CODE(0x00887230, nfs::array::Initialise_887230);
NFS_BIND_CODE(0x00887250, nfs::array::Initialise_887250);
NFS_DIAGNOSTIC_CODE(0x00887250, nfs::array::Initialise_887250);
NFS_BIND_CODE(0x00887270, nfs::array::Initialise_887270);
NFS_DIAGNOSTIC_CODE(0x00887270, nfs::array::Initialise_887270);
NFS_BIND_CODE(0x00887290, nfs::array::Initialise_887290);
NFS_DIAGNOSTIC_CODE(0x00887290, nfs::array::Initialise_887290);
NFS_BIND_CODE(0x008872b0, nfs::array::Initialise_8872b0);
NFS_DIAGNOSTIC_CODE(0x008872b0, nfs::array::Initialise_8872b0);
NFS_BIND_CODE(0x008872d0, nfs::array::Initialise_8872d0);
NFS_DIAGNOSTIC_CODE(0x008872d0, nfs::array::Initialise_8872d0);
NFS_BIND_CODE(0x008872f0, nfs::array::Initialise_8872f0);
NFS_DIAGNOSTIC_CODE(0x008872f0, nfs::array::Initialise_8872f0);
NFS_BIND_CODE(0x00887870, nfs::array::Initialise_887870);
NFS_DIAGNOSTIC_CODE(0x00887870, nfs::array::Initialise_887870);
NFS_BIND_CODE(0x0088b7e0, nfs::array::Initialise_88b7e0);
NFS_DIAGNOSTIC_CODE(0x0088b7e0, nfs::array::Initialise_88b7e0);
NFS_BIND_CODE(0x0088d4a0, nfs::array::Initialise_88d4a0);
NFS_DIAGNOSTIC_CODE(0x0088d4a0, nfs::array::Initialise_88d4a0);

// Batch 19.
static_assert(__is_same(decltype(nfs::array::Create<nfs::array::AIVehicleHuman_Construct>), nfs::car::VehicleFactoryFn));

NFS_BIND_CODE(0x0043bbb0, nfs::array::Create<nfs::array::New_43bbb0>);
NFS_DIAGNOSTIC_CODE(0x0043bbb0, nfs::array::Create<nfs::array::New_43bbb0>);
NFS_BIND_CODE(0x0043d4e0, nfs::array::Create<nfs::array::AIGoalNone_Construct>);
NFS_DIAGNOSTIC_CODE(0x0043d4e0, nfs::array::Create<nfs::array::AIGoalNone_Construct>);
NFS_BIND_CODE(0x0043d540, nfs::array::Create<nfs::array::AIGoalTraffic_Construct>);
NFS_DIAGNOSTIC_CODE(0x0043d540, nfs::array::Create<nfs::array::AIGoalTraffic_Construct>);
NFS_BIND_CODE(0x0043d5a0, nfs::array::Create<nfs::array::New_43d5a0>);
NFS_DIAGNOSTIC_CODE(0x0043d5a0, nfs::array::Create<nfs::array::New_43d5a0>);
NFS_BIND_CODE(0x0043d600, nfs::array::Create<nfs::array::New_43d600>);
NFS_DIAGNOSTIC_CODE(0x0043d600, nfs::array::Create<nfs::array::New_43d600>);
NFS_BIND_CODE(0x0043d660, nfs::array::Create<nfs::array::New_43d660>);
NFS_DIAGNOSTIC_CODE(0x0043d660, nfs::array::Create<nfs::array::New_43d660>);
NFS_BIND_CODE(0x0043d6c0, nfs::array::Create<nfs::array::New_43d6c0>);
NFS_DIAGNOSTIC_CODE(0x0043d6c0, nfs::array::Create<nfs::array::New_43d6c0>);
NFS_BIND_CODE(0x0043d720, nfs::array::Create<nfs::array::New_43d720>);
NFS_DIAGNOSTIC_CODE(0x0043d720, nfs::array::Create<nfs::array::New_43d720>);
NFS_BIND_CODE(0x0043d780, nfs::array::Create<nfs::array::New_43d780>);
NFS_DIAGNOSTIC_CODE(0x0043d780, nfs::array::Create<nfs::array::New_43d780>);
NFS_BIND_CODE(0x0043d7e0, nfs::array::Create<nfs::array::New_43d7e0>);
NFS_DIAGNOSTIC_CODE(0x0043d7e0, nfs::array::Create<nfs::array::New_43d7e0>);
NFS_BIND_CODE(0x0043d840, nfs::array::Create<nfs::array::New_43d840>);
NFS_DIAGNOSTIC_CODE(0x0043d840, nfs::array::Create<nfs::array::New_43d840>);
NFS_BIND_CODE(0x0043d8a0, nfs::array::Create<nfs::array::New_43d8a0>);
NFS_DIAGNOSTIC_CODE(0x0043d8a0, nfs::array::Create<nfs::array::New_43d8a0>);
NFS_BIND_CODE(0x0043d900, nfs::array::Create<nfs::array::New_43d900>);
NFS_DIAGNOSTIC_CODE(0x0043d900, nfs::array::Create<nfs::array::New_43d900>);
NFS_BIND_CODE(0x0043d960, nfs::array::Create<nfs::array::New_43d960>);
NFS_DIAGNOSTIC_CODE(0x0043d960, nfs::array::Create<nfs::array::New_43d960>);
NFS_BIND_CODE(0x0043f040, nfs::array::Create<nfs::array::AIVehicleHuman_Construct>);
NFS_DIAGNOSTIC_CODE(0x0043f040, nfs::array::Create<nfs::array::AIVehicleHuman_Construct>);
