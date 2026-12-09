#include "game/car/damage/smackabletrigger.h"
#include <bit>
#include "game/car/powertrain/engine_drivetrain.h"
#include "game/math/curves/parameter_graph.h"
#include "game/car/physics/rigidbody.h"
#include "game/car/physics/rigidbody_geometry.h"
#include "game/math/sampling/average_window.h"
#include "game/sim/clock.h"
#include "game/sim/model_object.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/math/legacy/rawmath.h"
#include "game/attrib/instances/attrib.h"
#include "game/memory/legacy/memory.h"
#include "game/stl/legacy/nodetraits.h"
#include "game/stl/trees/tree.h"
#include "game/car/effects/soundcar.h"
#include "game/car/suspension/suspensionracer.h"
#include "game/audio/legacy/soundcop.h"
#include "game/car/suspension/chassis.h"
#include "game/car/legacy/class_008ab7c0.h"
#include "game/car/damage/damagevehicle.h"
#include "game/car/parts/drawvehicle_part.h"
#include "game/car/powertrain/engineracer.h"
#include "game/car/powertrain/drivetrain_speedometer.h"
#include "game/car/physics/rbvehicle.h"
#include "game/car/legacy/resetcar.h"
#include "game/car/vehicles/simplechopper.h"
#include "game/car/suspension/suspensionsimple.h"
#include "game/car/suspension/suspensionspline.h"
#include "game/car/suspension/suspensiontraffic.h"
#include "game/car/suspension/suspensiontrailer.h"
#include "game/car/original_data/objects.h"
#include "core/original_data/shared/objects.h"

#include "game/attrib/instances/attrib.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::attrib {
unsigned NFS_THISCALL ArrayGetCount(const Array* array);
}  // namespace nfs::attrib
namespace nfs::car {
void* NFS_THISCALL Wheel_Wheel(void* self, unsigned flag);
}  // namespace nfs::car
namespace nfs::math {
}  // namespace nfs::math
namespace nfs::stl {
}  // namespace nfs::stl



namespace nfs::stl {

void* NFS_THISCALL SortedFindValue8(void* self, unsigned key);

}  // namespace nfs::stl


namespace nfs::math {

                        // 0x004018f0
float AbsoluteValue(float value);
                                         // 0x00401d10
float Clamp_401d70(float value, float low, float high);
                   // 0x00401d70

                                         // 0x005c5e80
float TableAngleScrubbed(float first, float second);
                      // 0x005cb5d0
                                                 // 0x006e8de0

}  // namespace nfs::math

namespace nfs::math {
float InverseLerp_401ae0(float value, float low, float high);
             // 0x00401ae0
void TransformVector_401670(const void* vector, const void* matrix,
                            void* out);
         // 0x00444fe0
void Transpose4x4_4665b0(const void* source, void* destination);
}  // namespace nfs::math

namespace nfs::car {

          // 0x004665b0
void* RecordAt_723c90(unsigned index);

}  // namespace nfs::car

namespace nfs::world {

unsigned NFS_THISCALL Notify_728920(void* self);

}  // namespace nfs::world

namespace nfs::attrib {

struct Bind_66b970;
template <class T>
CollectionHandle* NFS_THISCALL HandleBind(CollectionHandle* self, void* source,
                                          unsigned unknown_0c,
                                          void* unknown_00);

}  // namespace nfs::attrib

namespace nfs::shape8 {

template <unsigned Field, unsigned Slot>
void NFS_THISCALL ReleaseFieldVirtual(void* self);

}  // namespace nfs::shape8

namespace nfs::stl {

template <class T>
unsigned* NFS_THISCALL MapIndex(TreeOf<T>* self, const unsigned* key);

}  // namespace nfs::stl

namespace nfs::init {

template <unsigned Offset, unsigned Scale>
void NFS_THISCALL ExpandThreeShorts(void* self, float* result);

}  // namespace nfs::init

namespace nfs::math {

template <unsigned Pointer, unsigned First, unsigned Second, unsigned Third,
          unsigned FirstScale, unsigned SecondScale, unsigned ThirdScale>
float CombineTableEntries(void* self, unsigned char flag);

}  // namespace nfs::math

