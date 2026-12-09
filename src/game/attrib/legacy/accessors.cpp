#include "game/attrib/instances/attrib.h"

#include "core/hook.h"

// Two hundred and forty-seven attribute accessors, all of one shape.
//
// This is the family defaults.cpp describes: ask the database for an
// attribute, and if it is not there hand back the shared zero instead, so the
// caller never sees a null. MSVC generated one of these per attribute per
// class and folded none of them, which is why there are so many and why they
// are all four instructions long.
//
//     void* Get(void* owner) {
//         if (void* p = GetValuePtr(owner, key, 0)) return p;
//         return DefaultValuePtr(size);
//     }
//
// The owner is not pushed: it arrives in ecx and is passed straight through,
// which makes each of these a member function of the class it reads from. The
// size argument is what the attribute would occupy — 1, 4, 8, 0x10, 0x40 — and
// DefaultValuePtr ignores it, so it survives only as a record of the type.
//
// The keys have no names in this image: they are hashes of attribute names
// that were stripped from the retail build, and the name table does not
// resolve them. Each function is therefore named after its key, which is at
// least unique and is what a reader has to search for anyway.
//
// Both callees are already ours, so they are called directly rather than
// through their addresses.

namespace nfs::attrib {

// 0x00467D70  key 0x585517F3, 12 bytes
void* NFS_THISCALL Get_585517f3(void* owner) {
    if (void* const value = GetValuePtr(owner, 0x585517f3, 0)) {
        return value;
    }
    return DefaultValuePtr(12);
}

// 0x00467D90  key 0x0C2DA793, 12 bytes
void* NFS_THISCALL Get_0c2da793(void* owner) {
    if (void* const value = GetValuePtr(owner, 0x0c2da793, 0)) {
        return value;
    }
    return DefaultValuePtr(12);
}

// 0x00467DB0  key 0x4B675DC8, 12 bytes
void* NFS_THISCALL Get_4b675dc8(void* owner) {
    if (void* const value = GetValuePtr(owner, 0x4b675dc8, 0)) {
        return value;
    }
    return DefaultValuePtr(12);
}

// 0x00467DD0  key 0xCCF03CB3, 12 bytes
void* NFS_THISCALL Get_ccf03cb3(void* owner) {
    if (void* const value = GetValuePtr(owner, 0xccf03cb3, 0)) {
        return value;
    }
    return DefaultValuePtr(12);
}

// 0x00467DF0  key 0xD74C1435, 12 bytes
void* NFS_THISCALL Get_d74c1435(void* owner) {
    if (void* const value = GetValuePtr(owner, 0xd74c1435, 0)) {
        return value;
    }
    return DefaultValuePtr(12);
}

// 0x00467E10  key 0xD76A6FAD, 12 bytes
void* NFS_THISCALL Get_d76a6fad(void* owner) {
    if (void* const value = GetValuePtr(owner, 0xd76a6fad, 0)) {
        return value;
    }
    return DefaultValuePtr(12);
}

// 0x00467E30  key 0x10204A90, 12 bytes
void* NFS_THISCALL Get_10204a90(void* owner) {
    if (void* const value = GetValuePtr(owner, 0x10204a90, 0)) {
        return value;
    }
    return DefaultValuePtr(12);
}

// 0x004AAE00  key 0xFCC8E754, 8 bytes
void* NFS_THISCALL Get_fcc8e754(void* owner) {
    if (void* const value = GetValuePtr(owner, 0xfcc8e754, 0)) {
        return value;
    }
    return DefaultValuePtr(8);
}

// 0x004AAE50  key 0xBEC30F42, 16 bytes
void* NFS_THISCALL Get_bec30f42(void* owner) {
    if (void* const value = GetValuePtr(owner, 0xbec30f42, 0)) {
        return value;
    }
    return DefaultValuePtr(16);
}

// 0x004AB250  key 0xB12CCB69, 4 bytes
void* NFS_THISCALL Get_b12ccb69(void* owner) {
    if (void* const value = GetValuePtr(owner, 0xb12ccb69, 0)) {
        return value;
    }
    return DefaultValuePtr(4);
}

// 0x004AB2A0  key 0xEACB7696, 1 bytes
void* NFS_THISCALL Get_eacb7696(void* owner) {
    if (void* const value = GetValuePtr(owner, 0xeacb7696, 0)) {
        return value;
    }
    return DefaultValuePtr(1);
}

// 0x004AB4C0  key 0x38AFE02E, 4 bytes
void* NFS_THISCALL Get_38afe02e(void* owner) {
    if (void* const value = GetValuePtr(owner, 0x38afe02e, 0)) {
        return value;
    }
    return DefaultValuePtr(4);
}

// 0x004AB520  key 0xE3836473, 4 bytes
void* NFS_THISCALL Get_e3836473(void* owner) {
    if (void* const value = GetValuePtr(owner, 0xe3836473, 0)) {
        return value;
    }
    return DefaultValuePtr(4);
}

// 0x004AB5B0  key 0x07E3C833, 64 bytes
void* NFS_THISCALL Get_07e3c833(void* owner) {
    if (void* const value = GetValuePtr(owner, 0x07e3c833, 0)) {
        return value;
    }
    return DefaultValuePtr(64);
}

// 0x004ABD80  key 0x7E6BA5C8, 16 bytes
void* NFS_THISCALL Get_7e6ba5c8(void* owner) {
    if (void* const value = GetValuePtr(owner, 0x7e6ba5c8, 0)) {
        return value;
    }
    return DefaultValuePtr(16);
}

// 0x004ABDE0  key 0x0663AAF3, 16 bytes
void* NFS_THISCALL Get_0663aaf3(void* owner) {
    if (void* const value = GetValuePtr(owner, 0x0663aaf3, 0)) {
        return value;
    }
    return DefaultValuePtr(16);
}

// 0x004AD190  key 0x3E1A0DB6, 4 bytes
void* NFS_THISCALL Attrib_Gen_shiftpattern_Down_Engaging_Fall_RPM(void* owner) {
    if (void* const value = GetValuePtr(owner, 0x3e1a0db6, 0)) {
        return value;
    }
    return DefaultValuePtr(4);
}

// 0x004AD300  key 0xCB89B8C8, 4 bytes
void* NFS_THISCALL Attrib_Gen_shiftpattern_Up_Engage(void* owner) {
    if (void* const value = GetValuePtr(owner, 0xcb89b8c8, 0)) {
        return value;
    }
    return DefaultValuePtr(4);
}

// 0x004AD320  key 0x68DA6275, 64 bytes
void* NFS_THISCALL Attrib_Gen_shiftpattern_Up_Engage_Curve(void* owner) {
    if (void* const value = GetValuePtr(owner, 0x68da6275, 0)) {
        return value;
    }
    return DefaultValuePtr(64);
}

// 0x004AD370  key 0x49FB8CE5, 4 bytes
void* NFS_THISCALL Get_49fb8ce5(void* owner) {
    if (void* const value = GetValuePtr(owner, 0x49fb8ce5, 0)) {
        return value;
    }
    return DefaultValuePtr(4);
}

// 0x004B0BD0  key 0xAD8C27F5, 4 bytes
void* NFS_THISCALL Get_ad8c27f5(void* owner) {
    if (void* const value = GetValuePtr(owner, 0xad8c27f5, 0)) {
        return value;
    }
    return DefaultValuePtr(4);
}

// 0x004B0BF0  key 0x1553CD23, 4 bytes
void* NFS_THISCALL Get_1553cd23(void* owner) {
    if (void* const value = GetValuePtr(owner, 0x1553cd23, 0)) {
        return value;
    }
    return DefaultValuePtr(4);
}

// 0x004D1DC0  key 0x2907C135, 4 bytes
void* NFS_THISCALL Get_2907c135(void* owner) {
    if (void* const value = GetValuePtr(owner, 0x2907c135, 0)) {
        return value;
    }
    return DefaultValuePtr(4);
}

// 0x004D1DE0  key 0xCDF83544, 4 bytes
void* NFS_THISCALL Get_cdf83544(void* owner) {
    if (void* const value = GetValuePtr(owner, 0xcdf83544, 0)) {
        return value;
    }
    return DefaultValuePtr(4);
}

// 0x004D1E00  key 0xB4C1B2CF, 4 bytes
void* NFS_THISCALL Get_b4c1b2cf(void* owner) {
    if (void* const value = GetValuePtr(owner, 0xb4c1b2cf, 0)) {
        return value;
    }
    return DefaultValuePtr(4);
}

// 0x004D1E20  key 0xD377B339, 4 bytes
void* NFS_THISCALL Get_d377b339(void* owner) {
    if (void* const value = GetValuePtr(owner, 0xd377b339, 0)) {
        return value;
    }
    return DefaultValuePtr(4);
}

// 0x004D2260  key 0x7F440672, 4 bytes
void* NFS_THISCALL Get_7f440672(void* owner) {
    if (void* const value = GetValuePtr(owner, 0x7f440672, 0)) {
        return value;
    }
    return DefaultValuePtr(4);
}

// 0x004D2320  key 0x170D5554, 4 bytes
void* NFS_THISCALL Get_170d5554(void* owner) {
    if (void* const value = GetValuePtr(owner, 0x170d5554, 0)) {
        return value;
    }
    return DefaultValuePtr(4);
}

// 0x004D23D0  key 0x7E744600, 4 bytes
void* NFS_THISCALL Get_7e744600(void* owner) {
    if (void* const value = GetValuePtr(owner, 0x7e744600, 0)) {
        return value;
    }
    return DefaultValuePtr(4);
}

// 0x004D25A0  key 0x34BECA33, 4 bytes
void* NFS_THISCALL Get_34beca33(void* owner) {
    if (void* const value = GetValuePtr(owner, 0x34beca33, 0)) {
        return value;
    }
    return DefaultValuePtr(4);
}

// 0x004D25C0  key 0xC1EDDD78, 4 bytes
void* NFS_THISCALL Get_c1eddd78(void* owner) {
    if (void* const value = GetValuePtr(owner, 0xc1eddd78, 0)) {
        return value;
    }
    return DefaultValuePtr(4);
}

// 0x004D58C0  key 0xFDF3BC20, 4 bytes
void* NFS_THISCALL Get_fdf3bc20(void* owner) {
    if (void* const value = GetValuePtr(owner, 0xfdf3bc20, 0)) {
        return value;
    }
    return DefaultValuePtr(4);
}

// 0x004D9BE0  key 0x7E744600, 4 bytes
void* NFS_THISCALL Attrib_Gen_smackable_WooshType(void* owner) {
    if (void* const value = GetValuePtr(owner, 0x7e744600, 0)) {
        return value;
    }
    return DefaultValuePtr(4);
}

// 0x004DD240  key 0xB34FC11D, 1 bytes
void* NFS_THISCALL Get_b34fc11d(void* owner) {
    if (void* const value = GetValuePtr(owner, 0xb34fc11d, 0)) {
        return value;
    }
    return DefaultValuePtr(1);
}

// 0x004DD260  key 0xC4E7F7C2, 1 bytes
void* NFS_THISCALL Get_c4e7f7c2(void* owner) {
    if (void* const value = GetValuePtr(owner, 0xc4e7f7c2, 0)) {
        return value;
    }
    return DefaultValuePtr(1);
}

// 0x00564DF0  key 0x85885722, 12 bytes
void* NFS_THISCALL Get_85885722(void* owner) {
    if (void* const value = GetValuePtr(owner, 0x85885722, 0)) {
        return value;
    }
    return DefaultValuePtr(12);
}

// 0x00564E40  key 0xF099B6AC, 1 bytes
void* NFS_THISCALL Get_f099b6ac(void* owner) {
    if (void* const value = GetValuePtr(owner, 0xf099b6ac, 0)) {
        return value;
    }
    return DefaultValuePtr(1);
}

// 0x00564ED0  key 0x5611DB83, 12 bytes
void* NFS_THISCALL Get_5611db83(void* owner) {
    if (void* const value = GetValuePtr(owner, 0x5611db83, 0)) {
        return value;
    }
    return DefaultValuePtr(12);
}

// 0x00565CB0  key 0xAB0179F4, 4 bytes
void* NFS_THISCALL Get_ab0179f4(void* owner) {
    if (void* const value = GetValuePtr(owner, 0xab0179f4, 0)) {
        return value;
    }
    return DefaultValuePtr(4);
}

// 0x00565CD0  key 0x06A077D5, 4 bytes
void* NFS_THISCALL Get_06a077d5(void* owner) {
    if (void* const value = GetValuePtr(owner, 0x06a077d5, 0)) {
        return value;
    }
    return DefaultValuePtr(4);
}

// 0x00565CF0  key 0xD267FACC, 4 bytes
void* NFS_THISCALL Get_d267facc(void* owner) {
    if (void* const value = GetValuePtr(owner, 0xd267facc, 0)) {
        return value;
    }
    return DefaultValuePtr(4);
}

// 0x00565D10  key 0x3C2FDAAB, 4 bytes
void* NFS_THISCALL Get_3c2fdaab(void* owner) {
    if (void* const value = GetValuePtr(owner, 0x3c2fdaab, 0)) {
        return value;
    }
    return DefaultValuePtr(4);
}

// 0x00565D30  key 0xC385F75D, 4 bytes
void* NFS_THISCALL Get_c385f75d(void* owner) {
    if (void* const value = GetValuePtr(owner, 0xc385f75d, 0)) {
        return value;
    }
    return DefaultValuePtr(4);
}

// 0x0056D210  key 0x3B874697, 4 bytes
void* NFS_THISCALL Get_3b874697(void* owner) {
    if (void* const value = GetValuePtr(owner, 0x3b874697, 0)) {
        return value;
    }
    return DefaultValuePtr(4);
}

// 0x0056D320  key 0x58F80E5E, 16 bytes
void* NFS_THISCALL Get_58f80e5e(void* owner) {
    if (void* const value = GetValuePtr(owner, 0x58f80e5e, 0)) {
        return value;
    }
    return DefaultValuePtr(16);
}

// 0x0056EA30  key 0xE52D0FB6, 4 bytes
void* NFS_THISCALL Get_e52d0fb6(void* owner) {
    if (void* const value = GetValuePtr(owner, 0xe52d0fb6, 0)) {
        return value;
    }
    return DefaultValuePtr(4);
}

// 0x0056EA50  key 0x1F71A77C, 4 bytes
void* NFS_THISCALL Get_1f71a77c(void* owner) {
    if (void* const value = GetValuePtr(owner, 0x1f71a77c, 0)) {
        return value;
    }
    return DefaultValuePtr(4);
}

// 0x0056EA70  key 0x678A0C91, 4 bytes
void* NFS_THISCALL Get_678a0c91(void* owner) {
    if (void* const value = GetValuePtr(owner, 0x678a0c91, 0)) {
        return value;
    }
    return DefaultValuePtr(4);
}

// 0x0056EA90  key 0xA9EF0056, 4 bytes
void* NFS_THISCALL Get_a9ef0056(void* owner) {
    if (void* const value = GetValuePtr(owner, 0xa9ef0056, 0)) {
        return value;
    }
    return DefaultValuePtr(4);
}

// 0x0056EAB0  key 0x072CA287, 4 bytes
void* NFS_THISCALL Get_072ca287(void* owner) {
    if (void* const value = GetValuePtr(owner, 0x072ca287, 0)) {
        return value;
    }
    return DefaultValuePtr(4);
}

// 0x0056EAD0  key 0x4192719A, 4 bytes
void* NFS_THISCALL Get_4192719a(void* owner) {
    if (void* const value = GetValuePtr(owner, 0x4192719a, 0)) {
        return value;
    }
    return DefaultValuePtr(4);
}

// 0x0056EAF0  key 0xA27DE5FF, 4 bytes
void* NFS_THISCALL Get_a27de5ff(void* owner) {
    if (void* const value = GetValuePtr(owner, 0xa27de5ff, 0)) {
        return value;
    }
    return DefaultValuePtr(4);
}

// 0x0056EB10  key 0xF8BE97EF, 4 bytes
void* NFS_THISCALL Get_f8be97ef(void* owner) {
    if (void* const value = GetValuePtr(owner, 0xf8be97ef, 0)) {
        return value;
    }
    return DefaultValuePtr(4);
}

// 0x0056EB30  key 0xE5D29656, 4 bytes
void* NFS_THISCALL Get_e5d29656(void* owner) {
    if (void* const value = GetValuePtr(owner, 0xe5d29656, 0)) {
        return value;
    }
    return DefaultValuePtr(4);
}

// 0x0056EB50  key 0x55B9418B, 4 bytes
void* NFS_THISCALL Get_55b9418b(void* owner) {
    if (void* const value = GetValuePtr(owner, 0x55b9418b, 0)) {
        return value;
    }
    return DefaultValuePtr(4);
}

// 0x0056EB70  key 0x550807A7, 4 bytes
void* NFS_THISCALL Get_550807a7(void* owner) {
    if (void* const value = GetValuePtr(owner, 0x550807a7, 0)) {
        return value;
    }
    return DefaultValuePtr(4);
}

// 0x005D9500  key 0xA1009A23, 1 bytes
void* NFS_THISCALL Get_a1009a23(void* owner) {
    if (void* const value = GetValuePtr(owner, 0xa1009a23, 0)) {
        return value;
    }
    return DefaultValuePtr(1);
}

// 0x005D9520  key 0x883C65E3, 1 bytes
void* NFS_THISCALL Get_883c65e3(void* owner) {
    if (void* const value = GetValuePtr(owner, 0x883c65e3, 0)) {
        return value;
    }
    return DefaultValuePtr(1);
}

// 0x005D9540  key 0x39509746, 1 bytes
void* NFS_THISCALL Get_39509746(void* owner) {
    if (void* const value = GetValuePtr(owner, 0x39509746, 0)) {
        return value;
    }
    return DefaultValuePtr(1);
}

// 0x005D9560  key 0xB39ED8C3, 1 bytes
void* NFS_THISCALL Get_b39ed8c3(void* owner) {
    if (void* const value = GetValuePtr(owner, 0xb39ed8c3, 0)) {
        return value;
    }
    return DefaultValuePtr(1);
}

// 0x005D9700  key 0x8F186AC4, 4 bytes
void* NFS_THISCALL Get_8f186ac4(void* owner) {
    if (void* const value = GetValuePtr(owner, 0x8f186ac4, 0)) {
        return value;
    }
    return DefaultValuePtr(4);
}

// 0x005D9720  key 0x6CE23062, 4 bytes
void* NFS_THISCALL Get_6ce23062(void* owner) {
    if (void* const value = GetValuePtr(owner, 0x6ce23062, 0)) {
        return value;
    }
    return DefaultValuePtr(4);
}

// 0x005D9740  key 0xA5F39DC7, 4 bytes
void* NFS_THISCALL Get_a5f39dc7(void* owner) {
    if (void* const value = GetValuePtr(owner, 0xa5f39dc7, 0)) {
        return value;
    }
    return DefaultValuePtr(4);
}

// 0x005D9760  key 0xFF5EE5D6, 1 bytes
void* NFS_THISCALL Get_ff5ee5d6(void* owner) {
    if (void* const value = GetValuePtr(owner, 0xff5ee5d6, 0)) {
        return value;
    }
    return DefaultValuePtr(1);
}

// 0x005D9800  key 0x1D33241A, 4 bytes
void* NFS_THISCALL Get_1d33241a(void* owner) {
    if (void* const value = GetValuePtr(owner, 0x1d33241a, 0)) {
        return value;
    }
    return DefaultValuePtr(4);
}

// 0x005D9820  key 0x8E1904C7, 4 bytes
void* NFS_THISCALL Get_8e1904c7(void* owner) {
    if (void* const value = GetValuePtr(owner, 0x8e1904c7, 0)) {
        return value;
    }
    return DefaultValuePtr(4);
}

// 0x005D9840  key 0x462F2E36, 4 bytes
void* NFS_THISCALL Get_462f2e36(void* owner) {
    if (void* const value = GetValuePtr(owner, 0x462f2e36, 0)) {
        return value;
    }
    return DefaultValuePtr(4);
}

// 0x005D9890  key 0x52DC742C, 4 bytes
void* NFS_THISCALL Get_52dc742c(void* owner) {
    if (void* const value = GetValuePtr(owner, 0x52dc742c, 0)) {
        return value;
    }
    return DefaultValuePtr(4);
}

// 0x005D98B0  key 0xF833C06F, 4 bytes
void* NFS_THISCALL Get_f833c06f(void* owner) {
    if (void* const value = GetValuePtr(owner, 0xf833c06f, 0)) {
        return value;
    }
    return DefaultValuePtr(4);
}

// 0x005D98D0  key 0xFD3CF790, 4 bytes
void* NFS_THISCALL Get_fd3cf790(void* owner) {
    if (void* const value = GetValuePtr(owner, 0xfd3cf790, 0)) {
        return value;
    }
    return DefaultValuePtr(4);
}

// 0x005D98F0  key 0xD8BAA07B, 4 bytes
void* NFS_THISCALL Get_d8baa07b(void* owner) {
    if (void* const value = GetValuePtr(owner, 0xd8baa07b, 0)) {
        return value;
    }
    return DefaultValuePtr(4);
}

// 0x005D9910  key 0x10DB04E6, 1 bytes
void* NFS_THISCALL Get_10db04e6(void* owner) {
    if (void* const value = GetValuePtr(owner, 0x10db04e6, 0)) {
        return value;
    }
    return DefaultValuePtr(1);
}

// 0x005D9930  key 0x515AA4E4, 4 bytes
void* NFS_THISCALL Get_515aa4e4(void* owner) {
    if (void* const value = GetValuePtr(owner, 0x515aa4e4, 0)) {
        return value;
    }
    return DefaultValuePtr(4);
}

// 0x005D9950  key 0x4545AB74, 4 bytes
void* NFS_THISCALL Get_4545ab74(void* owner) {
    if (void* const value = GetValuePtr(owner, 0x4545ab74, 0)) {
        return value;
    }
    return DefaultValuePtr(4);
}

// 0x005D9970  key 0x9EB17C1E, 1 bytes
void* NFS_THISCALL Get_9eb17c1e(void* owner) {
    if (void* const value = GetValuePtr(owner, 0x9eb17c1e, 0)) {
        return value;
    }
    return DefaultValuePtr(1);
}

// 0x005D9990  key 0x8069B5A9, 4 bytes
void* NFS_THISCALL Get_8069b5a9(void* owner) {
    if (void* const value = GetValuePtr(owner, 0x8069b5a9, 0)) {
        return value;
    }
    return DefaultValuePtr(4);
}

// 0x005D99B0  key 0xA18A07BA, 4 bytes
void* NFS_THISCALL Get_a18a07ba(void* owner) {
    if (void* const value = GetValuePtr(owner, 0xa18a07ba, 0)) {
        return value;
    }
    return DefaultValuePtr(4);
}

// 0x005D99D0  key 0x1C650104, 1 bytes
void* NFS_THISCALL Get_1c650104(void* owner) {
    if (void* const value = GetValuePtr(owner, 0x1c650104, 0)) {
        return value;
    }
    return DefaultValuePtr(1);
}

// 0x005D9A70  key 0x2AD67092, 1 bytes
void* NFS_THISCALL Get_2ad67092(void* owner) {
    if (void* const value = GetValuePtr(owner, 0x2ad67092, 0)) {
        return value;
    }
    return DefaultValuePtr(1);
}

// 0x005D9B20  key 0x637584FE, 1 bytes
void* NFS_THISCALL Get_637584fe(void* owner) {
    if (void* const value = GetValuePtr(owner, 0x637584fe, 0)) {
        return value;
    }
    return DefaultValuePtr(1);
}

// 0x005D9B40  key 0xDBC08D32, 4 bytes
void* NFS_THISCALL Get_dbc08d32(void* owner) {
    if (void* const value = GetValuePtr(owner, 0xdbc08d32, 0)) {
        return value;
    }
    return DefaultValuePtr(4);
}

// 0x005D9B60  key 0x3918E889, 1 bytes
void* NFS_THISCALL Get_3918e889(void* owner) {
    if (void* const value = GetValuePtr(owner, 0x3918e889, 0)) {
        return value;
    }
    return DefaultValuePtr(1);
}

// 0x005D9B80  key 0x8CB01ABF, 1 bytes
void* NFS_THISCALL Get_8cb01abf(void* owner) {
    if (void* const value = GetValuePtr(owner, 0x8cb01abf, 0)) {
        return value;
    }
    return DefaultValuePtr(1);
}

// 0x005D9BA0  key 0x88A7E3BE, 4 bytes
void* NFS_THISCALL Get_88a7e3be(void* owner) {
    if (void* const value = GetValuePtr(owner, 0x88a7e3be, 0)) {
        return value;
    }
    return DefaultValuePtr(4);
}

// 0x005D9BF0  key 0xEDE6017E, 1 bytes
void* NFS_THISCALL Get_ede6017e(void* owner) {
    if (void* const value = GetValuePtr(owner, 0xede6017e, 0)) {
        return value;
    }
    return DefaultValuePtr(1);
}

// 0x005D9C10  key 0x0F6BCDE1, 4 bytes
void* NFS_THISCALL Get_0f6bcde1(void* owner) {
    if (void* const value = GetValuePtr(owner, 0x0f6bcde1, 0)) {
        return value;
    }
    return DefaultValuePtr(4);
}

// 0x005D9C30  key 0xA78403EC, 4 bytes
void* NFS_THISCALL Get_a78403ec(void* owner) {
    if (void* const value = GetValuePtr(owner, 0xa78403ec, 0)) {
        return value;
    }
    return DefaultValuePtr(4);
}

// 0x005D9CE0  key 0x0D038CFA, 1 bytes
void* NFS_THISCALL Get_0d038cfa(void* owner) {
    if (void* const value = GetValuePtr(owner, 0x0d038cfa, 0)) {
        return value;
    }
    return DefaultValuePtr(1);
}

// 0x005D9D00  key 0x62DFC259, 4 bytes
void* NFS_THISCALL Get_62dfc259(void* owner) {
    if (void* const value = GetValuePtr(owner, 0x62dfc259, 0)) {
        return value;
    }
    return DefaultValuePtr(4);
}

// 0x005D9D20  key 0xB2AC32C7, 1 bytes
void* NFS_THISCALL Get_b2ac32c7(void* owner) {
    if (void* const value = GetValuePtr(owner, 0xb2ac32c7, 0)) {
        return value;
    }
    return DefaultValuePtr(1);
}

// 0x005D9D40  key 0x394ABBC6, 4 bytes
void* NFS_THISCALL Get_394abbc6(void* owner) {
    if (void* const value = GetValuePtr(owner, 0x394abbc6, 0)) {
        return value;
    }
    return DefaultValuePtr(4);
}

// 0x005D9D60  key 0xE4211F4F, 4 bytes
void* NFS_THISCALL Get_e4211f4f(void* owner) {
    if (void* const value = GetValuePtr(owner, 0xe4211f4f, 0)) {
        return value;
    }
    return DefaultValuePtr(4);
}

// 0x005D9D80  key 0x9652AF0F, 1 bytes
void* NFS_THISCALL Get_9652af0f(void* owner) {
    if (void* const value = GetValuePtr(owner, 0x9652af0f, 0)) {
        return value;
    }
    return DefaultValuePtr(1);
}

// 0x005D9DA0  key 0xAA0135E9, 1 bytes
void* NFS_THISCALL Get_aa0135e9(void* owner) {
    if (void* const value = GetValuePtr(owner, 0xaa0135e9, 0)) {
        return value;
    }
    return DefaultValuePtr(1);
}

// 0x005D9DC0  key 0x93FD9FDA, 4 bytes
void* NFS_THISCALL Get_93fd9fda(void* owner) {
    if (void* const value = GetValuePtr(owner, 0x93fd9fda, 0)) {
        return value;
    }
    return DefaultValuePtr(4);
}

// 0x005D9DE0  key 0x8445AF47, 4 bytes
void* NFS_THISCALL Get_8445af47(void* owner) {
    if (void* const value = GetValuePtr(owner, 0x8445af47, 0)) {
        return value;
    }
    return DefaultValuePtr(4);
}

// 0x005D9E00  key 0x857FE432, 4 bytes
void* NFS_THISCALL Get_857fe432(void* owner) {
    if (void* const value = GetValuePtr(owner, 0x857fe432, 0)) {
        return value;
    }
    return DefaultValuePtr(4);
}

// 0x005D9E20  key 0xEA855EAF, 1 bytes
void* NFS_THISCALL Get_ea855eaf(void* owner) {
    if (void* const value = GetValuePtr(owner, 0xea855eaf, 0)) {
        return value;
    }
    return DefaultValuePtr(1);
}

// 0x005D9E40  key 0x3A0E4B19, 4 bytes
void* NFS_THISCALL Get_3a0e4b19(void* owner) {
    if (void* const value = GetValuePtr(owner, 0x3a0e4b19, 0)) {
        return value;
    }
    return DefaultValuePtr(4);
}

// 0x005D9E60  key 0x4393F69B, 1 bytes
void* NFS_THISCALL Get_4393f69b(void* owner) {
    if (void* const value = GetValuePtr(owner, 0x4393f69b, 0)) {
        return value;
    }
    return DefaultValuePtr(1);
}

// 0x005D9E80  key 0x6A9A6F5B, 1 bytes
void* NFS_THISCALL Get_6a9a6f5b(void* owner) {
    if (void* const value = GetValuePtr(owner, 0x6a9a6f5b, 0)) {
        return value;
    }
    return DefaultValuePtr(1);
}

// 0x005D9EA0  key 0xF2FE50D7, 1 bytes
void* NFS_THISCALL Get_f2fe50d7(void* owner) {
    if (void* const value = GetValuePtr(owner, 0xf2fe50d7, 0)) {
        return value;
    }
    return DefaultValuePtr(1);
}

// 0x005D9F40  key 0x181462DA, 4 bytes
void* NFS_THISCALL Get_181462da(void* owner) {
    if (void* const value = GetValuePtr(owner, 0x181462da, 0)) {
        return value;
    }
    return DefaultValuePtr(4);
}

// 0x005D9F60  key 0x777ECE27, 4 bytes
void* NFS_THISCALL Get_777ece27(void* owner) {
    if (void* const value = GetValuePtr(owner, 0x777ece27, 0)) {
        return value;
    }
    return DefaultValuePtr(4);
}

// 0x005D9F80  key 0xDB89AB5C, 4 bytes
void* NFS_THISCALL Get_db89ab5c(void* owner) {
    if (void* const value = GetValuePtr(owner, 0xdb89ab5c, 0)) {
        return value;
    }
    return DefaultValuePtr(4);
}

// 0x005D9FA0  key 0xF5A03629, 4 bytes
void* NFS_THISCALL Get_f5a03629(void* owner) {
    if (void* const value = GetValuePtr(owner, 0xf5a03629, 0)) {
        return value;
    }
    return DefaultValuePtr(4);
}

// 0x005D9FC0  key 0xE8C24416, 4 bytes
void* NFS_THISCALL Get_e8c24416(void* owner) {
    if (void* const value = GetValuePtr(owner, 0xe8c24416, 0)) {
        return value;
    }
    return DefaultValuePtr(4);
}

// 0x005D9FF0  key 0x704F72E8, 4 bytes
void* NFS_THISCALL Get_704f72e8(void* owner) {
    if (void* const value = GetValuePtr(owner, 0x704f72e8, 0)) {
        return value;
    }
    return DefaultValuePtr(4);
}

// 0x005DA010  key 0x3E225EC1, 4 bytes
void* NFS_THISCALL Get_3e225ec1(void* owner) {
    if (void* const value = GetValuePtr(owner, 0x3e225ec1, 0)) {
        return value;
    }
    return DefaultValuePtr(4);
}

// 0x005DA030  key 0xA4E6FCFD, 1 bytes
void* NFS_THISCALL Get_a4e6fcfd(void* owner) {
    if (void* const value = GetValuePtr(owner, 0xa4e6fcfd, 0)) {
        return value;
    }
    return DefaultValuePtr(1);
}

// 0x005DA050  key 0x40F9929F, 1 bytes
void* NFS_THISCALL Get_40f9929f(void* owner) {
    if (void* const value = GetValuePtr(owner, 0x40f9929f, 0)) {
        return value;
    }
    return DefaultValuePtr(1);
}

// 0x005DA070  key 0x0EBDC165, 4 bytes
void* NFS_THISCALL Get_0ebdc165(void* owner) {
    if (void* const value = GetValuePtr(owner, 0x0ebdc165, 0)) {
        return value;
    }
    return DefaultValuePtr(4);
}

// 0x005DA090  key 0xCE4261AC, 1 bytes
void* NFS_THISCALL Get_ce4261ac(void* owner) {
    if (void* const value = GetValuePtr(owner, 0xce4261ac, 0)) {
        return value;
    }
    return DefaultValuePtr(1);
}

// 0x005DA0B0  key 0x1BB16F14, 1 bytes
void* NFS_THISCALL Get_1bb16f14(void* owner) {
    if (void* const value = GetValuePtr(owner, 0x1bb16f14, 0)) {
        return value;
    }
    return DefaultValuePtr(1);
}

// 0x005DA150  key 0x26FD42B0, 4 bytes
void* NFS_THISCALL Get_26fd42b0(void* owner) {
    if (void* const value = GetValuePtr(owner, 0x26fd42b0, 0)) {
        return value;
    }
    return DefaultValuePtr(4);
}

// 0x005DA170  key 0x5EF34802, 4 bytes
void* NFS_THISCALL Get_5ef34802(void* owner) {
    if (void* const value = GetValuePtr(owner, 0x5ef34802, 0)) {
        return value;
    }
    return DefaultValuePtr(4);
}

// 0x005DA190  key 0xE4542E9B, 1 bytes
void* NFS_THISCALL Get_e4542e9b(void* owner) {
    if (void* const value = GetValuePtr(owner, 0xe4542e9b, 0)) {
        return value;
    }
    return DefaultValuePtr(1);
}

// 0x005DA1B0  key 0xFB42C0B9, 4 bytes
void* NFS_THISCALL Get_fb42c0b9(void* owner) {
    if (void* const value = GetValuePtr(owner, 0xfb42c0b9, 0)) {
        return value;
    }
    return DefaultValuePtr(4);
}

// 0x005DA1D0  key 0xC0EEB909, 4 bytes
void* NFS_THISCALL Get_c0eeb909(void* owner) {
    if (void* const value = GetValuePtr(owner, 0xc0eeb909, 0)) {
        return value;
    }
    return DefaultValuePtr(4);
}

// 0x005DA1F0  key 0x9F743A0E, 12 bytes
void* NFS_THISCALL Get_9f743a0e(void* owner) {
    if (void* const value = GetValuePtr(owner, 0x9f743a0e, 0)) {
        return value;
    }
    return DefaultValuePtr(12);
}

// 0x005DA210  key 0x64273C71, 4 bytes
void* NFS_THISCALL Get_64273c71(void* owner) {
    if (void* const value = GetValuePtr(owner, 0x64273c71, 0)) {
        return value;
    }
    return DefaultValuePtr(4);
}

// 0x005DA230  key 0x038A3B53, 4 bytes
void* NFS_THISCALL Get_038a3b53(void* owner) {
    if (void* const value = GetValuePtr(owner, 0x038a3b53, 0)) {
        return value;
    }
    return DefaultValuePtr(4);
}

// 0x005DA250  key 0x416A8409, 4 bytes
void* NFS_THISCALL Get_416a8409(void* owner) {
    if (void* const value = GetValuePtr(owner, 0x416a8409, 0)) {
        return value;
    }
    return DefaultValuePtr(4);
}

// 0x005DA270  key 0x2B1F54F6, 1 bytes
void* NFS_THISCALL Get_2b1f54f6(void* owner) {
    if (void* const value = GetValuePtr(owner, 0x2b1f54f6, 0)) {
        return value;
    }
    return DefaultValuePtr(1);
}

// 0x005DA290  key 0xB0A24ADC, 4 bytes
void* NFS_THISCALL Get_b0a24adc(void* owner) {
    if (void* const value = GetValuePtr(owner, 0xb0a24adc, 0)) {
        return value;
    }
    return DefaultValuePtr(4);
}

// 0x005DA2B0  key 0x7C7CF20F, 4 bytes
void* NFS_THISCALL Get_7c7cf20f(void* owner) {
    if (void* const value = GetValuePtr(owner, 0x7c7cf20f, 0)) {
        return value;
    }
    return DefaultValuePtr(4);
}

// 0x005DA2D0  key 0x7C11C52E, 4 bytes
void* NFS_THISCALL Get_7c11c52e(void* owner) {
    if (void* const value = GetValuePtr(owner, 0x7c11c52e, 0)) {
        return value;
    }
    return DefaultValuePtr(4);
}

// 0x005DA2F0  key 0xBEAB64C5, 4 bytes
void* NFS_THISCALL Get_beab64c5(void* owner) {
    if (void* const value = GetValuePtr(owner, 0xbeab64c5, 0)) {
        return value;
    }
    return DefaultValuePtr(4);
}

// 0x005DA310  key 0xE43B2CCC, 4 bytes
void* NFS_THISCALL Get_e43b2ccc(void* owner) {
    if (void* const value = GetValuePtr(owner, 0xe43b2ccc, 0)) {
        return value;
    }
    return DefaultValuePtr(4);
}

// 0x005DA330  key 0xFD945479, 4 bytes
void* NFS_THISCALL Get_fd945479(void* owner) {
    if (void* const value = GetValuePtr(owner, 0xfd945479, 0)) {
        return value;
    }
    return DefaultValuePtr(4);
}

// 0x005DA380  key 0x9E7A18CE, 1 bytes
void* NFS_THISCALL Get_9e7a18ce(void* owner) {
    if (void* const value = GetValuePtr(owner, 0x9e7a18ce, 0)) {
        return value;
    }
    return DefaultValuePtr(1);
}

// 0x005DA3A0  key 0x5EC1880F, 1 bytes
void* NFS_THISCALL Get_5ec1880f(void* owner) {
    if (void* const value = GetValuePtr(owner, 0x5ec1880f, 0)) {
        return value;
    }
    return DefaultValuePtr(1);
}

// 0x005DA3C0  key 0xCB01E454, 4 bytes
void* NFS_THISCALL Get_cb01e454(void* owner) {
    if (void* const value = GetValuePtr(owner, 0xcb01e454, 0)) {
        return value;
    }
    return DefaultValuePtr(4);
}

// 0x005DA3E0  key 0x477EC5AA, 4 bytes
void* NFS_THISCALL Get_477ec5aa(void* owner) {
    if (void* const value = GetValuePtr(owner, 0x477ec5aa, 0)) {
        return value;
    }
    return DefaultValuePtr(4);
}

// 0x005DA400  key 0xD3657D92, 4 bytes
void* NFS_THISCALL Get_d3657d92(void* owner) {
    if (void* const value = GetValuePtr(owner, 0xd3657d92, 0)) {
        return value;
    }
    return DefaultValuePtr(4);
}

// 0x005DA420  key 0x6DD4B98B, 4 bytes
void* NFS_THISCALL Get_6dd4b98b(void* owner) {
    if (void* const value = GetValuePtr(owner, 0x6dd4b98b, 0)) {
        return value;
    }
    return DefaultValuePtr(4);
}

// 0x005DA440  key 0xD617FEDC, 4 bytes
void* NFS_THISCALL Get_d617fedc(void* owner) {
    if (void* const value = GetValuePtr(owner, 0xd617fedc, 0)) {
        return value;
    }
    return DefaultValuePtr(4);
}

// 0x005DA460  key 0xF9120D73, 4 bytes
void* NFS_THISCALL Get_f9120d73(void* owner) {
    if (void* const value = GetValuePtr(owner, 0xf9120d73, 0)) {
        return value;
    }
    return DefaultValuePtr(4);
}

// 0x005DA480  key 0xB809D19C, 1 bytes
void* NFS_THISCALL Get_b809d19c(void* owner) {
    if (void* const value = GetValuePtr(owner, 0xb809d19c, 0)) {
        return value;
    }
    return DefaultValuePtr(1);
}

// 0x005DA4A0  key 0x5A6A57C6, 4 bytes
void* NFS_THISCALL Get_5a6a57c6(void* owner) {
    if (void* const value = GetValuePtr(owner, 0x5a6a57c6, 0)) {
        return value;
    }
    return DefaultValuePtr(4);
}

// 0x005DA4C0  key 0x1823B89E, 4 bytes
void* NFS_THISCALL Get_1823b89e(void* owner) {
    if (void* const value = GetValuePtr(owner, 0x1823b89e, 0)) {
        return value;
    }
    return DefaultValuePtr(4);
}

// 0x005DA4E0  key 0x0E47FE63, 1 bytes
void* NFS_THISCALL Get_0e47fe63(void* owner) {
    if (void* const value = GetValuePtr(owner, 0x0e47fe63, 0)) {
        return value;
    }
    return DefaultValuePtr(1);
}

// 0x005DA580  key 0xDDF411F5, 4 bytes
void* NFS_THISCALL Get_ddf411f5(void* owner) {
    if (void* const value = GetValuePtr(owner, 0xddf411f5, 0)) {
        return value;
    }
    return DefaultValuePtr(4);
}

// 0x005DA5A0  key 0xCBD7ADF9, 4 bytes
void* NFS_THISCALL Get_cbd7adf9(void* owner) {
    if (void* const value = GetValuePtr(owner, 0xcbd7adf9, 0)) {
        return value;
    }
    return DefaultValuePtr(4);
}

// 0x005DA5C0  key 0xE0D01505, 4 bytes
void* NFS_THISCALL Get_e0d01505(void* owner) {
    if (void* const value = GetValuePtr(owner, 0xe0d01505, 0)) {
        return value;
    }
    return DefaultValuePtr(4);
}

// 0x005DA5E0  key 0x839602AB, 4 bytes
void* NFS_THISCALL Get_839602ab(void* owner) {
    if (void* const value = GetValuePtr(owner, 0x839602ab, 0)) {
        return value;
    }
    return DefaultValuePtr(4);
}

// 0x005DA600  key 0x918C796E, 4 bytes
void* NFS_THISCALL Get_918c796e(void* owner) {
    if (void* const value = GetValuePtr(owner, 0x918c796e, 0)) {
        return value;
    }
    return DefaultValuePtr(4);
}

// 0x005DA620  key 0x277566F3, 4 bytes
void* NFS_THISCALL Get_277566f3(void* owner) {
    if (void* const value = GetValuePtr(owner, 0x277566f3, 0)) {
        return value;
    }
    return DefaultValuePtr(4);
}

// 0x005DA640  key 0x3E9156CA, 1 bytes
void* NFS_THISCALL Get_3e9156ca(void* owner) {
    if (void* const value = GetValuePtr(owner, 0x3e9156ca, 0)) {
        return value;
    }
    return DefaultValuePtr(1);
}

// 0x005DA660  key 0xA0697302, 4 bytes
void* NFS_THISCALL Get_a0697302(void* owner) {
    if (void* const value = GetValuePtr(owner, 0xa0697302, 0)) {
        return value;
    }
    return DefaultValuePtr(4);
}

// 0x005DA680  key 0xC3710777, 4 bytes
void* NFS_THISCALL Get_c3710777(void* owner) {
    if (void* const value = GetValuePtr(owner, 0xc3710777, 0)) {
        return value;
    }
    return DefaultValuePtr(4);
}

// 0x005DA6A0  key 0x4E90219D, 4 bytes
void* NFS_THISCALL Get_4e90219d(void* owner) {
    if (void* const value = GetValuePtr(owner, 0x4e90219d, 0)) {
        return value;
    }
    return DefaultValuePtr(4);
}

// 0x005DA6C0  key 0x7585F041, 4 bytes
void* NFS_THISCALL Get_7585f041(void* owner) {
    if (void* const value = GetValuePtr(owner, 0x7585f041, 0)) {
        return value;
    }
    return DefaultValuePtr(4);
}

// 0x005DA6E0  key 0x9DFF3C3D, 4 bytes
void* NFS_THISCALL Get_9dff3c3d(void* owner) {
    if (void* const value = GetValuePtr(owner, 0x9dff3c3d, 0)) {
        return value;
    }
    return DefaultValuePtr(4);
}

// 0x005DA700  key 0xC64BC341, 4 bytes
void* NFS_THISCALL Get_c64bc341(void* owner) {
    if (void* const value = GetValuePtr(owner, 0xc64bc341, 0)) {
        return value;
    }
    return DefaultValuePtr(4);
}

// 0x005DA720  key 0x6319B692, 4 bytes
void* NFS_THISCALL Get_6319b692(void* owner) {
    if (void* const value = GetValuePtr(owner, 0x6319b692, 0)) {
        return value;
    }
    return DefaultValuePtr(4);
}

// 0x005DA740  key 0x45F2AD6C, 1 bytes
void* NFS_THISCALL Get_45f2ad6c(void* owner) {
    if (void* const value = GetValuePtr(owner, 0x45f2ad6c, 0)) {
        return value;
    }
    return DefaultValuePtr(1);
}

// 0x005DA760  key 0x5816C1FC, 4 bytes
void* NFS_THISCALL Get_5816c1fc(void* owner) {
    if (void* const value = GetValuePtr(owner, 0x5816c1fc, 0)) {
        return value;
    }
    return DefaultValuePtr(4);
}

// 0x005DA830  key 0xDB89AB5C, 4 bytes
void* NFS_THISCALL Get_db89ab5c_2(void* owner) {
    if (void* const value = GetValuePtr(owner, 0xdb89ab5c, 0)) {
        return value;
    }
    return DefaultValuePtr(4);
}

// 0x005DA860  key 0xAB4A196F, 1 bytes
void* NFS_THISCALL Get_ab4a196f(void* owner) {
    if (void* const value = GetValuePtr(owner, 0xab4a196f, 0)) {
        return value;
    }
    return DefaultValuePtr(1);
}

// 0x00603AB0  key 0xD686D61E, 4 bytes
void* NFS_THISCALL Get_d686d61e(void* owner) {
    if (void* const value = GetValuePtr(owner, 0xd686d61e, 0)) {
        return value;
    }
    return DefaultValuePtr(4);
}

// 0x00603AD0  key 0xFB84BE75, 4 bytes
void* NFS_THISCALL Get_fb84be75(void* owner) {
    if (void* const value = GetValuePtr(owner, 0xfb84be75, 0)) {
        return value;
    }
    return DefaultValuePtr(4);
}

// 0x00603AF0  key 0x5E161BBA, 4 bytes
void* NFS_THISCALL Get_5e161bba(void* owner) {
    if (void* const value = GetValuePtr(owner, 0x5e161bba, 0)) {
        return value;
    }
    return DefaultValuePtr(4);
}

// 0x00603B10  key 0x2241F4CD, 4 bytes
void* NFS_THISCALL Get_2241f4cd(void* owner) {
    if (void* const value = GetValuePtr(owner, 0x2241f4cd, 0)) {
        return value;
    }
    return DefaultValuePtr(4);
}

// 0x00604160  key 0x6DF0ABFE, 1 bytes
void* NFS_THISCALL Get_6df0abfe(void* owner) {
    if (void* const value = GetValuePtr(owner, 0x6df0abfe, 0)) {
        return value;
    }
    return DefaultValuePtr(1);
}

// 0x00668260  key 0x0EF6DDF2, 16 bytes
void* NFS_THISCALL Get_0ef6ddf2(void* owner) {
    if (void* const value = GetValuePtr(owner, 0x0ef6ddf2, 0)) {
        return value;
    }
    return DefaultValuePtr(16);
}

// 0x00668290  key 0x5AAB860F, 16 bytes
void* NFS_THISCALL Get_5aab860f(void* owner) {
    if (void* const value = GetValuePtr(owner, 0x5aab860f, 0)) {
        return value;
    }
    return DefaultValuePtr(16);
}

// 0x006682F0  key 0x171737E9, 12 bytes
void* NFS_THISCALL Get_171737e9(void* owner) {
    if (void* const value = GetValuePtr(owner, 0x171737e9, 0)) {
        return value;
    }
    return DefaultValuePtr(12);
}

// 0x00668310  key 0xCDC136E8, 4 bytes
void* NFS_THISCALL Get_cdc136e8(void* owner) {
    if (void* const value = GetValuePtr(owner, 0xcdc136e8, 0)) {
        return value;
    }
    return DefaultValuePtr(4);
}

// 0x00668340  key 0x9A5537FE, 12 bytes
void* NFS_THISCALL Get_9a5537fe(void* owner) {
    if (void* const value = GetValuePtr(owner, 0x9a5537fe, 0)) {
        return value;
    }
    return DefaultValuePtr(12);
}

// 0x00669990  key 0x6E4DE905, 1 bytes
void* NFS_THISCALL Get_6e4de905(void* owner) {
    if (void* const value = GetValuePtr(owner, 0x6e4de905, 0)) {
        return value;
    }
    return DefaultValuePtr(1);
}

// 0x006699B0  key 0xBEE139F1, 1 bytes
void* NFS_THISCALL Get_bee139f1(void* owner) {
    if (void* const value = GetValuePtr(owner, 0xbee139f1, 0)) {
        return value;
    }
    return DefaultValuePtr(1);
}

// 0x006699D0  key 0xB5C0DAC8, 4 bytes
void* NFS_THISCALL Get_b5c0dac8(void* owner) {
    if (void* const value = GetValuePtr(owner, 0xb5c0dac8, 0)) {
        return value;
    }
    return DefaultValuePtr(4);
}

// 0x00669A70  key 0xE9D83D0C, 1 bytes
void* NFS_THISCALL Get_e9d83d0c(void* owner) {
    if (void* const value = GetValuePtr(owner, 0xe9d83d0c, 0)) {
        return value;
    }
    return DefaultValuePtr(1);
}

// 0x00669A90  key 0xD1D3909A, 4 bytes
void* NFS_THISCALL Get_d1d3909a(void* owner) {
    if (void* const value = GetValuePtr(owner, 0xd1d3909a, 0)) {
        return value;
    }
    return DefaultValuePtr(4);
}

// 0x00669B00  key 0x360552DA, 4 bytes
void* NFS_THISCALL Get_360552da(void* owner) {
    if (void* const value = GetValuePtr(owner, 0x360552da, 0)) {
        return value;
    }
    return DefaultValuePtr(4);
}

// 0x00669B20  key 0xC141F7F8, 4 bytes
void* NFS_THISCALL Get_c141f7f8(void* owner) {
    if (void* const value = GetValuePtr(owner, 0xc141f7f8, 0)) {
        return value;
    }
    return DefaultValuePtr(4);
}

// 0x00669B80  key 0x73C58CBF, 1 bytes
void* NFS_THISCALL Get_73c58cbf(void* owner) {
    if (void* const value = GetValuePtr(owner, 0x73c58cbf, 0)) {
        return value;
    }
    return DefaultValuePtr(1);
}

// 0x00669BA0  key 0xEE0011E3, 1 bytes
void* NFS_THISCALL Get_ee0011e3(void* owner) {
    if (void* const value = GetValuePtr(owner, 0xee0011e3, 0)) {
        return value;
    }
    return DefaultValuePtr(1);
}

// 0x00669BC0  key 0x5739788B, 1 bytes
void* NFS_THISCALL Get_5739788b(void* owner) {
    if (void* const value = GetValuePtr(owner, 0x5739788b, 0)) {
        return value;
    }
    return DefaultValuePtr(1);
}

// 0x006BF050  key 0xC8BAF5D6, 4 bytes
void* NFS_THISCALL Get_c8baf5d6(void* owner) {
    if (void* const value = GetValuePtr(owner, 0xc8baf5d6, 0)) {
        return value;
    }
    return DefaultValuePtr(4);
}

// 0x006BF070  key 0x555FD699, 4 bytes
void* NFS_THISCALL Get_555fd699(void* owner) {
    if (void* const value = GetValuePtr(owner, 0x555fd699, 0)) {
        return value;
    }
    return DefaultValuePtr(4);
}

// 0x006BF090  key 0x2CF0B378, 16 bytes
void* NFS_THISCALL Get_2cf0b378(void* owner) {
    if (void* const value = GetValuePtr(owner, 0x2cf0b378, 0)) {
        return value;
    }
    return DefaultValuePtr(16);
}

// 0x006BF0B0  key 0xA450F56C, 16 bytes
void* NFS_THISCALL Get_a450f56c(void* owner) {
    if (void* const value = GetValuePtr(owner, 0xa450f56c, 0)) {
        return value;
    }
    return DefaultValuePtr(16);
}

// 0x006BF0D0  key 0x110882D5, 1 bytes
void* NFS_THISCALL Get_110882d5(void* owner) {
    if (void* const value = GetValuePtr(owner, 0x110882d5, 0)) {
        return value;
    }
    return DefaultValuePtr(1);
}

// 0x006BF0F0  key 0xDBA22A95, 4 bytes
void* NFS_THISCALL Get_dba22a95(void* owner) {
    if (void* const value = GetValuePtr(owner, 0xdba22a95, 0)) {
        return value;
    }
    return DefaultValuePtr(4);
}

// 0x006BF110  key 0x2F70D78A, 4 bytes
void* NFS_THISCALL Get_2f70d78a(void* owner) {
    if (void* const value = GetValuePtr(owner, 0x2f70d78a, 0)) {
        return value;
    }
    return DefaultValuePtr(4);
}

// 0x006C29E0  key 0x8BC39288, 4 bytes
void* NFS_THISCALL Get_8bc39288(void* owner) {
    if (void* const value = GetValuePtr(owner, 0x8bc39288, 0)) {
        return value;
    }
    return DefaultValuePtr(4);
}

// 0x006E8570  key 0xDEC18D3E, 4 bytes
void* NFS_THISCALL Get_dec18d3e(void* owner) {
    if (void* const value = GetValuePtr(owner, 0xdec18d3e, 0)) {
        return value;
    }
    return DefaultValuePtr(4);
}

// 0x006FE050  key 0xB6F42D73, 1 bytes
void* NFS_THISCALL Get_b6f42d73(void* owner) {
    if (void* const value = GetValuePtr(owner, 0xb6f42d73, 0)) {
        return value;
    }
    return DefaultValuePtr(1);
}

// 0x006FE070  key 0xFE3254EA, 1 bytes
void* NFS_THISCALL Get_fe3254ea(void* owner) {
    if (void* const value = GetValuePtr(owner, 0xfe3254ea, 0)) {
        return value;
    }
    return DefaultValuePtr(1);
}

// 0x006FE0B0  key 0x793293DD, 4 bytes
void* NFS_THISCALL Get_793293dd(void* owner) {
    if (void* const value = GetValuePtr(owner, 0x793293dd, 0)) {
        return value;
    }
    return DefaultValuePtr(4);
}

// 0x006FE160  key 0xDB3BD2F3, 4 bytes
void* NFS_THISCALL Get_db3bd2f3(void* owner) {
    if (void* const value = GetValuePtr(owner, 0xdb3bd2f3, 0)) {
        return value;
    }
    return DefaultValuePtr(4);
}

// 0x006FE190  key 0xFFBDAD32, 4 bytes
void* NFS_THISCALL Get_ffbdad32(void* owner) {
    if (void* const value = GetValuePtr(owner, 0xffbdad32, 0)) {
        return value;
    }
    return DefaultValuePtr(4);
}

// 0x006FE1B0  key 0xAECBB4AD, 1 bytes
void* NFS_THISCALL Get_aecbb4ad(void* owner) {
    if (void* const value = GetValuePtr(owner, 0xaecbb4ad, 0)) {
        return value;
    }
    return DefaultValuePtr(1);
}

// 0x006FE1D0  key 0x87930ED2, 1 bytes
void* NFS_THISCALL Get_87930ed2(void* owner) {
    if (void* const value = GetValuePtr(owner, 0x87930ed2, 0)) {
        return value;
    }
    return DefaultValuePtr(1);
}

// 0x006FE200  key 0x77F20778, 1 bytes
void* NFS_THISCALL Get_77f20778(void* owner) {
    if (void* const value = GetValuePtr(owner, 0x77f20778, 0)) {
        return value;
    }
    return DefaultValuePtr(1);
}

// 0x006FE220  key 0x7E18C2F8, 4 bytes
void* NFS_THISCALL Get_7e18c2f8(void* owner) {
    if (void* const value = GetValuePtr(owner, 0x7e18c2f8, 0)) {
        return value;
    }
    return DefaultValuePtr(4);
}

// 0x006FE240  key 0xB9BEFDE0, 4 bytes
void* NFS_THISCALL Get_b9befde0(void* owner) {
    if (void* const value = GetValuePtr(owner, 0xb9befde0, 0)) {
        return value;
    }
    return DefaultValuePtr(4);
}

// 0x006FE260  key 0x69603485, 1 bytes
void* NFS_THISCALL Get_69603485(void* owner) {
    if (void* const value = GetValuePtr(owner, 0x69603485, 0)) {
        return value;
    }
    return DefaultValuePtr(1);
}

// 0x006FE280  key 0x0994E624, 4 bytes
void* NFS_THISCALL Get_0994e624(void* owner) {
    if (void* const value = GetValuePtr(owner, 0x0994e624, 0)) {
        return value;
    }
    return DefaultValuePtr(4);
}

// 0x006FE2A0  key 0x4B331604, 1 bytes
void* NFS_THISCALL Get_4b331604(void* owner) {
    if (void* const value = GetValuePtr(owner, 0x4b331604, 0)) {
        return value;
    }
    return DefaultValuePtr(1);
}

// 0x006FE2C0  key 0x4D663BFC, 1 bytes
void* NFS_THISCALL Get_4d663bfc(void* owner) {
    if (void* const value = GetValuePtr(owner, 0x4d663bfc, 0)) {
        return value;
    }
    return DefaultValuePtr(1);
}

// 0x006FE2F0  key 0x2976B959, 1 bytes
void* NFS_THISCALL Get_2976b959(void* owner) {
    if (void* const value = GetValuePtr(owner, 0x2976b959, 0)) {
        return value;
    }
    return DefaultValuePtr(1);
}

// 0x006FE390  key 0xE0241FC1, 1 bytes
void* NFS_THISCALL Get_e0241fc1(void* owner) {
    if (void* const value = GetValuePtr(owner, 0xe0241fc1, 0)) {
        return value;
    }
    return DefaultValuePtr(1);
}

// 0x006FE550  key 0xE6E5C2A3, 12 bytes
void* NFS_THISCALL Get_e6e5c2a3(void* owner) {
    if (void* const value = GetValuePtr(owner, 0xe6e5c2a3, 0)) {
        return value;
    }
    return DefaultValuePtr(12);
}

// 0x006FEA00  key 0xA00DE933, 4 bytes
void* NFS_THISCALL Get_a00de933(void* owner) {
    if (void* const value = GetValuePtr(owner, 0xa00de933, 0)) {
        return value;
    }
    return DefaultValuePtr(4);
}

// 0x006FEA20  key 0x0E823327, 4 bytes
void* NFS_THISCALL Get_0e823327(void* owner) {
    if (void* const value = GetValuePtr(owner, 0x0e823327, 0)) {
        return value;
    }
    return DefaultValuePtr(4);
}

// 0x006FEA40  key 0x6E590F57, 1 bytes
void* NFS_THISCALL Get_6e590f57(void* owner) {
    if (void* const value = GetValuePtr(owner, 0x6e590f57, 0)) {
        return value;
    }
    return DefaultValuePtr(1);
}

// 0x007328B0  key 0x30B2997B, 12 bytes
void* NFS_THISCALL Attrib_Gen_ecar_DamageEffect(void* owner) {
    if (void* const value = GetValuePtr(owner, 0x30b2997b, 0)) {
        return value;
    }
    return DefaultValuePtr(12);
}

// 0x007328D0  key 0xF7B59FC7, 12 bytes
void* NFS_THISCALL Attrib_Gen_ecar_DeathEffect(void* owner) {
    if (void* const value = GetValuePtr(owner, 0xf7b59fc7, 0)) {
        return value;
    }
    return DefaultValuePtr(12);
}

// 0x007328F0  key 0xD9CCA9A3, 12 bytes
void* NFS_THISCALL Attrib_Gen_ecar_EngineBlownEffect(void* owner) {
    if (void* const value = GetValuePtr(owner, 0xd9cca9a3, 0)) {
        return value;
    }
    return DefaultValuePtr(12);
}

// 0x00732910  key 0x564773BE, 4 bytes
void* NFS_THISCALL Attrib_Gen_ecar_EngineRev(void* owner) {
    if (void* const value = GetValuePtr(owner, 0x564773be, 0)) {
        return value;
    }
    return DefaultValuePtr(4);
}

// 0x00732930  key 0xE2C63383, 4 bytes
void* NFS_THISCALL Attrib_Gen_ecar_EngineRevAngle(void* owner) {
    if (void* const value = GetValuePtr(owner, 0xe2c63383, 0)) {
        return value;
    }
    return DefaultValuePtr(4);
}

// 0x00732950  key 0xFAAD3E61, 4 bytes
void* NFS_THISCALL Attrib_Gen_ecar_EngineRevSpeed(void* owner) {
    if (void* const value = GetValuePtr(owner, 0xfaad3e61, 0)) {
        return value;
    }
    return DefaultValuePtr(4);
}

// 0x00732970  key 0x80E657FF, 4 bytes
void* NFS_THISCALL Attrib_Gen_ecar_EngineVibrationFreq(void* owner) {
    if (void* const value = GetValuePtr(owner, 0x80e657ff, 0)) {
        return value;
    }
    return DefaultValuePtr(4);
}

// 0x00732990  key 0xF947FE58, 4 bytes
void* NFS_THISCALL Attrib_Gen_ecar_EngineVibrationMax(void* owner) {
    if (void* const value = GetValuePtr(owner, 0xf947fe58, 0)) {
        return value;
    }
    return DefaultValuePtr(4);
}

// 0x007329B0  key 0xE91F59BD, 4 bytes
void* NFS_THISCALL Attrib_Gen_ecar_EngineVibrationMin(void* owner) {
    if (void* const value = GetValuePtr(owner, 0xe91f59bd, 0)) {
        return value;
    }
    return DefaultValuePtr(4);
}

// 0x007329D0  key 0xE95257C2, 4 bytes
void* NFS_THISCALL Attrib_Gen_ecar_ExtraPitch(void* owner) {
    if (void* const value = GetValuePtr(owner, 0xe95257c2, 0)) {
        return value;
    }
    return DefaultValuePtr(4);
}

// 0x007329F0  key 0xB1304FDE, 4 bytes
void* NFS_THISCALL Attrib_Gen_ecar_ExtraRearTireOffset(void* owner) {
    if (void* const value = GetValuePtr(owner, 0xb1304fde, 0)) {
        return value;
    }
    return DefaultValuePtr(4);
}

// 0x00732A30  key 0xD9102C65, 1 bytes
void* NFS_THISCALL Attrib_Gen_ecar_IsSkinned(void* owner) {
    if (void* const value = GetValuePtr(owner, 0xd9102c65, 0)) {
        return value;
    }
    return DefaultValuePtr(1);
}

// 0x00732AB0  key 0xA9633FDE, 4 bytes
void* NFS_THISCALL Get_a9633fde(void* owner) {
    if (void* const value = GetValuePtr(owner, 0xa9633fde, 0)) {
        return value;
    }
    return DefaultValuePtr(4);
}

// 0x00732AD0  key 0xB699B7BE, 12 bytes
void* NFS_THISCALL Get_b699b7be(void* owner) {
    if (void* const value = GetValuePtr(owner, 0xb699b7be, 0)) {
        return value;
    }
    return DefaultValuePtr(12);
}

// 0x00732AF0  key 0x60CEC115, 12 bytes
void* NFS_THISCALL Get_60cec115(void* owner) {
    if (void* const value = GetValuePtr(owner, 0x60cec115, 0)) {
        return value;
    }
    return DefaultValuePtr(12);
}

// 0x00732B30  key 0x13EB7DA2, 4 bytes
void* NFS_THISCALL Get_13eb7da2(void* owner) {
    if (void* const value = GetValuePtr(owner, 0x13eb7da2, 0)) {
        return value;
    }
    return DefaultValuePtr(4);
}

// 0x00732B50  key 0x24E25513, 4 bytes
void* NFS_THISCALL Get_24e25513(void* owner) {
    if (void* const value = GetValuePtr(owner, 0x24e25513, 0)) {
        return value;
    }
    return DefaultValuePtr(4);
}

// 0x00732B70  key 0xDA27CD35, 4 bytes
void* NFS_THISCALL Get_da27cd35(void* owner) {
    if (void* const value = GetValuePtr(owner, 0xda27cd35, 0)) {
        return value;
    }
    return DefaultValuePtr(4);
}

// 0x00732BF0  key 0x79356463, 4 bytes
void* NFS_THISCALL Get_79356463(void* owner) {
    if (void* const value = GetValuePtr(owner, 0x79356463, 0)) {
        return value;
    }
    return DefaultValuePtr(4);
}

// 0x00732CD0  key 0x44E52948, 4 bytes
void* NFS_THISCALL Get_44e52948(void* owner) {
    if (void* const value = GetValuePtr(owner, 0x44e52948, 0)) {
        return value;
    }
    return DefaultValuePtr(4);
}

// 0x00732D00  key 0x24CB15EA, 4 bytes
void* NFS_THISCALL Get_24cb15ea(void* owner) {
    if (void* const value = GetValuePtr(owner, 0x24cb15ea, 0)) {
        return value;
    }
    return DefaultValuePtr(4);
}

// 0x0073DA90  key 0xD0B003F4, 4 bytes
void* NFS_THISCALL Get_d0b003f4(void* owner) {
    if (void* const value = GetValuePtr(owner, 0xd0b003f4, 0)) {
        return value;
    }
    return DefaultValuePtr(4);
}

// 0x00764DB0  key 0x16FABA11, 4 bytes
void* NFS_THISCALL Attrib_Gen_gameplay_ShortcutMaxChance(void* owner) {
    if (void* const value = GetValuePtr(owner, 0x16faba11, 0)) {
        return value;
    }
    return DefaultValuePtr(4);
}

// 0x00764DD0  key 0x4EFB950A, 4 bytes
void* NFS_THISCALL Attrib_Gen_gameplay_ShortcutMinChance(void* owner) {
    if (void* const value = GetValuePtr(owner, 0x4efb950a, 0)) {
        return value;
    }
    return DefaultValuePtr(4);
}

// 0x007685E0  key 0x98DBA438, 4 bytes
void* NFS_THISCALL Attrib_Gen_effects_AudioCullDist(void* owner) {
    if (void* const value = GetValuePtr(owner, 0x98dba438, 0)) {
        return value;
    }
    return DefaultValuePtr(4);
}

// 0x00768600  key 0xE82F96CF, 12 bytes
void* NFS_THISCALL Attrib_Gen_effects_AudioFX_BOTTOM(void* owner) {
    if (void* const value = GetValuePtr(owner, 0xe82f96cf, 0)) {
        return value;
    }
    return DefaultValuePtr(12);
}

// 0x00768630  key 0x53DE9F00, 12 bytes
void* NFS_THISCALL Get_53de9f00(void* owner) {
    if (void* const value = GetValuePtr(owner, 0x53de9f00, 0)) {
        return value;
    }
    return DefaultValuePtr(12);
}

// 0x00768650  key 0x7BC5F444, 12 bytes
void* NFS_THISCALL Attrib_Gen_effects_AudioFX_REAR(void* owner) {
    if (void* const value = GetValuePtr(owner, 0x7bc5f444, 0)) {
        return value;
    }
    return DefaultValuePtr(12);
}

// 0x00768670  key 0x4C64ED7B, 12 bytes
void* NFS_THISCALL Attrib_Gen_effects_AudioFX_SIDE(void* owner) {
    if (void* const value = GetValuePtr(owner, 0x4c64ed7b, 0)) {
        return value;
    }
    return DefaultValuePtr(12);
}

// 0x00768690  key 0x74EF4FC8, 12 bytes
void* NFS_THISCALL Attrib_Gen_effects_AudioFX_TOP(void* owner) {
    if (void* const value = GetValuePtr(owner, 0x74ef4fc8, 0)) {
        return value;
    }
    return DefaultValuePtr(12);
}

// 0x007686B0  key 0x15E6552F, 16 bytes
void* NFS_THISCALL Get_15e6552f(void* owner) {
    if (void* const value = GetValuePtr(owner, 0x15e6552f, 0)) {
        return value;
    }
    return DefaultValuePtr(16);
}

// 0x007686E0  key 0xABA86E60, 12 bytes
void* NFS_THISCALL Get_aba86e60(void* owner) {
    if (void* const value = GetValuePtr(owner, 0xaba86e60, 0)) {
        return value;
    }
    return DefaultValuePtr(12);
}

// 0x00768700  key 0xA9402C33, 16 bytes
void* NFS_THISCALL Get_a9402c33(void* owner) {
    if (void* const value = GetValuePtr(owner, 0xa9402c33, 0)) {
        return value;
    }
    return DefaultValuePtr(16);
}

// 0x00768720  key 0x0099CB26, 4 bytes
void* NFS_THISCALL Get_0099cb26(void* owner) {
    if (void* const value = GetValuePtr(owner, 0x0099cb26, 0)) {
        return value;
    }
    return DefaultValuePtr(4);
}

// 0x00768740  key 0x1A2F2B1B, 4 bytes
void* NFS_THISCALL Attrib_Gen_effects_VisualCullDist(void* owner) {
    if (void* const value = GetValuePtr(owner, 0x1a2f2b1b, 0)) {
        return value;
    }
    return DefaultValuePtr(4);
}

// 0x00768D90  key 0x00756239, 4 bytes
void* NFS_THISCALL Get_00756239(void* owner) {
    if (void* const value = GetValuePtr(owner, 0x00756239, 0)) {
        return value;
    }
    return DefaultValuePtr(4);
}

// 0x00768DB0  key 0x1D76EA96, 16 bytes
void* NFS_THISCALL Get_1d76ea96(void* owner) {
    if (void* const value = GetValuePtr(owner, 0x1d76ea96, 0)) {
        return value;
    }
    return DefaultValuePtr(16);
}

// 0x00768DE0  key 0x2EF8A8BF, 4 bytes
void* NFS_THISCALL Get_2ef8a8bf(void* owner) {
    if (void* const value = GetValuePtr(owner, 0x2ef8a8bf, 0)) {
        return value;
    }
    return DefaultValuePtr(4);
}


// 33 more of the same shape, found by the skeleton sweep. Same database
// call, same default, same four instructions; only the key and the size
// differ.

// 0x00402C30  key 0xCC320329, 4 bytes
void* NFS_THISCALL Get_cc320329(void* owner) {
    if (void* const value = GetValuePtr(owner, 0xcc320329, 0)) {
        return value;
    }
    return DefaultValuePtr(4);
}

// 0x00402CE0  key 0x75A2BCD7, 12 bytes
void* NFS_THISCALL Get_75a2bcd7(void* owner) {
    if (void* const value = GetValuePtr(owner, 0x75a2bcd7, 0)) {
        return value;
    }
    return DefaultValuePtr(12);
}

// 0x00402D30  key 0xEC57E16B, 4 bytes
void* NFS_THISCALL Get_ec57e16b(void* owner) {
    if (void* const value = GetValuePtr(owner, 0xec57e16b, 0)) {
        return value;
    }
    return DefaultValuePtr(4);
}

// 0x00402EB0  key 0x858B1097, 4 bytes
void* NFS_THISCALL Get_858b1097(void* owner) {
    if (void* const value = GetValuePtr(owner, 0x858b1097, 0)) {
        return value;
    }
    return DefaultValuePtr(4);
}

// 0x00402ED0  key 0x67A15750, 4 bytes
void* NFS_THISCALL Get_67a15750(void* owner) {
    if (void* const value = GetValuePtr(owner, 0x67a15750, 0)) {
        return value;
    }
    return DefaultValuePtr(4);
}

// 0x00402EF0  key 0x769E8D9E, 4 bytes
void* NFS_THISCALL Get_769e8d9e(void* owner) {
    if (void* const value = GetValuePtr(owner, 0x769e8d9e, 0)) {
        return value;
    }
    return DefaultValuePtr(4);
}

// 0x00402F10  key 0x594E1492, 4 bytes
void* NFS_THISCALL Get_594e1492(void* owner) {
    if (void* const value = GetValuePtr(owner, 0x594e1492, 0)) {
        return value;
    }
    return DefaultValuePtr(4);
}

// 0x00402F30  key 0x1E0AF662, 4 bytes
void* NFS_THISCALL Attrib_Gen_pursuitlevels_CollapseInnerRadius(void* owner) {
    if (void* const value = GetValuePtr(owner, 0x1e0af662, 0)) {
        return value;
    }
    return DefaultValuePtr(4);
}

// 0x00402F50  key 0x947542F2, 4 bytes
void* NFS_THISCALL Attrib_Gen_pursuitlevels_CollapseOuterRadius(void* owner) {
    if (void* const value = GetValuePtr(owner, 0x947542f2, 0)) {
        return value;
    }
    return DefaultValuePtr(4);
}

// 0x00402F70  key 0xDB66950C, 4 bytes
void* NFS_THISCALL Get_db66950c(void* owner) {
    if (void* const value = GetValuePtr(owner, 0xdb66950c, 0)) {
        return value;
    }
    return DefaultValuePtr(4);
}

// 0x00403080  key 0xBEF78612, 4 bytes
void* NFS_THISCALL Get_bef78612(void* owner) {
    if (void* const value = GetValuePtr(owner, 0xbef78612, 0)) {
        return value;
    }
    return DefaultValuePtr(4);
}

// 0x00403100  key 0x7FCEE250, 4 bytes
void* NFS_THISCALL Get_7fcee250(void* owner) {
    if (void* const value = GetValuePtr(owner, 0x7fcee250, 0)) {
        return value;
    }
    return DefaultValuePtr(4);
}

// 0x00403120  key 0x0C77D463, 4 bytes
void* NFS_THISCALL Attrib_Gen_pursuitlevels_MaxCopsCollapsing(void* owner) {
    if (void* const value = GetValuePtr(owner, 0x0c77d463, 0)) {
        return value;
    }
    return DefaultValuePtr(4);
}

// 0x00403140  key 0x8CE3219F, 4 bytes
void* NFS_THISCALL Get_8ce3219f(void* owner) {
    if (void* const value = GetValuePtr(owner, 0x8ce3219f, 0)) {
        return value;
    }
    return DefaultValuePtr(4);
}

// 0x00403160  key 0xEDA0E29C, 4 bytes
void* NFS_THISCALL Get_eda0e29c(void* owner) {
    if (void* const value = GetValuePtr(owner, 0xeda0e29c, 0)) {
        return value;
    }
    return DefaultValuePtr(4);
}

// 0x00403190  key 0x24F7A1BC, 4 bytes
void* NFS_THISCALL Get_24f7a1bc(void* owner) {
    if (void* const value = GetValuePtr(owner, 0x24f7a1bc, 0)) {
        return value;
    }
    return DefaultValuePtr(4);
}

// 0x004031E0  key 0x5A318AF6, 4 bytes
void* NFS_THISCALL Get_5a318af6(void* owner) {
    if (void* const value = GetValuePtr(owner, 0x5a318af6, 0)) {
        return value;
    }
    return DefaultValuePtr(4);
}

// 0x00403200  key 0x5C9F5F55, 4 bytes
void* NFS_THISCALL Get_5c9f5f55(void* owner) {
    if (void* const value = GetValuePtr(owner, 0x5c9f5f55, 0)) {
        return value;
    }
    return DefaultValuePtr(4);
}

// 0x00403220  key 0xC146FC03, 4 bytes
void* NFS_THISCALL Get_c146fc03(void* owner) {
    if (void* const value = GetValuePtr(owner, 0xc146fc03, 0)) {
        return value;
    }
    return DefaultValuePtr(4);
}

// 0x00403270  key 0x3F11FBFC, 4 bytes
void* NFS_THISCALL Get_3f11fbfc(void* owner) {
    if (void* const value = GetValuePtr(owner, 0x3f11fbfc, 0)) {
        return value;
    }
    return DefaultValuePtr(4);
}

// 0x00403320  key 0x0F575B64, 4 bytes
void* NFS_THISCALL Get_0f575b64(void* owner) {
    if (void* const value = GetValuePtr(owner, 0x0f575b64, 0)) {
        return value;
    }
    return DefaultValuePtr(4);
}

// 0x00403340  key 0x7648C884, 4 bytes
void* NFS_THISCALL Attrib_Gen_pursuitlevels_StaggerFormationTime(void* owner) {
    if (void* const value = GetValuePtr(owner, 0x7648c884, 0)) {
        return value;
    }
    return DefaultValuePtr(4);
}

// 0x00403370  key 0x9BF0F433, 4 bytes
void* NFS_THISCALL Get_9bf0f433(void* owner) {
    if (void* const value = GetValuePtr(owner, 0x9bf0f433, 0)) {
        return value;
    }
    return DefaultValuePtr(4);
}

// 0x004033A0  key 0x06CB70D5, 4 bytes
void* NFS_THISCALL Get_06cb70d5(void* owner) {
    if (void* const value = GetValuePtr(owner, 0x06cb70d5, 0)) {
        return value;
    }
    return DefaultValuePtr(4);
}

// 0x004036E0  key 0xE4E4BC48, 4 bytes
void* NFS_THISCALL Get_e4e4bc48(void* owner) {
    if (void* const value = GetValuePtr(owner, 0xe4e4bc48, 0)) {
        return value;
    }
    return DefaultValuePtr(4);
}

// 0x00403AF0  key 0xBF2FDB5C, 4 bytes
void* NFS_THISCALL Attrib_Gen_trafficpattern_SpawnTime(void* owner) {
    if (void* const value = GetValuePtr(owner, 0xbf2fdb5c, 0)) {
        return value;
    }
    return DefaultValuePtr(4);
}

// 0x00403B10  key 0x9E404E33, 4 bytes
void* NFS_THISCALL Attrib_Gen_trafficpattern_SpeedHighway(void* owner) {
    if (void* const value = GetValuePtr(owner, 0x9e404e33, 0)) {
        return value;
    }
    return DefaultValuePtr(4);
}

// 0x00403B30  key 0x7C44962F, 4 bytes
void* NFS_THISCALL Attrib_Gen_trafficpattern_SpeedStreet(void* owner) {
    if (void* const value = GetValuePtr(owner, 0x7c44962f, 0)) {
        return value;
    }
    return DefaultValuePtr(4);
}

// 0x00403CA0  key 0x22515733, 12 bytes
void* NFS_THISCALL Get_22515733(void* owner) {
    if (void* const value = GetValuePtr(owner, 0x22515733, 0)) {
        return value;
    }
    return DefaultValuePtr(12);
}

// 0x00403D10  key 0x7C90BB38, 12 bytes
void* NFS_THISCALL Get_7c90bb38(void* owner) {
    if (void* const value = GetValuePtr(owner, 0x7c90bb38, 0)) {
        return value;
    }
    return DefaultValuePtr(12);
}

// 0x00404970  key 0xB1ECE070, 4 bytes
void* NFS_THISCALL Get_b1ece070(void* owner) {
    if (void* const value = GetValuePtr(owner, 0xb1ece070, 0)) {
        return value;
    }
    return DefaultValuePtr(4);
}

// 0x00404990  key 0x3B798AA2, 4 bytes
void* NFS_THISCALL Attrib_Gen_gameplay_SkillLevel(void* owner) {
    if (void* const value = GetValuePtr(owner, 0x3b798aa2, 0)) {
        return value;
    }
    return DefaultValuePtr(4);
}

// 0x00407D30  key 0x6DB7D192, 4 bytes
void* NFS_THISCALL Get_6db7d192(void* owner) {
    if (void* const value = GetValuePtr(owner, 0x6db7d192, 0)) {
        return value;
    }
    return DefaultValuePtr(4);
}

}  // namespace nfs::attrib

