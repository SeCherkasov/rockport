#include "game/audio/state/sound_dispatch_tables.h"
#include "game/audio/effects/sfxobj_woosh.h"
#include "game/audio/effects/sfxobj_speech.h"
#include "game/audio/music/pursuit_music_construction.h"
#include "game/audio/controllers/object_position_sound_controller.h"
#include "game/audio/vehicle/road_noise_sound.h"
#include "game/audio/vehicle/gearbox_sound.h"
#include "game/audio/streams/sfxobj_momentstrm.h"
#include "core/hook.h"
#include "game/audio/legacy/audiomem.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::audio {
void* NFS_THISCALL Construct_4f5360(void* self);
void* NFS_THISCALL Construct_4f7600(void* self);

}  // namespace nfs::audio



// The audio subsystem's factories: fifty-one functions that each take one
// object out of the audio pool and construct it.
//
// They come in one shape with three variations, and the shape is the same
// every time: take `size` bytes under a label, give up if there is nothing to
// be had, construct what came back, return it. The argument every one of them
// takes is the end of the pool to allocate from — it is passed straight
// through to AudioAlloc as its third argument, normalised to 0 or 1 on the way.
//
// The three variations are what the constructor step looks like.
//
//   * a call to a constructor that is still the original's;
//   * the same, followed by a vtable store the caller does rather than the
//     constructor — those are the classes whose constructor belongs to a base;
//   * no call at all, because the constructor was inlined: a run of stores
//     that clear the fields and put the vtable in place.
//
// Twenty of them are wrapped in an SEH frame in the original, whose only job
// is to give the block back if the constructor throws. It is not reproduced,
// for the reason recorded in attrib/load.cpp: this module is built without
// unwinding, and the allocator hits an int3 rather than throwing. What the
// frame does on the ordinary path is nothing, and the ordinary path is the
// only one the retail build has.
//
// The labels are worth more than the code. Each factory reads its label out of
// a `const char*` slot in .data rather than pushing a literal, and the wrapper
// never reads it — but the fifty-one names spell out what the audio subsystem
// is made of, and they are quoted in the comments below.

namespace nfs::straight {
// frontend/straight.cpp; by name, or the call lands back on our own hook.
void* NFS_THISCALL Construct_4f6210(void* self);
void* NFS_THISCALL Construct_4f6a90(void* self);
}  // namespace nfs::straight

namespace nfs::sweep14 {
// audio/switch.cpp; by name, or the call lands back on our own hook.
void* NFS_THISCALL Construct_4e5540(void* self);
}  // namespace nfs::sweep14

namespace nfs::sweep26 {
// audio/constructscale.cpp; by name, or the call lands back on our own hook.
void* NFS_THISCALL Construct_4f6c30(void* self);
void* NFS_THISCALL Construct_4f71b0(void* self);
}  // namespace nfs::sweep26