namespace nfs::sweep47 {

namespace {

template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}

template <class T>
const T& At(const void* self, unsigned offset) {
    return *reinterpret_cast<const T*>(
        static_cast<const unsigned char*>(self) + offset);
}

// Miles per hour into metres per second, out of .rdata at 0x00890958.
constexpr float kMilesPerHour = 0.44703f;

// A whole turn and half of one, out of .rdata at 0x008AABD8 and 0x008AABD4.
// They are the float pi the game ships, not the one a compiler would fold, so
// they are written to the bit rather than as an expression.
constexpr float kTurn = 6.2831855f;

// The floor a differential's demand has to clear before it is worth dividing
// by, out of .rdata at 0x008AABE0.
constexpr float kTinySum = 1e-06f;

// A half, out of .rdata at 0x008933D4, and the two conversions between
// revolutions per minute and radians per second, at 0x008A9398 and 0x008A9394.
constexpr float kHalf = 0.5f;
constexpr float kRadiansPerRevolution = 0.10471976f;
constexpr float kRevolutionsPerRadian = 9.549296f;

// The speed above which a tick starts watching the steering, out of .rdata at
// 0x008AAC18, and the two numbers the starting count is built from, at
// 0x008AB698 and 0x008AAC78.
constexpr float kSpeedFloor = 5.0f;
constexpr float kAmplitudeScale = 0.71428573f;
constexpr float kCycleBase = 1.5f;

// The tick's own limits, all in .data and so all read through their addresses.
// The last of the six is an integer operand -- the original reaches it with
// `fimul`, not `fmul` -- and reading it as a float would give 8.4e-45 instead
// of six.
constexpr unsigned kStrengthFloor = ::nfs::copy::at::data_008F8D07 + 0x5;
constexpr unsigned kSteeringLimit = ::nfs::copy::at::data_008F8D10;
constexpr unsigned kIdleLimit = ::nfs::copy::at::data_008F8D14;
constexpr unsigned kIdleSpeedLimit = ::nfs::copy::at::data_008F8D18;
constexpr unsigned kReload = ::nfs::copy::at::data_008F8D1C;
constexpr unsigned kCycleCount = ::nfs::copy::at::data_008F8D20;

// The generator the tick draws its number from.
constexpr unsigned kPicker = ::nfs::copy::at::data_008F8FA8;

// The first word of a message is the id the handlers switch on.
inline unsigned MessageId(const void* message) {
    return *static_cast<const unsigned*>(message);
}

// A message id kept in .data and filled at startup.
inline unsigned Guard(unsigned address) {
    return *reinterpret_cast<const unsigned*>(address);
}

// The lookup every handler performs. The map lives at owner+4 and the key is
// the address of the routine that builds the entry.
inline void* Bind(void* owner, unsigned key) {
    return nfs::stl::SortedFindValue8(At<void*>(owner, 0x4), key);
}

// Some classes hold the map itself rather than the owner that carries it.
inline void* BindIn(void* map, unsigned key) {
    return nfs::stl::SortedFindValue8(map, key);
}

// Others reach the owner through a subobject embedded at +0x48, whose second
// vtable slot answers with it.
using OwnerFn = void* NFS_THISCALL(void* self);
inline void* Owner48(void* self) {
    unsigned char* const sub = static_cast<unsigned char*>(self) + 0x48;
    unsigned char* const vtable = *reinterpret_cast<unsigned char**>(sub);
    return (*reinterpret_cast<OwnerFn**>(vtable + 0x4))(sub);
}

// Virtual slots the handlers below reach through. The offsets are byte
// offsets into the vtable, which is how the disassembler shows them.
template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    unsigned char* const vtable = *reinterpret_cast<unsigned char**>(object);
    return *reinterpret_cast<Fn**>(vtable + offset);
}

using StepFn = void* NFS_THISCALL(void* self);
using TellFn = void NFS_THISCALL(void* self, unsigned first, unsigned second);
// ---------------------------------------------------------------------------
// Family A: message handlers that re-cache pointers.
// ---------------------------------------------------------------------------
//
// Twenty-four of them. Every one is a member taking a pointer to a message,
// returning nothing, and ending in `ret 4`; the object arrives in ecx.
//
// Two shapes of guard appear and they are not interchangeable. Where the
// original tests the message id once and every arm returns, the id is read
// into a local and the arms are an else-if chain. Where the original re-reads
// the word before each test, the code below re-reads it too -- the lookups in
// between are virtual calls, and a handler that answers two ids in one pass is
// a different function from one that answers the first it matches.

