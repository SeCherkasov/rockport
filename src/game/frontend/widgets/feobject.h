#pragma once

#include <cstddef>
#include "core/original.h"

namespace nfs::frontend {

// The observed FEObject prefix is 0x5c bytes. Derived widget storage is external.
struct __attribute__((may_alias)) FEObject {
    union {
        unsigned field_0;
        unsigned table;
    };
    unsigned field_4;
    unsigned field_8;
    union {
        unsigned field_c;
        unsigned serial;
    };
    unsigned field_10;
    union {
        unsigned field_14;
        unsigned name;
    };
    union {
        unsigned field_18;
        unsigned kind;
    };
    union {
        unsigned field_1c;
        unsigned flags;
    };
    unsigned short field_20;
    unsigned short field_22;
    unsigned field_24;
    unsigned field_28;
    union {
        unsigned field_2c;
        unsigned trackData;
    };
    union {
        unsigned field_30;
        unsigned trackBytes;
    };
    unsigned field_34;
    union {
        unsigned field_38;
        unsigned responseCount;
    };
    union {
        unsigned field_3c;
        unsigned responseHead;
    };
    union {
        unsigned field_40;
        unsigned responseTail;
    };
    unsigned field_44;
    union {
        unsigned field_48;
        unsigned scriptCount;
    };
    union {
        void* field_4c;
        void* scripts;
    };
    union {
        unsigned field_50;
        unsigned scriptTail;
    };
    union {
        void* field_54;
        void* currentScript;
    };
    unsigned field_58;

    __attribute__((noipa, force_align_arg_pointer, optimize("no-optimize-sibling-calls")))
    FEObject* Initialize();
    __attribute__((noipa, force_align_arg_pointer, optimize("no-optimize-sibling-calls")))
    void CopyInitialize(const void* source, unsigned fieldwise);
    __attribute__((noipa, force_align_arg_pointer, optimize("no-optimize-sibling-calls")))
    void Destroy();
    FEObject* Clone(unsigned fieldwise);
    FEObject* Delete(unsigned flags);

    static FEObject* NFS_THISCALL
        __attribute__((noipa, force_align_arg_pointer, optimize("no-optimize-sibling-calls")))
        InitializeStorage(FEObject* object);
    static void NFS_THISCALL
        __attribute__((noipa, force_align_arg_pointer, optimize("no-optimize-sibling-calls")))
        DestroyStorage(FEObject* object);
    static FEObject* NFS_THISCALL
        __attribute__((noipa, force_align_arg_pointer, optimize("no-optimize-sibling-calls")))
        CopyInitializeStorage(FEObject* object, const void* source, unsigned fieldwise);
    static FEObject* NFS_THISCALL
        __attribute__((noipa, force_align_arg_pointer, optimize("no-optimize-sibling-calls")))
        CloneStorage(FEObject* object, unsigned fieldwise);
    static FEObject* NFS_THISCALL
        __attribute__((noipa, force_align_arg_pointer, optimize("no-optimize-sibling-calls")))
        DeleteStorage(FEObject* object, unsigned flags);

    __attribute__((noipa, force_align_arg_pointer, optimize("no-optimize-sibling-calls")))
    void* FindScript(const void* key) const;
    __attribute__((noipa, force_align_arg_pointer, optimize("no-optimize-sibling-calls")))
    void* MakeScriptCurrent(void* script, char force);
    __attribute__((noipa, force_align_arg_pointer, optimize("no-optimize-sibling-calls")))
    void* SetScript(unsigned hash, unsigned char force);
    __attribute__((noipa, force_align_arg_pointer, optimize("no-optimize-sibling-calls")))
    unsigned SetCurrentScript(void* script);
    // Missing objects and scripts leave the current script unchanged.
    static void SelectScriptByHash(FEObject* object, unsigned hash, unsigned char resetTime);
    // Null objects are ignored. Showing a tree leaves protected branches unchanged.
    static void HideTree(FEObject* object);
    static void ShowTree(FEObject* object);
    __attribute__((noipa, optimize("no-optimize-sibling-calls")))
    unsigned ApplyCurrentTrackOffsets();
    unsigned InitializePackageScriptState();