namespace nfs::audio {
namespace {

using CtorFn = void* NFS_THISCALL(void*);

// The label slots are written once at startup and never again; the pointer in
// the image is already the right one.
inline const char* Label(unsigned slot) {
    return *reinterpret_cast<const char* const*>(slot);
}

// The allocation half all fifty-one share. Anything nonzero means the bottom
// of the pool: the original tests the argument and pushes a literal 1, so a
// caller passing 2 gets the same block as one passing 1.
inline void* Take(unsigned size, unsigned label, unsigned from_bottom) {
    return Alloc(size, Label(label), from_bottom != 0 ? 1u : 0u);
}

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

// Two dwords at 0x009142D8 and 0x009142DC are cleared by twelve of the
// factories below, and they are not part of any object: they are globals that
// the inlined constructor of that one class happens to reset. Something else
// reads 0x009142D8 as a float (0x004B5040 multiplies by it), so the reset is
// not dead — it is a side effect of building a sound object, in the original.
template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// 0x004D97A0  "SFXCTL_3DRearPos", 112 bytes
void* New_4d97a0(unsigned from_bottom) {
    void* const object = Take(0x70, NFS_AT_INT(data_008EFA18), from_bottom);
    if (object == nullptr) {
        return nullptr;
    }
    CodeAt<CtorFn>(0x004c60d0)(object);
    At<unsigned>(object, 0) = NFS_AT_INT(rdata_008985D0);  // vtable
    return object;
}

// 0x004DB1C0  "SFXCTL_3DLeftWindPos", 92 bytes
void* New_4db1c0(unsigned from_bottom) {
    void* const object = Take(0x5c, NFS_AT_INT(data_008EFAA0), from_bottom);
    if (object == nullptr) {
        return nullptr;
    }
    ::nfs::audio::ConstructObjectPosition_4bf270(object);
    At<unsigned>(object, 0) = NFS_AT_INT(rdata_008984F8);  // vtable
    return object;
}

// 0x004DB280  "SFXCTL_3DRightWindPos", 92 bytes
void* New_4db280(unsigned from_bottom) {
    void* const object = Take(0x5c, NFS_AT_INT(data_008EFAB0), from_bottom);
    if (object == nullptr) {
        return nullptr;
    }
    ::nfs::audio::ConstructObjectPosition_4bf270(object);
    At<unsigned>(object, 0) = NFS_AT_INT(rdata_008984B0);  // vtable
    return object;
}

// 0x004DBF70  "SFXCTL_3DRightWheelPos", 92 bytes
void* New_4dbf70(unsigned from_bottom) {
    void* const object = Take(0x5c, NFS_AT_INT(data_008EFAF0), from_bottom);
    if (object == nullptr) {
        return nullptr;
    }
    ::nfs::audio::ConstructObjectPosition_4bf270(object);
    At<unsigned>(object, 0) = NFS_AT_INT(rdata_00898468);  // vtable
    return object;
}

// 0x004DC030  "SFXCTL_3DLeftWheelPos", 92 bytes
void* New_4dc030(unsigned from_bottom) {
    void* const object = Take(0x5c, NFS_AT_INT(data_008EFB00), from_bottom);
    if (object == nullptr) {
        return nullptr;
    }
    ::nfs::audio::ConstructObjectPosition_4bf270(object);
    At<unsigned>(object, 0) = NFS_AT_INT(rdata_00898420);  // vtable
    return object;
}

// 0x004DDA30  "SFXCTL_3DWooshPos", 92 bytes
void* New_4dda30(unsigned from_bottom) {
    void* const object = Take(0x5c, NFS_AT_INT(data_008EFBB0), from_bottom);
    if (object == nullptr) {
        return nullptr;
    }
    ::nfs::audio::ConstructObjectPosition_4bf270(object);
    At<unsigned>(object, 0) = NFS_AT_INT(rdata_00898588);  // vtable
    return object;
}

// 0x004E0B40  "SFXCTL_3DFountainPos", 92 bytes
void* New_4e0b40(unsigned from_bottom) {
    void* const object = Take(0x5c, NFS_AT_INT(data_008EFDB8), from_bottom);
    if (object == nullptr) {
        return nullptr;
    }
    ::nfs::audio::ConstructObjectPosition_4bf270(object);
    At<unsigned>(object, 0) = NFS_AT_INT(rdata_00898540);  // vtable
    return object;
}

// 0x004E6C00  "SFXCTL_3DVoiceActorPos", 92 bytes
void* New_4e6c00(unsigned from_bottom) {
    void* const object = Take(0x5c, NFS_AT_INT(data_008EFBE0), from_bottom);
    if (object == nullptr) {
        return nullptr;
    }
    ::nfs::audio::ConstructObjectPosition_4bf270(object);
    At<unsigned>(object, 0) = NFS_AT_INT(rdata_008987C8);  // vtable
    return object;
}

// 0x004E6D50  "SFXCTL_3DTrafficPos", 92 bytes
void* New_4e6d50(unsigned from_bottom) {
    void* const object = Take(0x5c, NFS_AT_INT(data_008EFC20), from_bottom);
    if (object == nullptr) {
        return nullptr;
    }
    CodeAt<CtorFn>(0x004c60d0)(object);
    At<unsigned>(object, 0) = NFS_AT_INT(rdata_00898810);  // vtable
    return object;
}

// 0x004E8320  "SFXCTL_3DMomentPos", 92 bytes
void* New_4e8320(unsigned from_bottom) {
    void* const object = Take(0x5c, NFS_AT_INT(data_008EFDA8), from_bottom);
    if (object == nullptr) {
        return nullptr;
    }
    ::nfs::audio::ConstructObjectPosition_4bf270(object);
    At<unsigned>(object, 0) = NFS_AT_INT(rdata_00898B08);  // vtable
    return object;
}

// 0x004E8550  "SFXCTL_3DTrailerPos", 92 bytes
void* New_4e8550(unsigned from_bottom) {
    void* const object = Take(0x5c, NFS_AT_INT(data_008EFDF8), from_bottom);
    if (object == nullptr) {
        return nullptr;
    }
    CodeAt<CtorFn>(0x004c60d0)(object);
    At<unsigned>(object, 0) = NFS_AT_INT(rdata_00898B50);  // vtable
    return object;
}

// 0x004EB950  "CSTATE_Collision", 72 bytes
void* New_4eb950(unsigned from_bottom) {
    void* const object = Take(0x48, NFS_AT_INT(data_008EF9C8), from_bottom);
    if (object == nullptr) {
        return nullptr;
    }
    At<unsigned>(object, 0x04) = 0;
    At<unsigned>(object, 0x08) = 0;
    At<unsigned>(object, 0x0c) = 0;
    At<unsigned>(object, 0x10) = 0;
    At<unsigned>(object, 0x14) = 0;
    At<unsigned>(object, 0x20) = 0;
    At<unsigned>(object, 0x24) = 0;
    At<unsigned>(object, 0x2c) = 0;
    At<unsigned>(object, 0x30) = 0;
    At<unsigned>(object, 0x34) = 0;
    At<unsigned>(object, 0x3c) = 0;
    At<unsigned>(object, 0x40) = 0;
    At<unsigned>(object, 0x00) = NFS_AT_INT(rdata_00898BBC, 0x6c);  // vtable
    At<unsigned>(object, 0x44) = 0;
    return object;
}

// 0x004EB9D0  "CSTATE_Main", 68 bytes
void* New_4eb9d0(unsigned from_bottom) {
    void* const object = Take(0x44, NFS_AT_INT(data_008EF9D8), from_bottom);
    if (object == nullptr) {
        return nullptr;
    }
    At<unsigned>(object, 0x04) = 0;
    At<unsigned>(object, 0x08) = 0;
    At<unsigned>(object, 0x0c) = 0;
    At<unsigned>(object, 0x10) = 0;
    At<unsigned>(object, 0x14) = 0;
    At<unsigned>(object, 0x20) = 0;
    At<unsigned>(object, 0x24) = 0;
    At<unsigned>(object, 0x2c) = 0;
    At<unsigned>(object, 0x30) = 0;
    At<unsigned>(object, 0x34) = 0;
    At<unsigned>(object, 0x3c) = 0;
    At<unsigned>(object, 0x40) = 0;
    At<unsigned>(object, 0x00) = NFS_AT_INT(rdata_00898BBC, 0x98);  // vtable
    return object;
}

// 0x004EBA50  "CSTATE_DriveBy", 128 bytes
void* New_4eba50(unsigned from_bottom) {
    void* const object = Take(0x80, NFS_AT_INT(data_008EF9E8), from_bottom);
    if (object == nullptr) {
        return nullptr;
    }
    return ::nfs::sweep14::Construct_4e5540(object);
}

// 0x004EBAC0  "CSTATE_Music", 68 bytes
void* New_4ebac0(unsigned from_bottom) {
    void* const object = Take(0x44, NFS_AT_INT(data_008EF9F8), from_bottom);
    if (object == nullptr) {
        return nullptr;
    }
    At<unsigned>(object, 0x04) = 0;
    At<unsigned>(object, 0x08) = 0;
    At<unsigned>(object, 0x0c) = 0;
    At<unsigned>(object, 0x10) = 0;
    At<unsigned>(object, 0x14) = 0;
    At<unsigned>(object, 0x20) = 0;
    At<unsigned>(object, 0x24) = 0;
    At<unsigned>(object, 0x2c) = 0;
    At<unsigned>(object, 0x30) = 0;
    At<unsigned>(object, 0x34) = 0;
    At<unsigned>(object, 0x3c) = 0;
    At<unsigned>(object, 0x40) = 0;
    At<unsigned>(object, 0x00) = NFS_AT_INT(rdata_00898BBC, 0xf0);  // vtable
    return object;
}

// 0x004EBB40  "CSTATE_Helicopter", 72 bytes
void* New_4ebb40(unsigned from_bottom) {
    void* const object = Take(0x48, NFS_AT_INT(data_008EFA08), from_bottom);
    if (object == nullptr) {
        return nullptr;
    }
    At<unsigned>(object, 0x04) = 0;
    At<unsigned>(object, 0x08) = 0;
    At<unsigned>(object, 0x0c) = 0;
    At<unsigned>(object, 0x10) = 0;
    At<unsigned>(object, 0x14) = 0;
    At<unsigned>(object, 0x20) = 0;
    At<unsigned>(object, 0x24) = 0;
    At<unsigned>(object, 0x2c) = 0;
    At<unsigned>(object, 0x30) = 0;
    At<unsigned>(object, 0x34) = 0;
    At<unsigned>(object, 0x3c) = 0;
    At<unsigned>(object, 0x40) = 0;
    At<unsigned>(object, 0x00) = NFS_AT_INT(rdata_00898BBC, 0x11c);  // vtable
    At<unsigned>(object, 0x44) = 0;
    return object;
}

// 0x004EBC70  "CSTATE_WorldObject", 72 bytes
void* New_4ebc70(unsigned from_bottom) {
    void* const object = Take(0x48, NFS_AT_INT(data_008EFA2C), from_bottom);
    if (object == nullptr) {
        return nullptr;
    }
    At<unsigned>(object, 0x04) = 0;
    At<unsigned>(object, 0x08) = 0;
    At<unsigned>(object, 0x0c) = 0;
    At<unsigned>(object, 0x10) = 0;
    At<unsigned>(object, 0x14) = 0;
    At<unsigned>(object, 0x20) = 0;
    At<unsigned>(object, 0x24) = 0;
    At<unsigned>(object, 0x2c) = 0;
    At<unsigned>(object, 0x30) = 0;
    At<unsigned>(object, 0x34) = 0;
    At<unsigned>(object, 0x3c) = 0;
    At<unsigned>(object, 0x40) = 0;
    At<unsigned>(object, 0x00) = NFS_AT_INT(rdata_00898BBC, 0x188);  // vtable
    At<unsigned>(object, 0x44) = 0;
    return object;
}

// 0x004F7940  "SFX_Common", 56 bytes
void* New_4f7940(unsigned from_bottom) {
    void* const object = Take(0x38, NFS_AT_INT(data_008EFA44), from_bottom);
    if (object == nullptr) {
        return nullptr;
    }
    return ::nfs::Named<CtorFn>(&::nfs::audio::Construct_4f5360)(object);
}

// 0x004F79F0  "CARSFX_Shift", 88 bytes
void* New_4f79f0(unsigned from_bottom) {
    void* const object = Take(0x58, NFS_AT_INT(data_008EFA58), from_bottom);
    if (object == nullptr) {
        return nullptr;
    }
    return static_cast<::nfs::audio::GearboxSound*>(object)->Initialize();
}

// 0x004F7A60  "CARSFX_Turbo", 312 bytes


// 0x004F7B80  "CARSFX_RoadNoise", 128 bytes
void* New_4f7b80(unsigned from_bottom) {
    void* const object = Take(0x80, NFS_AT_INT(data_008EFA90), from_bottom);
    if (object == nullptr) {
        return nullptr;
    }
    return static_cast<::nfs::audio::RoadNoiseSound*>(object)->Initialize();
}




// 0x004F7CF0  "CARSFX_Skids", 72 bytes

// 0x004F7D80  "CARSFX_TrafficSkids", 72 bytes
void* New_4f7d80(unsigned from_bottom) {
    void* const object = Take(0x48, NFS_AT_INT(data_008EFB10), from_bottom);
    if (object == nullptr) {
        return nullptr;
    }
    At<unsigned char>(object, 0x08) = 0;
    At<unsigned>(object, 0x04) = 0;
    At<unsigned>(object, 0x10) = 0;
    At<unsigned>(object, 0x0c) = 0;
    At<unsigned>(object, 0x14) = 0;
    At<unsigned>(object, 0x18) = 0;
    At<unsigned short>(object, 0x1c) = 0;
    Global<unsigned>(NFS_AT(bss_009142DC)) = 0;
    Global<unsigned>(NFS_AT(bss_009142D8)) = 0;
    At<unsigned>(object, 0x24) = 0;
    At<unsigned>(object, 0x28) = 0;
    At<unsigned>(object, 0x30) = 0;
    At<unsigned>(object, 0x34) = 0;
    At<unsigned>(object, 0x00) = static_cast<int>(::nfs::audio::kTrafficSkidSoundDispatch.Address());  // vtable
    return object;
}

// 0x004F8170  "SFXObj_Collision", 144 bytes
void* New_4f8170(unsigned from_bottom) {
    void* const object = Take(0x90, NFS_AT_INT(data_008EFB90), from_bottom);
    if (object == nullptr) {
        return nullptr;
    }
    return ::nfs::straight::Construct_4f6210(object);
}

// 0x004F81E0  "SFXObj_Woosh", 80 bytes
void* New_4f81e0(unsigned from_bottom) {
    void* const object = Take(0x50, NFS_AT_INT(data_008EFBA0), from_bottom);
    if (object == nullptr) {
        return nullptr;
    }
    return SFXObj_Woosh::Construct(object);
}

// 0x004F8250  "SFXObj_Ambience", 40 bytes
void* New_4f8250(unsigned from_bottom) {
    void* const object = Take(0x28, NFS_AT_INT(data_008EFBC0), from_bottom);
    if (object == nullptr) {
        return nullptr;
    }
    At<unsigned char>(object, 0x08) = 0;
    At<unsigned>(object, 0x04) = 0;
    At<unsigned>(object, 0x10) = 0;
    At<unsigned>(object, 0x0c) = 0;
    At<unsigned>(object, 0x14) = 0;
    At<unsigned>(object, 0x18) = 0;
    At<unsigned short>(object, 0x1c) = 0;
    Global<unsigned>(NFS_AT(bss_009142DC)) = 0;
    Global<unsigned>(NFS_AT(bss_009142D8)) = 0;
    At<unsigned>(object, 0x24) = 0;
    At<unsigned>(object, 0x00) = NFS_AT_INT(rdata_00899664, 0x108);  // vtable
    return object;
}

// 0x004F82E0  "SFXObj_Speech", 80 bytes
void* New_4f82e0(unsigned from_bottom) {
    void* const object = Take(0x50, NFS_AT_INT(data_008EFBD0), from_bottom);
    if (object == nullptr) {
        return nullptr;
    }
    return SFXObj_Speech::Construct(object);
}

// 0x004F8350  "SFXObj_Movies", 40 bytes
void* New_4f8350(unsigned from_bottom) {
    void* const object = Take(0x28, NFS_AT_INT(data_008EFBF0), from_bottom);
    if (object == nullptr) {
        return nullptr;
    }
    At<unsigned char>(object, 0x08) = 0;
    At<unsigned>(object, 0x04) = 0;
    At<unsigned>(object, 0x10) = 0;
    At<unsigned>(object, 0x0c) = 0;
    At<unsigned>(object, 0x14) = 0;
    At<unsigned>(object, 0x18) = 0;
    At<unsigned short>(object, 0x1c) = 0;
    Global<unsigned>(NFS_AT(bss_009142DC)) = 0;
    Global<unsigned>(NFS_AT(bss_009142D8)) = 0;
    At<unsigned>(object, 0x24) = 0;
    At<unsigned>(object, 0x00) = NFS_AT_INT(rdata_00899664, 0x170);  // vtable
    return object;
}

// 0x004F83E0  "SFXObj_FEHUD", 40 bytes
void* New_4f83e0(unsigned from_bottom) {
    void* const object = Take(0x28, NFS_AT_INT(data_008EFC00), from_bottom);
    if (object == nullptr) {
        return nullptr;
    }
    At<unsigned char>(object, 0x08) = 0;
    At<unsigned>(object, 0x04) = 0;
    At<unsigned>(object, 0x10) = 0;
    At<unsigned>(object, 0x0c) = 0;
    At<unsigned>(object, 0x14) = 0;
    At<unsigned>(object, 0x18) = 0;
    At<unsigned short>(object, 0x1c) = 0;
    Global<unsigned>(NFS_AT(bss_009142DC)) = 0;
    Global<unsigned>(NFS_AT(bss_009142D8)) = 0;
    At<unsigned>(object, 0x24) = 0;
    At<unsigned>(object, 0x00) = NFS_AT_INT(rdata_00899664, 0x1a4);  // vtable
    return object;
}

// 0x004F8470  "CARSFX_TrafficEngine", 56 bytes
void* New_4f8470(unsigned from_bottom) {
    void* const object = Take(0x38, NFS_AT_INT(data_008EFC10), from_bottom);
    if (object == nullptr) {
        return nullptr;
    }
    At<unsigned char>(object, 0x08) = 0;
    At<unsigned>(object, 0x04) = 0;
    At<unsigned>(object, 0x10) = 0;
    At<unsigned>(object, 0x0c) = 0;
    At<unsigned>(object, 0x14) = 0;
    At<unsigned>(object, 0x18) = 0;
    At<unsigned short>(object, 0x1c) = 0;
    Global<unsigned>(NFS_AT(bss_009142DC)) = 0;
    Global<unsigned>(NFS_AT(bss_009142D8)) = 0;
    At<unsigned>(object, 0x24) = 0;
    At<unsigned>(object, 0x00) = NFS_AT_INT(rdata_00899664, 0x1d8);  // vtable
    At<unsigned>(object, 0x28) = 0;
    At<unsigned>(object, 0x2c) = 0;
    At<unsigned>(object, 0x30) = 0;
    return object;
}



// 0x004F86E0  "SFXObj_Reverb", 44 bytes
void* New_4f86e0(unsigned from_bottom) {
    void* const object = Take(0x2c, NFS_AT_INT(data_008EFC84), from_bottom);
    if (object == nullptr) {
        return nullptr;
    }
    return ::nfs::straight::Construct_4f6a90(object);
}


// 0x004F87E0  "SFXObj_Pathfinder", 280 bytes
void* New_4f87e0(unsigned from_bottom) {
    void* const object = Take(0x118, NFS_AT_INT(data_008EFD0C), from_bottom);
    if (object == nullptr) {
        return nullptr;
    }
    return ::nfs::sweep26::Construct_4f6c30(object);
}


// 0x004F8C30  "SFXObj_NISStream", 52 bytes
void* New_4f8c30(unsigned from_bottom) {
    void* const object = Take(0x34, NFS_AT_INT(data_008EFD88), from_bottom);
    if (object == nullptr) {
        return nullptr;
    }
    return ::nfs::sweep26::Construct_4f71b0(object);
}

// 0x004F8CA0  "SFXObj_MomentStrm", 1440 bytes
void* New_4f8ca0(unsigned from_bottom) {
    void* const object = Take(0x5a0, NFS_AT_INT(data_008EFD98), from_bottom);
    if (object == nullptr) {
        return nullptr;
    }
    return ::nfs::audio::SFXObj_MomentStrm::Construct(object);
}

// 0x004F8D50  "SFXObj_WorldObject", 80 bytes
void* New_4f8d50(unsigned from_bottom) {
    void* const object = Take(0x50, NFS_AT_INT(data_008EFDC8), from_bottom);
    if (object == nullptr) {
        return nullptr;
    }
    At<unsigned char>(object, 0x08) = 0;
    At<unsigned>(object, 0x04) = 0;
    At<unsigned>(object, 0x10) = 0;
    At<unsigned>(object, 0x0c) = 0;
    At<unsigned>(object, 0x14) = 0;
    At<unsigned>(object, 0x18) = 0;
    At<unsigned short>(object, 0x1c) = 0;
    Global<unsigned>(NFS_AT(bss_009142DC)) = 0;
    Global<unsigned>(NFS_AT(bss_009142D8)) = 0;
    At<unsigned>(object, 0x40) = 0;
    At<unsigned>(object, 0x28) = 0;
    At<unsigned>(object, 0x00) = NFS_AT_INT(rdata_00899664, 0x3f4);  // vtable
    At<unsigned>(object, 0x24) = 0;
    At<unsigned>(object, 0x30) = 0;
    At<unsigned>(object, 0x34) = 0;
    At<unsigned>(object, 0x38) = 0;
    return object;
}


// 0x004F8E90  "CARSFX_TruckWoosh", 112 bytes
void* New_4f8e90(unsigned from_bottom) {
    void* const object = Take(0x70, NFS_AT_INT(data_008EFDE8), from_bottom);
    if (object == nullptr) {
        return nullptr;
    }
    return ::nfs::Named<CtorFn>(&::nfs::audio::Construct_4f7600)(object);
}

// 0x004F9CA0  "SFXObj_PFEATrax", 396 bytes
void* New_4f9ca0(unsigned from_bottom) {
    void* const object = Take(0x18c, NFS_AT_INT(data_008EFD5C), from_bottom);
    if (object == nullptr) {
        return nullptr;
    }
    return PursuitMusicConstruction::Construct(static_cast<SFXObj_PFEATrax*>(object));
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x004d97a0, nfs::audio::New_4d97a0);
NFS_DIAGNOSTIC_CODE(0x004d97a0, nfs::audio::New_4d97a0);
NFS_BIND_CODE(0x004db1c0, nfs::audio::New_4db1c0);
NFS_DIAGNOSTIC_CODE(0x004db1c0, nfs::audio::New_4db1c0);
NFS_BIND_CODE(0x004db280, nfs::audio::New_4db280);
NFS_DIAGNOSTIC_CODE(0x004db280, nfs::audio::New_4db280);
NFS_BIND_CODE(0x004dbf70, nfs::audio::New_4dbf70);
NFS_DIAGNOSTIC_CODE(0x004dbf70, nfs::audio::New_4dbf70);
NFS_BIND_CODE(0x004dc030, nfs::audio::New_4dc030);
NFS_DIAGNOSTIC_CODE(0x004dc030, nfs::audio::New_4dc030);
NFS_BIND_CODE(0x004dda30, nfs::audio::New_4dda30);
NFS_DIAGNOSTIC_CODE(0x004dda30, nfs::audio::New_4dda30);
NFS_BIND_CODE(0x004e0b40, nfs::audio::New_4e0b40);
NFS_DIAGNOSTIC_CODE(0x004e0b40, nfs::audio::New_4e0b40);
NFS_BIND_CODE(0x004e6c00, nfs::audio::New_4e6c00);
NFS_DIAGNOSTIC_CODE(0x004e6c00, nfs::audio::New_4e6c00);
NFS_BIND_CODE(0x004e6d50, nfs::audio::New_4e6d50);
NFS_DIAGNOSTIC_CODE(0x004e6d50, nfs::audio::New_4e6d50);
NFS_BIND_CODE(0x004e8320, nfs::audio::New_4e8320);
NFS_DIAGNOSTIC_CODE(0x004e8320, nfs::audio::New_4e8320);
NFS_BIND_CODE(0x004e8550, nfs::audio::New_4e8550);
NFS_DIAGNOSTIC_CODE(0x004e8550, nfs::audio::New_4e8550);
NFS_BIND_CODE(0x004eb950, nfs::audio::New_4eb950);
NFS_DIAGNOSTIC_CODE(0x004eb950, nfs::audio::New_4eb950);
NFS_BIND_CODE(0x004eb9d0, nfs::audio::New_4eb9d0);
NFS_DIAGNOSTIC_CODE(0x004eb9d0, nfs::audio::New_4eb9d0);
NFS_BIND_CODE(0x004eba50, nfs::audio::New_4eba50);
NFS_DIAGNOSTIC_CODE(0x004eba50, nfs::audio::New_4eba50);
NFS_BIND_CODE(0x004ebac0, nfs::audio::New_4ebac0);
NFS_DIAGNOSTIC_CODE(0x004ebac0, nfs::audio::New_4ebac0);
NFS_BIND_CODE(0x004ebb40, nfs::audio::New_4ebb40);
NFS_DIAGNOSTIC_CODE(0x004ebb40, nfs::audio::New_4ebb40);
NFS_BIND_CODE(0x004ebc70, nfs::audio::New_4ebc70);
NFS_DIAGNOSTIC_CODE(0x004ebc70, nfs::audio::New_4ebc70);
NFS_BIND_CODE(0x004f7940, nfs::audio::New_4f7940);
NFS_DIAGNOSTIC_CODE(0x004f7940, nfs::audio::New_4f7940);
NFS_BIND_CODE(0x004f79f0, nfs::audio::New_4f79f0);
NFS_DIAGNOSTIC_CODE(0x004f79f0, nfs::audio::New_4f79f0);
NFS_BIND_CODE(0x004f7b80, nfs::audio::New_4f7b80);
NFS_DIAGNOSTIC_CODE(0x004f7b80, nfs::audio::New_4f7b80);
NFS_BIND_CODE(0x004f7d80, nfs::audio::New_4f7d80);
NFS_DIAGNOSTIC_CODE(0x004f7d80, nfs::audio::New_4f7d80);
NFS_BIND_CODE(0x004f8170, nfs::audio::New_4f8170);
NFS_DIAGNOSTIC_CODE(0x004f8170, nfs::audio::New_4f8170);
NFS_BIND_CODE(0x004f81e0, nfs::audio::New_4f81e0);
NFS_DIAGNOSTIC_CODE(0x004f81e0, nfs::audio::New_4f81e0);
NFS_BIND_CODE(0x004f8250, nfs::audio::New_4f8250);
NFS_DIAGNOSTIC_CODE(0x004f8250, nfs::audio::New_4f8250);
NFS_BIND_CODE(0x004f82e0, nfs::audio::New_4f82e0);
NFS_DIAGNOSTIC_CODE(0x004f82e0, nfs::audio::New_4f82e0);
NFS_BIND_CODE(0x004f8350, nfs::audio::New_4f8350);
NFS_DIAGNOSTIC_CODE(0x004f8350, nfs::audio::New_4f8350);
NFS_BIND_CODE(0x004f83e0, nfs::audio::New_4f83e0);
NFS_DIAGNOSTIC_CODE(0x004f83e0, nfs::audio::New_4f83e0);
NFS_BIND_CODE(0x004f8470, nfs::audio::New_4f8470);
NFS_DIAGNOSTIC_CODE(0x004f8470, nfs::audio::New_4f8470);
NFS_BIND_CODE(0x004f86e0, nfs::audio::New_4f86e0);
NFS_DIAGNOSTIC_CODE(0x004f86e0, nfs::audio::New_4f86e0);
NFS_BIND_CODE(0x004f87e0, nfs::audio::New_4f87e0);
NFS_DIAGNOSTIC_CODE(0x004f87e0, nfs::audio::New_4f87e0);
NFS_BIND_CODE(0x004f8c30, nfs::audio::New_4f8c30);
NFS_DIAGNOSTIC_CODE(0x004f8c30, nfs::audio::New_4f8c30);
NFS_BIND_CODE(0x004f8ca0, nfs::audio::New_4f8ca0);
NFS_DIAGNOSTIC_CODE(0x004f8ca0, nfs::audio::New_4f8ca0);
NFS_BIND_CODE(0x004f8d50, nfs::audio::New_4f8d50);
NFS_DIAGNOSTIC_CODE(0x004f8d50, nfs::audio::New_4f8d50);
NFS_BIND_CODE(0x004f8e90, nfs::audio::New_4f8e90);
NFS_DIAGNOSTIC_CODE(0x004f8e90, nfs::audio::New_4f8e90);
NFS_BIND_CODE(0x004f9ca0, nfs::audio::New_4f9ca0);
NFS_DIAGNOSTIC_CODE(0x004f9ca0, nfs::audio::New_4f9ca0);
