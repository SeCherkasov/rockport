#pragma once

#include <cstddef>

namespace nfs::audio {

// SoundConn::Pkt_Car_Service, as its methods read it. Offsets are from the
// bodies at 0x004AE3F0, 0x004AE660; `this` is the object itself in each. The
// size is not known.
struct SoundConn_Pkt_Car_Service {
    unsigned field_0;
    unsigned field_4;
    unsigned field_8;
    unsigned field_c;
    unsigned field_10;
    unsigned field_14;
    int field_18;
    unsigned char pad_1c[0x10];
    int field_2c;
    unsigned char field_30;
    unsigned char pad_31[0x3];
    unsigned field_34;
    unsigned field_38;
    unsigned field_3c;
    unsigned char pad_40[0x54];
    void* field_94;
    unsigned field_98;
    unsigned field_9c;
    unsigned field_a0;
    unsigned field_a4;
    unsigned field_a8;
    unsigned field_ac;
    unsigned field_b0;
    unsigned field_b4;
    unsigned field_b8;
    unsigned field_bc;
    unsigned field_c0;
    unsigned field_c4;
    unsigned field_c8;
    unsigned field_cc;
    unsigned field_d0;
    unsigned field_d4;
    unsigned char field_d8;
    unsigned char field_d9;
    unsigned char field_da;
    unsigned char pad_db[0x5];
    unsigned char field_e0;
    unsigned char pad_e1[0x3];
    unsigned field_e4;
    unsigned field_e8;
    unsigned char field_ec;
    unsigned char field_ed;
    unsigned char field_ee;
    unsigned char field_ef;
    unsigned field_f0;
    unsigned field_f4;
    unsigned field_f8;
};
static_assert(offsetof(SoundConn_Pkt_Car_Service, field_0) == 0x0);
static_assert(offsetof(SoundConn_Pkt_Car_Service, field_4) == 0x4);
static_assert(offsetof(SoundConn_Pkt_Car_Service, field_8) == 0x8);
static_assert(offsetof(SoundConn_Pkt_Car_Service, field_c) == 0xc);
static_assert(offsetof(SoundConn_Pkt_Car_Service, field_10) == 0x10);
static_assert(offsetof(SoundConn_Pkt_Car_Service, field_14) == 0x14);
static_assert(offsetof(SoundConn_Pkt_Car_Service, field_18) == 0x18);
static_assert(offsetof(SoundConn_Pkt_Car_Service, field_2c) == 0x2c);
static_assert(offsetof(SoundConn_Pkt_Car_Service, field_30) == 0x30);
static_assert(offsetof(SoundConn_Pkt_Car_Service, field_34) == 0x34);
static_assert(offsetof(SoundConn_Pkt_Car_Service, field_38) == 0x38);
static_assert(offsetof(SoundConn_Pkt_Car_Service, field_3c) == 0x3c);
static_assert(offsetof(SoundConn_Pkt_Car_Service, field_94) == 0x94);
static_assert(offsetof(SoundConn_Pkt_Car_Service, field_98) == 0x98);
static_assert(offsetof(SoundConn_Pkt_Car_Service, field_9c) == 0x9c);
static_assert(offsetof(SoundConn_Pkt_Car_Service, field_a0) == 0xa0);
static_assert(offsetof(SoundConn_Pkt_Car_Service, field_a4) == 0xa4);
static_assert(offsetof(SoundConn_Pkt_Car_Service, field_a8) == 0xa8);
static_assert(offsetof(SoundConn_Pkt_Car_Service, field_ac) == 0xac);
static_assert(offsetof(SoundConn_Pkt_Car_Service, field_b0) == 0xb0);
static_assert(offsetof(SoundConn_Pkt_Car_Service, field_b4) == 0xb4);
static_assert(offsetof(SoundConn_Pkt_Car_Service, field_b8) == 0xb8);
static_assert(offsetof(SoundConn_Pkt_Car_Service, field_bc) == 0xbc);
static_assert(offsetof(SoundConn_Pkt_Car_Service, field_c0) == 0xc0);
static_assert(offsetof(SoundConn_Pkt_Car_Service, field_c4) == 0xc4);
static_assert(offsetof(SoundConn_Pkt_Car_Service, field_c8) == 0xc8);
static_assert(offsetof(SoundConn_Pkt_Car_Service, field_cc) == 0xcc);
static_assert(offsetof(SoundConn_Pkt_Car_Service, field_d0) == 0xd0);
static_assert(offsetof(SoundConn_Pkt_Car_Service, field_d4) == 0xd4);
static_assert(offsetof(SoundConn_Pkt_Car_Service, field_d8) == 0xd8);
static_assert(offsetof(SoundConn_Pkt_Car_Service, field_d9) == 0xd9);
static_assert(offsetof(SoundConn_Pkt_Car_Service, field_da) == 0xda);
static_assert(offsetof(SoundConn_Pkt_Car_Service, field_e0) == 0xe0);
static_assert(offsetof(SoundConn_Pkt_Car_Service, field_e4) == 0xe4);
static_assert(offsetof(SoundConn_Pkt_Car_Service, field_e8) == 0xe8);
static_assert(offsetof(SoundConn_Pkt_Car_Service, field_ec) == 0xec);
static_assert(offsetof(SoundConn_Pkt_Car_Service, field_ed) == 0xed);
static_assert(offsetof(SoundConn_Pkt_Car_Service, field_ee) == 0xee);
static_assert(offsetof(SoundConn_Pkt_Car_Service, field_ef) == 0xef);
static_assert(offsetof(SoundConn_Pkt_Car_Service, field_f0) == 0xf0);
static_assert(offsetof(SoundConn_Pkt_Car_Service, field_f4) == 0xf4);
static_assert(offsetof(SoundConn_Pkt_Car_Service, field_f8) == 0xf8);

}  // namespace nfs::audio