    __attribute__((noipa, force_align_arg_pointer, optimize("no-optimize-sibling-calls")))
    void* WriteVector3(unsigned kind, const float* value, unsigned char additive);
    __attribute__((noipa, force_align_arg_pointer, optimize("no-optimize-sibling-calls")))
    void* WriteVector2(unsigned kind, const float* value, unsigned char additive);
    __attribute__((noipa, force_align_arg_pointer, optimize("no-optimize-sibling-calls")))
    void* WriteWord4(unsigned kind, const int* value, unsigned char additive);
    template <unsigned Store, unsigned Kind>
    __attribute__((noipa, force_align_arg_pointer, optimize("no-optimize-sibling-calls")))
    void PublishVector3(const float* value, unsigned char additive);
    __attribute__((noipa, force_align_arg_pointer, optimize("no-optimize-sibling-calls")))
    void PublishQuaternion(const float* value, unsigned char compose);
    __attribute__((noipa, force_align_arg_pointer, optimize("no-optimize-sibling-calls")))
    void SetColor(const int* color, unsigned char additive);
    // Active color publication; the physical entry preserves incidental EAX.
    __attribute__((noipa, force_align_arg_pointer, optimize("no-optimize-sibling-calls")))
    void* WriteColor(const int* color, unsigned char additive);

    // Native script/track entries retain their writable incoming argument cells.
    static void* NFS_THISCALL
        __attribute__((noipa, force_align_arg_pointer, optimize("no-optimize-sibling-calls")))
        FindScriptStorage(FEObject*, const void*);
    static void* NFS_THISCALL
        __attribute__((noipa, force_align_arg_pointer, optimize("no-optimize-sibling-calls")))
        MakeScriptCurrentStorage(FEObject*, void*, char);
    static void* NFS_THISCALL
        __attribute__((noipa, force_align_arg_pointer, optimize("no-optimize-sibling-calls")))
        SetScriptStorage(FEObject*, unsigned, unsigned);
    static unsigned NFS_THISCALL
        __attribute__((noipa, force_align_arg_pointer, optimize("no-optimize-sibling-calls")))
        SetCurrentScriptStorage(FEObject*, void*);
    static unsigned NFS_THISCALL
        __attribute__((noipa, force_align_arg_pointer, optimize("no-optimize-sibling-calls")))
        ApplyCurrentTrackOffsetsStorage(FEObject*);
    static void* NFS_THISCALL
        __attribute__((noipa, force_align_arg_pointer, optimize("no-optimize-sibling-calls")))
        WriteVector3Storage(FEObject*, unsigned, const float*, unsigned);
    static void* NFS_THISCALL
        __attribute__((noipa, force_align_arg_pointer, optimize("no-optimize-sibling-calls")))
        WriteVector2Storage(FEObject*, unsigned, const float*, unsigned);
    static void* NFS_THISCALL
        __attribute__((noipa, force_align_arg_pointer, optimize("no-optimize-sibling-calls")))
        WriteWord4Storage(FEObject*, unsigned, const int*, unsigned);
    template <unsigned Store, unsigned Kind>
    static unsigned NFS_THISCALL __attribute__((naked, noipa))
        PublishVector3Storage(FEObject*, const float*, unsigned);
    static unsigned NFS_THISCALL __attribute__((naked, noipa))
        PublishQuaternionStorage(FEObject*, const float*, unsigned);
    static void* NFS_THISCALL __attribute__((naked, noipa))
        SetColorStorage(FEObject*, const int*, unsigned);

    // Surface-relative geometry. These cdecl fronts retain the original
    // writable argument cells; unsigned pair results are opaque raw EAX.
    static long double __attribute__((naked, noipa)) SurfaceWidthRatio(FEObject*);
    static long double __attribute__((naked, noipa)) SurfaceHeightRatio(FEObject*);
    static unsigned __attribute__((naked, noipa)) ReadSurfaceExtent(
        FEObject*, float* across, float* down);
    static unsigned __attribute__((naked, noipa)) ReadSurfaceScale(
        FEObject*, float* across, float* down);
    static unsigned __attribute__((naked, noipa)) WriteSurfaceExtent(
        FEObject*, unsigned acrossWord, unsigned downWord);
    static unsigned __attribute__((naked, noipa)) WriteSurfaceScale(
        FEObject*, unsigned acrossWord, unsigned downWord);

