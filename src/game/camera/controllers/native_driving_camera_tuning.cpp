#include "game/camera/controllers/native_driving_camera_tuning.h"
#include "game/camera/controllers/cubiccameramover.h"
#include <cstdint>
#include <bit>
#include "game/math/precision_arithmetic.h"
#include <cstring>
namespace nfs::camera {
namespace {
struct __attribute__((packed)) Data_008ED5C0 {
    char field_00[9];
    uint8_t unk_09[2];
};
struct __attribute__((packed)) Data_008ED5CB {
    char field_00[6];
    uint8_t unk_06[47];
    uint32_t unk_35[14];
    uint8_t unk_6D[8];
    uint32_t unk_75[2];
    uint8_t unk_7D[8];
    uint32_t unk_85[2];
    uint8_t unk_8D[8];
    uint32_t unk_95[8];
    uint8_t unk_B5[64];
    uint32_t unk_F5[7];
    uint8_t unk_111[20];
    uint32_t unk_125[2];
    uint8_t unk_12D[8];
    uint32_t unk_135[2];
    uint8_t unk_13D[8];
    uint32_t unk_145[10];
    uint8_t unk_16D[8];
    uint32_t unk_175[9];
    uint8_t unk_199[12];
    uint32_t unk_1A5[9];
    uint8_t unk_1C9[12];
    uint32_t unk_1D5[18];
    uint8_t unk_21D[8];
    uint32_t unk_225[9];
    uint8_t unk_249[12];
    uint32_t unk_255[9];
    uint8_t unk_279[12];
    uint32_t unk_285[18];
    uint8_t unk_2CD[8];
    uint32_t unk_2D5[9];
    uint8_t unk_2F9[12];
    uint32_t unk_305[9];
    uint8_t unk_329[12];
    uint32_t unk_335[18];
    uint8_t unk_37D[8];
    uint32_t unk_385[9];
    uint8_t unk_3A9[12];
    uint32_t unk_3B5[9];
    uint8_t unk_3D9[12];
    uint32_t unk_3E5[18];
    uint8_t unk_42D[8];
    uint32_t unk_435[9];
    uint8_t unk_459[12];
    uint32_t unk_465[9];
    uint8_t unk_489[12];
    uint32_t unk_495[18];
    uint8_t unk_4DD[8];
    uint32_t unk_4E5[9];
    uint8_t unk_509[12];
    uint32_t unk_515[9];
    uint8_t unk_539[12];
    uint32_t unk_545[18];
    uint8_t unk_58D[8];
    uint32_t unk_595[9];
    uint8_t unk_5B9[12];
    uint32_t unk_5C5[9];
    uint8_t unk_5E9[12];
    uint32_t unk_5F5[18];
    uint8_t unk_63D[8];
    uint32_t unk_645[9];
    uint8_t unk_669[12];
    uint32_t unk_675[9];
    uint8_t unk_699[12];
    uint32_t unk_6A5[18];
    uint8_t unk_6ED[8];
    uint32_t unk_6F5[9];
    uint8_t unk_719[12];
    uint32_t unk_725[9];
    uint8_t unk_749[12];
    uint32_t unk_755[18];
    uint8_t unk_79D[8];
    uint32_t unk_7A5[9];
    uint8_t unk_7C9[12];
    uint32_t unk_7D5[9];
    uint8_t unk_7F9[12];
    uint32_t unk_805[12];
};
struct __attribute__((packed)) Group_008ED5C0 {
    Data_008ED5C0 data_008ED5C0;
    Data_008ED5CB data_008ED5CB;
};
static_assert(sizeof(Group_008ED5C0)==0x840);
// Exact numerical response data from the accepted mover.
const Group_008ED5C0 responses = {
    {"333\?333\?", {0x00, 0x80}},
    {
        "\?333\?", {},
        {
            0xbc23d70au, 0xbca3d70au, 0x3dcccccdu, 0x00000000u, 0xbdcccccdu,
            0xbdcccccdu, 0xbdcccccdu, 0x00000000u, 0x3e99999au, 0x3dcccccdu,
            0x3dcccccdu, 0x00000000u, 0xbdcccccdu, 0xbca3d70au
        },
        {}, {0xbd4ccccdu, 0xbdcccccdu}, {}, {0x3e4ccccdu, 0x3dcccccdu}, {},
        {
            0x3ecccccdu, 0x3ecccccdu, 0x3ecccccdu, 0x00000000u, 0x3f000000u,
            0x3f000000u, 0x3f000000u, 0x3f000000u
        },
        {},
        {
            0xbdcccccdu, 0xbdcccccdu, 0xbdcccccdu, 0x00000000u, 0x3e99999au,
            0x3dcccccdu, 0x3dcccccdu
        },
        {}, {0xbd4ccccdu, 0xbdcccccdu}, {}, {0x3e4ccccdu, 0x3dcccccdu}, {},
        {
            0x3e4ccccdu, 0x3e4ccccdu, 0x3e4ccccdu, 0x00000000u, 0x3fa00000u,
            0x3ecccccdu, 0x3f800000u, 0x3f4ccccdu, 0x3b83126fu, 0x3b83126fu
        },
        {},
        {
            0xbf800000u, 0xbf800000u, 0x3f800000u, 0x00000000u, 0x3f800000u,
            0x3f800000u, 0x3f800000u, 0x00000000u, 0xbf800000u
        },
        {},
        {
            0xbfa00000u, 0xbf800000u, 0xbf800000u, 0x00000000u, 0x3fc00000u,
            0x3f800000u, 0x3f800000u, 0x00000000u, 0xbf000000u
        },
        {},
        {
            0xc0000000u, 0x00000000u, 0xbf800000u, 0x00000000u, 0x40000000u,
            0x00000000u, 0x3f800000u, 0x00000000u, 0x3ecccccdu, 0x3ecccccdu,
            0x3ecccccdu, 0x00000000u, 0x3f400000u, 0x3e99999au, 0x3f000000u,
            0x3ecccccdu, 0x3b03126fu, 0x3b03126fu
        },
        {},
        {
            0xbf800000u, 0xbf800000u, 0x3f800000u, 0x00000000u, 0x3f800000u,
            0x3f800000u, 0x3f800000u, 0x00000000u, 0xbf400000u
        },
        {},
        {
            0xbf800000u, 0xbf800000u, 0xbf800000u, 0x00000000u, 0x3f800000u,
            0x3f800000u, 0x3f800000u, 0x00000000u, 0xbe4ccccdu
        },
        {},
        {
            0xbf000000u, 0x00000000u, 0xbf800000u, 0x00000000u, 0x3f000000u,
            0x00000000u, 0x3f800000u, 0x00000000u, 0x3e4ccccdu, 0x3e4ccccdu,
            0x3e4ccccdu, 0x00000000u, 0x3fa00000u, 0x3ecccccdu, 0x3f800000u,
            0x3f4ccccdu, 0x3ba3d70au, 0x3ba3d70au
        },
        {},
        {
            0xbf800000u, 0xbf800000u, 0x3f800000u, 0x00000000u, 0x3f800000u,
            0x3f800000u, 0x3f800000u, 0x00000000u, 0xbf800000u
        },
        {},
        {
            0xbf800000u, 0xbf800000u, 0xbf800000u, 0x00000000u, 0x40000000u,
            0x3f800000u, 0x3f800000u, 0x00000000u, 0xbdcccccdu
        },
        {},
        {
            0xc0000000u, 0x00000000u, 0xbf800000u, 0x00000000u, 0x40000000u,
            0x00000000u, 0x3f800000u, 0x00000000u, 0x3ecccccdu, 0x3ecccccdu,
            0x3ecccccdu, 0x00000000u, 0x3f400000u, 0x3e99999au, 0x3f000000u,
            0x3ecccccdu, 0x3b449ba6u, 0x3b449ba6u
        },
        {},
        {
            0xbf800000u, 0xbf800000u, 0x3f800000u, 0x00000000u, 0x3f800000u,
            0x3f800000u, 0x3f800000u, 0x00000000u, 0xbf000000u
        },
        {},
        {
            0xbf800000u, 0xbf800000u, 0xbf800000u, 0x00000000u, 0x40000000u,
            0x3f800000u, 0x3f800000u, 0x00000000u, 0xbd4ccccdu
        },
        {},
        {
            0xbf000000u, 0x00000000u, 0xbf800000u, 0x00000000u, 0x3f000000u,
            0x00000000u, 0x3f800000u, 0x00000000u, 0x3e4ccccdu, 0x3e4ccccdu,
            0x3e4ccccdu, 0x00000000u, 0x3fc00000u, 0x3f000000u, 0x3f800000u,
            0x3f800000u, 0x3bc49ba6u, 0x3bc49ba6u
        },
        {},
        {
            0xbf800000u, 0xbf800000u, 0x3f800000u, 0x00000000u, 0x3f800000u,
            0x3f800000u, 0x3f800000u, 0x00000000u, 0xbe800000u
        },
        {},
        {
            0xc0200000u, 0xbf800000u, 0xbf800000u, 0x00000000u, 0x40000000u,
            0x3f800000u, 0x3f800000u, 0x00000000u, 0xbdcccccdu
        },
        {},
        {
            0xc0000000u, 0x00000000u, 0xbf800000u, 0x00000000u, 0x40000000u,
            0x00000000u, 0x3f800000u, 0x00000000u, 0x3f000000u, 0x3f000000u,
            0x3f000000u, 0x00000000u, 0x3f000000u, 0x3e4ccccdu, 0x3f000000u,
            0x3f000000u, 0x3b03126fu, 0x3b03126fu
        },
        {},
        {
            0xbf800000u, 0xbf800000u, 0x3f800000u, 0x00000000u, 0x3f800000u,
            0x3f800000u, 0x3f800000u, 0x00000000u, 0xbd4ccccdu
        },
        {},
        {
            0xbf000000u, 0xbf800000u, 0xbf800000u, 0x00000000u, 0x3f000000u,
            0x3f800000u, 0x3f800000u, 0x00000000u, 0xbca3d70au
        },
        {},
        {
            0xbf000000u, 0x00000000u, 0xbf800000u, 0x00000000u, 0x3f000000u,
            0x00000000u, 0x3f800000u, 0x00000000u, 0x3dcccccdu, 0x3dcccccdu,
            0x3dcccccdu, 0x00000000u, 0x3fc00000u, 0x3f000000u, 0x3f800000u,
            0x3f800000u, 0x3bc49ba6u, 0x3bc49ba6u
        },
        {},
        {
            0xbf800000u, 0xbf800000u, 0x3f800000u, 0x00000000u, 0x3f800000u,
            0x3f800000u, 0x3f800000u, 0x00000000u, 0xbe800000u
        },
        {},
        {
            0xc0200000u, 0xbf800000u, 0xbf800000u, 0x00000000u, 0x40000000u,
            0x3f800000u, 0x3f800000u, 0x00000000u, 0xbdcccccdu
        },
        {},
        {
            0xc0000000u, 0x00000000u, 0xbf800000u, 0x00000000u, 0x40000000u,
            0x00000000u, 0x3f800000u, 0x00000000u, 0x3f000000u, 0x3f000000u,
            0x3f000000u, 0x00000000u, 0x3f000000u, 0x3e4ccccdu, 0x3f000000u,
            0x3f000000u, 0x3b03126fu, 0x3b03126fu
        },
        {},
        {
            0xbf800000u, 0xbf800000u, 0x3f800000u, 0x00000000u, 0x3f800000u,
            0x3f800000u, 0x3f800000u, 0x00000000u, 0xbd4ccccdu
        },
        {},
        {
            0xbf000000u, 0xbf800000u, 0xbf800000u, 0x00000000u, 0x3f000000u,
            0x3f800000u, 0x3f800000u, 0x00000000u, 0xbca3d70au
        },
        {},
        {
            0xbf000000u, 0x00000000u, 0xbf800000u, 0x00000000u, 0x3f000000u,
            0x00000000u, 0x3f800000u, 0x00000000u, 0x3dcccccdu, 0x3dcccccdu,
            0x3dcccccdu, 0x00000000u, 0x3fc00000u, 0x3f000000u, 0x3f800000u,
            0x3f800000u, 0x3bc49ba6u, 0x3bc49ba6u
        },
        {},
        {
            0xbf800000u, 0xbf800000u, 0x3f800000u, 0x00000000u, 0x3f800000u,
            0x3f800000u, 0x3f800000u, 0x00000000u, 0xbe800000u
        },
        {},
        {
            0xc0200000u, 0xbf800000u, 0xbf800000u, 0x00000000u, 0x40000000u,
            0x3f800000u, 0x3f800000u, 0x00000000u, 0xbdcccccdu
        },
        {},
        {
            0xc0000000u, 0x00000000u, 0xbf800000u, 0x00000000u, 0x40000000u,
            0x00000000u, 0x3f800000u, 0x00000000u, 0x3f000000u, 0x3f000000u,
            0x3f000000u, 0x00000000u, 0x3f000000u, 0x3e4ccccdu, 0x3f000000u,
            0x3f000000u, 0x3b03126fu, 0x3b03126fu
        },
        {},
        {
            0xbf800000u, 0xbf800000u, 0x3f800000u, 0x00000000u, 0x3f800000u,
            0x3f800000u, 0x3f800000u, 0x00000000u, 0xbd4ccccdu
        },
        {},
        {
            0xbf000000u, 0xbf800000u, 0xbf800000u, 0x00000000u, 0x3f000000u,
            0x3f800000u, 0x3f800000u, 0x00000000u, 0xbca3d70au
        },
        {},
        {
            0xbf000000u, 0x00000000u, 0xbf800000u, 0x00000000u, 0x3f000000u,
            0x00000000u, 0x3f800000u, 0x00000000u, 0x3dcccccdu, 0x3dcccccdu,
            0x3dcccccdu, 0x00000000u
        }
    }
};
}
void ScaleNativeDrivingCameraBasis(float speed, float range, float basis[3]) {
    // 47CE80, five X/Z pairs at 8EE0CC. Preserve its nonpositive-range exit.
    if(range<=0) return;
    static constexpr float keys[]{1,1,1,1,std::bit_cast<float>(0x3f828f5cu),1,
                                 1.125f,1,std::bit_cast<float>(0x3f99999au),1};
    math::WithPrecision([&]<class Real>() {
        CubicCameraSampleTable table{5,0,range,
            math::StoreCalculation32(math::RoundCalculation<Real>(4.0/math::Calculation(range))),keys};
        float factors[2];CubicCameraSampleTable::ReadVector2(&table,factors,speed);
        basis[0]=math::StoreCalculation32(math::RoundCalculation<Real>(math::Calculation(factors[0])*basis[0]));
        basis[2]=math::StoreCalculation32(math::RoundCalculation<Real>(math::Calculation(factors[1])*basis[2]));
    });
}
void SampleNativeDrivingCameraTuning(unsigned mode, float speed, CameraPoseBlock& output) {
    if(mode==0) { output={};output.primaryRow[2]=1;return; }
    const unsigned offset=(mode-1)*0x160;
    alignas(16) float keys[88];
    std::memcpy(keys,reinterpret_cast<const unsigned char*>(&responses)+offset,sizeof keys);
    CubicCameraSampleTable table{2,0,1,1,keys};
    const float ratio=speed*0.014084507f;
    CubicCameraSampleTable::ReadPose(&table,&output,ratio<0?0:ratio>1?1:ratio);
}
}
