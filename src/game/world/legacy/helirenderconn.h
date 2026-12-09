#pragma once

#include <cstddef>

namespace nfs::world {

struct HeliConstructionArguments;

// HeliRenderConn, as its methods read it (constructor 0x0075D810, Update
// 0x00739420, OnRender 0x007511E0). The words at +0x1B0 and +0x1B4 are
// initialized as raw F32 words and copied as integers by OnFetch
// 0x007394E0, and OnRender reads +0x1BC as an integer against the float the
// constructor plants. Adjacent working methods retain their existing field
// spellings; the lifetime owner uses a named raw-pose view. Native allocation
// and scalar deletion both use 0x1C0 bytes.
struct HeliRenderConn {
    unsigned field_0;
    unsigned char pad_4[0x24];
    int field_28;
    unsigned char pad_2c[0x4];
    unsigned field_30;
    void* field_34;
    unsigned char pad_38[0xc];
    void* field_44;
    unsigned char pad_48[0x8];
    float field_50;
    float field_54;
    float field_58;
    float field_5c;
    unsigned char field_60;
    unsigned char pad_61[0x13f];
    float field_1a0;
    float field_1a4;
    float field_1a8;
    unsigned char pad_1ac[0xc];
    float field_1b8;
    float field_1bc;

    static HeliRenderConn* ConstructIncoming(void* storage,
        const volatile HeliConstructionArguments& incoming);
    static HeliRenderConn* Create(void* request);
    void Destroy();
    static unsigned ServicePacketSize();
    HeliRenderConn* DeleteIncoming(const volatile unsigned char& flags);
};

static_assert(offsetof(HeliRenderConn, field_0) == 0x0);
static_assert(offsetof(HeliRenderConn, field_28) == 0x28);
static_assert(offsetof(HeliRenderConn, field_30) == 0x30);
static_assert(offsetof(HeliRenderConn, field_34) == 0x34);
static_assert(offsetof(HeliRenderConn, field_44) == 0x44);
static_assert(offsetof(HeliRenderConn, field_50) == 0x50);
static_assert(offsetof(HeliRenderConn, field_54) == 0x54);
static_assert(offsetof(HeliRenderConn, field_58) == 0x58);
static_assert(offsetof(HeliRenderConn, field_5c) == 0x5c);
static_assert(offsetof(HeliRenderConn, field_60) == 0x60);
static_assert(offsetof(HeliRenderConn, field_1a0) == 0x1a0);
static_assert(offsetof(HeliRenderConn, field_1a4) == 0x1a4);
static_assert(offsetof(HeliRenderConn, field_1a8) == 0x1a8);
static_assert(offsetof(HeliRenderConn, field_1b8) == 0x1b8);
static_assert(offsetof(HeliRenderConn, field_1bc) == 0x1bc);

static_assert(sizeof(HeliRenderConn) == 0x1c0);

}  // namespace nfs::world
