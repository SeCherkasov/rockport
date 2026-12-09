#include "core/original_data/shared/early_shared_numeric_operands.h"
#include "game/audio/state/vehicle_sound_registries.h"
#include "game/message/events/vector_event.h"
#include "game/math/vectors/vector_constants.h"
#include "game/audio/streams/world_streaming_state.h"
#include "game/audio/banks/message_bank_runtime.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/x87.h"
#include "game/audio/legacy/sfxobj_collision.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

#include "game/attrib/instances/attrib.h"

namespace nfs::attrib {
Collection* FindCollection(unsigned class_key, unsigned collection_key);;
using FindCollectionFn = Collection*(unsigned class_key, unsigned collection_key);;
}  // namespace nfs::attrib

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::audio {
int NFS_THISCALL Guarded_83198b(void* self, void* argument);
unsigned NFS_THISCALL EAXSound_SetCsisName(void* /*self*/, unsigned value);
void NFS_THISCALL Play_4cfce0(void* self, unsigned first, unsigned second, unsigned third);
void* NFS_THISCALL cStichWrapper_cStichWrapper(void* self, void* owner);
}  // namespace nfs::audio
namespace nfs::memory {
void* BumpAllocate(unsigned size);
}  // namespace nfs::memory



// SFXObj_Collision, zEAXSound2.obj.

namespace nfs::audio {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(*static_cast<void**>(object), offset);
}

}  // namespace


}  // namespace nfs::audio

// Bodies the earlier rounds left for their C++ EH frame. Every frame here
// has nTryBlocks == 0 in its FuncInfo: it only runs destructors when an
// exception flies, which never happens with this module, so the fs:0
// registration and the state stores are dropped.