using HandlerFn = void NFS_THISCALL(void* self, const void* message);

}  // namespace















// Two copies keep the map itself at +0x30 rather than the owner that carries
// it, and tell whatever they found about it straight away.
void NFS_THISCALL Rebind_67ec50(void* self, const void* message) {
    if (MessageId(message) == Guard(NFS_AT_INT(bss_0092C5E0))) {
        void* const made = BindIn(At<void*>(self, 0x30), CodeAddress(0x668400));
        At<void*>(self, 0xc0) = made;
        if (made != nullptr) {
            Slot<TellFn>(made, 0x4)(made, 0x0, 0xc100);
        }
    }
    ::nfs::CodeAt<HandlerFn>(0x0067b520u)(self, message);
}


namespace {

// ---------------------------------------------------------------------------
// Family B: constructors of the same classes.
// ---------------------------------------------------------------------------
//
// Chain to the base constructor with both arguments, plant the vtable words
// this level owns, then do the family-A lookups once so the fields start out
// bound. All five end in `ret 8` and answer with `this`.
//
// The vtable words are addresses in .rdata and stay addresses. The stores are
// in the original's order, which is not the order of the offsets: the base has
// just written +0x00 and +0x08 with its own tables and each level overwrites
// them before touching anything of its own.


}  // namespace

namespace {

// ---------------------------------------------------------------------------
// The rest: one-off bodies.
// ---------------------------------------------------------------------------

using VoidFn = void NFS_THISCALL(void* self);

}  // namespace

// Re-read one tuning value and put the record back the way it was. The tail is
// the "clear" arm of the routine above with the state forced to zero.
void NFS_THISCALL Reload_677830(void* self) {
    ::nfs::sim::ModelObject::EnsureServiceHandle(
        static_cast<::nfs::sim::ModelObject*>(self),
        reinterpret_cast<void*>(At<unsigned>(At<void*>(self, 0xac), 0x8)));

    attrib::CollectionHandle* const handle =
        reinterpret_cast<attrib::CollectionHandle*>(
            static_cast<unsigned char*>(self) + 0xa4);
    const void* value = attrib::GetValuePtr(handle, 0xc141f7f8u, 0);
    if (value == nullptr) {
        value = attrib::DefaultValuePtr(4);
    }
    At<unsigned>(self, 0xd4) = *static_cast<const unsigned*>(value);

    void* const owner = At<void*>(self, 0xf0);
    if (owner == nullptr) {
        return;
    }
    if (At<unsigned char>(self, 0xec) == 0) {
        return;
    }
    void* const record = nfs::car::RecordAt_723c90(At<unsigned>(owner, 0x2c));
    if (record != nullptr) {
        At<unsigned char>(record, 0x4) |= 0x10;
        nfs::world::Notify_728920(record);
    }
    At<unsigned char>(self, 0xec) = 0;
}

// A chain of seven multiplications with two calls feeding it. The order is the
// original's and is kept: on x87 every product but the last stays at extended
// precision, so regrouping them would not give the same bits.
//
// 0x008A938C is 1.3558, 0x008AAE88 is 0.7376 and 0x008A9390 is 0.00019040366.
float NFS_THISCALL Combine_6a1370(void* self) {
    auto* const obj = static_cast<::nfs::car::Class_008AB7C0*>(self);
    using PairFn = float(const void* first, float value);

    unsigned char* const left = static_cast<unsigned char*>(self) + 0x84;
    const float held = obj->field_e8;

    const float pair = ::nfs::CodeAt<PairFn>(0x00672fe0u)(left, held);
    float result = static_cast<float>(::nfs::car::EngineTuning::Boost({
                       reinterpret_cast<unsigned>(left),
                       reinterpret_cast<unsigned>(static_cast<unsigned char*>(self) + 0xc0),
                       std::bit_cast<unsigned>(held), 0x3f800000u, 0, 0})) +
                   1.0f;
    result *= pair;
    result *= 1.3558f;
    result *= obj->field_20;
    result *= obj->field_e8;
    result *= 0.7376f;
    result *= 0.00019040366f;
    return result;
}