    // Cdecl color-transfer fronts borrow the original argument cells. Setter
    // replies preserve opaque native EAX; ordinary callers may discard it.
    static unsigned __attribute__((naked, noipa)) PublishColorFloats(
        FEObject*, const float*);
    static unsigned __attribute__((naked, noipa)) PublishPackedColor(
        FEObject*, unsigned);
    static unsigned __attribute__((naked, noipa)) PublishColorChannels(
        FEObject*, const int*);
    static void* __attribute__((naked, noipa)) CopyColorChannels(
        void* destination, FEObject* source);

private:
    typedef unsigned NativeWord __attribute__((may_alias));
    __attribute__((noipa)) void* FindScriptBorrowed(const void* const volatile*) const;
    __attribute__((noipa)) void* SetScriptBorrowed(
        const volatile unsigned*, const volatile unsigned char*);
    __attribute__((noipa)) void* WriteVector3Borrowed(
        const volatile unsigned*, volatile NativeWord*, const volatile unsigned char*);
    __attribute__((noipa)) void* WriteVector2Borrowed(
        const volatile unsigned*, const volatile NativeWord*, const volatile unsigned char*);
    __attribute__((noipa)) void* WriteWord4Borrowed(
        const volatile unsigned*, volatile NativeWord*, const volatile unsigned char*);
    __attribute__((noipa)) unsigned PublishQuaternionBorrowed(
        const float*, const volatile unsigned char*);
    template <unsigned Store, unsigned Kind>
    __attribute__((noipa)) unsigned PublishVector3Values(const float*, unsigned);
    __attribute__((noipa)) void* SetColorValues(const int*, unsigned);
    template <unsigned Store, unsigned Kind>
    static unsigned NFS_THISCALL
        __attribute__((noipa, force_align_arg_pointer, optimize("no-optimize-sibling-calls")))
        PublishVector3Active(FEObject*, const float*, unsigned);
    static unsigned NFS_THISCALL
        __attribute__((noipa, force_align_arg_pointer, optimize("no-optimize-sibling-calls")))
        PublishQuaternionActive(FEObject*, const float*, unsigned);
    static void* NFS_THISCALL
        __attribute__((noipa, force_align_arg_pointer, optimize("no-optimize-sibling-calls")))
        SetColorActive(FEObject*, const int*, unsigned);
    __attribute__((noipa)) void CopyInitializeBorrowed(
        const void* volatile* source, const volatile unsigned* fieldwise);
    __attribute__((noipa)) FEObject* CloneBorrowed(const volatile unsigned* fieldwise);
    __attribute__((noipa)) FEObject* DeleteBorrowed(const volatile unsigned char* flags);
    static unsigned __attribute__((noipa, force_align_arg_pointer))
        PublishColorFloatsFromCells(volatile unsigned*, unsigned initialReply);
    static unsigned __attribute__((noipa, force_align_arg_pointer))
        PublishPackedColorFromCells(volatile unsigned*, unsigned initialReply);
    static unsigned __attribute__((noipa, force_align_arg_pointer))
        PublishColorChannelsFromCells(volatile unsigned*, unsigned initialReply);
    static void* __attribute__((noipa, force_align_arg_pointer))
        CopyColorChannelsFromCells(volatile unsigned*);
    static long double __attribute__((noipa, force_align_arg_pointer))
        SurfaceRatioFromCells(volatile unsigned*, unsigned axis);
    static unsigned __attribute__((noipa, force_align_arg_pointer))
        ReadSurfacePairFromCells(volatile unsigned*, unsigned factor,
                                 unsigned initialReply);
    static unsigned __attribute__((noipa, force_align_arg_pointer))
        WriteSurfacePairFromCells(volatile unsigned*, unsigned factor,
                                  unsigned initialReply);
};
static_assert(sizeof(FEObject) == 0x5c);
static_assert(offsetof(FEObject, field_0) == 0x0);
static_assert(offsetof(FEObject, field_4) == 0x4);
static_assert(offsetof(FEObject, field_8) == 0x8);
static_assert(offsetof(FEObject, field_c) == 0xc);
static_assert(offsetof(FEObject, field_10) == 0x10);
static_assert(offsetof(FEObject, field_14) == 0x14);
static_assert(offsetof(FEObject, field_18) == 0x18);
static_assert(offsetof(FEObject, field_1c) == 0x1c);
static_assert(offsetof(FEObject, field_20) == 0x20);
static_assert(offsetof(FEObject, field_22) == 0x22);
static_assert(offsetof(FEObject, field_24) == 0x24);
static_assert(offsetof(FEObject, field_28) == 0x28);
static_assert(offsetof(FEObject, field_2c) == 0x2c);
static_assert(offsetof(FEObject, field_30) == 0x30);
static_assert(offsetof(FEObject, field_34) == 0x34);
static_assert(offsetof(FEObject, field_38) == 0x38);
static_assert(offsetof(FEObject, field_3c) == 0x3c);
static_assert(offsetof(FEObject, field_40) == 0x40);
static_assert(offsetof(FEObject, field_44) == 0x44);
static_assert(offsetof(FEObject, field_48) == 0x48);
static_assert(offsetof(FEObject, field_4c) == 0x4c);
static_assert(offsetof(FEObject, field_50) == 0x50);
static_assert(offsetof(FEObject, field_54) == 0x54);
static_assert(offsetof(FEObject, field_58) == 0x58);

}  // namespace nfs::frontend
