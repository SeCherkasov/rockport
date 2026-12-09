#include "game/audio/controllers/object_position_sound_controller.h"
#include "game/audio/controllers/engine_sound_controller.h"
#include "game/audio/controllers/pathfinder_sound_controller.h"
#include "game/audio/vehicle/accel_transition_controller.h"
#include "game/audio/controllers/tunnel_sound_controller.h"
#include "game/audio/vehicle/shift_sound_controller.h"
#include "game/audio/vehicle/wheel_sound_controller.h"
#include "game/audio/vehicle/hybrid_motor_controller.h"
#include "game/audio/controllers/ai_physics_sound_controller.h"
#include "core/hook.h"
#include "core/original_data/location.h"
#include "game/audio/legacy/audiomem.h"
#include "game/memory/allocation/heap.h"
#include "game/audio/original_data/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::audio {
void* NFS_THISCALL Construct_4b9bb0(void* self);
void* NFS_THISCALL MakeListener(void* self);
}  // namespace nfs::audio



// Fourteen more audio factories, and the fourth variation on the shape that
// factories.cpp describes: the allocation is inlined.
//
// The other fifty-one call AudioAlloc. These fourteen have its body written
// out inside them — the pool is asked whether it could serve the request, the
// index goes into the low nibble of the flags if it could, and the pool is
// dumped and the request sent to the general heap if it could not. The result
// is the same allocation; MSVC simply had the definition to hand in these
// translation units and did not have it in the others.
//
// One thing every one of the fourteen does is dropped here. Before it allocates
// anything each reads a different global out of .data and stores it into the
// slot its own argument arrived in. The argument is dead by then — it has been
// read into a register and tested — and nothing reads the slot back, in this
// function or in the exception funclet, so the load and the store are together
// a no-op. What the fourteen globals are is not settled by this: they are the
// only thing besides the size and the constructor that tells the fourteen
// apart, and they are named in the comment on each traits type below.
//
// The exception frames are not reproduced, for the reason factories.cpp gives.

namespace nfs::audio {
// Remaining legacy constructors defined in momentleaves.cpp.
}  // namespace nfs::audio