// Read one record out of the database, bind a handle to it, and answer which
// of three states it describes. The record is reached through the handle's
// `base` word, which the original uses as a pointer here.
//
// A missing attribute is not a failure: the shared block of zeroes stands in,
// and every one of the three comparisons then reads 0.0 and answers zero.
int Classify_672f50(void* owner) {
    void* value = attrib::GetValuePtr(owner, 0xc92a0142u, 0);
    if (value == nullptr) {
        value = attrib::DefaultValuePtr(0xc);
    }

    attrib::CollectionHandle handle;
    attrib::HandleBind<attrib::Bind_66b970>(&handle, value, 0, nullptr);

    const void* const record = reinterpret_cast<const void*>(handle.base);
    int answer;
    if (At<float>(record, 0x18) > 0.0f || At<float>(record, 0x0) > 0.0f) {
        answer = (At<float>(record, 0xc) > 0.0f) ? 1 : 2;
    } else {
        answer = 0;
    }
    attrib::HandleRelease(&handle);
    return answer;
}

// Through the address rather than by name: the original makes a plain
// `call` here, and the call has to land on whatever stands at that
// address -- our body today, a neighbouring plugin's patch tomorrow.
using ArrayGetCountFn = decltype(::nfs::attrib::ArrayGetCount);

// Through the address rather than by name: the original makes a plain
// `call` here, and the call has to land on whatever stands at that
// address -- our body today, a neighbouring plugin's patch tomorrow.
using ::nfs::math::SquareRootRawFn;

// Remember one association, unless the tree already holds the same one. The
// tree this reads is the one that starts 0x1C bytes before this object; the
// one it writes is its own at +0xBC. Both are the eight-byte-value map that
// stl/mapindex.cpp and stl/treeinst.cpp instantiate, so both are called by
// name rather than through OriginalAt.
void NFS_THISCALL Remember_6857a0(void* self, unsigned key, unsigned value) {
    using Node = nfs::stl::Node18;

    auto* const source = reinterpret_cast<nfs::stl::TreeOf<Node>*>(
        static_cast<unsigned char*>(self) - 0x1c);
    unsigned wanted = key;
    nfs::stl::NodeOf<Node>* found = nullptr;

    bool known = false;
    if (*nfs::stl::Find<Node>(source, &found, &wanted) != source->head) {
        const unsigned held = *nfs::stl::MapIndex<Node>(source, &wanted);
        if (held != 0 &&
            At<unsigned>(reinterpret_cast<void*>(held), 0x3c) == value) {
            known = true;
        }
    }

    if (!known) {
        auto* const own = reinterpret_cast<nfs::stl::TreeOf<Node>*>(
            static_cast<unsigned char*>(self) + 0xbc);
        *nfs::stl::MapIndex<Node>(own, &key) = value;
        At<unsigned char>(self, 0xc8) = 1;
    }
}

// Insertion sort over records of 0x30 bytes, keyed on the float at +0x1C, in
// descending order: the backward walk goes on while the record being placed is
// greater than the one it is looking at.
//
// The backward walk has no lower bound, and that is not an oversight -- it is
// std::__unguarded_linear_insert, and the branch above it is what guarantees
// the first record stops it. The two equality checks before the rotate are the
// original's; the second of them can never fire, because the two pointers are
// always 0x30 apart.
void InsertionSortByKey_6b54b0(unsigned char* first, unsigned char* last) {
    using RotateFn = void(unsigned char* position, unsigned char* item,
                          unsigned char* end, unsigned zero, unsigned also);

    if (first == last) {
        return;
    }
    unsigned char* current = first + 0x30;
    if (current == last) {
        return;
    }
    unsigned char* next = current + 0x30;

    do {
        unsigned char* position;
        if (At<float>(current, 0x1c) > At<float>(first, 0x1c)) {
            position = first;
        } else {
            position = current;
            unsigned char* probe = current;
            for (;;) {
                probe -= 0x30;
                if (!(At<float>(current, 0x1c) > At<float>(probe, 0x1c))) {
                    break;
                }
                position = probe;
            }
        }
        if (position != current && current != next) {
            ::nfs::CodeAt<RotateFn>(0x00695f50u)(position, current, next, 0, 0);
        }
        current += 0x30;
        next += 0x30;
    } while (current != last);
}

// Through the address rather than by name: the original makes a plain
// `call` here, and the call has to land on whatever stands at that
// address -- our body today, a neighbouring plugin's patch tomorrow.
using TableAngleScrubbedFn = decltype(::nfs::math::TableAngleScrubbed);

