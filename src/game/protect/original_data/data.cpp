// .data: protect.
//
// The original's .data, one definition per object of the `make
// globals` map, at the place the linker gives it: every object is in its
// own subsection `.odata$0x<address>`, which cmake/win32_layout.ld
// concatenates sorted by name, that is by the original's address, each
// aligned to four as the original laid them out. The symbol is the
// object's label: `nfs_data_N` resolves to it (tools/nfsre/datanames.py),
// and `make datasrc` compares the built executable with the original image
// object by object, a pointer by what it points at. `field_XX` has a type
// the original's own reads prove (tools/nfsre/datatypes.py); `unk_XX` is a
// word or byte nothing proves a type for. Only the self-boot executable
// builds this file: the ASI module reads the same bytes inside speed.exe.

#define NFS_COPY_DEFINITIONS
#include "game/protect/original_data/objects.h"
#include "game/protect/original_data/operator_storage.h"

namespace nfs::protect {

NFS_COPY_DATA(0x008FBB98)
RegionOperatorStorage NFS_COPY_NAME(regionOperatorStorage) = {
    {0, {}, {0x004fbad4u, 3, 0x78822408u}},
    {
        {0x67231341u, 0x184, 1, 0, 0}, 0x5cac5ac5u,
        0xc47cc6b0u, 0x10fd0f50u, 0x6528ac54u, 0x300983f4u,
        0x80496c2au, 0x673185c4u, 0xfc59dcc2u, 0x533f4d4bu
    },
    {},
    {},
    0,
    {0, {}, {0x004fbc58u, 4, 0x78822408u}},
    {
        {0x67231341u, 0x184, 1, 0, 0}, 0x5cac5ac5u,
        0xe9028932u, 0x0ee1928cu, 0x21e02a2cu, 0xfe09f4ebu,
        0xbd3a24c9u, 0x44d98ae6u, 0x952ee9beu, 0xe27b5f96u
    }
};
NFS_COPY_ALIAS(data_008FBB98, regionOperatorStorage, 0);
NFS_COPY_ALIAS(data_008FBC8C, regionOperatorStorage, 0xf4);
NFS_COPY_ALIAS(data_008FBC94, regionOperatorStorage, 0xfc);
NFS_COPY_ALIAS(data_008FBD18, regionOperatorStorage, 0x180);
NFS_COPY_ALIAS(data_008FBD1C, regionOperatorStorage, 0x184);

}  // namespace nfs::protect