namespace nfs::audio {
namespace {

using CtorFn = void* NFS_THISCALL(void* self);

// The flags the block is asked for under. 0x1000 is the plain request; the
// pool's own index goes in the low nibble when the pool can serve it, and
// memory::kHeapFromBottom is added when the caller asked for the other end.
constexpr unsigned kBlockFlags = 0x1000;

}  // namespace

// 0x004BB990, 0x168 bytes; the dropped global is 0x008EE6CC
struct P_4bb990 {
    static constexpr unsigned kSize = 0x168u;
    static void* Construct(void* object) {
        return static_cast<::nfs::audio::ShiftSoundController*>(object)->Construct();
    }
};
// 0x004BCB80, 0x98 bytes; the dropped global is 0x008EE708
struct P_4bcb80 {
    static constexpr unsigned kSize = 0x98u;
    static void* Construct(void* object) {
        return static_cast<::nfs::audio::AccelTransitionController*>(object)->Construct();
    }
};
// 0x004BD010, 0xd8 bytes; the dropped global is 0x008EE718
struct P_4bd010 {
    static constexpr unsigned kSize = 0xd8u;
    static void* Construct(void* object) {
        return static_cast<HybridMotorController*>(object)->Construct();
    }
};
// 0x004BE350, 0xe0 bytes; the dropped global is 0x008EE758
struct P_4be350 {
    static constexpr unsigned kSize = 0xe0u;
    static void* Construct(void* object) {
        return static_cast<TunnelSoundController*>(object)->Construct();
    }
};
// 0x004BF4F0, 0x40 bytes; the dropped global is 0x008EE7DC
struct P_4bf4f0 {
    static constexpr unsigned kSize = 0x40u;
    static void* Construct(void* object) {
        return static_cast<PathfinderSoundController*>(object)->Construct();
    }
};
// 0x004BF7B0, 0x5c bytes; the dropped global is 0x008EEA8C
struct P_4bf7b0 {
    static constexpr unsigned kSize = 0x5cu;
    static void* Construct(void* object) {
        return CodeAt<CtorFn>(0x00004bf730)(object);
    }
};
// 0x004C3830, 0x130 bytes; the dropped global is 0x008EE5FC
struct P_4c3830 {
    static constexpr unsigned kSize = 0x130u;
    static void* Construct(void* object) {
        return ::nfs::Named<CtorFn>(&::nfs::audio::Construct_4b9bb0)(object);
    }
};
// 0x004C4A70, 0x100 bytes; the dropped global is 0x008EE69C
struct P_4c4a70 {
    static constexpr unsigned kSize = 0x100u;
    static void* Construct(void* object) {
        return static_cast<WheelSoundController*>(object)->Construct();
    }
};
// 0x004C5EB0, 0x5c bytes; the dropped global is 0x008EE7A4
struct P_4c5eb0 {
    static constexpr unsigned kSize = 0x5cu;
    static void* Construct(void* object) {
        return CodeAt<CtorFn>(0x00004c5db0)(object);
    }
};
// 0x004C5FC0, 0x5c bytes; the dropped global is 0x008EE7B4
struct P_4c5fc0 {
    static constexpr unsigned kSize = 0x5cu;
    static void* Construct(void* object) {
        return CodeAt<CtorFn>(0x00004c5e30)(object);
    }
};
// 0x004C6140, 0x5c bytes; the dropped global is 0x008EE794
struct P_4c6140 {
    static constexpr unsigned kSize = 0x5cu;
    static void* Construct(void* object) {
        return ::nfs::audio::ConstructObjectPosition_4bf270(object);
    }
};
// 0x004C7FA0, 0x1e0 bytes; the dropped global is 0x008EE6EC
struct P_4c7fa0 {
    static constexpr unsigned kSize = 0x1e0u;
    static void* Construct(void* object) {
        return static_cast<EngineSoundController*>(object)->Construct();
    }
};
// 0x004C8A20, 0x28c bytes; the dropped global is 0x008EE738
struct P_4c8a20 {
    static constexpr unsigned kSize = 0x28cu;
    static void* Construct(void* object) {
        return static_cast<AIPhysicsSoundController*>(object)->Construct();
    }
};
// 0x004C8E70, 0x5c bytes; the dropped global is 0x008EE7C4
struct P_4c8e70 {
    static constexpr unsigned kSize = 0x5cu;
    static void* Construct(void* object) {
        return CodeAt<CtorFn>(0x00004c60d0)(object);
    }
};

template <class T>
void* PoolCreate(unsigned from_bottom) {
    const unsigned flags = static_cast<unsigned>(*kPoolFlags);
    const unsigned end = from_bottom != 0 ? memory::kHeapFromBottom : 0u;

    void* object;
    if (static_cast<int>(memory::HeapLargestFreeBlock(flags)) <
        static_cast<int>(T::kSize)) {
        memory::HeapDumpPool(static_cast<int>(flags), 0, 0x7fffffff);
        object = memory::HeapAlloc(T::kSize, kBlockFlags | end);
    } else {
        object =
            memory::HeapAlloc(T::kSize, (flags & 0xf) + (kBlockFlags | end));
    }

    if (object == nullptr) {
        return nullptr;
    }
    return T::Construct(object);
}


// Five more of the same shape, and the one thing that separates them from the
// fourteen above: after the constructor has run they overwrite the object's
// first word with an address out of .rdata, and only then hand the object
// back. What that address is, is not settled here -- for 0x008974AC the
// analysis reads a vtable of fourteen slots, and the other four sit in the same
// stretch of .rdata a few dozen bytes apart, so the likeliest reading is that
// the constructor leaves a base vtable behind and the factory finishes the
// derived object. The store is transcribed as it stands either way.
//
// They keep the dropped global too, and drop it for the same reason.
template <class T>
void* PoolCreateThenTag(unsigned from_bottom) {
    void* const object = PoolCreate<T>(from_bottom);
    if (object == nullptr) {
        return nullptr;
    }
    *static_cast<unsigned*>(object) = T::kFirstWord.Address();
    return object;
}

// 0x004B9D10, 0x48 bytes; the dropped global is 0x008EE62C
struct P_4b9d10 {
    static constexpr unsigned kSize = 0x48u;
    static constexpr auto kFirstWord = NFS_COPY_LOCATION(rdata_00896A14, 0x1c);
    static void* Construct(void* object) {
        return ::nfs::Named<CtorFn>(&::nfs::audio::MakeListener)(object);
    }
};
// 0x004BC280, 0x168 bytes; the dropped global is 0x008EE6DC
struct P_4bc280 {
    static constexpr unsigned kSize = 0x168u;
    static constexpr auto kFirstWord = NFS_COPY_LOCATION(rdata_00896B5C, 0x34);
    static void* Construct(void* object) {
        return static_cast<::nfs::audio::ShiftSoundController*>(object)->Construct();
    }
};
// 0x004C3B20, 0x130 bytes; the dropped global is 0x008EE60C
struct P_4c3b20 {
    static constexpr unsigned kSize = 0x130u;
    static constexpr auto kFirstWord = NFS_COPY_LOCATION(rdata_00896FA8, 0x50);
    static void* Construct(void* object) {
        return ::nfs::Named<CtorFn>(&::nfs::audio::Construct_4b9bb0)(object);
    }
};
// 0x004C3C90, 0x130 bytes; the dropped global is 0x008EE61C. The same size and
// the same constructor as the one above it -- only the first word differs.
struct P_4c3c90 {
    static constexpr unsigned kSize = 0x130u;
    static constexpr auto kFirstWord = NFS_COPY_LOCATION(rdata_00896FA8, 0xa0);
    static void* Construct(void* object) {
        return ::nfs::Named<CtorFn>(&::nfs::audio::Construct_4b9bb0)(object);
    }
};
// 0x004C8CD0, 0x28c bytes; the dropped global is 0x008EE748
struct P_4c8cd0 {
    static constexpr unsigned kSize = 0x28cu;
    static constexpr auto kFirstWord = NFS_COPY_LOCATION(rdata_008974AC);
    static void* Construct(void* object) {
        return static_cast<AIPhysicsSoundController*>(object)->Construct();
    }
};

}  // namespace nfs::audio

