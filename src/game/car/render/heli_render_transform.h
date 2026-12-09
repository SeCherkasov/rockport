#pragma once
#include <cstddef>
#include "core/original.h"

namespace nfs::car {
using HeliTransformWord = unsigned __attribute__((may_alias));
struct __attribute__((may_alias)) HeliTransformSource {
    unsigned char unk_00[0x0c];
    volatile HeliTransformWord unk_0c;
};
struct __attribute__((may_alias)) HeliTransformArguments {
    const volatile HeliTransformSource* volatile source;
    volatile HeliTransformWord unused;
};

// Borrowed connection view; this service owns no allocations or cleanup credits.
struct __attribute__((may_alias)) HeliRenderTransform {
    unsigned char unk_00[0x28];
    volatile int state;
    unsigned char unk_2c[8];
    const void* volatile basis;
    unsigned char unk_38[0x0c];
    void* volatile renderInfo;
    unsigned char unk_48[8];
    volatile HeliTransformWord localOffset[4];
    volatile unsigned char renderSuppressed;
    unsigned char unk_61[0x10f];
    volatile float worldFromModel[16];
    unsigned char unk_1b0[0x0c];
    volatile HeliTransformWord sourceWord;

    static void NFS_THISCALL Update(void* storage, unsigned source, unsigned unused);
    void UpdateIncoming(const volatile HeliTransformArguments& incoming);
private:
    void PrepareWorldFrame();
    void SubtractOffsetAndSettle(const float* offset);
};
static_assert(sizeof(HeliTransformArguments) == 8);
static_assert(offsetof(HeliTransformSource, unk_0c) == 0x0c);
static_assert(offsetof(HeliRenderTransform, state) == 0x28);
static_assert(offsetof(HeliRenderTransform, basis) == 0x34);
static_assert(offsetof(HeliRenderTransform, renderInfo) == 0x44);
static_assert(offsetof(HeliRenderTransform, localOffset) == 0x50);
static_assert(offsetof(HeliRenderTransform, renderSuppressed) == 0x60);
static_assert(offsetof(HeliRenderTransform, worldFromModel) == 0x170);
static_assert(offsetof(HeliRenderTransform, sourceWord) == 0x1bc);
static_assert(sizeof(HeliRenderTransform) == 0x1c0);
}  // namespace nfs::car