NFS_BIND_CODE(0x00467d70, nfs::attrib::Get_585517f3);
NFS_DIAGNOSTIC_CODE(0x00467d70, nfs::attrib::Get_585517f3);
NFS_BIND_CODE(0x00467d90, nfs::attrib::Get_0c2da793);
NFS_DIAGNOSTIC_CODE(0x00467d90, nfs::attrib::Get_0c2da793);
NFS_BIND_CODE(0x00467db0, nfs::attrib::Get_4b675dc8);
NFS_DIAGNOSTIC_CODE(0x00467db0, nfs::attrib::Get_4b675dc8);
NFS_BIND_CODE(0x00467dd0, nfs::attrib::Get_ccf03cb3);
NFS_DIAGNOSTIC_CODE(0x00467dd0, nfs::attrib::Get_ccf03cb3);
NFS_BIND_CODE(0x00467df0, nfs::attrib::Get_d74c1435);
NFS_DIAGNOSTIC_CODE(0x00467df0, nfs::attrib::Get_d74c1435);
NFS_BIND_CODE(0x00467e10, nfs::attrib::Get_d76a6fad);
NFS_DIAGNOSTIC_CODE(0x00467e10, nfs::attrib::Get_d76a6fad);
NFS_BIND_CODE(0x00467e30, nfs::attrib::Get_10204a90);
NFS_DIAGNOSTIC_CODE(0x00467e30, nfs::attrib::Get_10204a90);
NFS_BIND_CODE(0x004aae00, nfs::attrib::Get_fcc8e754);
NFS_DIAGNOSTIC_CODE(0x004aae00, nfs::attrib::Get_fcc8e754);
NFS_BIND_CODE(0x004aae50, nfs::attrib::Get_bec30f42);
NFS_DIAGNOSTIC_CODE(0x004aae50, nfs::attrib::Get_bec30f42);
NFS_BIND_CODE(0x004ab250, nfs::attrib::Get_b12ccb69);
NFS_DIAGNOSTIC_CODE(0x004ab250, nfs::attrib::Get_b12ccb69);
NFS_BIND_CODE(0x004ab2a0, nfs::attrib::Get_eacb7696);
NFS_DIAGNOSTIC_CODE(0x004ab2a0, nfs::attrib::Get_eacb7696);
NFS_BIND_CODE(0x004ab4c0, nfs::attrib::Get_38afe02e);
NFS_DIAGNOSTIC_CODE(0x004ab4c0, nfs::attrib::Get_38afe02e);
NFS_BIND_CODE(0x004ab520, nfs::attrib::Get_e3836473);
NFS_DIAGNOSTIC_CODE(0x004ab520, nfs::attrib::Get_e3836473);
NFS_BIND_CODE(0x004ab5b0, nfs::attrib::Get_07e3c833);
NFS_DIAGNOSTIC_CODE(0x004ab5b0, nfs::attrib::Get_07e3c833);
NFS_BIND_CODE(0x004abd80, nfs::attrib::Get_7e6ba5c8);
NFS_DIAGNOSTIC_CODE(0x004abd80, nfs::attrib::Get_7e6ba5c8);
NFS_BIND_CODE(0x004abde0, nfs::attrib::Get_0663aaf3);
NFS_DIAGNOSTIC_CODE(0x004abde0, nfs::attrib::Get_0663aaf3);
NFS_BIND_CODE(0x004ad190, nfs::attrib::Attrib_Gen_shiftpattern_Down_Engaging_Fall_RPM);
NFS_DIAGNOSTIC_CODE(0x004ad190, nfs::attrib::Attrib_Gen_shiftpattern_Down_Engaging_Fall_RPM);
NFS_BIND_CODE(0x004ad300, nfs::attrib::Attrib_Gen_shiftpattern_Up_Engage);
NFS_DIAGNOSTIC_CODE(0x004ad300, nfs::attrib::Attrib_Gen_shiftpattern_Up_Engage);
NFS_BIND_CODE(0x004ad320, nfs::attrib::Attrib_Gen_shiftpattern_Up_Engage_Curve);
NFS_DIAGNOSTIC_CODE(0x004ad320, nfs::attrib::Attrib_Gen_shiftpattern_Up_Engage_Curve);
NFS_BIND_CODE(0x004ad370, nfs::attrib::Get_49fb8ce5);
NFS_DIAGNOSTIC_CODE(0x004ad370, nfs::attrib::Get_49fb8ce5);
NFS_BIND_CODE(0x004b0bd0, nfs::attrib::Get_ad8c27f5);
NFS_DIAGNOSTIC_CODE(0x004b0bd0, nfs::attrib::Get_ad8c27f5);
NFS_BIND_CODE(0x004b0bf0, nfs::attrib::Get_1553cd23);
NFS_DIAGNOSTIC_CODE(0x004b0bf0, nfs::attrib::Get_1553cd23);
NFS_BIND_CODE(0x004d1dc0, nfs::attrib::Get_2907c135);
NFS_DIAGNOSTIC_CODE(0x004d1dc0, nfs::attrib::Get_2907c135);
NFS_BIND_CODE(0x004d1de0, nfs::attrib::Get_cdf83544);
NFS_DIAGNOSTIC_CODE(0x004d1de0, nfs::attrib::Get_cdf83544);
NFS_BIND_CODE(0x004d1e00, nfs::attrib::Get_b4c1b2cf);
NFS_DIAGNOSTIC_CODE(0x004d1e00, nfs::attrib::Get_b4c1b2cf);
NFS_BIND_CODE(0x004d1e20, nfs::attrib::Get_d377b339);
NFS_DIAGNOSTIC_CODE(0x004d1e20, nfs::attrib::Get_d377b339);
NFS_BIND_CODE(0x004d2260, nfs::attrib::Get_7f440672);
NFS_DIAGNOSTIC_CODE(0x004d2260, nfs::attrib::Get_7f440672);
NFS_BIND_CODE(0x004d2320, nfs::attrib::Get_170d5554);
NFS_DIAGNOSTIC_CODE(0x004d2320, nfs::attrib::Get_170d5554);
NFS_BIND_CODE(0x004d23d0, nfs::attrib::Get_7e744600);
NFS_DIAGNOSTIC_CODE(0x004d23d0, nfs::attrib::Get_7e744600);
NFS_BIND_CODE(0x004d25a0, nfs::attrib::Get_34beca33);
NFS_DIAGNOSTIC_CODE(0x004d25a0, nfs::attrib::Get_34beca33);
NFS_BIND_CODE(0x004d25c0, nfs::attrib::Get_c1eddd78);
NFS_DIAGNOSTIC_CODE(0x004d25c0, nfs::attrib::Get_c1eddd78);
NFS_BIND_CODE(0x004d58c0, nfs::attrib::Get_fdf3bc20);
NFS_DIAGNOSTIC_CODE(0x004d58c0, nfs::attrib::Get_fdf3bc20);
NFS_BIND_CODE(0x004d9be0, nfs::attrib::Attrib_Gen_smackable_WooshType);
NFS_DIAGNOSTIC_CODE(0x004d9be0, nfs::attrib::Attrib_Gen_smackable_WooshType);
NFS_BIND_CODE(0x004dd240, nfs::attrib::Get_b34fc11d);
NFS_DIAGNOSTIC_CODE(0x004dd240, nfs::attrib::Get_b34fc11d);
NFS_BIND_CODE(0x004dd260, nfs::attrib::Get_c4e7f7c2);
NFS_DIAGNOSTIC_CODE(0x004dd260, nfs::attrib::Get_c4e7f7c2);
NFS_BIND_CODE(0x00564df0, nfs::attrib::Get_85885722);
NFS_DIAGNOSTIC_CODE(0x00564df0, nfs::attrib::Get_85885722);
NFS_BIND_CODE(0x00564e40, nfs::attrib::Get_f099b6ac);
NFS_DIAGNOSTIC_CODE(0x00564e40, nfs::attrib::Get_f099b6ac);
NFS_BIND_CODE(0x00564ed0, nfs::attrib::Get_5611db83);
NFS_DIAGNOSTIC_CODE(0x00564ed0, nfs::attrib::Get_5611db83);
NFS_BIND_CODE(0x00565cb0, nfs::attrib::Get_ab0179f4);
NFS_DIAGNOSTIC_CODE(0x00565cb0, nfs::attrib::Get_ab0179f4);
NFS_BIND_CODE(0x00565cd0, nfs::attrib::Get_06a077d5);
NFS_DIAGNOSTIC_CODE(0x00565cd0, nfs::attrib::Get_06a077d5);
NFS_BIND_CODE(0x00565cf0, nfs::attrib::Get_d267facc);
NFS_DIAGNOSTIC_CODE(0x00565cf0, nfs::attrib::Get_d267facc);
NFS_BIND_CODE(0x00565d10, nfs::attrib::Get_3c2fdaab);
NFS_DIAGNOSTIC_CODE(0x00565d10, nfs::attrib::Get_3c2fdaab);
NFS_BIND_CODE(0x00565d30, nfs::attrib::Get_c385f75d);
NFS_DIAGNOSTIC_CODE(0x00565d30, nfs::attrib::Get_c385f75d);
NFS_BIND_CODE(0x0056d210, nfs::attrib::Get_3b874697);
NFS_DIAGNOSTIC_CODE(0x0056d210, nfs::attrib::Get_3b874697);
NFS_BIND_CODE(0x0056d320, nfs::attrib::Get_58f80e5e);
NFS_DIAGNOSTIC_CODE(0x0056d320, nfs::attrib::Get_58f80e5e);
NFS_BIND_CODE(0x0056ea30, nfs::attrib::Get_e52d0fb6);
NFS_DIAGNOSTIC_CODE(0x0056ea30, nfs::attrib::Get_e52d0fb6);
NFS_BIND_CODE(0x0056ea50, nfs::attrib::Get_1f71a77c);
NFS_DIAGNOSTIC_CODE(0x0056ea50, nfs::attrib::Get_1f71a77c);
NFS_BIND_CODE(0x0056ea70, nfs::attrib::Get_678a0c91);
NFS_DIAGNOSTIC_CODE(0x0056ea70, nfs::attrib::Get_678a0c91);
NFS_BIND_CODE(0x0056ea90, nfs::attrib::Get_a9ef0056);
NFS_DIAGNOSTIC_CODE(0x0056ea90, nfs::attrib::Get_a9ef0056);
NFS_BIND_CODE(0x0056eab0, nfs::attrib::Get_072ca287);
NFS_DIAGNOSTIC_CODE(0x0056eab0, nfs::attrib::Get_072ca287);
NFS_BIND_CODE(0x0056ead0, nfs::attrib::Get_4192719a);
NFS_DIAGNOSTIC_CODE(0x0056ead0, nfs::attrib::Get_4192719a);
NFS_BIND_CODE(0x0056eaf0, nfs::attrib::Get_a27de5ff);
NFS_DIAGNOSTIC_CODE(0x0056eaf0, nfs::attrib::Get_a27de5ff);
NFS_BIND_CODE(0x0056eb10, nfs::attrib::Get_f8be97ef);
NFS_DIAGNOSTIC_CODE(0x0056eb10, nfs::attrib::Get_f8be97ef);
NFS_BIND_CODE(0x0056eb30, nfs::attrib::Get_e5d29656);
NFS_DIAGNOSTIC_CODE(0x0056eb30, nfs::attrib::Get_e5d29656);
NFS_BIND_CODE(0x0056eb50, nfs::attrib::Get_55b9418b);
NFS_DIAGNOSTIC_CODE(0x0056eb50, nfs::attrib::Get_55b9418b);
NFS_BIND_CODE(0x0056eb70, nfs::attrib::Get_550807a7);
NFS_DIAGNOSTIC_CODE(0x0056eb70, nfs::attrib::Get_550807a7);
NFS_BIND_CODE(0x005d9500, nfs::attrib::Get_a1009a23);
NFS_DIAGNOSTIC_CODE(0x005d9500, nfs::attrib::Get_a1009a23);
NFS_BIND_CODE(0x005d9520, nfs::attrib::Get_883c65e3);
NFS_DIAGNOSTIC_CODE(0x005d9520, nfs::attrib::Get_883c65e3);
NFS_BIND_CODE(0x005d9540, nfs::attrib::Get_39509746);
NFS_DIAGNOSTIC_CODE(0x005d9540, nfs::attrib::Get_39509746);
NFS_BIND_CODE(0x005d9560, nfs::attrib::Get_b39ed8c3);
NFS_DIAGNOSTIC_CODE(0x005d9560, nfs::attrib::Get_b39ed8c3);
NFS_BIND_CODE(0x005d9700, nfs::attrib::Get_8f186ac4);
NFS_DIAGNOSTIC_CODE(0x005d9700, nfs::attrib::Get_8f186ac4);
NFS_BIND_CODE(0x005d9720, nfs::attrib::Get_6ce23062);
NFS_DIAGNOSTIC_CODE(0x005d9720, nfs::attrib::Get_6ce23062);
NFS_BIND_CODE(0x005d9740, nfs::attrib::Get_a5f39dc7);
NFS_DIAGNOSTIC_CODE(0x005d9740, nfs::attrib::Get_a5f39dc7);
NFS_BIND_CODE(0x005d9760, nfs::attrib::Get_ff5ee5d6);
NFS_DIAGNOSTIC_CODE(0x005d9760, nfs::attrib::Get_ff5ee5d6);
NFS_BIND_CODE(0x005d9800, nfs::attrib::Get_1d33241a);
NFS_DIAGNOSTIC_CODE(0x005d9800, nfs::attrib::Get_1d33241a);
NFS_BIND_CODE(0x005d9820, nfs::attrib::Get_8e1904c7);
NFS_DIAGNOSTIC_CODE(0x005d9820, nfs::attrib::Get_8e1904c7);
NFS_BIND_CODE(0x005d9840, nfs::attrib::Get_462f2e36);
NFS_DIAGNOSTIC_CODE(0x005d9840, nfs::attrib::Get_462f2e36);
NFS_BIND_CODE(0x005d9890, nfs::attrib::Get_52dc742c);
NFS_DIAGNOSTIC_CODE(0x005d9890, nfs::attrib::Get_52dc742c);
NFS_BIND_CODE(0x005d98b0, nfs::attrib::Get_f833c06f);
NFS_DIAGNOSTIC_CODE(0x005d98b0, nfs::attrib::Get_f833c06f);
NFS_BIND_CODE(0x005d98d0, nfs::attrib::Get_fd3cf790);
NFS_DIAGNOSTIC_CODE(0x005d98d0, nfs::attrib::Get_fd3cf790);
NFS_BIND_CODE(0x005d98f0, nfs::attrib::Get_d8baa07b);
NFS_DIAGNOSTIC_CODE(0x005d98f0, nfs::attrib::Get_d8baa07b);
NFS_BIND_CODE(0x005d9910, nfs::attrib::Get_10db04e6);
NFS_DIAGNOSTIC_CODE(0x005d9910, nfs::attrib::Get_10db04e6);
NFS_BIND_CODE(0x005d9930, nfs::attrib::Get_515aa4e4);
NFS_DIAGNOSTIC_CODE(0x005d9930, nfs::attrib::Get_515aa4e4);
NFS_BIND_CODE(0x005d9950, nfs::attrib::Get_4545ab74);
NFS_DIAGNOSTIC_CODE(0x005d9950, nfs::attrib::Get_4545ab74);
NFS_BIND_CODE(0x005d9970, nfs::attrib::Get_9eb17c1e);
NFS_DIAGNOSTIC_CODE(0x005d9970, nfs::attrib::Get_9eb17c1e);
NFS_BIND_CODE(0x005d9990, nfs::attrib::Get_8069b5a9);
NFS_DIAGNOSTIC_CODE(0x005d9990, nfs::attrib::Get_8069b5a9);
NFS_BIND_CODE(0x005d99b0, nfs::attrib::Get_a18a07ba);
NFS_DIAGNOSTIC_CODE(0x005d99b0, nfs::attrib::Get_a18a07ba);
NFS_BIND_CODE(0x005d99d0, nfs::attrib::Get_1c650104);
NFS_DIAGNOSTIC_CODE(0x005d99d0, nfs::attrib::Get_1c650104);
NFS_BIND_CODE(0x005d9a70, nfs::attrib::Get_2ad67092);
NFS_DIAGNOSTIC_CODE(0x005d9a70, nfs::attrib::Get_2ad67092);
NFS_BIND_CODE(0x005d9b20, nfs::attrib::Get_637584fe);
NFS_DIAGNOSTIC_CODE(0x005d9b20, nfs::attrib::Get_637584fe);
NFS_BIND_CODE(0x005d9b40, nfs::attrib::Get_dbc08d32);
NFS_DIAGNOSTIC_CODE(0x005d9b40, nfs::attrib::Get_dbc08d32);
NFS_BIND_CODE(0x005d9b60, nfs::attrib::Get_3918e889);
NFS_DIAGNOSTIC_CODE(0x005d9b60, nfs::attrib::Get_3918e889);
NFS_BIND_CODE(0x005d9b80, nfs::attrib::Get_8cb01abf);
NFS_DIAGNOSTIC_CODE(0x005d9b80, nfs::attrib::Get_8cb01abf);
NFS_BIND_CODE(0x005d9ba0, nfs::attrib::Get_88a7e3be);
NFS_DIAGNOSTIC_CODE(0x005d9ba0, nfs::attrib::Get_88a7e3be);
NFS_BIND_CODE(0x005d9bf0, nfs::attrib::Get_ede6017e);
NFS_DIAGNOSTIC_CODE(0x005d9bf0, nfs::attrib::Get_ede6017e);
NFS_BIND_CODE(0x005d9c10, nfs::attrib::Get_0f6bcde1);
NFS_DIAGNOSTIC_CODE(0x005d9c10, nfs::attrib::Get_0f6bcde1);
NFS_BIND_CODE(0x005d9c30, nfs::attrib::Get_a78403ec);
NFS_DIAGNOSTIC_CODE(0x005d9c30, nfs::attrib::Get_a78403ec);
NFS_BIND_CODE(0x005d9ce0, nfs::attrib::Get_0d038cfa);
NFS_DIAGNOSTIC_CODE(0x005d9ce0, nfs::attrib::Get_0d038cfa);
NFS_BIND_CODE(0x005d9d00, nfs::attrib::Get_62dfc259);
NFS_DIAGNOSTIC_CODE(0x005d9d00, nfs::attrib::Get_62dfc259);
NFS_BIND_CODE(0x005d9d20, nfs::attrib::Get_b2ac32c7);
NFS_DIAGNOSTIC_CODE(0x005d9d20, nfs::attrib::Get_b2ac32c7);
NFS_BIND_CODE(0x005d9d40, nfs::attrib::Get_394abbc6);
NFS_DIAGNOSTIC_CODE(0x005d9d40, nfs::attrib::Get_394abbc6);
NFS_BIND_CODE(0x005d9d60, nfs::attrib::Get_e4211f4f);
NFS_DIAGNOSTIC_CODE(0x005d9d60, nfs::attrib::Get_e4211f4f);
NFS_BIND_CODE(0x005d9d80, nfs::attrib::Get_9652af0f);
NFS_DIAGNOSTIC_CODE(0x005d9d80, nfs::attrib::Get_9652af0f);
NFS_BIND_CODE(0x005d9da0, nfs::attrib::Get_aa0135e9);
NFS_DIAGNOSTIC_CODE(0x005d9da0, nfs::attrib::Get_aa0135e9);
NFS_BIND_CODE(0x005d9dc0, nfs::attrib::Get_93fd9fda);
NFS_DIAGNOSTIC_CODE(0x005d9dc0, nfs::attrib::Get_93fd9fda);
NFS_BIND_CODE(0x005d9de0, nfs::attrib::Get_8445af47);
NFS_DIAGNOSTIC_CODE(0x005d9de0, nfs::attrib::Get_8445af47);
NFS_BIND_CODE(0x005d9e00, nfs::attrib::Get_857fe432);
NFS_DIAGNOSTIC_CODE(0x005d9e00, nfs::attrib::Get_857fe432);
NFS_BIND_CODE(0x005d9e20, nfs::attrib::Get_ea855eaf);
NFS_DIAGNOSTIC_CODE(0x005d9e20, nfs::attrib::Get_ea855eaf);
NFS_BIND_CODE(0x005d9e40, nfs::attrib::Get_3a0e4b19);
NFS_DIAGNOSTIC_CODE(0x005d9e40, nfs::attrib::Get_3a0e4b19);
NFS_BIND_CODE(0x005d9e60, nfs::attrib::Get_4393f69b);
NFS_DIAGNOSTIC_CODE(0x005d9e60, nfs::attrib::Get_4393f69b);
NFS_BIND_CODE(0x005d9e80, nfs::attrib::Get_6a9a6f5b);
NFS_DIAGNOSTIC_CODE(0x005d9e80, nfs::attrib::Get_6a9a6f5b);
NFS_BIND_CODE(0x005d9ea0, nfs::attrib::Get_f2fe50d7);
NFS_DIAGNOSTIC_CODE(0x005d9ea0, nfs::attrib::Get_f2fe50d7);
NFS_BIND_CODE(0x005d9f40, nfs::attrib::Get_181462da);
NFS_DIAGNOSTIC_CODE(0x005d9f40, nfs::attrib::Get_181462da);
NFS_BIND_CODE(0x005d9f60, nfs::attrib::Get_777ece27);
NFS_DIAGNOSTIC_CODE(0x005d9f60, nfs::attrib::Get_777ece27);
NFS_BIND_CODE(0x005d9f80, nfs::attrib::Get_db89ab5c);
NFS_DIAGNOSTIC_CODE(0x005d9f80, nfs::attrib::Get_db89ab5c);
NFS_BIND_CODE(0x005d9fa0, nfs::attrib::Get_f5a03629);
NFS_DIAGNOSTIC_CODE(0x005d9fa0, nfs::attrib::Get_f5a03629);
NFS_BIND_CODE(0x005d9fc0, nfs::attrib::Get_e8c24416);
NFS_DIAGNOSTIC_CODE(0x005d9fc0, nfs::attrib::Get_e8c24416);
NFS_BIND_CODE(0x005d9ff0, nfs::attrib::Get_704f72e8);
NFS_DIAGNOSTIC_CODE(0x005d9ff0, nfs::attrib::Get_704f72e8);
NFS_BIND_CODE(0x005da010, nfs::attrib::Get_3e225ec1);
NFS_DIAGNOSTIC_CODE(0x005da010, nfs::attrib::Get_3e225ec1);
NFS_BIND_CODE(0x005da030, nfs::attrib::Get_a4e6fcfd);
NFS_DIAGNOSTIC_CODE(0x005da030, nfs::attrib::Get_a4e6fcfd);
NFS_BIND_CODE(0x005da050, nfs::attrib::Get_40f9929f);
NFS_DIAGNOSTIC_CODE(0x005da050, nfs::attrib::Get_40f9929f);
NFS_BIND_CODE(0x005da070, nfs::attrib::Get_0ebdc165);
NFS_DIAGNOSTIC_CODE(0x005da070, nfs::attrib::Get_0ebdc165);
NFS_BIND_CODE(0x005da090, nfs::attrib::Get_ce4261ac);
NFS_DIAGNOSTIC_CODE(0x005da090, nfs::attrib::Get_ce4261ac);
NFS_BIND_CODE(0x005da0b0, nfs::attrib::Get_1bb16f14);
NFS_DIAGNOSTIC_CODE(0x005da0b0, nfs::attrib::Get_1bb16f14);
NFS_BIND_CODE(0x005da150, nfs::attrib::Get_26fd42b0);
NFS_DIAGNOSTIC_CODE(0x005da150, nfs::attrib::Get_26fd42b0);
NFS_BIND_CODE(0x005da170, nfs::attrib::Get_5ef34802);
NFS_DIAGNOSTIC_CODE(0x005da170, nfs::attrib::Get_5ef34802);
NFS_BIND_CODE(0x005da190, nfs::attrib::Get_e4542e9b);
NFS_DIAGNOSTIC_CODE(0x005da190, nfs::attrib::Get_e4542e9b);
NFS_BIND_CODE(0x005da1b0, nfs::attrib::Get_fb42c0b9);
NFS_DIAGNOSTIC_CODE(0x005da1b0, nfs::attrib::Get_fb42c0b9);
NFS_BIND_CODE(0x005da1d0, nfs::attrib::Get_c0eeb909);
NFS_DIAGNOSTIC_CODE(0x005da1d0, nfs::attrib::Get_c0eeb909);
NFS_BIND_CODE(0x005da1f0, nfs::attrib::Get_9f743a0e);
NFS_DIAGNOSTIC_CODE(0x005da1f0, nfs::attrib::Get_9f743a0e);
NFS_BIND_CODE(0x005da210, nfs::attrib::Get_64273c71);
NFS_DIAGNOSTIC_CODE(0x005da210, nfs::attrib::Get_64273c71);
NFS_BIND_CODE(0x005da230, nfs::attrib::Get_038a3b53);
NFS_DIAGNOSTIC_CODE(0x005da230, nfs::attrib::Get_038a3b53);
NFS_BIND_CODE(0x005da250, nfs::attrib::Get_416a8409);
NFS_DIAGNOSTIC_CODE(0x005da250, nfs::attrib::Get_416a8409);
NFS_BIND_CODE(0x005da270, nfs::attrib::Get_2b1f54f6);
NFS_DIAGNOSTIC_CODE(0x005da270, nfs::attrib::Get_2b1f54f6);
NFS_BIND_CODE(0x005da290, nfs::attrib::Get_b0a24adc);
NFS_DIAGNOSTIC_CODE(0x005da290, nfs::attrib::Get_b0a24adc);
NFS_BIND_CODE(0x005da2b0, nfs::attrib::Get_7c7cf20f);
NFS_DIAGNOSTIC_CODE(0x005da2b0, nfs::attrib::Get_7c7cf20f);
NFS_BIND_CODE(0x005da2d0, nfs::attrib::Get_7c11c52e);
NFS_DIAGNOSTIC_CODE(0x005da2d0, nfs::attrib::Get_7c11c52e);
NFS_BIND_CODE(0x005da2f0, nfs::attrib::Get_beab64c5);
NFS_DIAGNOSTIC_CODE(0x005da2f0, nfs::attrib::Get_beab64c5);
NFS_BIND_CODE(0x005da310, nfs::attrib::Get_e43b2ccc);
NFS_DIAGNOSTIC_CODE(0x005da310, nfs::attrib::Get_e43b2ccc);
NFS_BIND_CODE(0x005da330, nfs::attrib::Get_fd945479);
NFS_DIAGNOSTIC_CODE(0x005da330, nfs::attrib::Get_fd945479);
NFS_BIND_CODE(0x005da380, nfs::attrib::Get_9e7a18ce);
NFS_DIAGNOSTIC_CODE(0x005da380, nfs::attrib::Get_9e7a18ce);
NFS_BIND_CODE(0x005da3a0, nfs::attrib::Get_5ec1880f);
NFS_DIAGNOSTIC_CODE(0x005da3a0, nfs::attrib::Get_5ec1880f);
NFS_BIND_CODE(0x005da3c0, nfs::attrib::Get_cb01e454);
NFS_DIAGNOSTIC_CODE(0x005da3c0, nfs::attrib::Get_cb01e454);
NFS_BIND_CODE(0x005da3e0, nfs::attrib::Get_477ec5aa);
NFS_DIAGNOSTIC_CODE(0x005da3e0, nfs::attrib::Get_477ec5aa);
NFS_BIND_CODE(0x005da400, nfs::attrib::Get_d3657d92);
NFS_DIAGNOSTIC_CODE(0x005da400, nfs::attrib::Get_d3657d92);
NFS_BIND_CODE(0x005da420, nfs::attrib::Get_6dd4b98b);
NFS_DIAGNOSTIC_CODE(0x005da420, nfs::attrib::Get_6dd4b98b);
NFS_BIND_CODE(0x005da440, nfs::attrib::Get_d617fedc);
NFS_DIAGNOSTIC_CODE(0x005da440, nfs::attrib::Get_d617fedc);
NFS_BIND_CODE(0x005da460, nfs::attrib::Get_f9120d73);
NFS_DIAGNOSTIC_CODE(0x005da460, nfs::attrib::Get_f9120d73);
NFS_BIND_CODE(0x005da480, nfs::attrib::Get_b809d19c);
NFS_DIAGNOSTIC_CODE(0x005da480, nfs::attrib::Get_b809d19c);
NFS_BIND_CODE(0x005da4a0, nfs::attrib::Get_5a6a57c6);
NFS_DIAGNOSTIC_CODE(0x005da4a0, nfs::attrib::Get_5a6a57c6);
NFS_BIND_CODE(0x005da4c0, nfs::attrib::Get_1823b89e);
NFS_DIAGNOSTIC_CODE(0x005da4c0, nfs::attrib::Get_1823b89e);
NFS_BIND_CODE(0x005da4e0, nfs::attrib::Get_0e47fe63);
NFS_DIAGNOSTIC_CODE(0x005da4e0, nfs::attrib::Get_0e47fe63);
NFS_BIND_CODE(0x005da580, nfs::attrib::Get_ddf411f5);
NFS_DIAGNOSTIC_CODE(0x005da580, nfs::attrib::Get_ddf411f5);
NFS_BIND_CODE(0x005da5a0, nfs::attrib::Get_cbd7adf9);
NFS_DIAGNOSTIC_CODE(0x005da5a0, nfs::attrib::Get_cbd7adf9);
NFS_BIND_CODE(0x005da5c0, nfs::attrib::Get_e0d01505);
NFS_DIAGNOSTIC_CODE(0x005da5c0, nfs::attrib::Get_e0d01505);
NFS_BIND_CODE(0x005da5e0, nfs::attrib::Get_839602ab);
NFS_DIAGNOSTIC_CODE(0x005da5e0, nfs::attrib::Get_839602ab);
NFS_BIND_CODE(0x005da600, nfs::attrib::Get_918c796e);
NFS_DIAGNOSTIC_CODE(0x005da600, nfs::attrib::Get_918c796e);
NFS_BIND_CODE(0x005da620, nfs::attrib::Get_277566f3);
NFS_DIAGNOSTIC_CODE(0x005da620, nfs::attrib::Get_277566f3);
NFS_BIND_CODE(0x005da640, nfs::attrib::Get_3e9156ca);
NFS_DIAGNOSTIC_CODE(0x005da640, nfs::attrib::Get_3e9156ca);
NFS_BIND_CODE(0x005da660, nfs::attrib::Get_a0697302);
NFS_DIAGNOSTIC_CODE(0x005da660, nfs::attrib::Get_a0697302);
NFS_BIND_CODE(0x005da680, nfs::attrib::Get_c3710777);
NFS_DIAGNOSTIC_CODE(0x005da680, nfs::attrib::Get_c3710777);
NFS_BIND_CODE(0x005da6a0, nfs::attrib::Get_4e90219d);
NFS_DIAGNOSTIC_CODE(0x005da6a0, nfs::attrib::Get_4e90219d);
NFS_BIND_CODE(0x005da6c0, nfs::attrib::Get_7585f041);
NFS_DIAGNOSTIC_CODE(0x005da6c0, nfs::attrib::Get_7585f041);
NFS_BIND_CODE(0x005da6e0, nfs::attrib::Get_9dff3c3d);
NFS_DIAGNOSTIC_CODE(0x005da6e0, nfs::attrib::Get_9dff3c3d);
NFS_BIND_CODE(0x005da700, nfs::attrib::Get_c64bc341);
NFS_DIAGNOSTIC_CODE(0x005da700, nfs::attrib::Get_c64bc341);
NFS_BIND_CODE(0x005da720, nfs::attrib::Get_6319b692);
NFS_DIAGNOSTIC_CODE(0x005da720, nfs::attrib::Get_6319b692);
NFS_BIND_CODE(0x005da740, nfs::attrib::Get_45f2ad6c);
NFS_DIAGNOSTIC_CODE(0x005da740, nfs::attrib::Get_45f2ad6c);
NFS_BIND_CODE(0x005da760, nfs::attrib::Get_5816c1fc);
NFS_DIAGNOSTIC_CODE(0x005da760, nfs::attrib::Get_5816c1fc);
NFS_BIND_CODE(0x005da830, nfs::attrib::Get_db89ab5c_2);
NFS_DIAGNOSTIC_CODE(0x005da830, nfs::attrib::Get_db89ab5c_2);
NFS_BIND_CODE(0x005da860, nfs::attrib::Get_ab4a196f);
NFS_DIAGNOSTIC_CODE(0x005da860, nfs::attrib::Get_ab4a196f);
NFS_BIND_CODE(0x00603ab0, nfs::attrib::Get_d686d61e);
NFS_DIAGNOSTIC_CODE(0x00603ab0, nfs::attrib::Get_d686d61e);
NFS_BIND_CODE(0x00603ad0, nfs::attrib::Get_fb84be75);
NFS_DIAGNOSTIC_CODE(0x00603ad0, nfs::attrib::Get_fb84be75);
NFS_BIND_CODE(0x00603af0, nfs::attrib::Get_5e161bba);
NFS_DIAGNOSTIC_CODE(0x00603af0, nfs::attrib::Get_5e161bba);
NFS_BIND_CODE(0x00603b10, nfs::attrib::Get_2241f4cd);
NFS_DIAGNOSTIC_CODE(0x00603b10, nfs::attrib::Get_2241f4cd);
NFS_BIND_CODE(0x00604160, nfs::attrib::Get_6df0abfe);
NFS_DIAGNOSTIC_CODE(0x00604160, nfs::attrib::Get_6df0abfe);
NFS_BIND_CODE(0x00668260, nfs::attrib::Get_0ef6ddf2);
NFS_DIAGNOSTIC_CODE(0x00668260, nfs::attrib::Get_0ef6ddf2);
NFS_BIND_CODE(0x00668290, nfs::attrib::Get_5aab860f);
NFS_DIAGNOSTIC_CODE(0x00668290, nfs::attrib::Get_5aab860f);
NFS_BIND_CODE(0x006682f0, nfs::attrib::Get_171737e9);
NFS_DIAGNOSTIC_CODE(0x006682f0, nfs::attrib::Get_171737e9);
NFS_BIND_CODE(0x00668310, nfs::attrib::Get_cdc136e8);
NFS_DIAGNOSTIC_CODE(0x00668310, nfs::attrib::Get_cdc136e8);
NFS_BIND_CODE(0x00668340, nfs::attrib::Get_9a5537fe);
NFS_DIAGNOSTIC_CODE(0x00668340, nfs::attrib::Get_9a5537fe);
NFS_BIND_CODE(0x00669990, nfs::attrib::Get_6e4de905);
NFS_DIAGNOSTIC_CODE(0x00669990, nfs::attrib::Get_6e4de905);
NFS_BIND_CODE(0x006699b0, nfs::attrib::Get_bee139f1);
NFS_DIAGNOSTIC_CODE(0x006699b0, nfs::attrib::Get_bee139f1);
NFS_BIND_CODE(0x006699d0, nfs::attrib::Get_b5c0dac8);
NFS_DIAGNOSTIC_CODE(0x006699d0, nfs::attrib::Get_b5c0dac8);
NFS_BIND_CODE(0x00669a70, nfs::attrib::Get_e9d83d0c);
NFS_DIAGNOSTIC_CODE(0x00669a70, nfs::attrib::Get_e9d83d0c);
NFS_BIND_CODE(0x00669a90, nfs::attrib::Get_d1d3909a);
NFS_DIAGNOSTIC_CODE(0x00669a90, nfs::attrib::Get_d1d3909a);
NFS_BIND_CODE(0x00669b00, nfs::attrib::Get_360552da);
NFS_DIAGNOSTIC_CODE(0x00669b00, nfs::attrib::Get_360552da);
NFS_BIND_CODE(0x00669b20, nfs::attrib::Get_c141f7f8);
NFS_DIAGNOSTIC_CODE(0x00669b20, nfs::attrib::Get_c141f7f8);
NFS_BIND_CODE(0x00669b80, nfs::attrib::Get_73c58cbf);
NFS_DIAGNOSTIC_CODE(0x00669b80, nfs::attrib::Get_73c58cbf);
NFS_BIND_CODE(0x00669ba0, nfs::attrib::Get_ee0011e3);
NFS_DIAGNOSTIC_CODE(0x00669ba0, nfs::attrib::Get_ee0011e3);
NFS_BIND_CODE(0x00669bc0, nfs::attrib::Get_5739788b);
NFS_DIAGNOSTIC_CODE(0x00669bc0, nfs::attrib::Get_5739788b);
NFS_BIND_CODE(0x006bf050, nfs::attrib::Get_c8baf5d6);
NFS_DIAGNOSTIC_CODE(0x006bf050, nfs::attrib::Get_c8baf5d6);
NFS_BIND_CODE(0x006bf070, nfs::attrib::Get_555fd699);
NFS_DIAGNOSTIC_CODE(0x006bf070, nfs::attrib::Get_555fd699);
NFS_BIND_CODE(0x006bf090, nfs::attrib::Get_2cf0b378);
NFS_DIAGNOSTIC_CODE(0x006bf090, nfs::attrib::Get_2cf0b378);
NFS_BIND_CODE(0x006bf0b0, nfs::attrib::Get_a450f56c);
NFS_DIAGNOSTIC_CODE(0x006bf0b0, nfs::attrib::Get_a450f56c);
NFS_BIND_CODE(0x006bf0d0, nfs::attrib::Get_110882d5);
NFS_DIAGNOSTIC_CODE(0x006bf0d0, nfs::attrib::Get_110882d5);
NFS_BIND_CODE(0x006bf0f0, nfs::attrib::Get_dba22a95);
NFS_DIAGNOSTIC_CODE(0x006bf0f0, nfs::attrib::Get_dba22a95);
NFS_BIND_CODE(0x006bf110, nfs::attrib::Get_2f70d78a);
NFS_DIAGNOSTIC_CODE(0x006bf110, nfs::attrib::Get_2f70d78a);
NFS_BIND_CODE(0x006c29e0, nfs::attrib::Get_8bc39288);
NFS_DIAGNOSTIC_CODE(0x006c29e0, nfs::attrib::Get_8bc39288);
NFS_BIND_CODE(0x006e8570, nfs::attrib::Get_dec18d3e);
NFS_DIAGNOSTIC_CODE(0x006e8570, nfs::attrib::Get_dec18d3e);
NFS_BIND_CODE(0x006fe050, nfs::attrib::Get_b6f42d73);
NFS_DIAGNOSTIC_CODE(0x006fe050, nfs::attrib::Get_b6f42d73);
NFS_BIND_CODE(0x006fe070, nfs::attrib::Get_fe3254ea);
NFS_DIAGNOSTIC_CODE(0x006fe070, nfs::attrib::Get_fe3254ea);
NFS_BIND_CODE(0x006fe0b0, nfs::attrib::Get_793293dd);
NFS_DIAGNOSTIC_CODE(0x006fe0b0, nfs::attrib::Get_793293dd);
NFS_BIND_CODE(0x006fe160, nfs::attrib::Get_db3bd2f3);
NFS_DIAGNOSTIC_CODE(0x006fe160, nfs::attrib::Get_db3bd2f3);
NFS_BIND_CODE(0x006fe190, nfs::attrib::Get_ffbdad32);
NFS_DIAGNOSTIC_CODE(0x006fe190, nfs::attrib::Get_ffbdad32);
NFS_BIND_CODE(0x006fe1b0, nfs::attrib::Get_aecbb4ad);
NFS_DIAGNOSTIC_CODE(0x006fe1b0, nfs::attrib::Get_aecbb4ad);
NFS_BIND_CODE(0x006fe1d0, nfs::attrib::Get_87930ed2);
NFS_DIAGNOSTIC_CODE(0x006fe1d0, nfs::attrib::Get_87930ed2);
NFS_BIND_CODE(0x006fe200, nfs::attrib::Get_77f20778);
NFS_DIAGNOSTIC_CODE(0x006fe200, nfs::attrib::Get_77f20778);
NFS_BIND_CODE(0x006fe220, nfs::attrib::Get_7e18c2f8);
NFS_DIAGNOSTIC_CODE(0x006fe220, nfs::attrib::Get_7e18c2f8);
NFS_BIND_CODE(0x006fe240, nfs::attrib::Get_b9befde0);
NFS_DIAGNOSTIC_CODE(0x006fe240, nfs::attrib::Get_b9befde0);
NFS_BIND_CODE(0x006fe260, nfs::attrib::Get_69603485);
NFS_DIAGNOSTIC_CODE(0x006fe260, nfs::attrib::Get_69603485);
NFS_BIND_CODE(0x006fe280, nfs::attrib::Get_0994e624);
NFS_DIAGNOSTIC_CODE(0x006fe280, nfs::attrib::Get_0994e624);
NFS_BIND_CODE(0x006fe2a0, nfs::attrib::Get_4b331604);
NFS_DIAGNOSTIC_CODE(0x006fe2a0, nfs::attrib::Get_4b331604);
NFS_BIND_CODE(0x006fe2c0, nfs::attrib::Get_4d663bfc);
NFS_DIAGNOSTIC_CODE(0x006fe2c0, nfs::attrib::Get_4d663bfc);
NFS_BIND_CODE(0x006fe2f0, nfs::attrib::Get_2976b959);
NFS_DIAGNOSTIC_CODE(0x006fe2f0, nfs::attrib::Get_2976b959);
NFS_BIND_CODE(0x006fe390, nfs::attrib::Get_e0241fc1);
NFS_DIAGNOSTIC_CODE(0x006fe390, nfs::attrib::Get_e0241fc1);
NFS_BIND_CODE(0x006fe550, nfs::attrib::Get_e6e5c2a3);
NFS_DIAGNOSTIC_CODE(0x006fe550, nfs::attrib::Get_e6e5c2a3);
NFS_BIND_CODE(0x006fea00, nfs::attrib::Get_a00de933);
NFS_DIAGNOSTIC_CODE(0x006fea00, nfs::attrib::Get_a00de933);
NFS_BIND_CODE(0x006fea20, nfs::attrib::Get_0e823327);
NFS_DIAGNOSTIC_CODE(0x006fea20, nfs::attrib::Get_0e823327);
NFS_BIND_CODE(0x006fea40, nfs::attrib::Get_6e590f57);
NFS_DIAGNOSTIC_CODE(0x006fea40, nfs::attrib::Get_6e590f57);
NFS_BIND_CODE(0x007328b0, nfs::attrib::Attrib_Gen_ecar_DamageEffect);
NFS_DIAGNOSTIC_CODE(0x007328b0, nfs::attrib::Attrib_Gen_ecar_DamageEffect);
NFS_BIND_CODE(0x007328d0, nfs::attrib::Attrib_Gen_ecar_DeathEffect);
NFS_DIAGNOSTIC_CODE(0x007328d0, nfs::attrib::Attrib_Gen_ecar_DeathEffect);
NFS_BIND_CODE(0x007328f0, nfs::attrib::Attrib_Gen_ecar_EngineBlownEffect);
NFS_DIAGNOSTIC_CODE(0x007328f0, nfs::attrib::Attrib_Gen_ecar_EngineBlownEffect);
NFS_BIND_CODE(0x00732910, nfs::attrib::Attrib_Gen_ecar_EngineRev);
NFS_DIAGNOSTIC_CODE(0x00732910, nfs::attrib::Attrib_Gen_ecar_EngineRev);
NFS_BIND_CODE(0x00732930, nfs::attrib::Attrib_Gen_ecar_EngineRevAngle);
NFS_DIAGNOSTIC_CODE(0x00732930, nfs::attrib::Attrib_Gen_ecar_EngineRevAngle);
NFS_BIND_CODE(0x00732950, nfs::attrib::Attrib_Gen_ecar_EngineRevSpeed);
NFS_DIAGNOSTIC_CODE(0x00732950, nfs::attrib::Attrib_Gen_ecar_EngineRevSpeed);
NFS_BIND_CODE(0x00732970, nfs::attrib::Attrib_Gen_ecar_EngineVibrationFreq);
NFS_DIAGNOSTIC_CODE(0x00732970, nfs::attrib::Attrib_Gen_ecar_EngineVibrationFreq);
NFS_BIND_CODE(0x00732990, nfs::attrib::Attrib_Gen_ecar_EngineVibrationMax);
NFS_DIAGNOSTIC_CODE(0x00732990, nfs::attrib::Attrib_Gen_ecar_EngineVibrationMax);
NFS_BIND_CODE(0x007329b0, nfs::attrib::Attrib_Gen_ecar_EngineVibrationMin);
NFS_DIAGNOSTIC_CODE(0x007329b0, nfs::attrib::Attrib_Gen_ecar_EngineVibrationMin);
NFS_BIND_CODE(0x007329d0, nfs::attrib::Attrib_Gen_ecar_ExtraPitch);
NFS_DIAGNOSTIC_CODE(0x007329d0, nfs::attrib::Attrib_Gen_ecar_ExtraPitch);
NFS_BIND_CODE(0x007329f0, nfs::attrib::Attrib_Gen_ecar_ExtraRearTireOffset);
NFS_DIAGNOSTIC_CODE(0x007329f0, nfs::attrib::Attrib_Gen_ecar_ExtraRearTireOffset);
NFS_BIND_CODE(0x00732a30, nfs::attrib::Attrib_Gen_ecar_IsSkinned);
NFS_DIAGNOSTIC_CODE(0x00732a30, nfs::attrib::Attrib_Gen_ecar_IsSkinned);
NFS_BIND_CODE(0x00732ab0, nfs::attrib::Get_a9633fde);
NFS_DIAGNOSTIC_CODE(0x00732ab0, nfs::attrib::Get_a9633fde);
NFS_BIND_CODE(0x00732ad0, nfs::attrib::Get_b699b7be);
NFS_DIAGNOSTIC_CODE(0x00732ad0, nfs::attrib::Get_b699b7be);
NFS_BIND_CODE(0x00732af0, nfs::attrib::Get_60cec115);
NFS_DIAGNOSTIC_CODE(0x00732af0, nfs::attrib::Get_60cec115);
NFS_BIND_CODE(0x00732b30, nfs::attrib::Get_13eb7da2);
NFS_DIAGNOSTIC_CODE(0x00732b30, nfs::attrib::Get_13eb7da2);
NFS_BIND_CODE(0x00732b50, nfs::attrib::Get_24e25513);
NFS_DIAGNOSTIC_CODE(0x00732b50, nfs::attrib::Get_24e25513);
NFS_BIND_CODE(0x00732b70, nfs::attrib::Get_da27cd35);
NFS_DIAGNOSTIC_CODE(0x00732b70, nfs::attrib::Get_da27cd35);
NFS_BIND_CODE(0x00732bf0, nfs::attrib::Get_79356463);
NFS_DIAGNOSTIC_CODE(0x00732bf0, nfs::attrib::Get_79356463);
NFS_BIND_CODE(0x00732cd0, nfs::attrib::Get_44e52948);
NFS_DIAGNOSTIC_CODE(0x00732cd0, nfs::attrib::Get_44e52948);
NFS_BIND_CODE(0x00732d00, nfs::attrib::Get_24cb15ea);
NFS_DIAGNOSTIC_CODE(0x00732d00, nfs::attrib::Get_24cb15ea);
NFS_BIND_CODE(0x0073da90, nfs::attrib::Get_d0b003f4);
NFS_DIAGNOSTIC_CODE(0x0073da90, nfs::attrib::Get_d0b003f4);
NFS_BIND_CODE(0x00764db0, nfs::attrib::Attrib_Gen_gameplay_ShortcutMaxChance);
NFS_DIAGNOSTIC_CODE(0x00764db0, nfs::attrib::Attrib_Gen_gameplay_ShortcutMaxChance);
NFS_BIND_CODE(0x00764dd0, nfs::attrib::Attrib_Gen_gameplay_ShortcutMinChance);
NFS_DIAGNOSTIC_CODE(0x00764dd0, nfs::attrib::Attrib_Gen_gameplay_ShortcutMinChance);
NFS_BIND_CODE(0x007685e0, nfs::attrib::Attrib_Gen_effects_AudioCullDist);
NFS_DIAGNOSTIC_CODE(0x007685e0, nfs::attrib::Attrib_Gen_effects_AudioCullDist);
NFS_BIND_CODE(0x00768600, nfs::attrib::Attrib_Gen_effects_AudioFX_BOTTOM);
NFS_DIAGNOSTIC_CODE(0x00768600, nfs::attrib::Attrib_Gen_effects_AudioFX_BOTTOM);
NFS_BIND_CODE(0x00768630, nfs::attrib::Get_53de9f00);
NFS_DIAGNOSTIC_CODE(0x00768630, nfs::attrib::Get_53de9f00);
NFS_BIND_CODE(0x00768650, nfs::attrib::Attrib_Gen_effects_AudioFX_REAR);
NFS_DIAGNOSTIC_CODE(0x00768650, nfs::attrib::Attrib_Gen_effects_AudioFX_REAR);
NFS_BIND_CODE(0x00768670, nfs::attrib::Attrib_Gen_effects_AudioFX_SIDE);
NFS_DIAGNOSTIC_CODE(0x00768670, nfs::attrib::Attrib_Gen_effects_AudioFX_SIDE);
NFS_BIND_CODE(0x00768690, nfs::attrib::Attrib_Gen_effects_AudioFX_TOP);
NFS_DIAGNOSTIC_CODE(0x00768690, nfs::attrib::Attrib_Gen_effects_AudioFX_TOP);
NFS_BIND_CODE(0x007686b0, nfs::attrib::Get_15e6552f);
NFS_DIAGNOSTIC_CODE(0x007686b0, nfs::attrib::Get_15e6552f);
NFS_BIND_CODE(0x007686e0, nfs::attrib::Get_aba86e60);
NFS_DIAGNOSTIC_CODE(0x007686e0, nfs::attrib::Get_aba86e60);
NFS_BIND_CODE(0x00768700, nfs::attrib::Get_a9402c33);
NFS_DIAGNOSTIC_CODE(0x00768700, nfs::attrib::Get_a9402c33);
NFS_BIND_CODE(0x00768720, nfs::attrib::Get_0099cb26);
NFS_DIAGNOSTIC_CODE(0x00768720, nfs::attrib::Get_0099cb26);
NFS_BIND_CODE(0x00768740, nfs::attrib::Attrib_Gen_effects_VisualCullDist);
NFS_DIAGNOSTIC_CODE(0x00768740, nfs::attrib::Attrib_Gen_effects_VisualCullDist);
NFS_BIND_CODE(0x00768d90, nfs::attrib::Get_00756239);
NFS_DIAGNOSTIC_CODE(0x00768d90, nfs::attrib::Get_00756239);
NFS_BIND_CODE(0x00768db0, nfs::attrib::Get_1d76ea96);
NFS_DIAGNOSTIC_CODE(0x00768db0, nfs::attrib::Get_1d76ea96);
NFS_BIND_CODE(0x00768de0, nfs::attrib::Get_2ef8a8bf);
NFS_DIAGNOSTIC_CODE(0x00768de0, nfs::attrib::Get_2ef8a8bf);

