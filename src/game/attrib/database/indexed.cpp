#include "game/attrib/instances/attrib.h"

#include "core/hook.h"

// The indexed half of the accessor family in accessors.cpp.
//
// The shape is the same and the difference is one argument: these take an
// index and pass it through to Attrib_GetValuePtr instead of passing zero, so
// they read an element of an array-valued attribute rather than a scalar. That
// shows in the calling convention too — the owner still arrives in ecx, the
// index arrives on the stack, and the function takes it off itself, so the
// `ret 4` here is what `ret` is there.
//
// Names are the attribute key, for the same reason: the retail image has no
// name table that resolves them, and the key is what a reader searches for.

namespace nfs::attrib {

// 0x00467CC0  key 0xF0C9E498, 4 bytes
void* NFS_THISCALL GetAt_f0c9e498(void* owner, int index) {
    if (void* const value = GetValuePtr(owner, 0xf0c9e498, index)) {
        return value;
    }
    return DefaultValuePtr(4);
}
// 0x004AAC00  key 0xC15856DF, 4 bytes
void* NFS_THISCALL GetAt_c15856df(void* owner, int index) {
    if (void* const value = GetValuePtr(owner, 0xc15856df, index)) {
        return value;
    }
    return DefaultValuePtr(4);
}
// 0x004AAC80  key 0xDADB5580, 4 bytes
void* NFS_THISCALL GetAt_dadb5580(void* owner, int index) {
    if (void* const value = GetValuePtr(owner, 0xdadb5580, index)) {
        return value;
    }
    return DefaultValuePtr(4);
}
// 0x004AAD00  key 0xC9218F8C, 4 bytes
void* NFS_THISCALL GetAt_c9218f8c(void* owner, int index) {
    if (void* const value = GetValuePtr(owner, 0xc9218f8c, index)) {
        return value;
    }
    return DefaultValuePtr(4);
}
// 0x004AAD80  key 0xEFBCA3C9, 4 bytes
void* NFS_THISCALL GetAt_efbca3c9(void* owner, int index) {
    if (void* const value = GetValuePtr(owner, 0xefbca3c9, index)) {
        return value;
    }
    return DefaultValuePtr(4);
}
// 0x004AB230  key 0xF1F5FBC7, 12 bytes
void* NFS_THISCALL GetAt_f1f5fbc7(void* owner, int index) {
    if (void* const value = GetValuePtr(owner, 0xf1f5fbc7, index)) {
        return value;
    }
    return DefaultValuePtr(12);
}
// 0x004AB280  key 0x07A7A3E5, 12 bytes
void* NFS_THISCALL GetAt_07a7a3e5(void* owner, int index) {
    if (void* const value = GetValuePtr(owner, 0x07a7a3e5, index)) {
        return value;
    }
    return DefaultValuePtr(12);
}
// 0x004AB660  key 0x09925106, 16 bytes
void* NFS_THISCALL GetAt_09925106(void* owner, int index) {
    if (void* const value = GetValuePtr(owner, 0x09925106, index)) {
        return value;
    }
    return DefaultValuePtr(16);
}
// 0x004AB6E0  key 0x9047C9E0, 16 bytes
void* NFS_THISCALL GetAt_9047c9e0(void* owner, int index) {
    if (void* const value = GetValuePtr(owner, 0x9047c9e0, index)) {
        return value;
    }
    return DefaultValuePtr(16);
}
// 0x004ABDA0  key 0x9849F8DF, 16 bytes
void* NFS_THISCALL GetAt_9849f8df(void* owner, int index) {
    if (void* const value = GetValuePtr(owner, 0x9849f8df, index)) {
        return value;
    }
    return DefaultValuePtr(16);
}
// 0x004ABDC0  key 0xE48DF448, 16 bytes
void* NFS_THISCALL GetAt_e48df448(void* owner, int index) {
    if (void* const value = GetValuePtr(owner, 0xe48df448, index)) {
        return value;
    }
    return DefaultValuePtr(16);
}
// 0x004ABE00  key 0xEB1FD1BF, 16 bytes
void* NFS_THISCALL GetAt_eb1fd1bf(void* owner, int index) {
    if (void* const value = GetValuePtr(owner, 0xeb1fd1bf, index)) {
        return value;
    }
    return DefaultValuePtr(16);
}
// 0x004ABE20  key 0x916AA05D, 16 bytes
void* NFS_THISCALL GetAt_916aa05d(void* owner, int index) {
    if (void* const value = GetValuePtr(owner, 0x916aa05d, index)) {
        return value;
    }
    return DefaultValuePtr(16);
}
// 0x004ABE40  key 0x4166FA80, 16 bytes
void* NFS_THISCALL GetAt_4166fa80(void* owner, int index) {
    if (void* const value = GetValuePtr(owner, 0x4166fa80, index)) {
        return value;
    }
    return DefaultValuePtr(16);
}
// 0x004ABEC0  key 0xC243117C, 12 bytes
void* NFS_THISCALL Attrib_Gen_audiosystem_Locales(void* owner, int index) {
    if (void* const value = GetValuePtr(owner, 0xc243117c, index)) {
        return value;
    }
    return DefaultValuePtr(12);
}
// 0x004AD260  key 0xF2D90101, 4 bytes
void* NFS_THISCALL Attrib_Gen_shiftpattern_Up_DisengageFall(void* owner, int index) {
    if (void* const value = GetValuePtr(owner, 0xf2d90101, index)) {
        return value;
    }
    return DefaultValuePtr(4);
}
// 0x004AD2E0  key 0xF040E6B0, 64 bytes
void* NFS_THISCALL Attrib_Gen_shiftpattern_Up_DisengageFall_Curve(void* owner, int index) {
    if (void* const value = GetValuePtr(owner, 0xf040e6b0, index)) {
        return value;
    }
    return DefaultValuePtr(64);
}
// 0x004D1F00  key 0xA311C644, 16 bytes
void* NFS_THISCALL GetAt_a311c644(void* owner, int index) {
    if (void* const value = GetValuePtr(owner, 0xa311c644, index)) {
        return value;
    }
    return DefaultValuePtr(16);
}
// 0x004D21D0  key 0x50EAB0E6, 12 bytes
void* NFS_THISCALL GetAt_50eab0e6(void* owner, int index) {
    if (void* const value = GetValuePtr(owner, 0x50eab0e6, index)) {
        return value;
    }
    return DefaultValuePtr(12);
}
// 0x004D2290  key 0x8AE8BEE0, 16 bytes
void* NFS_THISCALL GetAt_8ae8bee0(void* owner, int index) {
    if (void* const value = GetValuePtr(owner, 0x8ae8bee0, index)) {
        return value;
    }
    return DefaultValuePtr(16);
}
// 0x004D2350  key 0x0E9BFB66, 16 bytes
void* NFS_THISCALL GetAt_0e9bfb66(void* owner, int index) {
    if (void* const value = GetValuePtr(owner, 0x0e9bfb66, index)) {
        return value;
    }
    return DefaultValuePtr(16);
}
// 0x004D2470  key 0x04935EAB, 16 bytes
void* NFS_THISCALL GetAt_04935eab(void* owner, int index) {
    if (void* const value = GetValuePtr(owner, 0x04935eab, index)) {
        return value;
    }
    return DefaultValuePtr(16);
}
// 0x004D2510  key 0xEE501C6A, 16 bytes
void* NFS_THISCALL GetAt_ee501c6a(void* owner, int index) {
    if (void* const value = GetValuePtr(owner, 0xee501c6a, index)) {
        return value;
    }
    return DefaultValuePtr(16);
}
// 0x004D28C0  key 0x8ACA07F9, 16 bytes
void* NFS_THISCALL GetAt_8aca07f9(void* owner, int index) {
    if (void* const value = GetValuePtr(owner, 0x8aca07f9, index)) {
        return value;
    }
    return DefaultValuePtr(16);
}
// 0x004D28E0  key 0xBD6F7135, 16 bytes
void* NFS_THISCALL GetAt_bd6f7135(void* owner, int index) {
    if (void* const value = GetValuePtr(owner, 0xbd6f7135, index)) {
        return value;
    }
    return DefaultValuePtr(16);
}
// 0x005112F0  key 0x2C3C7FEB, 1 bytes
void* NFS_THISCALL GetAt_2c3c7feb(void* owner, int index) {
    if (void* const value = GetValuePtr(owner, 0x2c3c7feb, index)) {
        return value;
    }
    return DefaultValuePtr(1);
}
// 0x00511310  key 0xF9A7D5F7, 4 bytes
void* NFS_THISCALL GetAt_f9a7d5f7(void* owner, int index) {
    if (void* const value = GetValuePtr(owner, 0xf9a7d5f7, index)) {
        return value;
    }
    return DefaultValuePtr(4);
}
// 0x00511390  key 0xB54D4A41, 4 bytes
void* NFS_THISCALL GetAt_b54d4a41(void* owner, int index) {
    if (void* const value = GetValuePtr(owner, 0xb54d4a41, index)) {
        return value;
    }
    return DefaultValuePtr(4);
}
// 0x00564EF0  key 0x737714DE, 12 bytes
void* NFS_THISCALL GetAt_737714de(void* owner, int index) {
    if (void* const value = GetValuePtr(owner, 0x737714de, index)) {
        return value;
    }
    return DefaultValuePtr(12);
}
// 0x0056D190  key 0x1002EA65, 12 bytes
void* NFS_THISCALL GetAt_1002ea65(void* owner, int index) {
    if (void* const value = GetValuePtr(owner, 0x1002ea65, index)) {
        return value;
    }
    return DefaultValuePtr(12);
}
// 0x005D9600  key 0xE244F26B, 4 bytes
void* NFS_THISCALL GetAt_e244f26b(void* owner, int index) {
    if (void* const value = GetValuePtr(owner, 0xe244f26b, index)) {
        return value;
    }
    return DefaultValuePtr(4);
}
// 0x005D9780  key 0xD5A174AA, 4 bytes
void* NFS_THISCALL GetAt_d5a174aa(void* owner, int index) {
    if (void* const value = GetValuePtr(owner, 0xd5a174aa, index)) {
        return value;
    }
    return DefaultValuePtr(4);
}
// 0x005D99F0  key 0x34AAE3FC, 4 bytes
void* NFS_THISCALL GetAt_34aae3fc(void* owner, int index) {
    if (void* const value = GetValuePtr(owner, 0x34aae3fc, index)) {
        return value;
    }
    return DefaultValuePtr(4);
}
// 0x005D9A90  key 0x916E0E78, 4 bytes
void* NFS_THISCALL GetAt_916e0e78(void* owner, int index) {
    if (void* const value = GetValuePtr(owner, 0x916e0e78, index)) {
        return value;
    }
    return DefaultValuePtr(4);
}
// 0x005DA0D0  key 0x5839FA1A, 4 bytes
void* NFS_THISCALL GetAt_5839fa1a(void* owner, int index) {
    if (void* const value = GetValuePtr(owner, 0x5839fa1a, index)) {
        return value;
    }
    return DefaultValuePtr(4);
}
// 0x005DA780  key 0xA7EF40EF, 4 bytes
void* NFS_THISCALL GetAt_a7ef40ef(void* owner, int index) {
    if (void* const value = GetValuePtr(owner, 0xa7ef40ef, index)) {
        return value;
    }
    return DefaultValuePtr(4);
}
// 0x00603B30  key 0x50104D90, 4 bytes
void* NFS_THISCALL GetAt_50104d90(void* owner, int index) {
    if (void* const value = GetValuePtr(owner, 0x50104d90, index)) {
        return value;
    }
    return DefaultValuePtr(4);
}
// 0x00603BB0  key 0x822179D1, 4 bytes
void* NFS_THISCALL GetAt_822179d1(void* owner, int index) {
    if (void* const value = GetValuePtr(owner, 0x822179d1, index)) {
        return value;
    }
    return DefaultValuePtr(4);
}
// 0x00603C30  key 0xFC8995C8, 4 bytes
void* NFS_THISCALL GetAt_fc8995c8(void* owner, int index) {
    if (void* const value = GetValuePtr(owner, 0xfc8995c8, index)) {
        return value;
    }
    return DefaultValuePtr(4);
}
// 0x00668240  key 0x36350867, 12 bytes
void* NFS_THISCALL GetAt_36350867(void* owner, int index) {
    if (void* const value = GetValuePtr(owner, 0x36350867, index)) {
        return value;
    }
    return DefaultValuePtr(12);
}
// 0x006682B0  key 0xAACBE2E7, 4 bytes
void* NFS_THISCALL GetAt_aacbe2e7(void* owner, int index) {
    if (void* const value = GetValuePtr(owner, 0xaacbe2e7, index)) {
        return value;
    }
    return DefaultValuePtr(4);
}
// 0x006682D0  key 0xC92A0142, 12 bytes
void* NFS_THISCALL GetAt_c92a0142(void* owner, int index) {
    if (void* const value = GetValuePtr(owner, 0xc92a0142, index)) {
        return value;
    }
    return DefaultValuePtr(12);
}
// 0x006688D0  key 0x104E9D16, 16 bytes
void* NFS_THISCALL GetAt_104e9d16(void* owner, int index) {
    if (void* const value = GetValuePtr(owner, 0x104e9d16, index)) {
        return value;
    }
    return DefaultValuePtr(16);
}
// 0x006699F0  key 0xDA5F19F9, 16 bytes
void* NFS_THISCALL GetAt_da5f19f9(void* owner, int index) {
    if (void* const value = GetValuePtr(owner, 0xda5f19f9, index)) {
        return value;
    }
    return DefaultValuePtr(16);
}
// 0x00669AD0  key 0x44F1273B, 4 bytes
void* NFS_THISCALL GetAt_44f1273b(void* owner, int index) {
    if (void* const value = GetValuePtr(owner, 0x44f1273b, index)) {
        return value;
    }
    return DefaultValuePtr(4);
}
// 0x006E8480  key 0x0DFC2418, 16 bytes
void* NFS_THISCALL GetAt_0dfc2418(void* owner, int index) {
    if (void* const value = GetValuePtr(owner, 0x0dfc2418, index)) {
        return value;
    }
    return DefaultValuePtr(16);
}
// 0x006FE0D0  key 0xC8C5D475, 12 bytes
void* NFS_THISCALL GetAt_c8c5d475(void* owner, int index) {
    if (void* const value = GetValuePtr(owner, 0xc8c5d475, index)) {
        return value;
    }
    return DefaultValuePtr(12);
}
// 0x006FE310  key 0x4710D6D5, 12 bytes
void* NFS_THISCALL GetAt_4710d6d5(void* owner, int index) {
    if (void* const value = GetValuePtr(owner, 0x4710d6d5, index)) {
        return value;
    }
    return DefaultValuePtr(12);
}
// 0x00732A10  key 0x8D5BEB72, 4 bytes
void* NFS_THISCALL Attrib_Gen_ecar_FECompressions(void* owner, int index) {
    if (void* const value = GetValuePtr(owner, 0x8d5beb72, index)) {
        return value;
    }
    return DefaultValuePtr(4);
}
// 0x007A1AF0  key 0xE4AF1260, 4 bytes
void* NFS_THISCALL GetAt_e4af1260(void* owner, int index) {
    if (void* const value = GetValuePtr(owner, 0xe4af1260, index)) {
        return value;
    }
    return DefaultValuePtr(4);
}
// 0x007A1B10  key 0x70B14851, 4 bytes
void* NFS_THISCALL GetAt_70b14851(void* owner, int index) {
    if (void* const value = GetValuePtr(owner, 0x70b14851, index)) {
        return value;
    }
    return DefaultValuePtr(4);
}
// 0x007A1B30  key 0x8E8B78E1, 4 bytes
void* NFS_THISCALL GetAt_8e8b78e1(void* owner, int index) {
    if (void* const value = GetValuePtr(owner, 0x8e8b78e1, index)) {
        return value;
    }
    return DefaultValuePtr(4);
}
// 0x007A1B50  key 0xB4DF5439, 4 bytes
void* NFS_THISCALL GetAt_b4df5439(void* owner, int index) {
    if (void* const value = GetValuePtr(owner, 0xb4df5439, index)) {
        return value;
    }
    return DefaultValuePtr(4);
}
// 0x007A1B70  key 0x512303AF, 4 bytes
void* NFS_THISCALL GetAt_512303af(void* owner, int index) {
    if (void* const value = GetValuePtr(owner, 0x512303af, index)) {
        return value;
    }
    return DefaultValuePtr(4);
}
// 0x007A1B90  key 0xDB8A8A1D, 4 bytes
void* NFS_THISCALL GetAt_db8a8a1d(void* owner, int index) {
    if (void* const value = GetValuePtr(owner, 0xdb8a8a1d, index)) {
        return value;
    }
    return DefaultValuePtr(4);
}
// 0x007A1BB0  key 0x4F56A655, 4 bytes
void* NFS_THISCALL GetAt_4f56a655(void* owner, int index) {
    if (void* const value = GetValuePtr(owner, 0x4f56a655, index)) {
        return value;
    }
    return DefaultValuePtr(4);
}
// 0x007A1BD0  key 0x85AB21DA, 4 bytes
void* NFS_THISCALL GetAt_85ab21da(void* owner, int index) {
    if (void* const value = GetValuePtr(owner, 0x85ab21da, index)) {
        return value;
    }
    return DefaultValuePtr(4);
}
// 0x007A1BF0  key 0x0E141CDE, 4 bytes
void* NFS_THISCALL GetAt_0e141cde(void* owner, int index) {
    if (void* const value = GetValuePtr(owner, 0x0e141cde, index)) {
        return value;
    }
    return DefaultValuePtr(4);
}
// 0x007A1C10  key 0x4D3B62F3, 4 bytes
void* NFS_THISCALL GetAt_4d3b62f3(void* owner, int index) {
    if (void* const value = GetValuePtr(owner, 0x4d3b62f3, index)) {
        return value;
    }
    return DefaultValuePtr(4);
}
// 0x007A1C30  key 0xEA7F3FE4, 4 bytes
void* NFS_THISCALL GetAt_ea7f3fe4(void* owner, int index) {
    if (void* const value = GetValuePtr(owner, 0xea7f3fe4, index)) {
        return value;
    }
    return DefaultValuePtr(4);
}
// 0x007A1C50  key 0xB6BE1D52, 4 bytes
void* NFS_THISCALL GetAt_b6be1d52(void* owner, int index) {
    if (void* const value = GetValuePtr(owner, 0xb6be1d52, index)) {
        return value;
    }
    return DefaultValuePtr(4);
}
// 0x007A1C70  key 0x7F6E85A3, 4 bytes
void* NFS_THISCALL GetAt_7f6e85a3(void* owner, int index) {
    if (void* const value = GetValuePtr(owner, 0x7f6e85a3, index)) {
        return value;
    }
    return DefaultValuePtr(4);
}
// 0x007A1C90  key 0xD810D2DC, 4 bytes
void* NFS_THISCALL GetAt_d810d2dc(void* owner, int index) {
    if (void* const value = GetValuePtr(owner, 0xd810d2dc, index)) {
        return value;
    }
    return DefaultValuePtr(4);
}
// 0x007A1CB0  key 0xA459ECEF, 4 bytes
void* NFS_THISCALL GetAt_a459ecef(void* owner, int index) {
    if (void* const value = GetValuePtr(owner, 0xa459ecef, index)) {
        return value;
    }
    return DefaultValuePtr(4);
}
// 0x007A1CD0  key 0x8DA087A4, 4 bytes
void* NFS_THISCALL GetAt_8da087a4(void* owner, int index) {
    if (void* const value = GetValuePtr(owner, 0x8da087a4, index)) {
        return value;
    }
    return DefaultValuePtr(4);
}
// 0x007A1CF0  key 0x37EA2169, 4 bytes
void* NFS_THISCALL GetAt_37ea2169(void* owner, int index) {
    if (void* const value = GetValuePtr(owner, 0x37ea2169, index)) {
        return value;
    }
    return DefaultValuePtr(4);
}
// 0x007A1D10  key 0xE5650914, 4 bytes
void* NFS_THISCALL GetAt_e5650914(void* owner, int index) {
    if (void* const value = GetValuePtr(owner, 0xe5650914, index)) {
        return value;
    }
    return DefaultValuePtr(4);
}
// 0x007A1D30  key 0xE321687D, 4 bytes
void* NFS_THISCALL GetAt_e321687d(void* owner, int index) {
    if (void* const value = GetValuePtr(owner, 0xe321687d, index)) {
        return value;
    }
    return DefaultValuePtr(4);
}
// 0x007A1D50  key 0xFB1EF23F, 4 bytes
void* NFS_THISCALL GetAt_fb1ef23f(void* owner, int index) {
    if (void* const value = GetValuePtr(owner, 0xfb1ef23f, index)) {
        return value;
    }
    return DefaultValuePtr(4);
}
// 0x007A1D70  key 0xF0C7C400, 4 bytes
void* NFS_THISCALL GetAt_f0c7c400(void* owner, int index) {
    if (void* const value = GetValuePtr(owner, 0xf0c7c400, index)) {
        return value;
    }
    return DefaultValuePtr(4);
}
// 0x007A1D90  key 0x01E6DDF1, 4 bytes
void* NFS_THISCALL GetAt_01e6ddf1(void* owner, int index) {
    if (void* const value = GetValuePtr(owner, 0x01e6ddf1, index)) {
        return value;
    }
    return DefaultValuePtr(4);
}
// 0x007A1DB0  key 0x92378A0A, 4 bytes
void* NFS_THISCALL GetAt_92378a0a(void* owner, int index) {
    if (void* const value = GetValuePtr(owner, 0x92378a0a, index)) {
        return value;
    }
    return DefaultValuePtr(4);
}
// 0x007A1DD0  key 0x16B700D6, 4 bytes
void* NFS_THISCALL GetAt_16b700d6(void* owner, int index) {
    if (void* const value = GetValuePtr(owner, 0x16b700d6, index)) {
        return value;
    }
    return DefaultValuePtr(4);
}
// 0x007A1DF0  key 0x1E823F0B, 4 bytes
void* NFS_THISCALL GetAt_1e823f0b(void* owner, int index) {
    if (void* const value = GetValuePtr(owner, 0x1e823f0b, index)) {
        return value;
    }
    return DefaultValuePtr(4);
}
// 0x007A1E10  key 0x79C8D7E9, 4 bytes
void* NFS_THISCALL GetAt_79c8d7e9(void* owner, int index) {
    if (void* const value = GetValuePtr(owner, 0x79c8d7e9, index)) {
        return value;
    }
    return DefaultValuePtr(4);
}
// 0x007A1E30  key 0xA1B53A33, 4 bytes
void* NFS_THISCALL GetAt_a1b53a33(void* owner, int index) {
    if (void* const value = GetValuePtr(owner, 0xa1b53a33, index)) {
        return value;
    }
    return DefaultValuePtr(4);
}
// 0x007A1E50  key 0xF424C06D, 4 bytes
void* NFS_THISCALL GetAt_f424c06d(void* owner, int index) {
    if (void* const value = GetValuePtr(owner, 0xf424c06d, index)) {
        return value;
    }
    return DefaultValuePtr(4);
}

// 0x00402C60  key 0x489212DA, 16 bytes
void* NFS_THISCALL GetAt_489212da(void* owner, int index) {
    if (void* const value = GetValuePtr(owner, 0x489212da, index)) {
        return value;
    }
    return DefaultValuePtr(16);
}
// 0x00402D00  key 0xC07C8040, 4 bytes
void* NFS_THISCALL GetAt_c07c8040(void* owner, int index) {
    if (void* const value = GetValuePtr(owner, 0xc07c8040, index)) {
        return value;
    }
    return DefaultValuePtr(4);
}
// 0x00402F90  key 0x5C2A7972, 12 bytes
void* NFS_THISCALL Attrib_Gen_pursuitlevels_CopFormations(void* owner, int index) {
    if (void* const value = GetValuePtr(owner, 0x5c2a7972, index)) {
        return value;
    }
    return DefaultValuePtr(12);
}
// 0x00403240  key 0x80DEB840, 4 bytes
void* NFS_THISCALL Attrib_Gen_pursuitlevels_ScaleEscalationPerBucket(void* owner, int index) {
    if (void* const value = GetValuePtr(owner, 0x80deb840, index)) {
        return value;
    }
    return DefaultValuePtr(4);
}
// 0x00403450  key 0xD4B0CC11, 12 bytes
void* NFS_THISCALL GetAt_d4b0cc11(void* owner, int index) {
    if (void* const value = GetValuePtr(owner, 0xd4b0cc11, index)) {
        return value;
    }
    return DefaultValuePtr(12);
}
// 0x00403470  key 0x2283ECAF, 12 bytes
void* NFS_THISCALL GetAt_2283ecaf(void* owner, int index) {
    if (void* const value = GetValuePtr(owner, 0x2283ecaf, index)) {
        return value;
    }
    return DefaultValuePtr(12);
}
// 0x00403490  key 0xE5332008, 12 bytes
void* NFS_THISCALL GetAt_e5332008(void* owner, int index) {
    if (void* const value = GetValuePtr(owner, 0xe5332008, index)) {
        return value;
    }
    return DefaultValuePtr(12);
}
// 0x004034B0  key 0xF3918F68, 12 bytes
void* NFS_THISCALL GetAt_f3918f68(void* owner, int index) {
    if (void* const value = GetValuePtr(owner, 0xf3918f68, index)) {
        return value;
    }
    return DefaultValuePtr(12);
}
// 0x00403560  key 0x3C6DBCB3, 12 bytes
void* NFS_THISCALL GetAt_3c6dbcb3(void* owner, int index) {
    if (void* const value = GetValuePtr(owner, 0x3c6dbcb3, index)) {
        return value;
    }
    return DefaultValuePtr(12);
}
// 0x004035E0  key 0xA73C3512, 16 bytes
void* NFS_THISCALL Attrib_Gen_pursuitsupport_HeavySupportOptions(void* owner, int index) {
    if (void* const value = GetValuePtr(owner, 0xa73c3512, index)) {
        return value;
    }
    return DefaultValuePtr(16);
}
// 0x00403660  key 0xEBD53935, 20 bytes
void* NFS_THISCALL Attrib_Gen_pursuitsupport_LeaderSupportOptions(void* owner, int index) {
    if (void* const value = GetValuePtr(owner, 0xebd53935, index)) {
        return value;
    }
    return DefaultValuePtr(20);
}
// 0x00403B50  key 0x94E3C795, 24 bytes
void* NFS_THISCALL Attrib_Gen_trafficpattern_Vehicles(void* owner, int index) {
    if (void* const value = GetValuePtr(owner, 0x94e3c795, index)) {
        return value;
    }
    return DefaultValuePtr(24);
}
// 0x00403CC0  key 0xAFA210F0, 12 bytes
void* NFS_THISCALL GetAt_afa210f0(void* owner, int index) {
    if (void* const value = GetValuePtr(owner, 0xafa210f0, index)) {
        return value;
    }
    return DefaultValuePtr(12);
}
// 0x00403CF0  key 0xB1669F64, 12 bytes
void* NFS_THISCALL GetAt_b1669f64(void* owner, int index) {
    if (void* const value = GetValuePtr(owner, 0xb1669f64, index)) {
        return value;
    }
    return DefaultValuePtr(12);
}
// 0x00403D30  key 0xBD38D1CA, 12 bytes
void* NFS_THISCALL GetAt_bd38d1ca(void* owner, int index) {
    if (void* const value = GetValuePtr(owner, 0xbd38d1ca, index)) {
        return value;
    }
    return DefaultValuePtr(12);
}
// 0x005D9580  key 0xF380286B, 4 bytes
void* NFS_THISCALL GetAt_f380286b(void* owner, int index) {
    if (void* const value = GetValuePtr(owner, 0xf380286b, index)) {
        return value;
    }
    return DefaultValuePtr(4);
}
// 0x005D9680  key 0xBAF89280, 4 bytes
void* NFS_THISCALL GetAt_baf89280(void* owner, int index) {
    if (void* const value = GetValuePtr(owner, 0xbaf89280, index)) {
        return value;
    }
    return DefaultValuePtr(4);
}
// 0x005D9EC0  key 0xB671ABB6, 4 bytes
void* NFS_THISCALL GetAt_b671abb6(void* owner, int index) {
    if (void* const value = GetValuePtr(owner, 0xb671abb6, index)) {
        return value;
    }
    return DefaultValuePtr(4);
}
// 0x005DA500  key 0x7B6D296E, 4 bytes
void* NFS_THISCALL GetAt_7b6d296e(void* owner, int index) {
    if (void* const value = GetValuePtr(owner, 0x7b6d296e, index)) {
        return value;
    }
    return DefaultValuePtr(4);
}

}  // namespace nfs::attrib