// 0x00697180 -- the velocity of a point of the body this object is attached
// to, written into the caller's vector.
//
// The attachment offset at +0xA8 is rotated by the body's basis at +0x70 and
// added to the body's position at +0x10, which gives the attachment in world
// space; the argument point is measured from it. That difference crossed with
// the body's angular velocity at +0x30 and added to its linear velocity at
// +0x20 is the answer.
//
// The cross product is `w x d`, not `d x w`: the first component is
// `dz*w.y - dy*w.z`, which is the second row of the matrix form, and the sign
// of every component follows from that.
//
// Where the original spills a value to the stack and reads it back, the code
// below uses a float local; where it keeps the value in a register across the
// next operation, it uses `long double`. That is not decoration -- the x87
// register holds more bits than the slot, and the two differ in the last
// place.

// 0x006a1a10 -- run the sampler over the last entry of one attribute array and
// hold its answer under a ceiling read from another.
//
// The count of the array at +0xA8 selects the entry: the sampler is asked for
// index count-1, and an empty array answers zero outright without asking.
//
// The ceiling comes from the array embedded at +0x2C of the object at +0x94,
// through the same inlined bounds check as everywhere else in this file, and
// is scaled by 0.44703 -- miles per hour into metres per second.
//
// A ceiling that is not above zero is no ceiling at all and the sampler's
// answer stands. Otherwise the two are compared with `fcom; test ah,0x5; jnp`,
// which takes the sampler's answer only when it is strictly below; equal, and
// unordered, hand back the ceiling.
long double NFS_THISCALL Limit_6a1a10(void* self) {
    const unsigned count = ::nfs::Named<ArrayGetCountFn>(&::nfs::attrib::ArrayGetCount)(
        At<attrib::Array*>(self, 0xa8));
    if (count == 0u) {
        return 0.0f;
    }

    void* const source = At<void*>(self, 0x94);
    const void* value = nullptr;
    if (::nfs::Named<ArrayGetCountFn>(&::nfs::attrib::ArrayGetCount)(
        reinterpret_cast<const attrib::Array*>(
            static_cast<unsigned char*>(source) + 0x2c)) == 0u) {
        value = attrib::DefaultValuePtr(4);
    } else {
        value = static_cast<const unsigned char*>(source) + 0x34;
    }
    volatile float ceiling =
        static_cast<long double>(*static_cast<const float*>(value)) * kMilesPerHour;

    const unsigned rpmBits = At<unsigned>(At<void*>(self, 0x94), 0x58);
    const long double answer = car::DrivetrainSpeedometer::Read(
        &At<attrib::CollectionHandle>(self, 0xa0),
        &At<attrib::CollectionHandle>(self, 0x8c),
        &At<attrib::CollectionHandle>(self, 0xb4), rpmBits, count - 1u, 0u);

    if (!(ceiling > 0.0f)) {
        return answer;
    }
    return (answer < ceiling) ? answer : ceiling;
}




}  // namespace nfs::sweep47

NFS_BIND_CODE(0x00672f50, nfs::sweep47::Classify_672f50);
NFS_DIAGNOSTIC_CODE(0x00672f50, nfs::sweep47::Classify_672f50);
NFS_BIND_CODE(0x00677830, nfs::sweep47::Reload_677830);
NFS_DIAGNOSTIC_CODE(0x00677830, nfs::sweep47::Reload_677830);
NFS_BIND_CODE(0x0067ec50, nfs::sweep47::Rebind_67ec50);
NFS_DIAGNOSTIC_CODE(0x0067ec50, nfs::sweep47::Rebind_67ec50);
NFS_BIND_CODE(0x006857a0, nfs::sweep47::Remember_6857a0);
NFS_DIAGNOSTIC_CODE(0x006857a0, nfs::sweep47::Remember_6857a0);
NFS_BIND_CODE(0x006a1370, nfs::sweep47::Combine_6a1370);
NFS_DIAGNOSTIC_CODE(0x006a1370, nfs::sweep47::Combine_6a1370);
NFS_BIND_CODE(0x006a1a10, nfs::sweep47::Limit_6a1a10);
NFS_DIAGNOSTIC_CODE(0x006a1a10, nfs::sweep47::Limit_6a1a10);
NFS_BIND_CODE(0x006b54b0, nfs::sweep47::InsertionSortByKey_6b54b0);
NFS_DIAGNOSTIC_CODE(0x006b54b0, nfs::sweep47::InsertionSortByKey_6b54b0);