namespace nfs::audio {
namespace {

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// 0x004EF360, 1160 bytes. SFXObj_Collision::InitSFX in the reference map,
// slot 47 of the vtable at 0x00899664. Marks the owner at +0x10 (+0x3C =
// 1), takes the collision record from [+0x28]+0x44 into +0x2C, sets +0x54
// and copies the record's three vectors +0x90/+0xA0/+0xB0 into +0x60/
// +0x70/+0x80 (two words through the coprocessor, the third by `mov`),
// then hands them to the two emitters at +0x3C and +0x40 (slots +0x38 and
// +0x40). The mix words +0x44..+0x50 are chosen from the record's flags at
// +0xEC in the order the original tests them (0x004EF460..0x004EF4EF).
//
// A record with flags 1 and 8, or 0x400, plays a sweetener: the
// audioimpact instance of [+0x100] (class 0xFBFFB107) is searched from its
// last StreamSweetner entry down for the last one whose byte +0xC is not
// above [+0xD4] (the lowest index wins); when one is found and the world
// is not streaming, a moment stream instance is bound to it, the car id
// matched against the list at [0x00913DB4] (count [0x00913DBC]) and a
// 0x44-byte event (0x006227D0, 15 stack words) posted with the position
// {-y, z, x}, the zero vector at 0x008A2FC0 twice, the id, 0 and the
// collection. Both instances are released inline, the inner first.
//
// Flag 0x200 names the Csis scrape (stdcall 0x004AE980: the ecx the
// original loads is not read), sets +0x34 to 1.0 and allocates a 0x28-byte
// Csis instance of class 0x00914A28 into +0x38, registering the class
// (0x0083198B) and retrying once when creation fails. Otherwise a 0x6C
// stitch wrapper for [+0x2C]+0xD8 goes to +0x30 and is played (0, 0, 0).
// The EH frame only unwinds. Thiscall, `ret`.
using Init4ef360SetFn = void NFS_THISCALL(void* self, void* vector);
using Init4ef360CollectionFn = void*(unsigned class_key, unsigned key);
using Init4ef360CountFn = int NFS_THISCALL(void* self);
using Init4ef360PointerFn = unsigned char* NFS_THISCALL(void* self,
                                                        unsigned key,
                                                        int index);
using Init4ef360DefaultFn = unsigned char*(unsigned size);
using Init4ef360BindFn = void* NFS_THISCALL(void* self, void* source,
                                            unsigned unknown_0c,
                                            void* unknown_00);
using Init4ef360NewFn = void*(unsigned size);
using Init4ef360NameFn = unsigned NFS_THISCALL (void* /*self*/, unsigned value);
using Init4ef360CreateFn = int(unsigned klass, void* slot, void* out);
using Init4ef360RegisterFn = int NFS_THISCALL(void* self, void* argument);
using Init4ef360WrapFn = void* NFS_THISCALL(void* self, void* owner);
using Init4ef360PlayFn = void NFS_THISCALL(void* self, unsigned a,
                                           unsigned b, unsigned c);

void NFS_THISCALL InitSFX_4ef360(void* self) {
    unsigned char* const at = static_cast<unsigned char*>(self);
    if (void* const owner = At<void*>(at, 0x10)) {
        At<unsigned>(owner, 0x3c) = 1;
    }
    At<unsigned char*>(at, 0x2c) =
        At<unsigned char*>(At<unsigned char*>(at, 0x28), 0x44);
    At<unsigned char>(at, 0x54) = 1;
    unsigned char* record = At<unsigned char*>(at, 0x2c);
    ::nfs::StoreWord(at, 0x60u, At<float>(record, 0x90));
    At<float>(at, 0x64) = At<float>(record, 0x94);
    At<unsigned>(at, 0x68) = At<unsigned>(record, 0x98);
    record = At<unsigned char*>(at, 0x2c);
    At<float>(at, 0x70) = At<float>(record, 0xa0);
    At<float>(at, 0x74) = At<float>(record, 0xa4);
    At<unsigned>(at, 0x78) = At<unsigned>(record, 0xa8);
    record = At<unsigned char*>(at, 0x2c);
    At<float>(at, 0x80) = At<float>(record, 0xb0);
    At<float>(at, 0x84) = At<float>(record, 0xb4);
    At<unsigned>(at, 0x88) = At<unsigned>(record, 0xb8);
    void* const first = At<void*>(at, 0x3c);
    Slot<Init4ef360SetFn>(first, 0x38)(first, at + 0x60);
    void* const first_again = At<void*>(at, 0x3c);
    Slot<Init4ef360SetFn>(first_again, 0x40)(first_again, at + 0x80);
    void* const second = At<void*>(at, 0x40);
    Slot<Init4ef360SetFn>(second, 0x38)(second, at + 0x70);
    void* const second_again = At<void*>(at, 0x40);
    Slot<Init4ef360SetFn>(second_again, 0x40)(second_again, at + 0x80);

    record = At<unsigned char*>(at, 0x2c);
    At<unsigned>(at, 0x48) = 0;
    At<unsigned>(at, 0x4c) = 0x10;
    At<unsigned>(at, 0x50) = 0xd;
    const unsigned flags = At<unsigned>(record, 0xec);
    if ((flags & 0x412u) == 0x412u) {
        At<unsigned>(at, 0x44) = 0xa;
        At<unsigned>(at, 0x48) = 2;
        At<unsigned>(at, 0x4c) = 0x11;
        At<unsigned>(at, 0x50) = 0xd;
    } else if ((flags & 0x2u) != 0) {
        At<unsigned>(at, 0x44) = 0xb;
        At<unsigned>(at, 0x48) = 2;
        At<unsigned>(at, 0x4c) = 0x11;
        At<unsigned>(at, 0x50) = 0xe;
    } else if ((flags & 0x10u) != 0) {
        if ((flags & 0x4u) != 0) {
            At<unsigned>(at, 0x44) = (flags & 0x80u) != 0x80u ? 8u : 7u;
        } else if ((flags & 0x40u) != 0) {
            At<unsigned>(at, 0x44) = 6;
        } else if ((flags & 0x20u) != 0) {
            At<unsigned>(at, 0x44) = 5;
        } else if ((flags & 0x100u) != 0) {
            At<unsigned>(at, 0x44) = 4;
        } else if ((flags & 0x80u) != 0) {
            At<unsigned>(at, 0x44) = 3;
        }
    }

    const unsigned kinds = At<unsigned>(record, 0xec);
    if (((kinds & 0x1u) != 0 && (kinds & 0x8u) != 0) ||
        (kinds & 0x400u) != 0) {
        const int limit = At<int>(record, 0xd4);
        unsigned impact[5];
        static_assert(sizeof(impact) == 0x14);
        ::nfs::attrib::HandleInit(
            reinterpret_cast<::nfs::attrib::CollectionHandle*>(impact),
            ::nfs::Named<::nfs::attrib::FindCollectionFn>(&::nfs::attrib::FindCollection)(
                0xfbffb107u, At<unsigned>(record, 0x100)),
            0, nullptr);
        unsigned char* chosen = nullptr;
        for (int index =
                 CodeAt<Init4ef360CountFn>(0x004d1f20u)(impact) - 1;
             index >= 0; --index) {
            unsigned char* entry = ::nfs::CodeAt<Init4ef360PointerFn>(0x00454810u)(
                impact, 0xa311c644u, index);
            if (entry == nullptr) {
                entry = ::nfs::CodeAt<Init4ef360DefaultFn>(0x006269b0u)(0x10);
            }
            if (!(static_cast<int>(At<unsigned char>(entry, 0xc)) > limit)) {
                chosen = entry;
            }
        }
        if (chosen != nullptr &&
            ::nfs::audio::WorldStreamingState::IsActiveFor(nullptr) != 1) {
            unsigned moment[5];
            static_assert(sizeof(moment) == 0x14);
            CodeAt<Init4ef360BindFn>(0x004dd1b0u)(moment, chosen, 0,
                                                  nullptr);
            unsigned position[4];
            const float flipped = -At<float>(at, 0x64);
            __builtin_memcpy(&position[0], &flipped, 4);
            position[1] = At<unsigned>(at, 0x68);
            position[2] = At<unsigned>(at, 0x60);
            position[3] = 0;
            unsigned car = 0;
            if (PlayerCarSoundRegistry().count > 0) {
                unsigned char* const self_record =
                    At<unsigned char*>(at, 0x2c);
                const unsigned mine = At<unsigned>(self_record, 0x104);
                unsigned char** const cars =
                    reinterpret_cast<unsigned char**>(PlayerCarSoundRegistry().data);
                for (int index = 0; index < PlayerCarSoundRegistry().count;
                     ++index) {
                    const unsigned id = At<unsigned>(cars[index], 0x230);
                    if ((id == mine ||
                         id == At<unsigned>(self_record, 0x108)) &&
                        At<unsigned>(cars[index], 0x228) != 0) {
                        car = At<unsigned>(cars[index], 0x230);
                        break;
                    }
                }
            }
            void* const event = ::nfs::Named<Init4ef360NewFn>(&::nfs::memory::BumpAllocate)(0x44);
            if (event != nullptr) {
                const unsigned key =
                    ::nfs::attrib::HandleGetCollectionKey(
                        reinterpret_cast<::nfs::attrib::CollectionHandle*>(moment));
                const unsigned zero0 = ::nfs::math::vectorConstants.zeroWords[0];
                const unsigned zero1 = ::nfs::math::vectorConstants.zeroWords[1];
                const unsigned zero2 = ::nfs::math::vectorConstants.zeroWords[2];
                const unsigned zero3 = ::nfs::math::vectorConstants.zeroWords[3];
                static_cast<::nfs::message::VectorEvent*>(event)->Initialize({{
                    position[0], position[1], position[2],
                    position[3], zero0, zero1, zero2, zero3, zero0, zero1,
                    zero2, zero3, car, 0, key}});
            }
            ::nfs::attrib::HandleRelease(
    reinterpret_cast<::nfs::attrib::CollectionHandle*>(moment));
        }
        ::nfs::attrib::HandleRelease(reinterpret_cast<::nfs::attrib::CollectionHandle*>(impact));
    }

    if ((At<unsigned>(At<unsigned char*>(at, 0x2c), 0xec) & 0x200u) != 0) {
        ::nfs::Named<Init4ef360NameFn>(&::nfs::audio::EAXSound_SetCsisName)(nullptr, NFS_AT(rdata_008991AC));
        At<unsigned>(at, 0x34) = 0x3f800000u;
        unsigned char* const instance =
            static_cast<unsigned char*>(
                ::nfs::audio::MessageBankRuntime::AllocateNodeLocked(0x28));
        if (instance == nullptr) {
            At<void*>(at, 0x38) = nullptr;
            return;
        }
        unsigned char* const slot = instance + 0x4;
        At<unsigned>(slot, 0x0) = 0;
        At<unsigned>(instance, 0x8) = 0;
        At<unsigned>(instance, 0xc) = 0;
        At<unsigned>(instance, 0x10) = 0;
        At<unsigned>(instance, 0x14) = 0;
        At<unsigned>(instance, 0x18) = 0x61a8;
        At<unsigned>(instance, 0x1c) = 0;
        At<unsigned>(instance, 0x20) = 0x7fff;
        At<unsigned>(instance, 0x24) = 0;
        if (::nfs::CodeAt<Init4ef360CreateFn>(0x00831a8au)(NFS_AT(bss_00914A28), slot,
                                                    instance) < 0) {
            ::nfs::Named<Init4ef360RegisterFn>(&::nfs::audio::Guarded_83198b)(
                reinterpret_cast<void*>(NFS_AT(bss_00914A28)),
                reinterpret_cast<void*>(NFS_AT(data_008F0338)));
            ::nfs::CodeAt<Init4ef360CreateFn>(0x00831a8au)(NFS_AT(bss_00914A28), slot,
                                                    instance);
        }
        At<void*>(at, 0x38) = instance;
        return;
    }
    void* wrapper = ::nfs::CodeAt<Init4ef360NewFn>(0x004b0cc0u)(0x6c);
    if (wrapper != nullptr) {
        wrapper = ::nfs::Named<Init4ef360WrapFn>(&::nfs::audio::cStichWrapper_cStichWrapper)(
            wrapper, At<void*>(At<unsigned char*>(at, 0x2c), 0xd8));
    }
    At<void*>(at, 0x30) = wrapper;
    ::nfs::Named<Init4ef360PlayFn>(&::nfs::audio::Play_4cfce0)(wrapper, 0, 0, 0);
}

}  // namespace nfs::audio

// 0x004EF7F0 -- slot 50 of vtable_00899664, the CARSFX table whose slot 22 is
// src/game/audio/vehicle/carsfxnitrousupdateparams.cpp.
//
// thiscall, no stack arguments, bare `ret` (0x004EF95A and 0x004EFA75).
//
// The object keeps a packed table at +0x10 and five indices into it (+0x44,
// +0x48, +0x4C, +0x50 and the cached answer at +0x58). The table is read
// sixteen bits at a time: the word at `table[index >> 1]` is shifted down by
// sixteen when the index is odd and masked, which is the shape
// `sar eax,1; mov eax,[base+eax*4]; and ecx,1; shl ecx,4; sar eax,cl; and eax,MASK`
// the original repeats five times over.
//
// The body does two things. First it fills a six-word block on its own stack
// -- nothing, 0x7FFF, 0x1000, nothing, nothing, nothing to begin with -- with
// the current readings and hands it to the channel at +0x30 (0x004CD570,
// thiscall, `ret 0x4`). Second, when there is a sink at +0x38, it publishes
// five more readings into it, each clamped: +0x04 to 0x7FFF, +0x08 to 0x2328,
// +0x0C to 0xFFFF, +0x24 to 0x7FFF and +0x14 to 0x7F, with +0x20 and +0x18
// set to the fixed 0x7FFF and 0x61A8.
//
// The one piece of arithmetic on the coprocessor is the countdown at +0x34:
// four times the float at +0x40 of the object at +0x14 is taken off it. MSVC
// writes `fst` and not `fstp` (0x004EF93F), so the field gets the rounded
// value while the comparison that follows is made on the wide one still in
// st(0); that is why the store goes through a volatile slot and the test is
// written against the wide value. The test itself is `fcomp; fnstsw; test
// ah,0x5; jp`, which sends "unordered" the same way as "not less" -- so it is
// the plain `wide < 0.0f`, and when it holds, slot 7 of the object at +0x14 is
// called and nothing else happens.
//
// 0x00890E98 is 4.0f and 0x00890968 is 0.0f; both are read out of their cells
// rather than written as literals, because that is where the original reads
// them.

namespace nfs::audio {
namespace {
// 0x004EA620 -- cdecl, one argument; it ends in a tail jump, so the caller
// cleans the word.
using ScaleFn = int(int packed);
// 0x004CD570 -- thiscall, one stack argument, `ret 0x4`.
using PublishFn = void NFS_THISCALL(void* channel, int* block);
// 0x0083179C -- thiscall, one stack argument, `ret 0x4`.
using SubmitFn = void NFS_THISCALL(void* self, void* params);
// slot 7 of the table of the object at +0x14 -- thiscall, nothing pushed.
using StopFn = void NFS_THISCALL(void* self);

constexpr auto kWorld = NFS_DATA_LOCATION(bss_00911FA8);
constexpr auto kFour = NFS_DATA_LOCATION(earlySharedFloatFour);    // 4.0f
constexpr auto kZero = NFS_DATA_LOCATION(sharedFloatZero);    // 0.0f

// One sixteen-bit reading out of the packed table.
inline int Pick(void* table, int index, int mask) {
    const int word = reinterpret_cast<int*>(table)[index >> 1];
    return (word >> ((index & 1) * 16)) & mask;
}

inline int Clamp(int value, int high) {
    if (value < 0) {
        return 0;
    }
    if (value > high) {
        return high;
    }
    return value;
}

// The gate the two readings that consult the world share: 0x00911FA8, its
// +0x24, and that record's own +0x24.
inline bool WorldSaysYes() {
    return At<int>(At<void*>(Global<void*>(NFS_LOCATION_ADDRESS(kWorld)), 0x24), 0x24) != 0;
}

}  // namespace

void NFS_THISCALL SFXObj_Collision_ProcessUpdate(void* self) {
    auto* const collision = static_cast<::nfs::audio::SFXObj_Collision*>(self);
    int block[6];
    block[0] = 0;
    block[1] = 0x7fff;
    block[2] = 0x1000;
    block[3] = 0;
    block[4] = 0;
    block[5] = 0;

    if (collision->field_54 != 0) {
        void* const table = collision->field_10;
        int cached = 0;
        if (table != nullptr && WorldSaysYes()) {
            cached = Pick(table, collision->field_48, 0xffff);
        }
        collision->field_58 = cached;
        collision->field_54 = 0;
    }

    void* const owner = collision->field_2c;
    void* const table = collision->field_10;
    const int level =
        (table != nullptr) ? Pick(table, collision->field_44, 0x7fff) : 0;
    if (owner != nullptr) {
        block[1] = (At<int>(owner, 0xd0) * level) >> 15;
    } else {
        block[1] = level;
    }

    block[2] = (table != nullptr)
                   ? ::nfs::CodeAt<ScaleFn>(0x004ea620u)(
                         Pick(table, collision->field_4c, 0xffff))
                   : 0;
    block[5] =
        (table != nullptr) ? Pick(table, collision->field_50, 0x7fff) : 0;
    block[3] = collision->field_58;

    void* const channel = collision->field_30;
    if (channel != nullptr) {
        ::nfs::CodeAt<PublishFn>(0x004cd570u)(channel, block);
    }

    void* const sink = At<void*>(self, 0x38);
    if (sink == nullptr) {
        return;
    }

    if (At<unsigned char>(collision->field_2c, 0xfc) == 0) {
        void* const source = collision->field_14;
        const long double wide =
            static_cast<long double>(collision->field_34) -
            static_cast<long double>(At<float>(source, 0x40)) *
                static_cast<long double>(Global<float>(NFS_LOCATION_ADDRESS(kFour)));
        volatile float rounded = static_cast<float>(wide);
        collision->field_34 = rounded;
        if (wide < static_cast<long double>(Global<float>(NFS_LOCATION_ADDRESS(kZero)))) {
            StopFn* const* const slots = *reinterpret_cast<StopFn* const* const*>(source);
            slots[7](source);
            return;
        }
    }

    void* held = collision->field_10;
    At<int>(sink, 0x04) =
        Clamp(held != nullptr ? (At<int>(held, 0x18) & 0x7fff) : 0, 0x7fff);

    held = collision->field_10;
    const int loudness =
        (held != nullptr)
            ? ::nfs::CodeAt<ScaleFn>(0x004ea620u)(At<int>(held, 0x24) & 0xffff)
            : 0;
    At<int>(At<void*>(self, 0x38), 0x08) = Clamp(loudness, 0x2328);

    held = collision->field_10;
    int pitch = 0;
    if (held != nullptr && WorldSaysYes()) {
        pitch = (At<int>(held, 0x00) >> 16) & 0xffff;
    }
    At<int>(At<void*>(self, 0x38), 0x0c) = Clamp(pitch, 0xffff);

    At<int>(At<void*>(self, 0x38), 0x20) = 0x7fff;

    held = collision->field_10;
    const int spread =
        (held != nullptr) ? ((At<int>(held, 0x1c) >> 16) & 0x7fff) : 0;
    At<int>(At<void*>(self, 0x38), 0x24) = Clamp(spread, 0x7fff);

    At<int>(At<void*>(self, 0x38), 0x18) = 0x61a8;
    At<int>(At<void*>(self, 0x38), 0x14) =
        Clamp(At<int>(collision->field_2c, 0xd4), 0x7f);

    void* const tail = At<void*>(self, 0x38);
    if (At<void*>(tail, 0x00) != nullptr) {
        ::nfs::CodeAt<SubmitFn>(0x0083179cu)(
            At<void*>(tail, 0x00), static_cast<unsigned char*>(tail) + 4);
    }
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x004ef360, nfs::audio::InitSFX_4ef360);
NFS_DIAGNOSTIC_CODE(0x004ef360, nfs::audio::InitSFX_4ef360);
NFS_BIND_CODE(0x004ef7f0, nfs::audio::SFXObj_Collision_ProcessUpdate);
NFS_DIAGNOSTIC_CODE(0x004ef7f0, nfs::audio::SFXObj_Collision_ProcessUpdate);
