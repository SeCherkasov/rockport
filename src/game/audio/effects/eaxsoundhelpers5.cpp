#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "game/audio/nis/nis_rev_manager.h"
#include "game/sim/interface_index_storage.h"
#include "game/math/vectors/vector_constants.h"
#include "core/field.h"
#include "game/array/destroy.h"
#include "game/array/element_lifetime.h"
#include "game/runtime/exit_registry.h"
#include "platform/runtime_cleanup.h"
#include "game/sim/registered_interface.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/x87.h"
#include "game/camera/controllers/camera_moment_messages.h"
#include "game/audio/curves/envelope_profiles.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs {
unsigned HashString(const char* text);
}  // namespace nfs
namespace nfs::frontend {
void NFS_THISCALL Hermes_Message_Deliver(void* self);
}  // namespace nfs::frontend
namespace nfs::math {
void NFS_THISCALL PublishClampedInterpolation(void* self);
void* NFS_THISCALL StoreInterval(void* self, float a, float b, float c, float d);
}  // namespace nfs::math
namespace nfs::stl {
void* NFS_THISCALL SortedFindValue8(void* self, unsigned key);
}  // namespace nfs::stl


// BlowBy, Construct, Register, Restart and others, zEAXSound.obj.

namespace nfs::audio {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(*static_cast<void**>(object), offset);
}

}  // namespace

// 0x004C3980, 405 bytes. Cop blow-by: with a car at +0x34, the nearest
// player car (0x004B0790 on its position +0x40) closer than 12.0
// (0x00896384; `test ah,0x5` + `jp` at 0x004C39D7: only strictly less
// goes on) and a relative speed (wide differences of +0x50..+0x58, wide
// root) not below 15.0 (0x0089654C, `test ah,0x5` + `jnp` at 0x004C3A15:
// strictly less leaves) builds an event: kind 8, self, the speed rounded
// (`fstp` at 0x004C3A1B), the car position and self again. A car whose
// +0x228 is 2 first delivers the moment "BlewByCop" (0x00897474) with
// the car's +0x230 through 0x00469B90 (three copies of the vector at
// 0x008A2FC0) and 0x0065FAF0. The event goes to the object at 0x00911F80
// (slot +0xC), and a handler it answers takes it through its slot +0xC.
// The stack word is not read. Thiscall, `ret 0x4`.
using Closest4c3980Fn = void*(const void* position, int zero, float* out);
using Distance4c3980Fn = long double(const void* from, const void* to);
using Hash4c3980Fn = unsigned(const char* text);
using Deliver4c3980Fn = void NFS_THISCALL(void* message);
using Handler4c3980Fn = void* NFS_THISCALL(void* self, void* event);
using Handle4c3980Fn = void NFS_THISCALL(void* self, void* event);

void NFS_THISCALL BlowBy_4c3980(void* self, unsigned) {
    unsigned char* const car = At<unsigned char*>(self, 0x34);
    if (car == nullptr) {
        return;
    }
    float range;
    unsigned char* const other = static_cast<unsigned char*>(
        ::nfs::CodeAt<Closest4c3980Fn>(0x004b0790u)(car + 0x40, 0, &range));
    if (other == nullptr) {
        return;
    }
    const long double apart = ::nfs::CodeAt<Distance4c3980Fn>(0x0045f340u)(
        At<unsigned char*>(self, 0x34) + 0x40, other + 0x40);
    if (!(apart < NFS_OBJ(rdata_00896384, .field_00))) {
        return;
    }
    unsigned char* const mine = At<unsigned char*>(self, 0x34);
    const long double dx = static_cast<long double>(At<float>(mine, 0x50)) -
                           At<float>(other, 0x50);
    const long double dy = static_cast<long double>(At<float>(mine, 0x54)) -
                           At<float>(other, 0x54);
    const long double dz = static_cast<long double>(At<float>(mine, 0x58)) -
                           At<float>(other, 0x58);
    const long double speed = ::nfs::SquareRoot(dx * dx + dy * dy + dz * dz);
    if (speed < NFS_OBJ(rdata_0089654C, .field_00)) {
        return;
    }
    alignas(16) unsigned char event[0x34];
    volatile float rounded = static_cast<float>(speed);
    At<float>(event, 0x8) = rounded;
    At<unsigned>(event, 0x10) = 0;
    At<float>(event, 0x14) = 0.0f;
    At<float>(event, 0x18) = 0.0f;
    At<unsigned>(event, 0x0) = 8;
    At<void*>(event, 0x4) = self;
    At<void*>(event, 0x20) = self;
    At<unsigned>(event, 0x10) = At<unsigned>(mine, 0x40);
    At<float>(event, 0x14) = At<float>(mine, 0x44);
    At<float>(event, 0x18) = At<float>(mine, 0x48);
    if (At<int>(mine, 0x228) == 2) {
        const unsigned moment = ::nfs::Named<Hash4c3980Fn>(&::nfs::HashString)(
            reinterpret_cast<const char*>(NFS_AT(rdata_00897474)));
        const unsigned kind = At<unsigned>(At<void*>(self, 0x34), 0x230);
        const unsigned seed[4] = {::nfs::math::vectorConstants.zeroWords[0],
                                  ::nfs::math::vectorConstants.zeroWords[1],
                                  ::nfs::math::vectorConstants.zeroWords[2],
                                  ::nfs::math::vectorConstants.zeroWords[3]};
        camera::GamePlayMomentMessage frame;
        auto* const message = frame.ConstructFromQuads(seed, seed, seed, kind, 0);
        message->subject = moment;
        ::nfs::Named<Deliver4c3980Fn>(&::nfs::frontend::Hermes_Message_Deliver)(message);
    }
    void* const router = NFS_OBJ(bss_00911F80);
    void* const handler =
        Slot<Handler4c3980Fn>(router, 0xc)(router, event);
    if (handler != nullptr) {
        Slot<Handle4c3980Fn>(handler, 0xc)(handler, event);
    }
}

}  // namespace nfs::audio


