#include "core/field.h"
#include "game/anim/resources/animation_allocator_storage.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/anim/channels/eagl4anim_csiseventchannel.h"
#include "game/anim/channels/child_channel_group.h"
#include "core/original_data/shared/objects.h"

namespace nfs::sweep21 {

namespace {

template <class T>
inline T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}

template <class T>
inline T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// The slot of the vtable an object carries at offset zero.
template <class Fn>
inline Fn* Slot(void* object, unsigned offset) {
    return *reinterpret_cast<Fn**>(*reinterpret_cast<unsigned char**>(object) +
                                   offset);
}

inline float Constant(unsigned address) {
    return *reinterpret_cast<const float*>(address);
}

// fsqrt on what is already on the x87 stack: the original spells it as one
// instruction, and sqrtf would be a library call the original does not make.
inline float SquareRoot(float value) {
    float result;
    __asm__("fsqrt" : "=t"(result) : "0"(value));
    return result;
}

// The manager every member of the first family reaches through.
inline void* Manager() { return ::nfs::anim::CurrentAnimationChannelManager(); }

}  // namespace

// 0x0048F370 -- 122 bytes. Four arguments, two of them scaled, child slot
// 0x24, answer the OR of what the children say.
unsigned char NFS_THISCALL ForEachChildFour(void* self, float first,
                                            float second, void* third,
                                            void* fourth) {
    auto* const object = static_cast<::nfs::anim::ChildChannelGroup*>(self);
    void* const descriptor = At<void*>(self, 0xc);
    unsigned char answer = 0;
    if (At<void*>(self, 0x10) == nullptr) {
        ::nfs::anim::ChildChannelGroup::Resolve(self);
    }
    if (object->field_14 != 0) {
        const float scale = static_cast<float>(object->field_15);
        first = first * scale;
        second = scale * second;
    }
    for (int index = static_cast<int>(At<unsigned short>(descriptor, 0x8)) - 1;
         index >= 0; --index) {
        void* const child = At<void**>(self, 0x10)[index];
        answer |= Slot<unsigned char NFS_THISCALL(void*, float, float, void*,
                                                  void*)>(child, 0x24)(
            child, first, second, third, fourth);
    }
    return answer;
}

// 0x0048F3F0 (child slot 0x18) and 0x0048F460 (child slot 0x30) -- 101 bytes
// each. Three arguments, the first of them scaled.
template <unsigned ChildSlot>
unsigned char NFS_THISCALL ForEachChildThree(void* self, float first,
                                             void* second, void* third) {
    auto* const object = static_cast<::nfs::anim::ChildChannelGroup*>(self);
    void* const descriptor = At<void*>(self, 0xc);
    unsigned char answer = 0;
    if (At<void*>(self, 0x10) == nullptr) {
        ::nfs::anim::ChildChannelGroup::Resolve(self);
    }
    if (object->field_14 != 0) {
        first = static_cast<float>(object->field_15) * first;
    }
    for (int index = static_cast<int>(At<unsigned short>(descriptor, 0x8)) - 1;
         index >= 0; --index) {
        void* const child = At<void**>(self, 0x10)[index];
        answer |=
            Slot<unsigned char NFS_THISCALL(void*, float, void*, void*)>(
                child, ChildSlot)(child, first, second, third);
    }
    return answer;
}

// 0x0048F4D0 (0x28), 0x0048F530 (0x20), 0x0048F590 (0x2C) and 0x0048F670
// (0x1C) -- two arguments, the first scaled. The last of the four does not
// resolve lazily; Lazy says which.
template <unsigned ChildSlot, unsigned Lazy>
unsigned char NFS_THISCALL ForEachChildTwo(void* self, float first,
                                           void* second) {
    auto* const object = static_cast<::nfs::anim::ChildChannelGroup*>(self);
    void* const descriptor = At<void*>(self, 0xc);
    unsigned char answer = 0;
    if (Lazy != 0u && At<void*>(self, 0x10) == nullptr) {
        ::nfs::anim::ChildChannelGroup::Resolve(self);
    }
    if (object->field_14 != 0) {
        first = static_cast<float>(object->field_15) * first;
    }
    for (int index = static_cast<int>(At<unsigned short>(descriptor, 0x8)) - 1;
         index >= 0; --index) {
        void* const child = At<void**>(self, 0x10)[index];
        answer |= Slot<unsigned char NFS_THISCALL(void*, float, void*)>(
            child, ChildSlot)(child, first, second);
    }
    return answer;
}

