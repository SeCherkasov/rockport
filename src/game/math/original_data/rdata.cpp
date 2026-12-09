// .rdata: math.
//
// The original's .rdata, one definition per object of the `make
// globals` map, at the place the linker gives it: every object is in its
// own subsection `.ordata$0x<address>`, which cmake/win32_layout.ld
// concatenates sorted by name, that is by the original's address, each
// aligned to four as the original laid them out. The symbol is the
// object's label: `nfs_data_N` resolves to it (tools/nfsre/datanames.py),
// and `make datasrc` compares the built executable with the original image
// object by object, a pointer by what it points at. `field_XX` has a type
// the original's own reads prove (tools/nfsre/datatypes.py); `unk_XX` is a
// word or byte nothing proves a type for. Only the self-boot executable
// builds this file: the ASI module reads the same bytes inside speed.exe.

#define NFS_COPY_DEFINITIONS
#include "game/math/original_data/historic_approximation_operands.h"
#include "game/math/original_data/split_scalar_operands.h"
#include "game/math/vectors/yiq_rgb_coefficients.h"
#include "game/math/original_data/objects.h"
#include "game/math/curves/curve_basis_tables.h"

namespace nfs::math {

// Packed colour grading at 0x006e7750 and the in-place transform share this matrix.
NFS_COPY_RDATA(0x008B0148)
const YiqToRgbCoefficients NFS_COPY_NAME(yiqToRgbCoefficients) = {
    1.702, 1.105, 0.647, 0.272, 0.621, 0.956,
};
NFS_COPY_ALIAS(rdata_008B0148, yiqToRgbCoefficients, 0x00);
NFS_COPY_ALIAS(rdata_008B0150, yiqToRgbCoefficients, 0x08);
NFS_COPY_ALIAS(rdata_008B0158, yiqToRgbCoefficients, 0x10);
NFS_COPY_ALIAS(rdata_008B0160, yiqToRgbCoefficients, 0x18);
NFS_COPY_ALIAS(rdata_008B0168, yiqToRgbCoefficients, 0x20);
NFS_COPY_ALIAS(rdata_008B0170, yiqToRgbCoefficients, 0x28);



}  // namespace nfs::math

