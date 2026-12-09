#if defined(__x86_64__)
#include "game/audio/vehicle/skid_sound.h"
namespace nfs::audio {
void SkidSound::Update() { UpdateSkidSound(*this); }
void SkidSound::Publish() { PublishSkidSound(*this); }
}
#else
#include "core/original_data/shared/shared_numeric_constants.h"
#include "game/audio/vehicle/skid_sound.h"
#include "game/math/scalar/integer_conversion.h"
#include "core/original.h"
#include "core/x87.h"
#include "core/original_data/shared/objects.h"

namespace nfs::audio {
namespace {
template<class T> volatile T& Field(void* base, unsigned offset = 0) {
    return *reinterpret_cast<volatile T*>(static_cast<unsigned char*>(base) + offset);
}
volatile int& Parameter(SkidRecord* record, unsigned offset) {
    return Field<int>(record, offset);
}
int Clamp(int value, int low, int high) {
    if (value < low) return low;
    if (value > high) return high;
    return value;
}
int Signed(unsigned bits) { return __builtin_bit_cast(int, bits); }
unsigned Bits(int value) { return __builtin_bit_cast(unsigned, value); }
int ShiftedMagnitude(int first, int second) {
    unsigned a = Bits(first), b = Bits(second);
    if (first < 0) a = 0u - a;
    if (second < 0) b = 0u - b;
    const unsigned selected = Signed(b) > Signed(a) ? b : a;
    return Clamp(Signed(selected << 5), 0, 0x7fff);
}
int Slew(int value, int previous, unsigned amount) {
    const int high = Signed(Bits(previous) + amount);
    if (value > high) return high;
    const int low = Signed(Bits(previous) - amount);
    return value < low ? low : value;
}
int Midpoint(void* settings, unsigned high, unsigned low) {
    const long double first = Field<float>(settings, high);
    const long double second = Field<float>(settings, low);
    const long double half = *reinterpret_cast<volatile float*>(NFS_AT(sharedGeneralHalf));
    return math::IntegerConversion::ToInt32((first + second) * half);
}
int Speed(void* body) {
    const long double z = Field<float>(body, 0x58);
    const long double y = Field<float>(body, 0x54);
    const long double x = Field<float>(body, 0x50);
    const long double length = SquareRoot((x * x + y * y) + z * z);
    return math::IntegerConversion::ToInt32(length *
        *reinterpret_cast<volatile float*>(NFS_AT(sharedMilesPerHourPerMetrePerSecond)));
}
}
void SkidSound::Update() {
    auto* const fields = static_cast<volatile SkidSound*>(this);
    if (fields->enabled == 0) return;
    if (fields->record == nullptr) return;
    void* view = fields->levels;
    int value = view != nullptr ? static_cast<int>((Field<unsigned>(view, 8) >> 16) & 0x7fffu) : 0;
    Parameter(fields->record, 4) = Clamp(value, 0, 0x7fff);
    view = fields->levels;
    value = view != nullptr ? static_cast<int>((Field<unsigned>(view, 0xc) >> 16) & 0x7fffu) : 0;
    Parameter(fields->record, 8) = Clamp(value, 0, 0x7fff);
    view = fields->levels;
    value = view != nullptr ? static_cast<int>(Field<unsigned>(view, 0xc) & 0x7fffu) : 0;
    Parameter(fields->record, 0xc) = Clamp(value, 0, 0x7fff);
    view = fields->levels;
    value = view != nullptr ? static_cast<int>((Field<unsigned>(view, 0x10) >> 16) & 0x7fffu) : 0;
    Parameter(fields->record, 0x58) = Clamp(value, 0, 0x7fff);
    view = fields->levels;
    value = view != nullptr ? CodeAt<int(int)>(0x004ea620u)(
        static_cast<int>(Field<unsigned>(view, 0x10) & 0xffffu)) : 0;
    Parameter(fields->record, 0x18) = Clamp(value, -0x4000, 0x4000);
    view = fields->levels;
    if (view == nullptr) value = 0;
    else {
        const unsigned raw = Field<unsigned>(view);
        void* const world = *reinterpret_cast<void* volatile*>(NFS_AT(bss_00911FA8));
        value = Field<int>(Field<void*>(world, 0x24), 0x24) == 0
            ? 0 : static_cast<int>(raw >> 16);
    }
    Parameter(fields->record, 0x10) = Clamp(value, 0, 0xffff);

    using Lookup = void* NFS_THISCALL(void*, unsigned, int);
    using Default = void*(unsigned);
    void* const firstCollection = static_cast<unsigned char*>(fields->controller) + 0x8c;
    void* first = CodeAt<Lookup>(0x00454810u)(firstCollection, 0xd377b339u, 0);
    if (first == nullptr) first = CodeAt<Default>(0x006269b0u)(4);
    void* const secondCollection = static_cast<unsigned char*>(fields->controller) + 0x78;
    void* second = CodeAt<Lookup>(0x00454810u)(secondCollection, 0xd377b339u, 0);
    if (second == nullptr) second = CodeAt<Default>(0x006269b0u)(4);
    // Both callbacks precede either payload read; the maximum is unsigned.
    const unsigned firstValue = Field<unsigned>(first);
    const unsigned secondValue = Field<unsigned>(second);
    value = Signed(secondValue > firstValue ? secondValue : firstValue);
    Parameter(fields->record, 0x30) = Clamp(value, 0, 5);

    void* body = Field<void*>(fields->source, 0x34);
    value = Speed(body);
    Parameter(fields->record, 0x20) = Clamp(value, 0, 0x3e8);
    body = Field<void*>(fields->source, 0x34);
    value = math::IntegerConversion::ToInt32FromFloat(Field<float>(body, 0x240));
    Parameter(fields->record, 0x28) = Clamp(value, 0, 0x3ff);
    body = Field<void*>(fields->source, 0x34);
    value = math::IntegerConversion::ToInt32FromFloat(Field<float>(body, 0x23c));
    Parameter(fields->record, 0x2c) = Clamp(value, 0, 0x3ff);

    void* const settings = fields->controller;
    if (Field<unsigned char>(settings, 0xf1) == 0 && Field<unsigned char>(settings, 0xf0) == 0) {
        Parameter(fields->record, 0x34) = 0;
        Parameter(fields->record, 0x38) = 0;
        Parameter(fields->record, 0x3c) = 0;
        Parameter(fields->record, 0x40) = 0;
        Parameter(fields->record, 0x44) = 0;
        Parameter(fields->record, 0x48) = 0;
    } else {
        value = Midpoint(fields->controller, 0x30, 0x28);
        Parameter(fields->record, 0x34) = Clamp(value, -0x3ff, 0x3ff);
        value = Midpoint(fields->controller, 0x34, 0x2c);
        Parameter(fields->record, 0x38) = Clamp(value, -0x3ff, 0x3ff);
        value = Midpoint(fields->controller, 0x6c, 0x68);
        Parameter(fields->record, 0x3c) = Clamp(value, 0, 0x3ff);
        value = Midpoint(fields->controller, 0x40, 0x38);
        Parameter(fields->record, 0x40) = Clamp(value, -0x3ff, 0x3ff);
        value = Midpoint(fields->controller, 0x44, 0x3c);
        Parameter(fields->record, 0x44) = Clamp(value, -0x3ff, 0x3ff);
        value = Midpoint(fields->controller, 0x74, 0x70);
        Parameter(fields->record, 0x48) = Clamp(value, 0, 0x3ff);
    }
    SkidRecord* const final = fields->record;
    void* const inner = static_cast<volatile SkidRecord*>(final)->inner;
    if (inner != nullptr)
        CodeAt<void NFS_THISCALL(void*, void*)>(0x0083179cu)(inner,
            reinterpret_cast<unsigned char*>(final) + 4);
}
void SkidSound::Publish() {
    auto* const fields = static_cast<volatile SkidSound*>(this);
    SkidRecord* source = fields->record;
    if (source == nullptr) return;
    const int firstA = Parameter(source, 0x40);
    const int firstB = Parameter(source, 0x34);
    const int first = ShiftedMagnitude(firstA, firstB);
    static_cast<volatile SkidOutputs*>(fields->outputs)->front = first;
    static_cast<volatile SkidOutputs*>(fields->outputs)->frontCopy = first;
    source = fields->record;
    const int secondA = Parameter(source, 0x44);
    const int secondB = Parameter(source, 0x38);
    const int second = ShiftedMagnitude(secondA, secondB);
    SkidOutputs* output = fields->outputs;
    const int previous = static_cast<volatile SkidOutputs*>(output)->rear;
    static_cast<volatile SkidOutputs*>(output)->rear = Slew(second, previous, 0x1f4);
    const int wanted = first > second ? first : second;
    output = fields->outputs;
    const int settled = static_cast<volatile SkidOutputs*>(output)->combined;
    static_cast<volatile SkidOutputs*>(output)->combined = Slew(wanted, settled, 0xbb8);
}
}  // namespace nfs::audio

#endif