NFS_BIND_CODE(0x00467cc0, nfs::attrib::GetAt_f0c9e498);
NFS_DIAGNOSTIC_CODE(0x00467cc0, nfs::attrib::GetAt_f0c9e498);
NFS_BIND_CODE(0x004aac00, nfs::attrib::GetAt_c15856df);
NFS_DIAGNOSTIC_CODE(0x004aac00, nfs::attrib::GetAt_c15856df);
NFS_BIND_CODE(0x004aac80, nfs::attrib::GetAt_dadb5580);
NFS_DIAGNOSTIC_CODE(0x004aac80, nfs::attrib::GetAt_dadb5580);
NFS_BIND_CODE(0x004aad00, nfs::attrib::GetAt_c9218f8c);
NFS_DIAGNOSTIC_CODE(0x004aad00, nfs::attrib::GetAt_c9218f8c);
NFS_BIND_CODE(0x004aad80, nfs::attrib::GetAt_efbca3c9);
NFS_DIAGNOSTIC_CODE(0x004aad80, nfs::attrib::GetAt_efbca3c9);
NFS_BIND_CODE(0x004ab230, nfs::attrib::GetAt_f1f5fbc7);
NFS_DIAGNOSTIC_CODE(0x004ab230, nfs::attrib::GetAt_f1f5fbc7);
NFS_BIND_CODE(0x004ab280, nfs::attrib::GetAt_07a7a3e5);
NFS_DIAGNOSTIC_CODE(0x004ab280, nfs::attrib::GetAt_07a7a3e5);
NFS_BIND_CODE(0x004ab660, nfs::attrib::GetAt_09925106);
NFS_DIAGNOSTIC_CODE(0x004ab660, nfs::attrib::GetAt_09925106);
NFS_BIND_CODE(0x004ab6e0, nfs::attrib::GetAt_9047c9e0);
NFS_DIAGNOSTIC_CODE(0x004ab6e0, nfs::attrib::GetAt_9047c9e0);
NFS_BIND_CODE(0x004abda0, nfs::attrib::GetAt_9849f8df);
NFS_DIAGNOSTIC_CODE(0x004abda0, nfs::attrib::GetAt_9849f8df);
NFS_BIND_CODE(0x004abdc0, nfs::attrib::GetAt_e48df448);
NFS_DIAGNOSTIC_CODE(0x004abdc0, nfs::attrib::GetAt_e48df448);
NFS_BIND_CODE(0x004abe00, nfs::attrib::GetAt_eb1fd1bf);
NFS_DIAGNOSTIC_CODE(0x004abe00, nfs::attrib::GetAt_eb1fd1bf);
NFS_BIND_CODE(0x004abe20, nfs::attrib::GetAt_916aa05d);
NFS_DIAGNOSTIC_CODE(0x004abe20, nfs::attrib::GetAt_916aa05d);
NFS_BIND_CODE(0x004abe40, nfs::attrib::GetAt_4166fa80);
NFS_DIAGNOSTIC_CODE(0x004abe40, nfs::attrib::GetAt_4166fa80);
NFS_BIND_CODE(0x004abec0, nfs::attrib::Attrib_Gen_audiosystem_Locales);
NFS_DIAGNOSTIC_CODE(0x004abec0, nfs::attrib::Attrib_Gen_audiosystem_Locales);
NFS_BIND_CODE(0x004ad260, nfs::attrib::Attrib_Gen_shiftpattern_Up_DisengageFall);
NFS_DIAGNOSTIC_CODE(0x004ad260, nfs::attrib::Attrib_Gen_shiftpattern_Up_DisengageFall);
NFS_BIND_CODE(0x004ad2e0, nfs::attrib::Attrib_Gen_shiftpattern_Up_DisengageFall_Curve);
NFS_DIAGNOSTIC_CODE(0x004ad2e0, nfs::attrib::Attrib_Gen_shiftpattern_Up_DisengageFall_Curve);
NFS_BIND_CODE(0x004d1f00, nfs::attrib::GetAt_a311c644);
NFS_DIAGNOSTIC_CODE(0x004d1f00, nfs::attrib::GetAt_a311c644);
NFS_BIND_CODE(0x004d21d0, nfs::attrib::GetAt_50eab0e6);
NFS_DIAGNOSTIC_CODE(0x004d21d0, nfs::attrib::GetAt_50eab0e6);
NFS_BIND_CODE(0x004d2290, nfs::attrib::GetAt_8ae8bee0);
NFS_DIAGNOSTIC_CODE(0x004d2290, nfs::attrib::GetAt_8ae8bee0);
NFS_BIND_CODE(0x004d2350, nfs::attrib::GetAt_0e9bfb66);
NFS_DIAGNOSTIC_CODE(0x004d2350, nfs::attrib::GetAt_0e9bfb66);
NFS_BIND_CODE(0x004d2470, nfs::attrib::GetAt_04935eab);
NFS_DIAGNOSTIC_CODE(0x004d2470, nfs::attrib::GetAt_04935eab);
NFS_BIND_CODE(0x004d2510, nfs::attrib::GetAt_ee501c6a);
NFS_DIAGNOSTIC_CODE(0x004d2510, nfs::attrib::GetAt_ee501c6a);
NFS_BIND_CODE(0x004d28c0, nfs::attrib::GetAt_8aca07f9);
NFS_DIAGNOSTIC_CODE(0x004d28c0, nfs::attrib::GetAt_8aca07f9);
NFS_BIND_CODE(0x004d28e0, nfs::attrib::GetAt_bd6f7135);
NFS_DIAGNOSTIC_CODE(0x004d28e0, nfs::attrib::GetAt_bd6f7135);
NFS_BIND_CODE(0x005112f0, nfs::attrib::GetAt_2c3c7feb);
NFS_DIAGNOSTIC_CODE(0x005112f0, nfs::attrib::GetAt_2c3c7feb);
NFS_BIND_CODE(0x00511310, nfs::attrib::GetAt_f9a7d5f7);
NFS_DIAGNOSTIC_CODE(0x00511310, nfs::attrib::GetAt_f9a7d5f7);
NFS_BIND_CODE(0x00511390, nfs::attrib::GetAt_b54d4a41);
NFS_DIAGNOSTIC_CODE(0x00511390, nfs::attrib::GetAt_b54d4a41);
NFS_BIND_CODE(0x00564ef0, nfs::attrib::GetAt_737714de);
NFS_DIAGNOSTIC_CODE(0x00564ef0, nfs::attrib::GetAt_737714de);
NFS_BIND_CODE(0x0056d190, nfs::attrib::GetAt_1002ea65);
NFS_DIAGNOSTIC_CODE(0x0056d190, nfs::attrib::GetAt_1002ea65);
NFS_BIND_CODE(0x005d9600, nfs::attrib::GetAt_e244f26b);
NFS_DIAGNOSTIC_CODE(0x005d9600, nfs::attrib::GetAt_e244f26b);
NFS_BIND_CODE(0x005d9780, nfs::attrib::GetAt_d5a174aa);
NFS_DIAGNOSTIC_CODE(0x005d9780, nfs::attrib::GetAt_d5a174aa);
NFS_BIND_CODE(0x005d99f0, nfs::attrib::GetAt_34aae3fc);
NFS_DIAGNOSTIC_CODE(0x005d99f0, nfs::attrib::GetAt_34aae3fc);
NFS_BIND_CODE(0x005d9a90, nfs::attrib::GetAt_916e0e78);
NFS_DIAGNOSTIC_CODE(0x005d9a90, nfs::attrib::GetAt_916e0e78);
NFS_BIND_CODE(0x005da0d0, nfs::attrib::GetAt_5839fa1a);
NFS_DIAGNOSTIC_CODE(0x005da0d0, nfs::attrib::GetAt_5839fa1a);
NFS_BIND_CODE(0x005da780, nfs::attrib::GetAt_a7ef40ef);
NFS_DIAGNOSTIC_CODE(0x005da780, nfs::attrib::GetAt_a7ef40ef);
NFS_BIND_CODE(0x00603b30, nfs::attrib::GetAt_50104d90);
NFS_DIAGNOSTIC_CODE(0x00603b30, nfs::attrib::GetAt_50104d90);
NFS_BIND_CODE(0x00603bb0, nfs::attrib::GetAt_822179d1);
NFS_DIAGNOSTIC_CODE(0x00603bb0, nfs::attrib::GetAt_822179d1);
NFS_BIND_CODE(0x00603c30, nfs::attrib::GetAt_fc8995c8);
NFS_DIAGNOSTIC_CODE(0x00603c30, nfs::attrib::GetAt_fc8995c8);
NFS_BIND_CODE(0x00668240, nfs::attrib::GetAt_36350867);
NFS_DIAGNOSTIC_CODE(0x00668240, nfs::attrib::GetAt_36350867);
NFS_BIND_CODE(0x006682b0, nfs::attrib::GetAt_aacbe2e7);
NFS_DIAGNOSTIC_CODE(0x006682b0, nfs::attrib::GetAt_aacbe2e7);
NFS_BIND_CODE(0x006682d0, nfs::attrib::GetAt_c92a0142);
NFS_DIAGNOSTIC_CODE(0x006682d0, nfs::attrib::GetAt_c92a0142);
NFS_BIND_CODE(0x006688d0, nfs::attrib::GetAt_104e9d16);
NFS_DIAGNOSTIC_CODE(0x006688d0, nfs::attrib::GetAt_104e9d16);
NFS_BIND_CODE(0x006699f0, nfs::attrib::GetAt_da5f19f9);
NFS_DIAGNOSTIC_CODE(0x006699f0, nfs::attrib::GetAt_da5f19f9);
NFS_BIND_CODE(0x00669ad0, nfs::attrib::GetAt_44f1273b);
NFS_DIAGNOSTIC_CODE(0x00669ad0, nfs::attrib::GetAt_44f1273b);
NFS_BIND_CODE(0x006e8480, nfs::attrib::GetAt_0dfc2418);
NFS_DIAGNOSTIC_CODE(0x006e8480, nfs::attrib::GetAt_0dfc2418);
NFS_BIND_CODE(0x006fe0d0, nfs::attrib::GetAt_c8c5d475);
NFS_DIAGNOSTIC_CODE(0x006fe0d0, nfs::attrib::GetAt_c8c5d475);
NFS_BIND_CODE(0x006fe310, nfs::attrib::GetAt_4710d6d5);
NFS_DIAGNOSTIC_CODE(0x006fe310, nfs::attrib::GetAt_4710d6d5);
NFS_BIND_CODE(0x00732a10, nfs::attrib::Attrib_Gen_ecar_FECompressions);
NFS_DIAGNOSTIC_CODE(0x00732a10, nfs::attrib::Attrib_Gen_ecar_FECompressions);
NFS_BIND_CODE(0x007a1af0, nfs::attrib::GetAt_e4af1260);
NFS_DIAGNOSTIC_CODE(0x007a1af0, nfs::attrib::GetAt_e4af1260);
NFS_BIND_CODE(0x007a1b10, nfs::attrib::GetAt_70b14851);
NFS_DIAGNOSTIC_CODE(0x007a1b10, nfs::attrib::GetAt_70b14851);
NFS_BIND_CODE(0x007a1b30, nfs::attrib::GetAt_8e8b78e1);
NFS_DIAGNOSTIC_CODE(0x007a1b30, nfs::attrib::GetAt_8e8b78e1);
NFS_BIND_CODE(0x007a1b50, nfs::attrib::GetAt_b4df5439);
NFS_DIAGNOSTIC_CODE(0x007a1b50, nfs::attrib::GetAt_b4df5439);
NFS_BIND_CODE(0x007a1b70, nfs::attrib::GetAt_512303af);
NFS_DIAGNOSTIC_CODE(0x007a1b70, nfs::attrib::GetAt_512303af);
NFS_BIND_CODE(0x007a1b90, nfs::attrib::GetAt_db8a8a1d);
NFS_DIAGNOSTIC_CODE(0x007a1b90, nfs::attrib::GetAt_db8a8a1d);
NFS_BIND_CODE(0x007a1bb0, nfs::attrib::GetAt_4f56a655);
NFS_DIAGNOSTIC_CODE(0x007a1bb0, nfs::attrib::GetAt_4f56a655);
NFS_BIND_CODE(0x007a1bd0, nfs::attrib::GetAt_85ab21da);
NFS_DIAGNOSTIC_CODE(0x007a1bd0, nfs::attrib::GetAt_85ab21da);
NFS_BIND_CODE(0x007a1bf0, nfs::attrib::GetAt_0e141cde);
NFS_DIAGNOSTIC_CODE(0x007a1bf0, nfs::attrib::GetAt_0e141cde);
NFS_BIND_CODE(0x007a1c10, nfs::attrib::GetAt_4d3b62f3);
NFS_DIAGNOSTIC_CODE(0x007a1c10, nfs::attrib::GetAt_4d3b62f3);
NFS_BIND_CODE(0x007a1c30, nfs::attrib::GetAt_ea7f3fe4);
NFS_DIAGNOSTIC_CODE(0x007a1c30, nfs::attrib::GetAt_ea7f3fe4);
NFS_BIND_CODE(0x007a1c50, nfs::attrib::GetAt_b6be1d52);
NFS_DIAGNOSTIC_CODE(0x007a1c50, nfs::attrib::GetAt_b6be1d52);
NFS_BIND_CODE(0x007a1c70, nfs::attrib::GetAt_7f6e85a3);
NFS_DIAGNOSTIC_CODE(0x007a1c70, nfs::attrib::GetAt_7f6e85a3);
NFS_BIND_CODE(0x007a1c90, nfs::attrib::GetAt_d810d2dc);
NFS_DIAGNOSTIC_CODE(0x007a1c90, nfs::attrib::GetAt_d810d2dc);
NFS_BIND_CODE(0x007a1cb0, nfs::attrib::GetAt_a459ecef);
NFS_DIAGNOSTIC_CODE(0x007a1cb0, nfs::attrib::GetAt_a459ecef);
NFS_BIND_CODE(0x007a1cd0, nfs::attrib::GetAt_8da087a4);
NFS_DIAGNOSTIC_CODE(0x007a1cd0, nfs::attrib::GetAt_8da087a4);
NFS_BIND_CODE(0x007a1cf0, nfs::attrib::GetAt_37ea2169);
NFS_DIAGNOSTIC_CODE(0x007a1cf0, nfs::attrib::GetAt_37ea2169);
NFS_BIND_CODE(0x007a1d10, nfs::attrib::GetAt_e5650914);
NFS_DIAGNOSTIC_CODE(0x007a1d10, nfs::attrib::GetAt_e5650914);
NFS_BIND_CODE(0x007a1d30, nfs::attrib::GetAt_e321687d);
NFS_DIAGNOSTIC_CODE(0x007a1d30, nfs::attrib::GetAt_e321687d);
NFS_BIND_CODE(0x007a1d50, nfs::attrib::GetAt_fb1ef23f);
NFS_DIAGNOSTIC_CODE(0x007a1d50, nfs::attrib::GetAt_fb1ef23f);
NFS_BIND_CODE(0x007a1d70, nfs::attrib::GetAt_f0c7c400);
NFS_DIAGNOSTIC_CODE(0x007a1d70, nfs::attrib::GetAt_f0c7c400);
NFS_BIND_CODE(0x007a1d90, nfs::attrib::GetAt_01e6ddf1);
NFS_DIAGNOSTIC_CODE(0x007a1d90, nfs::attrib::GetAt_01e6ddf1);
NFS_BIND_CODE(0x007a1db0, nfs::attrib::GetAt_92378a0a);
NFS_DIAGNOSTIC_CODE(0x007a1db0, nfs::attrib::GetAt_92378a0a);
NFS_BIND_CODE(0x007a1dd0, nfs::attrib::GetAt_16b700d6);
NFS_DIAGNOSTIC_CODE(0x007a1dd0, nfs::attrib::GetAt_16b700d6);
NFS_BIND_CODE(0x007a1df0, nfs::attrib::GetAt_1e823f0b);
NFS_DIAGNOSTIC_CODE(0x007a1df0, nfs::attrib::GetAt_1e823f0b);
NFS_BIND_CODE(0x007a1e10, nfs::attrib::GetAt_79c8d7e9);
NFS_DIAGNOSTIC_CODE(0x007a1e10, nfs::attrib::GetAt_79c8d7e9);
NFS_BIND_CODE(0x007a1e30, nfs::attrib::GetAt_a1b53a33);
NFS_DIAGNOSTIC_CODE(0x007a1e30, nfs::attrib::GetAt_a1b53a33);
NFS_BIND_CODE(0x007a1e50, nfs::attrib::GetAt_f424c06d);
NFS_DIAGNOSTIC_CODE(0x007a1e50, nfs::attrib::GetAt_f424c06d);