NFS_BIND_CODE(0x00402c30, nfs::attrib::Get_cc320329);
NFS_DIAGNOSTIC_CODE(0x00402c30, nfs::attrib::Get_cc320329);
NFS_BIND_CODE(0x00402ce0, nfs::attrib::Get_75a2bcd7);
NFS_DIAGNOSTIC_CODE(0x00402ce0, nfs::attrib::Get_75a2bcd7);
NFS_BIND_CODE(0x00402d30, nfs::attrib::Get_ec57e16b);
NFS_DIAGNOSTIC_CODE(0x00402d30, nfs::attrib::Get_ec57e16b);
NFS_BIND_CODE(0x00402eb0, nfs::attrib::Get_858b1097);
NFS_DIAGNOSTIC_CODE(0x00402eb0, nfs::attrib::Get_858b1097);
NFS_BIND_CODE(0x00402ed0, nfs::attrib::Get_67a15750);
NFS_DIAGNOSTIC_CODE(0x00402ed0, nfs::attrib::Get_67a15750);
NFS_BIND_CODE(0x00402ef0, nfs::attrib::Get_769e8d9e);
NFS_DIAGNOSTIC_CODE(0x00402ef0, nfs::attrib::Get_769e8d9e);
NFS_BIND_CODE(0x00402f10, nfs::attrib::Get_594e1492);
NFS_DIAGNOSTIC_CODE(0x00402f10, nfs::attrib::Get_594e1492);
NFS_BIND_CODE(0x00402f30, nfs::attrib::Attrib_Gen_pursuitlevels_CollapseInnerRadius);
NFS_DIAGNOSTIC_CODE(0x00402f30, nfs::attrib::Attrib_Gen_pursuitlevels_CollapseInnerRadius);
NFS_BIND_CODE(0x00402f50, nfs::attrib::Attrib_Gen_pursuitlevels_CollapseOuterRadius);
NFS_DIAGNOSTIC_CODE(0x00402f50, nfs::attrib::Attrib_Gen_pursuitlevels_CollapseOuterRadius);
NFS_BIND_CODE(0x00402f70, nfs::attrib::Get_db66950c);
NFS_DIAGNOSTIC_CODE(0x00402f70, nfs::attrib::Get_db66950c);
NFS_BIND_CODE(0x00403080, nfs::attrib::Get_bef78612);
NFS_DIAGNOSTIC_CODE(0x00403080, nfs::attrib::Get_bef78612);
NFS_BIND_CODE(0x00403100, nfs::attrib::Get_7fcee250);
NFS_DIAGNOSTIC_CODE(0x00403100, nfs::attrib::Get_7fcee250);
NFS_BIND_CODE(0x00403120, nfs::attrib::Attrib_Gen_pursuitlevels_MaxCopsCollapsing);
NFS_DIAGNOSTIC_CODE(0x00403120, nfs::attrib::Attrib_Gen_pursuitlevels_MaxCopsCollapsing);
NFS_BIND_CODE(0x00403140, nfs::attrib::Get_8ce3219f);
NFS_DIAGNOSTIC_CODE(0x00403140, nfs::attrib::Get_8ce3219f);
NFS_BIND_CODE(0x00403160, nfs::attrib::Get_eda0e29c);
NFS_DIAGNOSTIC_CODE(0x00403160, nfs::attrib::Get_eda0e29c);
NFS_BIND_CODE(0x00403190, nfs::attrib::Get_24f7a1bc);
NFS_DIAGNOSTIC_CODE(0x00403190, nfs::attrib::Get_24f7a1bc);
NFS_BIND_CODE(0x004031e0, nfs::attrib::Get_5a318af6);
NFS_DIAGNOSTIC_CODE(0x004031e0, nfs::attrib::Get_5a318af6);
NFS_BIND_CODE(0x00403200, nfs::attrib::Get_5c9f5f55);
NFS_DIAGNOSTIC_CODE(0x00403200, nfs::attrib::Get_5c9f5f55);
NFS_BIND_CODE(0x00403220, nfs::attrib::Get_c146fc03);
NFS_DIAGNOSTIC_CODE(0x00403220, nfs::attrib::Get_c146fc03);
NFS_BIND_CODE(0x00403270, nfs::attrib::Get_3f11fbfc);
NFS_DIAGNOSTIC_CODE(0x00403270, nfs::attrib::Get_3f11fbfc);
NFS_BIND_CODE(0x00403320, nfs::attrib::Get_0f575b64);
NFS_DIAGNOSTIC_CODE(0x00403320, nfs::attrib::Get_0f575b64);
NFS_BIND_CODE(0x00403340, nfs::attrib::Attrib_Gen_pursuitlevels_StaggerFormationTime);
NFS_DIAGNOSTIC_CODE(0x00403340, nfs::attrib::Attrib_Gen_pursuitlevels_StaggerFormationTime);
NFS_BIND_CODE(0x00403370, nfs::attrib::Get_9bf0f433);
NFS_DIAGNOSTIC_CODE(0x00403370, nfs::attrib::Get_9bf0f433);
NFS_BIND_CODE(0x004033a0, nfs::attrib::Get_06cb70d5);
NFS_DIAGNOSTIC_CODE(0x004033a0, nfs::attrib::Get_06cb70d5);
NFS_BIND_CODE(0x004036e0, nfs::attrib::Get_e4e4bc48);
NFS_DIAGNOSTIC_CODE(0x004036e0, nfs::attrib::Get_e4e4bc48);
NFS_BIND_CODE(0x00403af0, nfs::attrib::Attrib_Gen_trafficpattern_SpawnTime);
NFS_DIAGNOSTIC_CODE(0x00403af0, nfs::attrib::Attrib_Gen_trafficpattern_SpawnTime);
NFS_BIND_CODE(0x00403b10, nfs::attrib::Attrib_Gen_trafficpattern_SpeedHighway);
NFS_DIAGNOSTIC_CODE(0x00403b10, nfs::attrib::Attrib_Gen_trafficpattern_SpeedHighway);
NFS_BIND_CODE(0x00403b30, nfs::attrib::Attrib_Gen_trafficpattern_SpeedStreet);
NFS_DIAGNOSTIC_CODE(0x00403b30, nfs::attrib::Attrib_Gen_trafficpattern_SpeedStreet);
NFS_BIND_CODE(0x00403ca0, nfs::attrib::Get_22515733);
NFS_DIAGNOSTIC_CODE(0x00403ca0, nfs::attrib::Get_22515733);
NFS_BIND_CODE(0x00403d10, nfs::attrib::Get_7c90bb38);
NFS_DIAGNOSTIC_CODE(0x00403d10, nfs::attrib::Get_7c90bb38);
NFS_BIND_CODE(0x00404970, nfs::attrib::Get_b1ece070);
NFS_DIAGNOSTIC_CODE(0x00404970, nfs::attrib::Get_b1ece070);
NFS_BIND_CODE(0x00404990, nfs::attrib::Attrib_Gen_gameplay_SkillLevel);
NFS_DIAGNOSTIC_CODE(0x00404990, nfs::attrib::Attrib_Gen_gameplay_SkillLevel);
NFS_BIND_CODE(0x00407d30, nfs::attrib::Get_6db7d192);
NFS_DIAGNOSTIC_CODE(0x00407d30, nfs::attrib::Get_6db7d192);