namespace nfs::copy {

NFS_COPY_DATA(0x008F5610)
Data_008F5610 NFS_COPY_NAME(data_008F5610) = {
    0x903fdb8fu, 0xa6be76cfu, 0xa74a3c0fu, 0xcc922b0fu
};

NFS_COPY_DATA(0x008F5620)
Data_008F5620 NFS_COPY_NAME(data_008F5620) = {
    0xc49b83cbu, 0xa216268bu, 0xf3e26c4bu, 0xccb6334bu
};

NFS_COPY_DATA(0x008F5630)
Data_008F5630 NFS_COPY_NAME(data_008F5630) = {
    0xcd1f534fu, 0x45c3c90fu, 0x45bd04cfu, 0x903fdb8fu
};

NFS_COPY_DATA(0x008F5640)
Data_008F5640 NFS_COPY_NAME(data_008F5640) = {
    0x893f0b0bu, 0x0167914bu, 0x0119148bu, 0xc49b83cbu
};

NFS_COPY_DATA(0x008F5650)
Data_008F5650 NFS_COPY_NAME(data_008F5650) = {
    0x88a4f54fu, 0x32f5b00fu, 0xbb9bec4fu, 0x1e39b18fu
};

NFS_COPY_DATA(0x008F5660)
Data_008F5660 NFS_COPY_NAME(data_008F5660) = {
    0xd8a8ad0bu, 0x32fde04bu, 0xeb9fbc0bu, 0x4699a9cbu
};

NFS_COPY_DATA(0x008F5BA8)
Data_008F5BA8 NFS_COPY_NAME(data_008F5BA8) = {
    0x88367bcfu, 0xe1396bcfu, 0xb7aacf8fu, 0x15ac93cfu
};

NFS_COPY_DATA(0x008F5BB8)
Data_008F5BB8 NFS_COPY_NAME(data_008F5BB8) = {
    0xccb6334bu, 0xe511234bu, 0xa3aedf0bu, 0x5d049b4bu
};

NFS_COPY_DATA(0x008F5BC8)
Data_008F5BC8 NFS_COPY_NAME(data_008F5BC8) = {
    0xaba0828fu, 0x4c01fc4fu, 0xbf25370fu, 0x4e1246cfu
};

NFS_COPY_DATA(0x008F5BD8)
Data_008F5BD8 NFS_COPY_NAME(data_008F5BD8) = {
    0xb30c900bu, 0x048deecbu, 0xa7a1278bu, 0x4e9a144bu
};

NFS_COPY_DATA(0x008F5BE8)
Data_008F5BE8 NFS_COPY_NAME(data_008F5BE8) = {
    0x0759158fu, 0x1f6ebfcfu, 0x6e419bcfu, 0x1e08abcfu
};

NFS_COPY_DATA(0x008F5BF8)
Data_008F5BF8 NFS_COPY_NAME(data_008F5BF8) = {
    0x4359050bu, 0x5bc6af4bu, 0x6a41934bu, 0x5204e34bu
};

NFS_COPY_DATA(0x008F5C08)
Data_008F5C08 NFS_COPY_NAME(data_008F5C08) = {
    0xd01f8b4fu, 0xaeba340fu, 0xaf4e7ecfu, 0x88367bcfu
};

NFS_COPY_DATA(0x008F5C18)
Data_008F5C18 NFS_COPY_NAME(data_008F5C18) = {
    0xc49b83cbu, 0xa216268bu, 0xf3e26c4bu, 0xccb6334bu
};

NFS_COPY_DATA(0x008F5C28)
Data_008F5C28 NFS_COPY_NAME(data_008F5C28) = {
    0xaeba340fu, 0xaf4e7ecfu, 0x88367bcfu, 0xe1396bcfu
};

NFS_COPY_DATA(0x008F5C38)
Data_008F5C38 NFS_COPY_NAME(data_008F5C38) = {
    0xa216268bu, 0xf3e26c4bu, 0xccb6334bu, 0xe511234bu, 0x7fcb7abau, 0xff4fe4b0u
};

NFS_COPY_DATA(0x008F8588)
Data_008F8588 NFS_COPY_NAME(data_008F8588) = {
    0xf82f0f4fu, 0x38e7b70fu, 0xe300d24fu, 0x5801fc8fu
};

NFS_COPY_DATA(0x008F8598)
Data_008F8598 NFS_COPY_NAME(data_008F8598) = {
    0xb0a70d0bu, 0x2443b54bu, 0xb30c900bu, 0x048deecbu
};

NFS_COPY_DATA(0x008F85A8)
Data_008F85A8 NFS_COPY_NAME(data_008F85A8) = {
    0xe313a4ceu, 0x0ab5e30eu, 0xe08b1fceu, 0x78efe78eu
};

NFS_COPY_DATA(0x008F85B8)
Data_008F85B8 NFS_COPY_NAME(data_008F85B8) = {
    0xeb9fbc0bu, 0x4699a9cbu, 0xb0a70d0bu, 0x2443b54bu
};

NFS_COPY_DATA(0x008F85C8)
Data_008F85C8 NFS_COPY_NAME(data_008F85C8) = {
    0x1147c30fu, 0x051906cfu, 0xdc3bd18fu, 0xf6b234cfu
};

NFS_COPY_DATA(0x008F85D8)
Data_008F85D8 NFS_COPY_NAME(data_008F85D8) = {
    0x0167914bu, 0x0119148bu, 0xc49b83cbu, 0xa216268bu
};

NFS_COPY_DATA(0x008F85E8)
Data_008F85E8 NFS_COPY_NAME(data_008F85E8) = {
    0x2640220eu, 0x899f01ceu, 0x49e79b8eu, 0x59114c4eu
};

NFS_COPY_DATA(0x008F85F8)
Data_008F85F8 NFS_COPY_NAME(data_008F85F8) = {
    0x326072cbu, 0x893f0b0bu, 0x0167914bu, 0x0119148bu
};

NFS_COPY_DATA(0x008F8608)
Data_008F8608 NFS_COPY_NAME(data_008F8608) = {
    0x051906cfu, 0xdc3bd18fu, 0xf6b234cfu, 0xff467e0fu
};

NFS_COPY_DATA(0x008F8618)
Data_008F8618 NFS_COPY_NAME(data_008F8618) = {
    0x0119148bu, 0xc49b83cbu, 0xa216268bu, 0xf3e26c4bu
};

NFS_COPY_DATA(0x008F8628)
Data_008F8628 NFS_COPY_NAME(data_008F8628) = {
    0x26d9a20fu, 0xbf9bae4fu, 0x4a15fb8fu, 0xf82f0f4fu
};

NFS_COPY_DATA(0x008F8638)
Data_008F8638 NFS_COPY_NAME(data_008F8638) = {
    0x32fde04bu, 0xeb9fbc0bu, 0x4699a9cbu, 0xb0a70d0bu
};

NFS_COPY_DATA(0x008F8648)
Data_008F8648 NFS_COPY_NAME(data_008F8648) = {
    0x899f01ceu, 0x49e79b8eu, 0x59114c4eu, 0xcc3b890eu
};

NFS_COPY_DATA(0x008F8658)
Data_008F8658 NFS_COPY_NAME(data_008F8658) = {
    0x893f0b0bu, 0x0167914bu, 0x0119148bu, 0xc49b83cbu
};

NFS_COPY_DATA(0x008F8668)
Data_008F8668 NFS_COPY_NAME(data_008F8668) = {
    0x8b237c8eu, 0xd004ffceu, 0x2e55b08eu, 0xe313a4ceu
};

NFS_COPY_DATA(0x008F8678)
Data_008F8678 NFS_COPY_NAME(data_008F8678) = {
    0xcb03644bu, 0xd8a8ad0bu, 0x32fde04bu, 0xeb9fbc0bu
};

NFS_COPY_DATA(0x008FB804)
uint32_t NFS_COPY_NAME(data_008FB804) = 0x00000000u;

NFS_COPY_DATA(0x008FB808)
Data_008FB808 NFS_COPY_NAME(data_008FB808) = {0x00000000u, {}};

NFS_COPY_DATA(0x008FB88C)
uint32_t NFS_COPY_NAME(data_008FB88C) = 0x00000000u;

NFS_COPY_DATA(0x008FB988)
uint32_t NFS_COPY_NAME(data_008FB988) = 0x00000000u;

NFS_COPY_DATA(0x008FB98C)
Data_008FB98C NFS_COPY_NAME(data_008FB98C) = {0x00000000u, {}};

NFS_COPY_DATA(0x008FBA10)
uint32_t NFS_COPY_NAME(data_008FBA10) = 0x00000000u;

NFS_COPY_DATA(0x008FBB0C)
uint32_t NFS_COPY_NAME(data_008FBB0C) = 0x00000000u;

NFS_COPY_DATA(0x008FBB10)
Data_008FBB10 NFS_COPY_NAME(data_008FBB10) = {0x00000000u, {}};

NFS_COPY_DATA(0x008FBB94)
uint32_t NFS_COPY_NAME(data_008FBB94) = 0x00000000u;

NFS_COPY_DATA(0x008FBE14)
uint32_t NFS_COPY_NAME(data_008FBE14) = 0x00000000u;

NFS_COPY_DATA(0x008FBE18)
Data_008FBE18 NFS_COPY_NAME(data_008FBE18) = {0x00000000u, {}};

NFS_COPY_DATA(0x008FBE9C)
uint32_t NFS_COPY_NAME(data_008FBE9C) = 0x00000000u;

NFS_COPY_DATA(0x008FBF98)
uint32_t NFS_COPY_NAME(data_008FBF98) = 0x00000000u;

NFS_COPY_DATA(0x008FBF9C)
Data_008FBF9C NFS_COPY_NAME(data_008FBF9C) = {0x00000000u, {}};

NFS_COPY_DATA(0x008FC020)
uint32_t NFS_COPY_NAME(data_008FC020) = 0x00000000u;

NFS_COPY_DATA(0x008FC2A0)
uint32_t NFS_COPY_NAME(data_008FC2A0) = 0x00000000u;

NFS_COPY_DATA(0x008FC2A4)
Data_008FC2A4 NFS_COPY_NAME(data_008FC2A4) = {0x00000000u, {}};

NFS_COPY_DATA(0x008FC328)
uint32_t NFS_COPY_NAME(data_008FC328) = 0x00000000u;

NFS_COPY_DATA(0x008FC32C)
Group_008FC32C NFS_COPY_NAME(group_008FC32C) = {
    {
        0x00000000u, {},
        {
            0x004fc268u, 0x00000008u, 0x78822408u, 0x67231341u, 0x00000184u,
            0x00000001u
        },
        {},
        {
            0x5cac5ac5u, 0x9f09c37fu, 0xcabe977eu, 0x7f83427bu, 0xf3fbf391u,
            0xe939e9aeu, 0x1d28268fu, 0x42d365d1u, 0x27473218u
        },
        {},
        {
            0x004fc3ecu, 0x00000009u, 0x78822408u, 0x67231341u, 0x00000184u,
            0x00000001u
        },
        {},
        {
            0x5cac5ac5u, 0xb08b3712u, 0x1c566fe4u, 0x349408e1u, 0xc25a530eu,
            0x169c76d9u, 0x80117612u, 0x63f343f0u, 0xb18ca4a9u
        },
        {},
        {
            0x004fc570u, 0x0000000au, 0x78822408u, 0x67231341u, 0x00000184u,
            0x00000001u
        },
        {},
        {
            0x5cac5ac5u, 0xfeb95f94u, 0xf145b34cu, 0xcb17b78au, 0x3c7fe0a8u,
            0x1ee1d38du, 0xd935d844u, 0xd21210f9u, 0xd0f66d58u
        },
        {},
        {
            0x004fc6f4u, 0x0000000bu, 0x78822408u, 0x67231341u, 0x00000184u,
            0x00000001u
        },
        {},
        {
            0x5cac5ac5u, 0x20ff789bu, 0xe44a9d85u, 0x5b9ab1bdu, 0x52598451u,
            0x964e1c1bu, 0x7e518592u, 0x93fc29fdu, 0x2c9bb574u
        },
        {},
        {
            0x004fc878u, 0x0000000cu, 0x78822408u, 0x67231341u, 0x00000184u,
            0x00000001u
        },
        {},
        {
            0x5cac5ac5u, 0xc03f805cu, 0xff9f7d95u, 0xf68fbe2du, 0xf4c8f1bdu,
            0x84522c77u, 0x5ba05000u, 0xa9520d5cu, 0x306a661eu
        },
        {},
        {
            0x004fc9fcu, 0x0000000du, 0x78822408u, 0x67231341u, 0x00000184u,
            0x00000001u
        },
        {},
        {
            0x5cac5ac5u, 0x36a0a111u, 0x9050410bu, 0xc7f95e13u, 0xbc73d1efu,
            0x85360df7u, 0x3869bffbu, 0x32793720u, 0x07beb9dbu
        },
        {},
        {
            0x004fcb80u, 0x0000000eu, 0x78822408u, 0x67231341u, 0x00000184u,
            0x00000001u
        },
        {},
        {
            0x5cac5ac5u, 0x3e7bbe23u, 0xc083b60du, 0x6fb6b853u, 0x50798729u,
            0xb0913650u, 0x37aadc3fu
        },
        {0x9c, 0xd1}
    },
    {
        "AgY8J[", {},
        {
            0x004fcd04u, 0x0000000fu, 0x78822408u, 0x67231341u, 0x00000184u,
            0x00000001u
        },
        {},
        {
            0x5cac5ac5u, 0x17895c6au, 0x8c47c080u, 0x03005dd5u, 0xde7100d0u,
            0x85d572b2u, 0xcef8d942u, 0x8002cd36u, 0x2f6316bdu
        },
        {},
        {
            0x004fce88u, 0x00000010u, 0x78822408u, 0x67231341u, 0x00000184u,
            0x00000001u
        },
        {},
        {
            0x5cac5ac5u, 0x711edcc8u, 0x767ba8a1u, 0xbbcc6cd8u, 0x42ed4e3fu,
            0x8d5feaa4u, 0xed0b97c3u, 0x323d9f38u, 0x87652f07u
        },
        {},
        {
            0x004fd00cu, 0x00000011u, 0x78822408u, 0x67231341u, 0x00000184u,
            0x00000001u
        },
        {},
        {
            0x5cac5ac5u, 0x08b681bcu, 0x2eff3098u, 0x2d102fdeu, 0x38494f4bu,
            0xb1b6d42du, 0xae48a0d6u, 0x72eadb09u, 0xf0172704u
        },
        {},
        {
            0x004fd190u, 0x00000012u, 0x78822408u, 0x67231341u, 0x00000184u,
            0x00000001u
        },
        {},
        {
            0x5cac5ac5u, 0xace5243eu, 0x98551132u, 0xe272ca43u, 0x2718fe59u,
            0x56c61ae0u, 0xe4ca3758u, 0xaf9b28fdu, 0x619eb4f9u
        },
        {},
        {
            0x004fd314u, 0x00000013u, 0x78822408u, 0x67231341u, 0x00000184u,
            0x00000001u
        },
        {},
        {
            0x5cac5ac5u, 0xaa2e4667u, 0x9e74f18cu, 0x640c316eu, 0xa6b52b23u,
            0x50e683c6u, 0x03585304u, 0x5a29faceu, 0x176f16cau
        },
        {},
        {
            0x004fd498u, 0x00000014u, 0x78822408u, 0x67231341u, 0x00000184u,
            0x00000001u
        },
        {},
        {
            0x5cac5ac5u, 0x19e9260bu, 0xdedd87b6u, 0xb6fbc8d4u, 0xacd7a5ecu,
            0x121d9b82u, 0x30252d78u, 0x50a50370u, 0xf40b4bcdu
        },
        {},
        {
            0x004fd61cu, 0x00000015u, 0x78822408u, 0x67231341u, 0x00000184u,
            0x00000001u
        },
        {},
        {
            0x5cac5ac5u, 0xede13cb4u, 0x8b4d0fa2u, 0x15267313u, 0x607cebc3u,
            0xba339589u, 0x7c1318e2u, 0x83273f98u, 0x5dc92078u
        },
        {},
        {
            0x004fd7a0u, 0x00000016u, 0x78822408u, 0x67231341u, 0x00000184u,
            0x00000001u
        },
        {},
        {
            0x5cac5ac5u, 0xef0cc2efu, 0x18f1fefbu, 0xcc24d50fu, 0x04960a85u,
            0x4289fff2u, 0xfdd35067u, 0x88347127u, 0x6e9428e5u
        },
        {},
        {
            0x004fd924u, 0x00000017u, 0x78822408u, 0x67231341u, 0x00000184u,
            0x00000001u
        },
        {},
        {
            0x5cac5ac5u, 0xfaf162deu, 0xdd7cf890u, 0x43bfac7au, 0xbde7427au,
            0x609ca006u, 0xede1230bu, 0x5b9b2ce8u, 0x1e1ad273u
        },
        {},
        {
            0x004fdaa8u, 0x00000018u, 0x78822408u, 0x67231341u, 0x00000184u,
            0x00000001u
        },
        {},
        {
            0x5cac5ac5u, 0x87637eecu, 0x149f0da1u, 0x24b67147u, 0xf8bded2au,
            0x36f53842u, 0x64f941ffu, 0x1d81b045u, 0xb975317cu
        },
        {},
        {
            0x004fdc2cu, 0x00000019u, 0x78822408u, 0x67231341u, 0x00000184u,
            0x00000001u
        },
        {},
        {
            0x5cac5ac5u, 0xabc568ecu, 0xf1073b0du, 0x7a1cfd4bu, 0x021647d1u,
            0x0afbb001u, 0xe0b762e6u, 0x844b88f0u, 0x549947fau
        },
        {},
        {
            0x004fddb0u, 0x0000001au, 0x78822408u, 0x67231341u, 0x00000184u,
            0x00000001u
        },
        {},
        {
            0x5cac5ac5u, 0x9b700dcau, 0xc9a39533u, 0xbe620fe6u, 0x87f04ae5u,
            0x705e113bu, 0x903e2b86u, 0xc818ef47u, 0xee242512u
        },
        {},
        {
            0x004fdf34u, 0x0000001bu, 0x78822408u, 0x67231341u, 0x00000184u,
            0x00000001u
        },
        {},
        {
            0x5cac5ac5u, 0x0f149a70u, 0x9181bf5du, 0x4d67d25du, 0x317058d8u,
            0x243581ccu, 0x10d5d185u, 0x2e16a5fau, 0x4eaabf0bu
        },
        {},
        {
            0x004fe0b8u, 0x0000001cu, 0x78822408u, 0x67231341u, 0x00000184u,
            0x00000001u
        },
        {},
        {
            0x5cac5ac5u, 0x163cece0u, 0xbfce2824u, 0x4fdea24eu, 0x2aac17adu,
            0xfc8a42d3u, 0x72ac179du, 0x9b2846bcu, 0x383a903cu
        },
        {},
        {
            0x004fe23cu, 0x0000001du, 0x78822408u, 0x67231341u, 0x00000184u,
            0x00000001u
        },
        {},
        {
            0x5cac5ac5u, 0x1e1758ebu, 0xe7d9847au, 0x610f89e8u, 0x2789c7b4u,
            0x4c9d0560u, 0x28c281aau, 0x5b3922e4u, 0xf94f28d2u
        },
        {},
        {
            0x004fe3c0u, 0x0000001eu, 0x78822408u, 0x67231341u, 0x00000184u,
            0x00000001u
        },
        {},
        {
            0x5cac5ac5u, 0x5a9099f9u, 0xfaa0285au, 0x6bf74621u, 0x2574c7b0u,
            0xd624fa52u, 0xb3ba98adu, 0x849f3584u, 0x54931ac9u
        },
        {},
        {
            0x004fe544u, 0x0000001fu, 0x78822408u, 0x67231341u, 0x00000184u,
            0x00000001u
        },
        {},
        {
            0x5cac5ac5u, 0x50934fe3u, 0x7287bc24u, 0x6deb8461u, 0xd9b8d48eu,
            0x93a9dbcdu, 0x23c7e3e2u, 0xf56a0edeu, 0xfdc570fbu
        },
        {},
        {
            0x004fe6c8u, 0x00000020u, 0x78822408u, 0x67231341u, 0x00000184u,
            0x00000001u
        },
        {},
        {
            0x5cac5ac5u, 0x7161a1ebu, 0x2a320c55u, 0x1f58bc46u, 0xaedfefe4u,
            0xb8f1f581u, 0xd96b5fddu, 0xab2e0bf2u, 0x687991feu
        },
        {},
        {
            0x004fe84cu, 0x00000021u, 0x78822408u, 0x67231341u, 0x00000184u,
            0x00000001u
        },
        {},
        {
            0x5cac5ac5u, 0x98ad601eu, 0x33162dc4u, 0x2fa70bfbu, 0xe33df2c4u,
            0xc2797da2u, 0xca39852du, 0xf97af00au, 0x0a3150abu
        },
        {},
        {
            0x004fe9d0u, 0x00000022u, 0x78822408u, 0x67231341u, 0x00000184u,
            0x00000001u
        },
        {},
        {
            0x5cac5ac5u, 0x327da16eu, 0x32879538u, 0x21c91d2eu, 0x2a0ef88eu,
            0x3ec7e87eu, 0xdff0144du, 0xab6de792u, 0x29a0809bu
        },
        {},
        {
            0x004feb54u, 0x00000023u, 0x78822408u, 0x67231341u, 0x00000184u,
            0x00000001u
        },
        {},
        {
            0x5cac5ac5u, 0x26a712b2u, 0x44fe46d3u, 0x504a3dcau, 0xdb207fb3u,
            0xdc9efacdu, 0x4f4637adu, 0x83debac9u, 0x1489b44bu
        },
        {},
        {
            0x004fecd8u, 0x00000024u, 0x78822408u, 0x67231341u, 0x00000184u,
            0x00000001u
        },
        {},
        {
            0x5cac5ac5u, 0xf358ee18u, 0x9496ff7bu, 0xf1098d58u, 0x3fb8f2c7u,
            0x00bcc632u, 0xad4b7765u, 0xdef5dd73u, 0xbcecf705u
        },
        {},
        {
            0x004fee5cu, 0x00000025u, 0x78822408u, 0x67231341u, 0x00000184u,
            0x00000001u
        },
        {},
        {
            0x5cac5ac5u, 0x0c08c9f1u, 0xf32514bfu, 0x31af93ffu, 0x3b2d29c3u,
            0x1d60df3fu, 0x2da90332u, 0xeef7f15au, 0xd8c173c4u
        },
        {},
        {
            0x004fefe0u, 0x00000026u, 0x78822408u, 0x67231341u, 0x00000184u,
            0x00000001u
        },
        {},
        {
            0x5cac5ac5u, 0x69dbf1a0u, 0x7bd4e32du, 0xa5995d27u, 0xd5d8b18du,
            0x03004c37u, 0x8047f56cu, 0x5c3af2a7u, 0x15618a75u
        },
        {},
        {
            0x004ff164u, 0x00000027u, 0x78822408u, 0x67231341u, 0x00000184u,
            0x00000001u
        },
        {},
        {
            0x5cac5ac5u, 0x9c012296u, 0x110c6edbu, 0x87f76140u, 0x3c45697cu,
            0x24114ca1u, 0xd93a6af3u, 0xd7be370cu, 0x624c9270u
        },
        {},
        {
            0x004ff2e8u, 0x00000028u, 0x78822408u, 0x67231341u, 0x00000184u,
            0x00000001u
        },
        {},
        {
            0x5cac5ac5u, 0xc440e280u, 0x429dfbc6u, 0xc07e1c14u, 0x5d3e7252u,
            0xc19b1120u, 0x4a52a589u, 0x0bd38726u, 0xacae8515u
        },
        {},
        {
            0x004ff46cu, 0x00000029u, 0x78822408u, 0x67231341u, 0x00000184u,
            0x00000001u
        },
        {},
        {
            0x5cac5ac5u, 0xcefb7552u, 0x9d9dcccau, 0x2f7bc956u, 0x7251e275u,
            0xb2c9f833u, 0x9b208a70u, 0x9a1b8dc0u, 0x1cbd6d3cu
        },
        {},
        {
            0x004ff5f0u, 0x0000002au, 0x78822408u, 0x67231341u, 0x00000184u,
            0x00000001u
        },
        {},
        {
            0x5cac5ac5u, 0xde6d3d69u, 0x241ec11au, 0x8e5f05a5u, 0xc713dcfcu,
            0x5f148cd4u, 0xda01b930u, 0xe2066658u, 0xbc740384u
        },
        {},
        {
            0x004ff774u, 0x0000002bu, 0x78822408u, 0x67231341u, 0x00000184u,
            0x00000001u
        },
        {},
        {
            0x5cac5ac5u, 0xc94d65e9u, 0xf05b4a81u, 0x12b50e7bu, 0xf916196eu,
            0x5de853f1u, 0xf2099eaau, 0x1d8c3fbeu, 0x6de226abu
        },
        {},
        {
            0x004ff8f8u, 0x0000002cu, 0x78822408u, 0x67231341u, 0x00000184u,
            0x00000001u
        },
        {},
        {
            0x5cac5ac5u, 0x8d077b58u, 0xbaefc72bu, 0xf9fd35f0u, 0x65586f19u,
            0xef4e4e62u, 0xa22fe840u, 0x7003a232u, 0x829cd9fbu
        },
        {},
        {
            0x004ffa7cu, 0x0000002du, 0x78822408u, 0x67231341u, 0x00000184u,
            0x00000001u
        },
        {},
        {
            0x5cac5ac5u, 0xbcf80c82u, 0x184ececdu, 0xe60a13e0u, 0x9b051fe5u,
            0x3634ee8cu, 0xf53b98efu
        },
        {0xdb, 0xc5, 0xb4}
    },
    {
        "\011_6Dt", {},
        {
            0x004ffc00u, 0x0000002eu, 0x78822408u, 0x67231341u, 0x00000184u,
            0x00000001u
        },
        {},
        {
            0x5cac5ac5u, 0x93428ee1u, 0xfa31eac9u, 0xa2782198u, 0x81103709u,
            0x7614d07fu, 0x56bbfa52u, 0xf8a6f127u, 0x2a5011aeu
        },
        {},
        {
            0x004ffd84u, 0x0000002fu, 0x78822408u, 0x67231341u, 0x00000184u,
            0x00000001u
        },
        {},
        {
            0x5cac5ac5u, 0xfdffb2fdu, 0x3f68c5fbu, 0xbc6177fbu, 0x28535f94u,
            0x1e2a0107u, 0x139cd1cdu, 0x71b0493fu, 0xc2670787u
        },
        {},
        {
            0x004fff08u, 0x00000030u, 0x78822408u, 0x67231341u, 0x00000184u,
            0x00000001u
        },
        {},
        {
            0x5cac5ac5u, 0x39561f4au, 0x99feecb6u, 0x3d458f4du, 0xc1ec59dbu,
            0x8cc7622du, 0x4c7cca28u, 0x336b3ce4u, 0xe3c15a2eu
        },
        {},
        {
            0x0050008cu, 0x00000031u, 0x78822408u, 0x67231341u, 0x00000184u,
            0x00000001u
        },
        {},
        {
            0x5cac5ac5u, 0x81616f95u, 0x04fd5d3cu, 0x75c8bbd7u, 0x6ad8a223u,
            0xa5299fe2u, 0x683228d9u, 0xce7662f1u, 0x6c9787ceu
        },
        {},
        {
            0x00500210u, 0x00000032u, 0x78822408u, 0x67231341u, 0x00000184u,
            0x00000001u
        },
        {},
        {
            0x5cac5ac5u, 0xb4f68c52u, 0x008e7a4fu, 0x36355b6eu, 0x162d63e4u,
            0x08d41c93u, 0xee6eca1cu, 0x7c7ef543u, 0x601ed281u
        },
        {},
        {
            0x00500394u, 0x00000033u, 0x78822408u, 0x67231341u, 0x00000184u,
            0x00000001u
        },
        {},
        {
            0x5cac5ac5u, 0x58953942u, 0xd65c6197u, 0x6c6ffc79u, 0x30c32ac3u,
            0xfa919a66u, 0x951d24e4u, 0x254b44e9u, 0xa8105095u
        },
        {},
        {
            0x00500518u, 0x00000034u, 0x78822408u, 0x67231341u, 0x00000184u,
            0x00000001u
        },
        {},
        {
            0x5cac5ac5u, 0x6ca250f5u, 0xb0646dcfu, 0x20bf9adau, 0x1994ad79u,
            0x20f21eebu, 0xa0ae489du, 0x1d19ce94u, 0xfbec36fau
        },
        {},
        {
            0x0050069cu, 0x00000035u, 0x78822408u, 0x67231341u, 0x00000184u,
            0x00000001u
        },
        {},
        {
            0x5cac5ac5u, 0x86a026cau, 0xc58cffccu, 0x64fae100u, 0x60ca4350u,
            0x558f5baeu, 0x06b19541u, 0x29d069dau, 0xe6d3aa4fu
        },
        {},
        {
            0x00500820u, 0x00000036u, 0x78822408u, 0x67231341u, 0x00000184u,
            0x00000001u
        },
        {},
        {
            0x5cac5ac5u, 0x01cb9fe7u, 0xc01bd4cdu, 0xbe4690eeu, 0x7b0831eeu,
            0xfcabbc51u, 0xc30e9909u, 0xc296b990u, 0x2f1fc394u
        },
        {},
        {
            0x005009a4u, 0x00000037u, 0x78822408u, 0x67231341u, 0x00000184u,
            0x00000001u
        },
        {},
        {
            0x5cac5ac5u, 0xcffe17e0u, 0x973be054u, 0x6b10e7c7u, 0xb5151310u,
            0x9f309865u, 0x3d5c7770u, 0x1b3143a3u, 0xbd6a209fu
        },
        {},
        {
            0x00500b28u, 0x00000038u, 0x78822408u, 0x67231341u, 0x00000184u,
            0x00000001u
        },
        {},
        {
            0x5cac5ac5u, 0x05314791u, 0x00e54f03u, 0x88976cf7u, 0x3600567cu,
            0x280b0246u, 0x650ca618u, 0xe5a4cad4u, 0xe7d5764eu
        },
        {},
        {
            0x00500cacu, 0x00000039u, 0x78822408u, 0x67231341u, 0x00000184u,
            0x00000001u
        },
        {},
        {
            0x5cac5ac5u, 0xc0e12eccu, 0x9adb27a1u, 0x35f1b02eu, 0x3fd8b86au,
            0xcf413973u, 0xa28c52a0u, 0x7e85c25du, 0x5e3e4286u
        },
        {},
        {
            0x00500e30u, 0x0000003au, 0x78822408u, 0x67231341u, 0x00000184u,
            0x00000001u
        },
        {},
        {
            0x5cac5ac5u, 0xd23dfc11u, 0x33076262u, 0xff92a8b0u, 0x355bd819u,
            0xadaef53du, 0x3838837bu, 0x3d62199du, 0x0cd53c5bu
        },
        {},
        {
            0x00500fb4u, 0x0000003bu, 0x78822408u, 0x67231341u, 0x00000184u,
            0x00000001u
        },
        {},
        {
            0x5cac5ac5u, 0x7f246f2du, 0x7efeeff3u, 0xad8abf89u, 0x7428da13u,
            0xbc590858u, 0x6a186a27u, 0x75211753u, 0xd8963129u
        },
        {},
        {
            0x00501138u, 0x0000003cu, 0x78822408u, 0x67231341u, 0x00000184u,
            0x00000001u
        },
        {},
        {
            0x5cac5ac5u, 0x085046e4u, 0x6e12508du, 0x2bb524dbu, 0xe38b054cu,
            0xff25ed20u, 0x8a05da49u, 0xffa78687u, 0x18178c29u
        },
        {},
        {
            0x005012bcu, 0x0000003du, 0x78822408u, 0x67231341u, 0x00000184u,
            0x00000001u
        },
        {},
        {
            0x5cac5ac5u, 0x10097351u, 0xa169a1d4u, 0x9a64ee93u, 0x6e491cffu,
            0x525dfc1au, 0xb33faaf5u, 0xba3e0750u, 0xb620b70eu
        },
        {},
        {
            0x00501440u, 0x0000003eu, 0x78822408u, 0x67231341u, 0x00000184u,
            0x00000001u
        },
        {},
        {
            0x5cac5ac5u, 0x4aeceb1eu, 0xe76fb49au, 0x166356bau, 0xa861626au,
            0x014de707u, 0xb2dbf652u, 0x7c931a1bu, 0xc8c6f33eu
        },
        {}, {0x005015c4u, 0x0000003fu, 0x78822408u}
    }
};
NFS_COPY_ALIAS(data_008FC32C, group_008FC32C, 0);
NFS_COPY_ALIAS(data_008FCD36, group_008FC32C, 2570);
NFS_COPY_ALIAS(data_008FFC33, group_008FC32C, 14599);

NFS_COPY_DATA(0x00901944)
Data_00901944 NFS_COPY_NAME(data_00901944) = {
    0x06b1fbcau, 0xac2f0f0au, 0x6cefb74au, 0xa708da0au
};

NFS_COPY_DATA(0x00901954)
Data_00901954 NFS_COPY_NAME(data_00901954) = {
    0x4699a9cbu, 0xb0a70d0bu, 0x2443b54bu, 0xb30c900bu
};

NFS_COPY_DATA(0x00901964)
Data_00901964 NFS_COPY_NAME(data_00901964) = {
    0xbb6a644bu, 0x88b2214bu, 0xfd15314bu, 0xab02c50bu
};

NFS_COPY_DATA(0x00901974)
Data_00901974 NFS_COPY_NAME(data_00901974) = {
    0xf3e26c4bu, 0xccb6334bu, 0xe511234bu, 0xa3aedf0bu
};

NFS_COPY_DATA(0x00901984)
Data_00901984 NFS_COPY_NAME(data_00901984) = {
    0x95e7df8au, 0x2a6838cau, 0x9133590au, 0x496bc34au
};

NFS_COPY_DATA(0x00901994)
Data_00901994 NFS_COPY_NAME(data_00901994) = {
    0xc94fdd8bu, 0x326072cbu, 0x893f0b0bu, 0x0167914bu
};

NFS_COPY_DATA(0x009019A4)
Data_009019A4 NFS_COPY_NAME(data_009019A4) = {
    0x3e69814fu, 0x5e2cf14fu, 0xf6b3354fu, 0x633eeb4fu
};

NFS_COPY_DATA(0x009019B4)
Data_009019B4 NFS_COPY_NAME(data_009019B4) = {
    0x6a41934bu, 0x5204e34bu, 0xaabb7f4bu, 0x631af94bu
};

NFS_COPY_DATA(0x009019C4)
Data_009019C4 NFS_COPY_NAME(data_009019C4) = {
    0xef4e364fu, 0x989a214fu, 0xb911314fu, 0xaf2a950fu
};

NFS_COPY_DATA(0x009019D4)
Data_009019D4 NFS_COPY_NAME(data_009019D4) = {
    0xf3e26c4bu, 0xccb6334bu, 0xe511234bu, 0xa3aedf0bu
};

NFS_COPY_DATA(0x009019E4)
Data_009019E4 NFS_COPY_NAME(data_009019E4) = {
    0xa4405e4bu, 0x03d91f0bu, 0x5f62f54bu, 0x62c5c14bu
};

NFS_COPY_DATA(0x009019F4)
Data_009019F4 NFS_COPY_NAME(data_009019F4) = {
    0xa068164bu, 0x4359050bu, 0x5bc6af4bu, 0x6a41934bu
};

NFS_COPY_DATA(0x00901A04)
Data_00901A04 NFS_COPY_NAME(data_00901A04) = {
    0x01b55c8bu, 0x8c93d1cbu, 0xe23e2e8bu, 0xbb6a644bu
};

NFS_COPY_DATA(0x00901A14)
Data_00901A14 NFS_COPY_NAME(data_00901A14) = {
    0x0119148bu, 0xc49b83cbu, 0xa216268bu, 0xf3e26c4bu
};

NFS_COPY_DATA(0x00901A24)
Data_00901A24 NFS_COPY_NAME(data_00901A24) = {
    0x990839cau, 0x97873e4au, 0x9428af0au, 0x3e71aa4au
};

NFS_COPY_DATA(0x00901A34)
Data_00901A34 NFS_COPY_NAME(data_00901A34) = {
    0x99ac6bcbu, 0xcb03644bu, 0xd8a8ad0bu, 0x32fde04bu
};

NFS_COPY_DATA(0x00901A44)
Data_00901A44 NFS_COPY_NAME(data_00901A44) = {
    0x989a214fu, 0xb911314fu, 0xaf2a950fu, 0x5988894fu
};

NFS_COPY_DATA(0x00901A54)
Data_00901A54 NFS_COPY_NAME(data_00901A54) = {
    0xccb6334bu, 0xe511234bu, 0xa3aedf0bu, 0x5d049b4bu
};

NFS_COPY_DATA(0x00901A64)
Data_00901A64 NFS_COPY_NAME(data_00901A64) = {
    0xe33bb40bu, 0x5eb5bbcbu, 0xb423170bu, 0x30ebef4bu
};

NFS_COPY_DATA(0x00901A74)
Data_00901A74 NFS_COPY_NAME(data_00901A74) = {
    0xeb9fbc0bu, 0x4699a9cbu, 0xb0a70d0bu, 0x2443b54bu
};

NFS_COPY_DATA(0x009061CC)
Data_009061CC NFS_COPY_NAME(data_009061CC) = {
    0xf6b234cfu, 0xff467e0fu, 0x9c32610fu, 0xa991710fu
};

NFS_COPY_DATA(0x009061DC)
Data_009061DC NFS_COPY_NAME(data_009061DC) = {
    0xa216268bu, 0xf3e26c4bu, 0xccb6334bu, 0xe511234bu
};

NFS_COPY_DATA(0x009061EC)
Data_009061EC NFS_COPY_NAME(data_009061EC) = {
    0xbf9bae4fu, 0x4a15fb8fu, 0xf82f0f4fu, 0x38e7b70fu
};

NFS_COPY_DATA(0x009061FC)
Data_009061FC NFS_COPY_NAME(data_009061FC) = {
    0xeb9fbc0bu, 0x4699a9cbu, 0xb0a70d0bu, 0x2443b54bu
};

NFS_COPY_DATA(0x0090620C)
Data_0090620C NFS_COPY_NAME(data_0090620C) = {
    0xc9dd598fu, 0xf4c4040fu, 0x0ff9074fu, 0x0346ad0fu
};

NFS_COPY_DATA(0x0090621C)
Data_0090621C NFS_COPY_NAME(data_0090621C) = {
    0x9df10bcbu, 0xa068164bu, 0x4359050bu, 0x5bc6af4bu
};

}  // namespace nfs::copy