namespace nfs::copy {

NFS_COPY_RDATA(0x008AE830)
const float NFS_COPY_NAME(cubicApproximationCoefficient) = 0.16666657f;
NFS_COPY_ALIAS(rdata_008AE830, cubicApproximationCoefficient, 0);

NFS_COPY_RDATA(0x008B48C0)
const float NFS_COPY_NAME(guardedTimerWrapAmount) = 0.120000005f;
NFS_COPY_ALIAS(rdata_008B48C0, guardedTimerWrapAmount, 0);

NFS_COPY_RDATA(0x008B2C18)
const ReferenceSlabThicknessRecord NFS_COPY_NAME(referenceSlabHalfThickness) = {
    20.0f, {0x40000000u, 0x3e800000u, 0x41f00000u, 0x3f800000u, 0x42f00000u}
};
NFS_COPY_ALIAS(rdata_008B2C18, referenceSlabHalfThickness, 0);

NFS_COPY_RDATA(0x008A355C)
const float NFS_COPY_NAME(geometryNegativeTolerance) = -0.0001f;
NFS_COPY_ALIAS(rdata_008A355C, geometryNegativeTolerance, 0);

NFS_COPY_RDATA(0x008A2BE0)
const VectorComponentEpsilonRecord NFS_COPY_NAME(vectorComponentEpsilon) = {0.000001f, 0x358637bdu};
NFS_COPY_ALIAS(rdata_008A2BE0, vectorComponentEpsilon, 0);

NFS_COPY_CODE(6095392);
NFS_COPY_CODE(6095408);
NFS_COPY_CODE(6634160);
NFS_COPY_CODE(6669888);
NFS_COPY_CODE(7253008);
NFS_COPY_CODE(7253024);
NFS_COPY_CODE(7253152);
NFS_COPY_CODE(7253168);
NFS_COPY_CODE(7253264);
NFS_COPY_CODE(7253280);
NFS_COPY_CODE(7253584);
NFS_COPY_CODE(7253616);
NFS_COPY_CODE(7253648);
NFS_COPY_CODE(7272016);
NFS_COPY_CODE(7272048);
NFS_COPY_CODE(7272096);
NFS_COPY_CODE(8147456);
NFS_COPY_REF(rdata_0089494C);

NFS_COPY_RDATA(0x00891084)
const float NFS_COPY_NAME(rdata_00891084) = 2.1f;

NFS_COPY_RDATA(0x00891210)
const float NFS_COPY_NAME(rdata_00891210) = 0.875f;

NFS_COPY_RDATA(0x00894158)
const Rdata_00894158 NFS_COPY_NAME(rdata_00894158) = {4.656613e-10f, {}};

NFS_COPY_RDATA(0x00894204)
const float NFS_COPY_NAME(rdata_00894204) = 0.0000027557319f;

NFS_COPY_RDATA(0x00894208)
const float NFS_COPY_NAME(rdata_00894208) = 0.0001984127f;

NFS_COPY_RDATA(0x0089420C)
const float NFS_COPY_NAME(rdata_0089420C) = 0.008333334f;

NFS_COPY_RDATA(0x00894214)
const float NFS_COPY_NAME(rdata_00894214) = 3.1415927f;

NFS_COPY_RDATA(0x00894218)
const float NFS_COPY_NAME(rdata_00894218) = 6.2831855f;

NFS_COPY_RDATA(0x0089421C)
const float NFS_COPY_NAME(rdata_0089421C) = 4.712389f;

NFS_COPY_RDATA(0x00894220)
const float NFS_COPY_NAME(rdata_00894220) = 2.755732e-7f;

NFS_COPY_RDATA(0x00894224)
const float NFS_COPY_NAME(rdata_00894224) = 0.000024801588f;

NFS_COPY_RDATA(0x0089422C)
const float NFS_COPY_NAME(rdata_0089422C) = 0.041666668f;

NFS_COPY_RDATA(0x00894230)
const float NFS_COPY_NAME(rdata_00894230) = -65536.0f;

NFS_COPY_RDATA(0x00894234)
const float NFS_COPY_NAME(rdata_00894234) = -256.0f;

NFS_COPY_RDATA(0x00894584)
const Rdata_00894584 NFS_COPY_NAME(rdata_00894584) = {
    0.000001f, {0x40490fdbu, 0x00000000u}, rdata_0089494C_ref
};

NFS_COPY_RDATA(0x008945FC)
const Rdata_008945FC NFS_COPY_NAME(rdata_008945FC) = {0.6f, 0x3f000000u};

NFS_COPY_RDATA(0x00894614)
const Rdata_00894614 NFS_COPY_NAME(rdata_00894614) = {
    15.0f,
    {
        0x3f4ccccdu, 0x40e00000u, 0x400ccccdu, 0x41700000u, 0x42c80000u,
        0x3fcdfefcu, 0x47800000u, 0x43b40000u, 0x40c90fdbu, 0x41c00000u,
        0x3f000000u, 0x3f800000u
    }
};

NFS_COPY_RDATA(0x00894C10)
const float NFS_COPY_NAME(rdata_00894C10) = 0.44f;

NFS_COPY_RDATA(0x00894C14)
const float NFS_COPY_NAME(rdata_00894C14) = 0.00007847377f;

NFS_COPY_RDATA(0x00895058)
const float NFS_COPY_NAME(rdata_00895058) = 0.011764706f;

NFS_COPY_RDATA(0x0089505C)
const float NFS_COPY_NAME(rdata_0089505C) = 4.84f;

NFS_COPY_RDATA(0x00895060)
const float NFS_COPY_NAME(rdata_00895060) = 49.0f;

NFS_COPY_RDATA(0x00895064)
const Rdata_00895064 NFS_COPY_NAME(rdata_00895064) = {
    0.64000005f, "SpeedCam", {}
};

NFS_COPY_RDATA(0x0089507C)
const float NFS_COPY_NAME(rdata_0089507C) = -20000.0f;

NFS_COPY_RDATA(0x00895080)
const float NFS_COPY_NAME(rdata_00895080) = 20000.0f;

NFS_COPY_RDATA(0x00895444)
const Rdata_00895444 NFS_COPY_NAME(rdata_00895444) = {
    3.1415927f, {0x54442d18u, 0x400921fbu}
};

NFS_COPY_RDATA(0x00895504)
const Rdata_00895504 NFS_COPY_NAME(rdata_00895504) = {
    0.06666667f, {0xc0490fdbu, 0x40490fdbu}
};

NFS_COPY_RDATA(0x00895510)
const Rdata_00895510 NFS_COPY_NAME(rdata_00895510) = {
    0.015873017f, 0x38000080u
};

NFS_COPY_RDATA(0x00895518)
const float NFS_COPY_NAME(rdata_00895518) = 0.0004884005f;

NFS_COPY_RDATA(0x008955A0)
const Rdata_008955A0 NFS_COPY_NAME(rdata_008955A0) = {
    0.99999f, "EAGL4Anim::BankStat::mBankFileName", {}
};

NFS_COPY_RDATA(0x008957C4)
const float NFS_COPY_NAME(rdata_008957C4) = 0.007843138f;

NFS_COPY_RDATA(0x00895C44)
const float NFS_COPY_NAME(rdata_00895C44) = -0.99f;

NFS_COPY_RDATA(0x0089642C)
const Rdata_0089642C NFS_COPY_NAME(rdata_0089642C) = {0.85f, 0x3f333333u};

NFS_COPY_RDATA(0x00896434)
const float NFS_COPY_NAME(rdata_00896434) = 0.55f;

NFS_COPY_RDATA(0x00896438)
const float NFS_COPY_NAME(rdata_00896438) = 0.3f;

NFS_COPY_RDATA(0x00896D68)
const float NFS_COPY_NAME(rdata_00896D68) = 5.5555553f;

NFS_COPY_RDATA(0x00897DE4)
const Rdata_00897DE4 NFS_COPY_NAME(rdata_00897DE4) = {18.8f, 0x428c0000u};

NFS_COPY_RDATA(0x00899C90)
const float NFS_COPY_NAME(rdata_00899C90) = 40.0f;

NFS_COPY_RDATA(0x0089F704)
const Rdata_0089F704 NFS_COPY_NAME(rdata_0089F704) = {
    0.001f, {0xc97423f0u, 0x3e4ccccdu, 0x3f733333u, 0x3f1d2f1bu, 0x41100000u}
};

NFS_COPY_RDATA(0x008A2F94)
const float NFS_COPY_NAME(rdata_008A2F94) = 6.2831855f;

NFS_COPY_RDATA(0x008A2F98)
const float NFS_COPY_NAME(rdata_008A2F98) = 0.15915494f;

NFS_COPY_RDATA(0x008A2F9C)
const Rdata_008A2F9C NFS_COPY_NAME(rdata_008A2F9C) = {
    0.000001f, {0x3e22f983u, 0x40490fdbu, 0x7ff00000u}
};

NFS_COPY_RDATA(0x008A30A8)
const Rdata_008A30A8 NFS_COPY_NAME(rdata_008A30A8) = {
    0.0027777778f,
    {
        0x00000001u, 0x00000000u, 0x00000001u, 0x00000002u, 0x00000000u,
        0x00000001u, 0x00000002u, 0x00000003u, 0x00000000u, 0x00000001u,
        0x00000002u, 0x00000003u, 0x00000004u, 0x00000000u, 0x00000001u,
        0x00000002u, 0x00000003u, 0x00000004u, 0x00000005u, 0x00000000u,
        0x00000001u, 0x00000002u, 0x00000003u, 0x00000004u, 0x00000005u,
        0x00000006u, 0x00000000u, 0x00000001u, 0x00000002u, 0x00000003u,
        0x00000004u, 0x00000005u, 0x00000006u
    }
};

NFS_COPY_RDATA(0x008A34D8)
const Rdata_008A34D8 NFS_COPY_NAME(rdata_008A34D8) = {
    1.0e-8f, {&nfs_code_6095392, &nfs_code_6095408}
};

NFS_COPY_RDATA(0x008A34E4)
const float NFS_COPY_NAME(rdata_008A34E4) = -0.15915494f;

NFS_COPY_RDATA(0x008A8AB4)
const Rdata_008A8AB4 NFS_COPY_NAME(rdata_008A8AB4) = {"Average::pData", {}};

NFS_COPY_RDATA(0x008A8AC4)
const Rdata_008A8AC4 NFS_COPY_NAME(rdata_008A8AC4) = {
    "AverageWindow::TimeData", {&nfs_code_6669888, &nfs_code_6634160}
};

NFS_COPY_RDATA(0x008A8DB8)
const Rdata_008A8DB8 NFS_COPY_NAME(rdata_008A8DB8) = {
    1.4f, "EasterEggActionQ", {}
};

NFS_COPY_RDATA(0x008AABF4)
const Rdata_008AABF4 NFS_COPY_NAME(rdata_008AABF4) = {
    300.0f,
    {
        0x457a0000u, 0x41f00000u, 0x42c80000u, 0x43fa0000u, 0x447a0000u,
        0xbe000000u
    },
    {}
};

NFS_COPY_RDATA(0x008AADEC)
const Group_008AADEC NFS_COPY_NAME(group_008AADEC) = {
    {
        80.0f, {0x3e800000u, 0x3d4ccccdu, 0x3f000000u, 0xc3fa0000u},
        {0x00, 0x00, 0x80}
    },
    {0x3e, 0.65f, 0x3fa00000u}
};
NFS_COPY_ALIAS(rdata_008AADEC, group_008AADEC, 0);
NFS_COPY_ALIAS(rdata_008AAE03, group_008AADEC, 23);

NFS_COPY_RDATA(0x008AAE0C)
const Rdata_008AAE0C NFS_COPY_NAME(rdata_008AAE0C) = {
    2.5f, 15.0f, 10.0f, 2.0f, 0.5f, 20.0f
};

NFS_COPY_RDATA(0x008AAE40)
const float NFS_COPY_NAME(rdata_008AAE40) = -0.1f;

NFS_COPY_RDATA(0x008AAE60)
const Rdata_008AAE60 NFS_COPY_NAME(rdata_008AAE60) = {0.035f, 0x40a00000u};

NFS_COPY_RDATA(0x008AAE68)
const Rdata_008AAE68 NFS_COPY_NAME(rdata_008AAE68) = {
    30.0f,
    {
        0x3e4ccccdu, 0x3f000000u, 0x3f000000u, 0x40800000u, 0x40000000u,
        0x40000000u
    }
};

NFS_COPY_RDATA(0x008AAE84)
const float NFS_COPY_NAME(rdata_008AAE84) = 3.5f;

NFS_COPY_RDATA(0x008AB228)
const float NFS_COPY_NAME(rdata_008AB228) = 2500.0f;

NFS_COPY_RDATA(0x008AB234)
const float NFS_COPY_NAME(rdata_008AB234) = 0.111849315f;

NFS_COPY_RDATA(0x008AB23C)
const float NFS_COPY_NAME(rdata_008AB23C) = -0.000001f;

NFS_COPY_RDATA(0x008AB24C)
const float NFS_COPY_NAME(rdata_008AB24C) = 0.55f;

NFS_COPY_RDATA(0x008AB37C)
const float NFS_COPY_NAME(rdata_008AB37C) = -30.0f;

NFS_COPY_RDATA(0x008AB380)
const float NFS_COPY_NAME(rdata_008AB380) = -300.0f;

NFS_COPY_RDATA(0x008ADF80)
const float NFS_COPY_NAME(rdata_008ADF80) = 256.0f;

NFS_COPY_RDATA(0x008ADFA0)
const float NFS_COPY_NAME(rdata_008ADFA0) = -0.45f;

NFS_COPY_RDATA(0x008ADFA4)
const Rdata_008ADFA4 NFS_COPY_NAME(rdata_008ADFA4) = {
    0.75f,
    {
        0x3dcccccdu, 0x40200000u, 0x49ccccccu, 0x3bd4fdf4u, 0x3d75c28fu,
        0x3cf5c28fu, 0x43020000u, 0x43960000u, 0xbf000000u, 0xbf000000u,
        0x3ecccccdu, 0x3dcccccdu, 0x3e99999au
    }
};

NFS_COPY_RDATA(0x008AE824)
const float NFS_COPY_NAME(rdata_008AE824) = 0.000002601887f;

NFS_COPY_RDATA(0x008AE828)
const float NFS_COPY_NAME(rdata_008AE828) = 0.00019807414f;

NFS_COPY_RDATA(0x008AE82C)
const float NFS_COPY_NAME(rdata_008AE82C) = 0.0083330255f;

NFS_COPY_RDATA(0x008B0474)
const float NFS_COPY_NAME(rdata_008B0474) = -0.25f;

NFS_COPY_RDATA(0x008B0488)
const Rdata_008B0488 NFS_COPY_NAME(rdata_008B0488) = {
    {
        &nfs_code_7253584, &nfs_code_8147456, &nfs_code_8147456,
        &nfs_code_7272016, &nfs_code_7253008, &nfs_code_7253024,
        &nfs_code_7253616, &nfs_code_8147456, &nfs_code_8147456,
        &nfs_code_7272048, &nfs_code_7253152, &nfs_code_7253168,
        &nfs_code_7253648, &nfs_code_8147456, &nfs_code_8147456,
        &nfs_code_7272096, &nfs_code_7253264, &nfs_code_7253280
    },
    0x3f800000u, 0x00000000u, 0x00000000u, 0xbf800000u, {}, 0x3f800000u, {},
    0xbf800000u, {}, 0x3f800000u, {}, 0xbf800000u
};

NFS_COPY_RDATA(0x008B2764)
const float NFS_COPY_NAME(rdata_008B2764) = 3.0f;

NFS_COPY_RDATA(0x008B2768)
const float NFS_COPY_NAME(rdata_008B2768) = 0.25f;

NFS_COPY_RDATA(0x008B276C)
const Rdata_008B276C NFS_COPY_NAME(rdata_008B276C) = {0.002f, 0x3e4ccccdu};

NFS_COPY_RDATA(0x008B2A3C)
const float NFS_COPY_NAME(rdata_008B2A3C) = -0.001f;

NFS_COPY_RDATA(0x008B5B2C)
const float NFS_COPY_NAME(rdata_008B5B2C) = 9.9e+31f;

NFS_COPY_RDATA(0x008B5BF8)
const NfsDouble NFS_COPY_NAME(rdata_008B5BF8) = 3.1415927410125732;

NFS_COPY_RDATA(0x008B5C98)
const float NFS_COPY_NAME(rdata_008B5C98) = 750.0f;

NFS_COPY_RDATA(0x008B5CD0)
const float NFS_COPY_NAME(rdata_008B5CD0) = -1.0f;

NFS_COPY_RDATA(0x008B5CD4)
const float NFS_COPY_NAME(rdata_008B5CD4) = -1.0f;

NFS_COPY_RDATA(0x008B5CD8)
const Rdata_008B5CD8 NFS_COPY_NAME(rdata_008B5CD8) = {
    1.0f,
    {
        0x3f800000u, 0x3f800000u, 0x3f800000u, 0xbf800000u, 0x3f800000u,
        0xbf800000u, 0x3f800000u, 0x3f800000u, 0x3f800000u, 0x3f800000u,
        0xbf800000u, 0xbf800000u, 0x3f800000u, 0x3f800000u, 0x3f800000u,
        0x3f800000u, 0x3f800000u, 0xbf800000u, 0xbf800000u, 0xbf800000u,
        0x3f800000u, 0x3f800000u, 0xbf800000u, 0x3f800000u, 0x3f800000u,
        0xbf800000u, 0x3f800000u, 0xbf800000u, 0x3f800000u
    }
};

NFS_COPY_RDATA(0x008B9188)
const NfsDouble NFS_COPY_NAME(rdata_008B9188) = 4195835.0;

NFS_COPY_RDATA(0x008B9190)
const Rdata_008B9190 NFS_COPY_NAME(rdata_008B9190) = {
    3145727.0, "IsProcessorFeaturePresent", {}
};

NFS_COPY_RDATA(0x008C5DA0)
const float NFS_COPY_NAME(rdata_008C5DA0) = 13.0f;

NFS_COPY_RDATA(0x008C5DBC)
const float NFS_COPY_NAME(rdata_008C5DBC) = -0.7857f;

NFS_COPY_RDATA(0x008C5DC0)
const float NFS_COPY_NAME(rdata_008C5DC0) = -0.625f;

NFS_COPY_RDATA(0x008C5DC4)
const float NFS_COPY_NAME(rdata_008C5DC4) = 0.54f;

NFS_COPY_RDATA(0x008C5DC8)
const float NFS_COPY_NAME(rdata_008C5DC8) = 0.46f;

NFS_COPY_RDATA(0x008C5DCC)
const float NFS_COPY_NAME(rdata_008C5DCC) = 0.7853982f;


NFS_COPY_REF(rdata_008DD438);
NFS_COPY_RDATA(0x008DD438)
const Rdata_008DD438 NFS_COPY_NAME(rdata_008DD438) = {
    {{-1, nullptr}},
    0x19930520u, 1, rdata_008DD438_ref, 0, nullptr, 0, nullptr
};
NFS_COPY_ALIAS(rdata_008DD440, rdata_008DD438, 8);

NFS_COPY_REF(rdata_008DD384);
NFS_COPY_RDATA(0x008DD384)
const Rdata_008DD384 NFS_COPY_NAME(rdata_008DD384) = {
    {{-1, nullptr}},
    0x19930520u, 1, rdata_008DD384_ref, 0, nullptr, 0, nullptr
};
NFS_COPY_ALIAS(rdata_008DD38C, rdata_008DD384, 8);


NFS_COPY_REF(rdata_008DD45C);
NFS_COPY_RDATA(0x008DD45C)
const Rdata_008DD45C NFS_COPY_NAME(rdata_008DD45C) = {
    {{-1, nullptr}},
    0x19930520u, 1, rdata_008DD45C_ref, 0, nullptr, 0, nullptr
};
NFS_COPY_ALIAS(rdata_008DD464, rdata_008DD45C, 8);

NFS_COPY_RDATA(0x008A87A8)
const float NFS_COPY_NAME(curveEndpointTolerance) = 1.0e-7f;
NFS_COPY_ALIAS(rdata_008A87A8, curveEndpointTolerance, 0);

}  // namespace nfs::copy
