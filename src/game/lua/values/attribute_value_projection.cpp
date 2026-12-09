#include "game/lua/values/attribute_value_projection.h"

#include <bit>
#include "game/attrib/collections/collection_handle.h"
#include "game/attrib/instances/default_value.h"

namespace nfs::lua {
namespace {
static_assert(offsetof(attrib::EntryCursor, value) == 0xc);

long double LoadFloat(const void* source) {
    long double value;
    __asm__ volatile("flds %1" : "=t"(value)
        : "m"(*static_cast<const float*>(source)) : "memory");
    return value;
}
long double LoadDouble(const void* source) {
    long double value;
    __asm__ volatile("fldl %1" : "=t"(value)
        : "m"(*static_cast<const double*>(source)) : "memory");
    return value;
}
long double LoadInt64(const void* source) {
    long double value;
    __asm__ volatile("fildq %1" : "=t"(value)
        : "m"(*static_cast<const long long*>(source)) : "memory");
    return value;
}
long double LoadInt32(const volatile unsigned* source) {
    long double value;
    __asm__ volatile("fildl %1" : "=t"(value) : "m"(*source) : "memory");
    return value;
}

Value* Top(ValueStack* state) {
    return static_cast<volatile ValueStack*>(state)->top;
}
void Advance(ValueStack* state) {
    // A value store may alias state->top, so advance its current value.
    Value* const current = Top(state);
    static_cast<volatile ValueStack*>(state)->top =
        reinterpret_cast<Value*>(reinterpret_cast<unsigned>(current) + 8u);
}
void StoreNumber(Value* top, long double value) {
    // This is the native FSTP32 rounding point, after the chosen tag/payload
    // publication boundary. No intermediate float argument is introduced.
    __asm__ volatile("fstps %0"
        : "=m"(static_cast<volatile Value*>(top)->payload)
        : "t"(value) : "st", "memory");
}
void PublishNumber(ValueStack* state, Value* top, long double value,
                   bool payloadFirst) {
    if (payloadFirst) StoreNumber(top, value);
    static_cast<volatile Value*>(top)->kind = 3;
    if (!payloadFirst) StoreNumber(top, value);
    Advance(state);
}
void PushNumber(AttributeValueRequest* request, long double value,
                bool payloadFirst) {
    ValueStack* const state = request->state;
    Value* const top = Top(state);
    PublishNumber(state, top, value, payloadFirst);
}
} // namespace

const void* AttributeValueProjection::Resolve(AttributeValueRequest* request,
                                              unsigned bytes) {
    attrib::EntryCursor* const cursor = request->cursor;
    const void* value = static_cast<volatile attrib::EntryCursor*>(cursor)->value;
    const int index = request->index;
    if (value == nullptr) {
        value = cursor->ValuePointer(index);
        if (value != nullptr) return value;
    } else if (index == 0) {
        return value;
    }
    return ::nfs::attrib::DefaultValuePtr(bytes);
}

void AttributeValueProjection::PushFloat(AttributeValueRequest* request) {
    const void* const value = Resolve(request, 4);
    PushNumber(request, LoadFloat(value), true);
}
void AttributeValueProjection::PushDouble(AttributeValueRequest* request) {
    const void* const value = Resolve(request, 8);
    PushNumber(request, LoadDouble(value), true);
}
void AttributeValueProjection::PushInt64(AttributeValueRequest* request) {
    const void* const value = Resolve(request, 8);
    PushNumber(request, LoadInt64(value), false);
}
void AttributeValueProjection::PushInt32(AttributeValueRequest* request) {
    const void* const value = Resolve(request, 4);
    PushNumber(request, LoadInt32(static_cast<const unsigned*>(value)), false);
}

__attribute__((noipa))
void AttributeValueProjection::PushSmallIncoming(AttributeValueRequest* request,
                                                volatile unsigned* incoming,
                                                SmallInteger kind) {
    const bool shortValue = kind == SmallInteger::Int16 || kind == SmallInteger::UInt16;
    const void* const value = Resolve(request, shortValue ? 2u : 1u);
    int integer = 0;
    switch (kind) {
    case SmallInteger::Int16: integer = *static_cast<const volatile short*>(value); break;
    case SmallInteger::Int8: integer = *static_cast<const volatile signed char*>(value); break;
    case SmallInteger::UInt16: integer = *static_cast<const volatile unsigned short*>(value); break;
    case SmallInteger::UInt8: integer = *static_cast<const volatile unsigned char*>(value); break;
    }
    *incoming = std::bit_cast<unsigned>(integer);
    ValueStack* const state = request->state;
    Value* const top = Top(state);
    // These four native operations load state/top before FILD of the replaced
    // caller word, then publish tag before the narrowed payload.
    const long double wide = LoadInt32(incoming);
    PublishNumber(state, top, wide, false);
}

__attribute__((noipa))
void AttributeValueProjection::PushUnsignedIncoming(AttributeValueRequest* request,
                                                   volatile unsigned* incoming) {
    const auto* value = static_cast<const volatile unsigned*>(Resolve(request, 4));
    const unsigned word = *value;
    *incoming = word;
    long double wide = LoadInt32(incoming);
    if (std::bit_cast<int>(word) < 0) {
        // Retain signed FILD + FADD(2^32), including x87 precision control.
        static const float bias = 4294967296.0f;
        __asm__ volatile("fadds %1" : "+t"(wide) : "m"(bias) : "memory");
    }
    PushNumber(request, wide, true);
}

void AttributeValueProjection::PushBoolean(AttributeValueRequest* request) {
    const auto* value = static_cast<const volatile unsigned char*>(Resolve(request, 1));
    const unsigned truth = *value != 0 ? 1u : 0u;
    ValueStack* const state = request->state;
    Value* const top = Top(state);
    static_cast<volatile Value*>(top)->kind = 1;
    static_cast<volatile Value*>(top)->payload = truth;
    Advance(state);
}

} // namespace nfs::lua
