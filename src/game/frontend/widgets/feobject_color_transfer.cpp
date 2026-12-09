#include "game/frontend/widgets/feobject.h"

#include "core/hook.h"
#include "game/frontend/types/fe_color_channels.h"
#include "game/math/scalar/integer_conversion.h"

namespace nfs::frontend {
namespace {
typedef unsigned Word __attribute__((may_alias));
typedef void* Pointer __attribute__((may_alias));

template <class T>
volatile T& Field(void* storage, unsigned offset) {
    return *reinterpret_cast<volatile T*>(
        static_cast<unsigned char*>(storage) + offset);
}

unsigned PublishChannels(FEObject* object, const int* channels) {
    // WriteColor already preserves the physical reply of native 0x005B8390.
    return reinterpret_cast<unsigned>(object->WriteColor(channels, 0));
}
}  // namespace

unsigned FEObject::PublishColorFloatsFromCells(
    volatile unsigned* incoming, unsigned initialReply) {
    auto* const object = reinterpret_cast<FEObject*>(incoming[0]);
    if (object == nullptr) {
        return initialReply;
    }

    void* const source = reinterpret_cast<void*>(incoming[1]);
    FEColorChannels packed;
    volatile int* const channels = packed.components;
    // Native consumes stored F32 words in source order and stores indices 2/1/0/3.
    channels[2] = math::IntegerConversion::ToInt32FromFloatBits(
        Field<Word>(source, 0));
    channels[1] = math::IntegerConversion::ToInt32FromFloatBits(
        Field<Word>(source, 4));
    channels[0] = math::IntegerConversion::ToInt32FromFloatBits(
        Field<Word>(source, 8));
    channels[3] = math::IntegerConversion::ToInt32FromFloatBits(
        Field<Word>(source, 12));
    return PublishChannels(object, packed.components);
}

unsigned FEObject::PublishPackedColorFromCells(
    volatile unsigned* incoming, unsigned initialReply) {
    auto* const object = reinterpret_cast<FEObject*>(incoming[0]);
    if (object == nullptr) {
        return initialReply;
    }

    FEColorChannels packed;
    FEColorChannels* const channels = packed.AssignPacked(incoming[1]);
    return PublishChannels(object, channels->components);
}

unsigned FEObject::PublishColorChannelsFromCells(
    volatile unsigned* incoming, unsigned initialReply) {
    auto* const object = reinterpret_cast<FEObject*>(incoming[0]);
    if (object == nullptr) {
        return initialReply;
    }

    const int* const channels = reinterpret_cast<const int*>(incoming[1]);
    return PublishChannels(object, channels);
}

void* FEObject::CopyColorChannelsFromCells(volatile unsigned* incoming) {
    auto* const source = reinterpret_cast<FEObject*>(incoming[1]);
    if (source == nullptr) {
        auto* const destination = reinterpret_cast<FEColorChannels*>(incoming[0]);
        destination->AssignPacked(0);
        return destination;
    }

    void* const channels = Field<Pointer>(source, 0x2c);
    const unsigned first = Field<Word>(channels, 0);
    // Native reads destination only after the first source word. Subsequent
    // loads and stores are interleaved, including overlapping buffers.
    void* const destination = reinterpret_cast<void*>(incoming[0]);
    Field<Word>(destination, 0) = first;
    Field<Word>(destination, 4) = Field<Word>(channels, 4);
    Field<Word>(destination, 8) = Field<Word>(channels, 8);
    Field<Word>(destination, 12) = Field<Word>(channels, 12);
    return destination;
}

#define COLOR_PUBLISH_FRONT(Name, Body, ValueType)                            \
    unsigned FEObject::Name(FEObject*, ValueType) {                          \
        asm volatile(                                                      \
            "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"                \
            "leal 8(%%esp), %%eax\n\t"                                  \
            "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"                \
            "call %P0\n\t"                                                \
            "addl $8, %%esp\n\t.cfi_adjust_cfa_offset -8\n\t"             \
            "ret\n\t" : : "i"(&FEObject::Body));                         \
    }

// 0x00515780/0x005157E0/0x00515810: cdecl two words, bare RET. No original
// incoming cell is replaced, including on a callback or provider tail path.
COLOR_PUBLISH_FRONT(PublishColorFloats, PublishColorFloatsFromCells, const float*)
COLOR_PUBLISH_FRONT(PublishPackedColor, PublishPackedColorFromCells, unsigned)
COLOR_PUBLISH_FRONT(PublishColorChannels, PublishColorChannelsFromCells, const int*)
#undef COLOR_PUBLISH_FRONT

void* FEObject::CopyColorChannels(void*, FEObject*) {
    asm volatile(
        "leal 4(%%esp), %%eax\n\t"
        "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P0\n\t"
        "addl $4, %%esp\n\t.cfi_adjust_cfa_offset -4\n\t"
        "ret\n\t" : : "i"(&FEObject::CopyColorChannelsFromCells));
}
}  // namespace nfs::frontend

NFS_BIND_CODE(0x00515780, nfs::frontend::FEObject::PublishColorFloats);
NFS_DIAGNOSTIC_CODE(0x00515780, nfs::frontend::FEObject::PublishColorFloats);
NFS_BIND_CODE(0x005157e0, nfs::frontend::FEObject::PublishPackedColor);
NFS_DIAGNOSTIC_CODE(0x005157e0, nfs::frontend::FEObject::PublishPackedColor);
NFS_BIND_CODE(0x00515810, nfs::frontend::FEObject::PublishColorChannels);
NFS_DIAGNOSTIC_CODE(0x00515810, nfs::frontend::FEObject::PublishColorChannels);
NFS_BIND_CODE(0x00515830, nfs::frontend::FEObject::CopyColorChannels);
NFS_DIAGNOSTIC_CODE(0x00515830, nfs::frontend::FEObject::CopyColorChannels);