// Batch 19.
NFS_BIND_CODE(0x00402c60, nfs::attrib::GetAt_489212da);
NFS_DIAGNOSTIC_CODE(0x00402c60, nfs::attrib::GetAt_489212da);
NFS_BIND_CODE(0x00402d00, nfs::attrib::GetAt_c07c8040);
NFS_DIAGNOSTIC_CODE(0x00402d00, nfs::attrib::GetAt_c07c8040);
NFS_BIND_CODE(0x00402f90, nfs::attrib::Attrib_Gen_pursuitlevels_CopFormations);
NFS_DIAGNOSTIC_CODE(0x00402f90, nfs::attrib::Attrib_Gen_pursuitlevels_CopFormations);
NFS_BIND_CODE(0x00403240, nfs::attrib::Attrib_Gen_pursuitlevels_ScaleEscalationPerBucket);
NFS_DIAGNOSTIC_CODE(0x00403240, nfs::attrib::Attrib_Gen_pursuitlevels_ScaleEscalationPerBucket);
NFS_BIND_CODE(0x00403450, nfs::attrib::GetAt_d4b0cc11);
NFS_DIAGNOSTIC_CODE(0x00403450, nfs::attrib::GetAt_d4b0cc11);
NFS_BIND_CODE(0x00403470, nfs::attrib::GetAt_2283ecaf);
NFS_DIAGNOSTIC_CODE(0x00403470, nfs::attrib::GetAt_2283ecaf);
NFS_BIND_CODE(0x00403490, nfs::attrib::GetAt_e5332008);
NFS_DIAGNOSTIC_CODE(0x00403490, nfs::attrib::GetAt_e5332008);
NFS_BIND_CODE(0x004034b0, nfs::attrib::GetAt_f3918f68);
NFS_DIAGNOSTIC_CODE(0x004034b0, nfs::attrib::GetAt_f3918f68);
NFS_BIND_CODE(0x00403560, nfs::attrib::GetAt_3c6dbcb3);
NFS_DIAGNOSTIC_CODE(0x00403560, nfs::attrib::GetAt_3c6dbcb3);
NFS_BIND_CODE(0x004035e0, nfs::attrib::Attrib_Gen_pursuitsupport_HeavySupportOptions);
NFS_DIAGNOSTIC_CODE(0x004035e0, nfs::attrib::Attrib_Gen_pursuitsupport_HeavySupportOptions);
NFS_BIND_CODE(0x00403660, nfs::attrib::Attrib_Gen_pursuitsupport_LeaderSupportOptions);
NFS_DIAGNOSTIC_CODE(0x00403660, nfs::attrib::Attrib_Gen_pursuitsupport_LeaderSupportOptions);
NFS_BIND_CODE(0x00403b50, nfs::attrib::Attrib_Gen_trafficpattern_Vehicles);
NFS_DIAGNOSTIC_CODE(0x00403b50, nfs::attrib::Attrib_Gen_trafficpattern_Vehicles);
NFS_BIND_CODE(0x00403cc0, nfs::attrib::GetAt_afa210f0);
NFS_DIAGNOSTIC_CODE(0x00403cc0, nfs::attrib::GetAt_afa210f0);
NFS_BIND_CODE(0x00403cf0, nfs::attrib::GetAt_b1669f64);
NFS_DIAGNOSTIC_CODE(0x00403cf0, nfs::attrib::GetAt_b1669f64);
NFS_BIND_CODE(0x00403d30, nfs::attrib::GetAt_bd38d1ca);
NFS_DIAGNOSTIC_CODE(0x00403d30, nfs::attrib::GetAt_bd38d1ca);
NFS_BIND_CODE(0x005d9580, nfs::attrib::GetAt_f380286b);
NFS_DIAGNOSTIC_CODE(0x005d9580, nfs::attrib::GetAt_f380286b);
NFS_BIND_CODE(0x005d9680, nfs::attrib::GetAt_baf89280);
NFS_DIAGNOSTIC_CODE(0x005d9680, nfs::attrib::GetAt_baf89280);
NFS_BIND_CODE(0x005d9ec0, nfs::attrib::GetAt_b671abb6);
NFS_DIAGNOSTIC_CODE(0x005d9ec0, nfs::attrib::GetAt_b671abb6);
NFS_BIND_CODE(0x005da500, nfs::attrib::GetAt_7b6d296e);
NFS_DIAGNOSTIC_CODE(0x005da500, nfs::attrib::GetAt_7b6d296e);