// 0x0048F5F0 -- 120 bytes. Stop at the first child that says yes, and undo the
// scale on the float the child wrote. No lazy resolve.
bool NFS_THISCALL FirstChildHit(void* self, void* first, float second,
                                float* third) {
    auto* const object = static_cast<::nfs::anim::ChildChannelGroup*>(self);
    void* const descriptor = At<void*>(self, 0xc);
    if (object->field_14 != 0) {
        second = static_cast<float>(object->field_15) * second;
    }
    for (int index = static_cast<int>(At<unsigned short>(descriptor, 0x8)) - 1;
         index >= 0; --index) {
        void* const child = At<void**>(self, 0x10)[index];
        if (Slot<unsigned char NFS_THISCALL(void*, void*, float, float*)>(
                child, 0x34)(child, first, second, third) != 0) {
            if (object->field_14 != 0) {
                third[0] = third[0] /
                           static_cast<float>(object->field_15);
            }
            return true;
        }
    }
    return false;
}

// 0x0048F700 -- 55 bytes. The first child that answers with anything.
void* NFS_THISCALL FirstChildAnswer(void* self) {
    void* const descriptor = At<void*>(self, 0xc);
    if (At<void*>(self, 0x10) == nullptr) {
        ::nfs::anim::ChildChannelGroup::Resolve(self);
    }
    for (int index = static_cast<int>(At<unsigned short>(descriptor, 0x8)) - 1;
         index >= 0; --index) {
        void* const child = At<void**>(self, 0x10)[index];
        void* const answer =
            Slot<void* NFS_THISCALL(void*)>(child, 0x38)(child);
        if (answer != nullptr) {
            return answer;
        }
    }
    return nullptr;
}

// 0x0048FD20 and 0x0048FDC0 -- 94 bytes each, the same body byte for byte.
// Point the object at a new source, keeping the scratch buffer when the new
// source is narrower than the old one and asking the manager for a new one
// otherwise.
void NFS_THISCALL RebindSource(void* self, void* source) {
    void* const buffer = At<void*>(self, 0x14);
    unsigned short width = 0;
    bool allocate = true;

    if (buffer != nullptr) {
        void* const current = At<void*>(self, 0xc);
        const unsigned short* const held =
            static_cast<const unsigned short*>(At<void*>(current, 0x4));
        const unsigned short* const wanted =
            static_cast<const unsigned short*>(At<void*>(source, 0x4));
        width = *wanted;
        if (width < *held) {
            allocate = false;
        } else {
            void* const manager = Manager();
            Slot<void NFS_THISCALL(void*, void*)>(manager, 0x18)(manager,
                                                                 buffer);
            width = *static_cast<const unsigned short*>(At<void*>(source, 0x4));
        }
    } else {
        width = *static_cast<const unsigned short*>(At<void*>(source, 0x4));
    }

    if (allocate) {
        void* const manager = Manager();
        At<void*>(self, 0x14) =
            Slot<void* NFS_THISCALL(void*, unsigned)>(manager, 0x14)(
                manager, static_cast<unsigned>(width) * 4u);
    }
    At<void*>(self, 0xc) = source;
    At<int>(self, 0x10) = -1;
}

// ---------------------------------------------------------------------------
// 0x0048F830 -- 347 bytes.
//
// Read a run of bit fields out of a stream and hand the results to one
// handler. The record the key names lives twelve bytes apart in the table the
// object holds at +0x8, and that same table carries the widths at +0x8 of
// itself and the bases at +0x4. Every field is as many bits wide as its byte
// of the width array says; the value read is added to the base of the field.
//
// The frame below is the block of locals the original builds on the stack and
// hands to the handler by address; the handler gets the block, and then the
// address of the field at +0x10 of it, which is what the original pushes.