NFS_BIND_CODE(0x004b9d10, nfs::audio::PoolCreateThenTag<nfs::audio::P_4b9d10>);
NFS_DIAGNOSTIC_CODE(0x004b9d10, nfs::audio::PoolCreateThenTag<nfs::audio::P_4b9d10>);
NFS_BIND_CODE(0x004bb990, nfs::audio::PoolCreate<nfs::audio::P_4bb990>);
NFS_DIAGNOSTIC_CODE(0x004bb990, nfs::audio::PoolCreate<nfs::audio::P_4bb990>);
NFS_BIND_CODE(0x004bc280, nfs::audio::PoolCreateThenTag<nfs::audio::P_4bc280>);
NFS_DIAGNOSTIC_CODE(0x004bc280, nfs::audio::PoolCreateThenTag<nfs::audio::P_4bc280>);
NFS_BIND_CODE(0x004bcb80, nfs::audio::PoolCreate<nfs::audio::P_4bcb80>);
NFS_DIAGNOSTIC_CODE(0x004bcb80, nfs::audio::PoolCreate<nfs::audio::P_4bcb80>);
NFS_BIND_CODE(0x004bd010, nfs::audio::PoolCreate<nfs::audio::P_4bd010>);
NFS_DIAGNOSTIC_CODE(0x004bd010, nfs::audio::PoolCreate<nfs::audio::P_4bd010>);
NFS_BIND_CODE(0x004be350, nfs::audio::PoolCreate<nfs::audio::P_4be350>);
NFS_DIAGNOSTIC_CODE(0x004be350, nfs::audio::PoolCreate<nfs::audio::P_4be350>);
NFS_BIND_CODE(0x004bf4f0, nfs::audio::PoolCreate<nfs::audio::P_4bf4f0>);
NFS_DIAGNOSTIC_CODE(0x004bf4f0, nfs::audio::PoolCreate<nfs::audio::P_4bf4f0>);
NFS_BIND_CODE(0x004bf7b0, nfs::audio::PoolCreate<nfs::audio::P_4bf7b0>);
NFS_DIAGNOSTIC_CODE(0x004bf7b0, nfs::audio::PoolCreate<nfs::audio::P_4bf7b0>);
NFS_BIND_CODE(0x004c3830, nfs::audio::PoolCreate<nfs::audio::P_4c3830>);
NFS_DIAGNOSTIC_CODE(0x004c3830, nfs::audio::PoolCreate<nfs::audio::P_4c3830>);
NFS_BIND_CODE(0x004c3b20, nfs::audio::PoolCreateThenTag<nfs::audio::P_4c3b20>);
NFS_DIAGNOSTIC_CODE(0x004c3b20, nfs::audio::PoolCreateThenTag<nfs::audio::P_4c3b20>);
NFS_BIND_CODE(0x004c3c90, nfs::audio::PoolCreateThenTag<nfs::audio::P_4c3c90>);
NFS_DIAGNOSTIC_CODE(0x004c3c90, nfs::audio::PoolCreateThenTag<nfs::audio::P_4c3c90>);
NFS_BIND_CODE(0x004c4a70, nfs::audio::PoolCreate<nfs::audio::P_4c4a70>);
NFS_DIAGNOSTIC_CODE(0x004c4a70, nfs::audio::PoolCreate<nfs::audio::P_4c4a70>);
NFS_BIND_CODE(0x004c5eb0, nfs::audio::PoolCreate<nfs::audio::P_4c5eb0>);
NFS_DIAGNOSTIC_CODE(0x004c5eb0, nfs::audio::PoolCreate<nfs::audio::P_4c5eb0>);
NFS_BIND_CODE(0x004c5fc0, nfs::audio::PoolCreate<nfs::audio::P_4c5fc0>);
NFS_DIAGNOSTIC_CODE(0x004c5fc0, nfs::audio::PoolCreate<nfs::audio::P_4c5fc0>);
NFS_BIND_CODE(0x004c6140, nfs::audio::PoolCreate<nfs::audio::P_4c6140>);
NFS_DIAGNOSTIC_CODE(0x004c6140, nfs::audio::PoolCreate<nfs::audio::P_4c6140>);
NFS_BIND_CODE(0x004c7fa0, nfs::audio::PoolCreate<nfs::audio::P_4c7fa0>);
NFS_DIAGNOSTIC_CODE(0x004c7fa0, nfs::audio::PoolCreate<nfs::audio::P_4c7fa0>);
NFS_BIND_CODE(0x004c8a20, nfs::audio::PoolCreate<nfs::audio::P_4c8a20>);
NFS_DIAGNOSTIC_CODE(0x004c8a20, nfs::audio::PoolCreate<nfs::audio::P_4c8a20>);
NFS_BIND_CODE(0x004c8cd0, nfs::audio::PoolCreateThenTag<nfs::audio::P_4c8cd0>);
NFS_DIAGNOSTIC_CODE(0x004c8cd0, nfs::audio::PoolCreateThenTag<nfs::audio::P_4c8cd0>);
NFS_BIND_CODE(0x004c8e70, nfs::audio::PoolCreate<nfs::audio::P_4c8e70>);
NFS_DIAGNOSTIC_CODE(0x004c8e70, nfs::audio::PoolCreate<nfs::audio::P_4c8e70>);
