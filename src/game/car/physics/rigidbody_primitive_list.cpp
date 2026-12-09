#include "game/car/physics/rigidbody_primitives.h"

#include "core/opaque.h"
#include "game/math/legacy/rawmath.h"
#include "game/memory/pools/fast_memory.h"

namespace nfs::car {
namespace {
using Word = unsigned __attribute__((may_alias));
using Float = float __attribute__((may_alias));
union FloatWord { float value; Word bits; };
template<class T> T Capture(const T& cell) {
    return static_cast<const volatile T&>(cell);
}
Word RoundedWord(long double value) {
    return FloatWord{.value = static_cast<float>(value)}.bits;
}
long double SquaredLength(const float* vector) {
    const auto* input = reinterpret_cast<const volatile Float*>(vector);
    const long double z = input[2];
    const long double y = input[1];
    const long double x = input[0];
    return (x * x + y * y) + z * z;
}
}

bool RigidBodyPrimitiveList::Add(RigidBodyPrimitiveParameters parameters) {
    return static_cast<unsigned char>(AddWord(parameters)) != 0;
}

unsigned RigidBodyPrimitiveList::AddWord(RigidBodyPrimitiveParameters parameters) {
    return AddArguments(parameters.dimensions, parameters.offset, parameters.surface,
        parameters.kind, parameters.orientation, parameters.flags, parameters.context);
}

unsigned RigidBodyPrimitiveList::AddArguments(const float*& actualDimensions,
    const float*& actualOffset, const unsigned* const& actualSurface,
    const unsigned& actualKind, const unsigned* const& actualOrientation,
    const unsigned& actualFlags, const unsigned* const& actualContext) {
    auto* primitive = static_cast<RigidBodyPrimitive*>(
        memory::FastMem::Global().Allocate(0x4c, nullptr));
    const float* const offsetVector = Capture(actualOffset);
    const float* const dimensionsVector = Capture(actualDimensions);
    if (primitive != nullptr) {
        const unsigned* const context = Capture(actualContext);
        const unsigned flags = Capture(actualFlags);
        const unsigned* const orientation = Capture(actualOrientation);
        const unsigned kind = Capture(actualKind);
        const unsigned* const surface = Capture(actualSurface);
        primitive->Initialize({dimensionsVector, offsetVector, surface, kind,
                               orientation, flags, context});
    } else {
        // The native allocation failure proceeds to its unguarded kind read.
        primitive = Opaque(static_cast<RigidBodyPrimitive*>(nullptr));
    }
    auto& fields = static_cast<volatile RigidBodyPrimitiveList&>(*this);
    auto& item = static_cast<volatile RigidBodyPrimitive&>(*primitive);
    auto* const sentinel = reinterpret_cast<RigidBodyPrimitive*>(this);
    if (item.kind == 2) {
        RigidBodyPrimitive* const head = fields.next;
        fields.next = primitive;
        static_cast<volatile RigidBodyPrimitive&>(*head).previous = primitive;
        item.previous = sentinel;
        item.next = head;
    } else {
        RigidBodyPrimitive* const tail = fields.previous;
        static_cast<volatile RigidBodyPrimitive&>(*tail).next = primitive;
        fields.previous = primitive;
        item.previous = tail;
        item.next = sentinel;
    }
    // The original reuses its first two physical argument cells as F32 scratch.
    auto& nearCell = *reinterpret_cast<volatile Word*>(&actualDimensions);
    auto& farCell = *reinterpret_cast<volatile Word*>(&actualOffset);
    nearCell = RoundedWord(SquaredLength(dimensionsVector));
    farCell = RoundedWord(SquaredLength(offsetVector));
    const long double farRoot = Named<math::SquareRootRawFn>(&math::SquareRootRaw)(
        FloatWord{.bits = farCell}.value);
    const Word nearWord = nearCell;
    farCell = RoundedWord(farRoot);
    const long double nearRoot = Named<math::SquareRootRawFn>(&math::SquareRootRaw)(
        FloatWord{.bits = nearWord}.value);
    const long double reach = nearRoot + FloatWord{.bits = farCell}.value;
    const float oldRadius = fields.radius;
    farCell = RoundedWord(oldRadius);
    const volatile bool keepRadius = static_cast<long double>(oldRadius) > reach;
    const long double selectedRadius = keepRadius ? FloatWord{.bits = farCell}.value : reach;
    const volatile unsigned oldCount = fields.count;
    fields.radius = static_cast<float>(selectedRadius);
    const unsigned updatedCount = oldCount + 1u;
    fields.count = updatedCount;
    // Native INC EAX followed by MOV AL,1 preserves the new count's upper bytes.
    return (updatedCount & 0xffffff00u) | 1u;
}

void RigidBodyPrimitiveList::Clear() {
    auto& list = static_cast<volatile RigidBodyPrimitiveList&>(*this);
    auto* const sentinel = reinterpret_cast<RigidBodyPrimitive*>(this);
    RigidBodyPrimitive* node = list.next;
    while (node != sentinel) {
        auto& item = static_cast<volatile RigidBodyPrimitive&>(*node);
        RigidBodyPrimitive* const next = item.next;
        RigidBodyPrimitive* const previous = item.previous;
        static_cast<volatile RigidBodyPrimitive&>(*previous).next = next;
        static_cast<volatile RigidBodyPrimitive&>(*next).previous = previous;
        memory::FastMem::Global().Free(node, 0x4c, nullptr);
        node = list.next;
    }
}
}  // namespace nfs::car