struct DecodeFrame {
    unsigned count;
    unsigned field04;
    unsigned field08;
    unsigned field0c;
    void* field10;
    unsigned short field14;
    unsigned short pad16;
    unsigned field18;
    unsigned* field1c;
    unsigned values[256];
};

void NFS_THISCALL EAGL4Anim_CsisEventChannel_HandleEvents(void* self, void* target, void* const* handlers,
                               void* payload, const void* key) {
    auto* const csisEventChannel = static_cast<::nfs::anim::EAGL4Anim_CsisEventChannel*>(self);
    unsigned char* const table = csisEventChannel->field_8;
    void* const record =
        table + static_cast<unsigned>(
                    *static_cast<const unsigned short*>(key)) * 12u;

    DecodeFrame frame;
    frame.count = At<unsigned>(record, 0xc);
    frame.field04 = At<unsigned>(const_cast<void*>(key), 0x4);
    frame.field08 = 0;
    frame.field0c = 0;
    frame.field10 = payload;
    frame.field14 = At<unsigned short>(record, 0x12);
    frame.pad16 = 0;
    frame.field18 = At<unsigned short>(record, 0x10);
    frame.field1c = frame.values;

    const unsigned short which = At<unsigned short>(const_cast<void*>(key), 0x2);
    const unsigned char* stream =
        csisEventChannel->field_10 +
        At<const unsigned short*>(self, 0xc)[which];

    const unsigned char* const widths = At<const unsigned char*>(table, 0x8);
    const unsigned* const bases = At<const unsigned*>(table, 0x4);
    const unsigned base = At<unsigned>(record, 0x14);
    const int total = static_cast<int>(At<unsigned short>(record, 0x10));

    int bit = 0;
    for (int index = 0; index < total; ++index) {
        const unsigned place =
            base + static_cast<unsigned short>(static_cast<unsigned>(index));
        int remaining = static_cast<int>(widths[place]);
        unsigned accumulated = 0;
        int shift = 0;
        do {
            int take = 8 - bit;
            if (remaining <= take) {
                take = remaining;
            }
            const unsigned mask = (1u << take) - 1u;
            accumulated |= ((static_cast<unsigned>(*stream) >> bit) & mask)
                           << shift;
            bit += take;
            remaining -= take;
            shift += take;
            if (bit >= 8) {
                bit = 0;
                ++stream;
            }
        } while (remaining > 0);
        frame.values[index] = bases[place] + accumulated;
    }

    void* const handler = handlers[frame.count];
    if (handler != nullptr) {
        Slot<void NFS_THISCALL(void*, void*, void*, void*)>(handler, 0x0)(
            handler, target, &frame, &frame.field10);
    }
}

// ---------------------------------------------------------------------------
// 0x0049AC00 (sources at +0x20 and +0x24, weight at +0x28) and 0x0049C390
// (+0x10, +0x14, +0x18) -- 283 bytes each.
//
// Ask both sources for a two-component sample and mix them by the weight; then
// restore the length, which is the mix of the two lengths rather than the
// length of the mix. A zero weight is the first sample untouched, and a mix
// that comes out of length zero is left alone.

template <unsigned First, unsigned Second, unsigned Weight>
bool NFS_THISCALL BlendTwoSamples(void* self, void* query, void*, float* out) {
    float firstSample[2];
    void* const firstSource = At<void*>(self, First);
    if (Slot<unsigned char NFS_THISCALL(void*, void*, float*)>(firstSource,
                                                               0x20)(
            firstSource, query, firstSample) == 0) {
        return false;
    }

    const float weight = At<float>(self, Weight);
    if (weight == Constant(NFS_AT(sharedFloatZero))) {
        out[0] = firstSample[0];
        out[1] = firstSample[1];
        return true;
    }

    float secondSample[2];
    void* const secondSource = At<void*>(self, Second);
    if (Slot<unsigned char NFS_THISCALL(void*, void*, float*)>(secondSource,
                                                               0x20)(
            secondSource, query, secondSample) == 0) {
        return false;
    }

    const float rest = Constant(NFS_AT(sharedUnitAndBaseInterface)) - weight;
    out[0] = secondSample[0] * weight + firstSample[0] * rest;
    out[1] = secondSample[1] * weight + firstSample[1] * rest;

    const float length = SquareRoot(out[0] * out[0] + out[1] * out[1]);
    if (length == Constant(NFS_AT(sharedFloatZero))) {
        return true;
    }

    const float firstLength = SquareRoot(firstSample[0] * firstSample[0] +
                                         firstSample[1] * firstSample[1]);
    const float secondLength = SquareRoot(secondSample[0] * secondSample[0] +
                                          secondSample[1] * secondSample[1]);
    const float scale = (firstLength * rest + secondLength * weight) / length;
    out[0] = scale * out[0];
    out[1] = scale * out[1];
    return true;
}

}  // namespace nfs::sweep21