namespace nfs::audio {
namespace {
void* Field(void* base, unsigned offset) {
    return static_cast<unsigned char*>(base) + offset;
}

}  // namespace


}  // namespace nfs::audio



namespace nfs::audio {
namespace {

inline long double Wide(float value) { return value; }

inline float Narrow(long double value) {
    volatile float slot = static_cast<float>(value);
    return slot;
}

template <class T>
inline const T& At(const void* self, unsigned offset) {
    return *reinterpret_cast<const T*>(
        reinterpret_cast<const char*>(self) + offset);
}

inline float Constant(unsigned address) {
    return *reinterpret_cast<const float*>(address);
}

inline void** VtableOf(void* self) { return *reinterpret_cast<void***>(self); }

// 0x004BA510, already ours: the four fields of an interval. Thiscall,
// `ret 0x10`.
using StoreIntervalFn = void* NFS_THISCALL(void*, float, float, float, float);

// 0x004B0720, already ours: the interval read at +0x10 and answered at +0x14.
// Thiscall, bare ret, no stack arguments.
using InterpolateFn = void NFS_THISCALL(void*);

// 0x005D59F0, already ours: a keyed lookup in the map the object holds.
// Thiscall, `ret 0x4`.
using FindValueFn = void* NFS_THISCALL(void*, unsigned);

// The two virtual calls at 0x004C84AB and 0x004C84C7. The second answers on
// the register stack and the instruction behind it is `fcom`, so its answer
// goes into use at full width.
using OwnerOfFn = void* NFS_THISCALL(void*);
using ReadingFn = long double NFS_THISCALL(void*);

// 0x004C81E5 and 0x004C8414: the pair the cursor stands on, taken out of the
// entry at +0xC4 and the one twelve bytes after it.
void PublishPair(void* self, const void* entry) {
    alignas(4) unsigned char first[0x1c];
    alignas(4) unsigned char second[0x1c];

    // The times come out of the table as words and go in as words; the two
    // whole numbers go through `fild` and are narrowed by the stack slot the
    // call puts them in.
    const float from = At<const float>(entry, 0x0u);
    const float to = At<const float>(entry, 0xcu);
    ::nfs::Named<StoreIntervalFn>(&::nfs::math::StoreInterval)(
        first, static_cast<float>(At<const int>(entry, 0x4u)),
        static_cast<float>(At<const int>(entry, 0x10u)), from, to);
    ::nfs::Named<StoreIntervalFn>(&::nfs::math::StoreInterval)(
        second, static_cast<float>(At<const int>(entry, 0x8u)),
        static_cast<float>(At<const int>(entry, 0x14u)), from, to);

    // Both fields are read back as floats by the clamp below and written here
    // as words, so the store goes through StoreWord.
    ::nfs::StoreWord(first, 0x10u, At<const float>(self, 0xbcu));
    ::nfs::Named<InterpolateFn>(&::nfs::math::PublishClampedInterpolation)(first);
    ::nfs::StoreWord(self, 0xc8u, At<const unsigned>(first, 0x14u));

    ::nfs::StoreWord(second, 0x10u, At<const float>(self, 0xbcu));
    ::nfs::Named<InterpolateFn>(&::nfs::math::PublishClampedInterpolation)(second);
    ::nfs::StoreWord(self, 0xccu, At<const unsigned>(second, 0x14u));
}

// 0x004C80EF: the selector at +0xA4 less six, compared unsigned against six.
void PickTable(void* self) {
    At<const void*>(self, 0xc4u) = nullptr;
    const unsigned pick =
        static_cast<unsigned>(At<const int>(self, 0xa4u)) - 6u;
    const EnvelopeProfile profile = SelectEnvelopeProfile(pick);
    At<const void*>(self, 0xc4u) = profile.points;
    At<int>(self, 0xc0u) = profile.intervalCount;
}

}  // namespace

void NFS_THISCALL Step_4c80c0(void* self, float placed, float step) {
    if (At<const int>(self, 0xb8u) == 1) {
        const bool requested = At<const unsigned char>(self, 0xa0u) != 0;
        At<int>(self, 0xb8u) = 1;
        if (requested) {
            At<unsigned char>(self, 0xa0u) = 0;
            PickTable(self);
            const void* const entry = At<const void*>(self, 0xc4u);
            if (entry == nullptr) {
                goto advance;
            }
            At<int>(self, 0xb8u) = 2;
            PublishPair(self, entry);
            goto advance;
        }

        // 0x004C8261: nothing was asked for, so the walk is taken from the
        // world list instead.
        ::nfs::StoreWord(self, 0xbcu, placed);
        const int index =
            At<const int>(At<void*>(At<void*>(self, 0x14u), 0x34u), 0x250u);
        At<int>(self, 0xa8u) = index;
        if (index < 0) {
            return;
        }
        if (At<const unsigned char>(::nfs::audio::CurrentNISRevManager(), 0x88u) == 0) {
            return;
        }
        if (At<const int>(::nfs::audio::CurrentNISRevManager(),
                          8u * static_cast<unsigned>(index) + 8u) <= 1) {
            return;
        }
        ::nfs::StoreWord(self, 0xbcu, placed);
        At<int>(self, 0xb8u) = 2;
        At<int>(self, 0xc0u) =
            At<const int>(::nfs::audio::CurrentNISRevManager(),
                          8u * static_cast<unsigned>(index) + 8u) - 1;
        // A word, not a typed pointer: the walk below steps the same slot as
        // a byte pointer and reads it back as a void one.
        ::nfs::StoreWord(self, 0xc4u,
                         At<const void*>(::nfs::audio::CurrentNISRevManager(),
                                         8u * static_cast<unsigned>(index) +
                                             0xcu));
    }

advance:
    if (At<const int>(self, 0xb8u) == 2) {
        // 0x004C8392: mask 0x5 with `jp`, so a cursor that is not below the
        // thousandth replaces the walk's own rather than adding to it.
        if (placed < Constant(NFS_AT(earlySharedFloat0p001))) {
            At<float>(self, 0xbcu) =
                Narrow(Wide(step) + At<const float>(self, 0xbcu));
        } else {
            ::nfs::StoreWord(self, 0xbcu, placed);
        }

        // 0x004C83C4: mask 0x41 with `jne`, so only "above" walks on.
        const void* entry = At<const void*>(self, 0xc4u);
        if (At<const float>(self, 0xbcu) > At<const float>(entry, 0xcu)) {
            for (;;) {
                if (At<const int>(self, 0xb8u) == 1) {
                    goto countdown;
                }
                if (--At<int>(self, 0xc0u) == 0) {
                    At<int>(self, 0xb8u) = 1;
                } else {
                    ::nfs::StoreWord(self, 0xc4u,
                                     At<const char*>(self, 0xc4u) + 0xc);
                }
                entry = At<const void*>(self, 0xc4u);
                if (!(At<const float>(self, 0xbcu) >
                      At<const float>(entry, 0xcu))) {
                    break;
                }
            }
        }
        if (At<const int>(self, 0xb8u) == 1) {
            goto countdown;
        }
        PublishPair(self, At<const void*>(self, 0xc4u));
    } else if (At<const int>(self, 0xb8u) == 3) {
        // 0x004C8313: the record's own reading decides the second track
        // outright, and bounds the first to five hundred either side.
        void* const record = At<void*>(self, 0x18u);
        const float reading = At<const float>(record, 0x64u);
        // Mask 0x5 with `jp`: "unordered" goes with "not below".
        At<float>(self, 0xccu) = reading < At<const float>(self, 0x2cu)
                                     ? Constant(NFS_AT(earlySharedFloatHundred))
                                     : Constant(NFS_AT(sharedFloatZero));

        const float here = At<const float>(self, 0x2cu);
        const long double upper = Wide(reading) + Constant(NFS_AT(rdata_00896564));
        long double held;
        if (here > upper) {
            held = upper;
        } else {
            const long double lower = Wide(reading) - Constant(NFS_AT(rdata_00896564));
            held = here < lower ? lower : Wide(here);
        }
        At<float>(self, 0xc8u) = Narrow(held);
        goto published;
    } else {
        At<float>(self, 0xc8u) = Narrow(Wide(At<const float>(self, 0xc8u)) -
                                        Constant(NFS_AT(rdata_00896564)));
        At<float>(self, 0xccu) = Narrow(Wide(At<const float>(self, 0xccu)) -
                                        Constant(NFS_AT(rdata_0089654C)));
        goto published;
    }

countdown:
    // 0x004C8494: a reading somewhere between nought and one puts the walk on
    // hold. Every step of the way out is guarded, and any of them ends it.
    if (Global<const int>(::nfs::sim::RegisteredInterfaceIndices::Address(::nfs::sim::kWorldPlayerCountOffset)) != 0) {
        void* const holder = *Global<void**>(::nfs::sim::RegisteredInterfaceIndices::Address(::nfs::sim::kWorldPlayerWordsOffset));
        if (holder != nullptr) {
            OwnerOfFn* const reach =
                reinterpret_cast<OwnerOfFn*>(VtableOf(holder)[0x20 / 4]);
            void* const owner = reach(holder);
            if (owner != nullptr) {
                void* const found = ::nfs::Named<FindValueFn>(&::nfs::stl::SortedFindValue8)(
                    At<void*>(owner, 0x4u),
                        sim::RegisteredInterface::Key<sim::RegisteredInterface::Kind::Countdown>());
                if (found != nullptr) {
                    const long double reading =
                        reinterpret_cast<ReadingFn*>(
                            VtableOf(found)[0xc / 4])(found);
                    if (reading < Constant(NFS_AT(sharedUnitAndBaseInterface)) &&
                        reading > Constant(NFS_AT(sharedFloatZero))) {
                        At<int>(self, 0xb8u) = 3;
                    }
                }
            }
        }
    }

published:
    // 0x004C84F2: the first track between a thousand and ten thousand, the
    // second between nought and a hundred.
    const float firstTrack = At<const float>(self, 0xc8u);
    float bounded;
    if (firstTrack > Constant(NFS_AT(rdata_00896480))) {
        bounded = Constant(NFS_AT(sharedFloat10000)) < firstTrack ? Constant(NFS_AT(sharedFloat10000))
                                                     : firstTrack;
    } else {
        bounded = Constant(NFS_AT(rdata_00896480));
    }
    At<float>(self, 0xc8u) = bounded;

    const float secondTrack = At<const float>(self, 0xccu);
    float level;
    if (secondTrack > Constant(NFS_AT(sharedFloatZero))) {
        level = Constant(NFS_AT(earlySharedFloatHundred)) < secondTrack ? Constant(NFS_AT(earlySharedFloatHundred))
                                                    : secondTrack;
    } else {
        level = Constant(NFS_AT(sharedFloatZero));
    }
    At<float>(self, 0xccu) = level;
    ::nfs::StoreWord(self, 0x2cu, bounded);
    At<float>(self, 0x40u) = level;
    // 0x004C8588: mask 0x41 again, so "above" alone sets the byte.
    At<unsigned char>(self, 0x80u) = level > Constant(NFS_AT(rdata_00896484)) ? 1 : 0;
    // +0x48 and the record's +0x64 are stored as words here and read as floats
    // elsewhere -- by 0x004C8316 in the held branch above, and by whoever
    // takes +0x48 out of the record.
    ::nfs::StoreWord(self, 0x48u, level);

    At<float>(At<void*>(self, 0x18u), 0x60u) = level;
    ::nfs::StoreWord(At<void*>(self, 0x18u), 0x64u,
                     At<const unsigned>(self, 0x2cu));
    At<unsigned char>(At<void*>(self, 0x18u), 0x68u) =
        At<const unsigned char>(self, 0x80u) != 0 ? 1 : 0;
    At<unsigned>(At<void*>(self, 0x18u), 0x6cu) =
        At<const unsigned>(self, 0x8cu);
    At<unsigned>(At<void*>(self, 0x18u), 0x70u) =
        At<const unsigned>(self, 0x48u);
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x004c3980, nfs::audio::BlowBy_4c3980);
NFS_DIAGNOSTIC_CODE(0x004c3980, nfs::audio::BlowBy_4c3980);
NFS_BIND_CODE(0x004c80c0, nfs::audio::Step_4c80c0);
NFS_DIAGNOSTIC_CODE(0x004c80c0, nfs::audio::Step_4c80c0);