NFS_BIND_CODE(0x0048f370, nfs::sweep21::ForEachChildFour);
NFS_DIAGNOSTIC_CODE(0x0048f370, nfs::sweep21::ForEachChildFour);
NFS_BIND_CODE(0x0048f3f0, nfs::sweep21::ForEachChildThree<0x18u>);
NFS_DIAGNOSTIC_CODE(0x0048f3f0, nfs::sweep21::ForEachChildThree<0x18u>);
NFS_BIND_CODE(0x0048f460, nfs::sweep21::ForEachChildThree<0x30u>);
NFS_DIAGNOSTIC_CODE(0x0048f460, nfs::sweep21::ForEachChildThree<0x30u>);
NFS_BIND_CODE(0x0048f4d0, nfs::sweep21::ForEachChildTwo<0x28u, 1u>);
NFS_DIAGNOSTIC_CODE(0x0048f4d0, nfs::sweep21::ForEachChildTwo<0x28u, 1u>);
NFS_BIND_CODE(0x0048f530, nfs::sweep21::ForEachChildTwo<0x20u, 1u>);
NFS_DIAGNOSTIC_CODE(0x0048f530, nfs::sweep21::ForEachChildTwo<0x20u, 1u>);
NFS_BIND_CODE(0x0048f590, nfs::sweep21::ForEachChildTwo<0x2cu, 1u>);
NFS_DIAGNOSTIC_CODE(0x0048f590, nfs::sweep21::ForEachChildTwo<0x2cu, 1u>);
NFS_BIND_CODE(0x0048f5f0, nfs::sweep21::FirstChildHit);
NFS_DIAGNOSTIC_CODE(0x0048f5f0, nfs::sweep21::FirstChildHit);
NFS_BIND_CODE(0x0048f670, nfs::sweep21::ForEachChildTwo<0x1cu, 0u>);
NFS_DIAGNOSTIC_CODE(0x0048f670, nfs::sweep21::ForEachChildTwo<0x1cu, 0u>);
NFS_BIND_CODE(0x0048f700, nfs::sweep21::FirstChildAnswer);
NFS_DIAGNOSTIC_CODE(0x0048f700, nfs::sweep21::FirstChildAnswer);
NFS_BIND_CODE(0x0048f830, nfs::sweep21::EAGL4Anim_CsisEventChannel_HandleEvents);
NFS_DIAGNOSTIC_CODE(0x0048f830, nfs::sweep21::EAGL4Anim_CsisEventChannel_HandleEvents);
NFS_BIND_CODE(0x0048fd20, nfs::sweep21::RebindSource);
NFS_DIAGNOSTIC_CODE(0x0048fd20, nfs::sweep21::RebindSource);
NFS_BIND_CODE(0x0048fdc0, nfs::sweep21::RebindSource);
NFS_DIAGNOSTIC_CODE(0x0048fdc0, nfs::sweep21::RebindSource);
NFS_BIND_CODE(0x0049ac00, nfs::sweep21::BlendTwoSamples<0x20u, 0x24u, 0x28u>);
NFS_DIAGNOSTIC_CODE(0x0049ac00, nfs::sweep21::BlendTwoSamples<0x20u, 0x24u, 0x28u>);
NFS_BIND_CODE(0x0049c390, nfs::sweep21::BlendTwoSamples<0x10u, 0x14u, 0x18u>);
NFS_DIAGNOSTIC_CODE(0x0049c390, nfs::sweep21::BlendTwoSamples<0x10u, 0x14u, 0x18u>);
