#pragma once

#include "game/frontend/scripts/fereflist.h"

namespace nfs::frontend {

// Original two-word setter packet; the value pointer is read after lookup.
struct __attribute__((may_alias)) KeyValuePacket {
    volatile int time;
    const void* volatile value;
};
static_assert(sizeof(KeyValuePacket) == 8);

// Native script array stride 0x38; base key at +8, references at +0x28.
struct __attribute__((may_alias)) FEKeyTrack {
    unsigned char field_0;
    unsigned char field_1;
    unsigned char field_2;
    unsigned char field_3;
    unsigned packed;
    unsigned keyTable;
    void* keyNext;
    void* keyPrevious;
    unsigned field_14;
    unsigned field_18;
    unsigned field_1c;
    unsigned field_20;
    unsigned field_24;
    union {
        FERefList references;
        struct {
            unsigned field_28;
            unsigned char field_2c;
            unsigned char unk_2d[3];
            void* field_30;
            void* field_34;
        };
    };

    static unsigned char NFS_THISCALL RetargetScalar(FEKeyTrack* self, int time,
                                                    const unsigned* target);
    static unsigned char NFS_THISCALL RetargetVector3(FEKeyTrack* self, int time,
                                                     const float* target);
    static unsigned char NFS_THISCALL RetargetVector2(FEKeyTrack* self, int time,
                                                     const float* target);
    static unsigned char NFS_THISCALL RetargetWords4(FEKeyTrack* self, int time,
                                                    const unsigned* target);
    static unsigned char NFS_THISCALL RetargetQuaternion(FEKeyTrack* self, int time,
                                                        float* target);
    unsigned char RetargetScalarBorrowed(KeyValuePacket& incoming);
    unsigned char RetargetVector3Borrowed(KeyValuePacket& incoming);
    unsigned char RetargetVector2Borrowed(KeyValuePacket& incoming);
    unsigned char RetargetWords4Borrowed(KeyValuePacket& incoming);
    unsigned char RetargetQuaternionBorrowed(KeyValuePacket& incoming);

    static unsigned NFS_THISCALL StorageSize(FEKeyTrack* self);
    static void NFS_THISCALL InsertKey(FEKeyTrack* self, void* node);
    void InsertKeyBorrowed(void* volatile& incoming);

    static void Sample(FEKeyTrack* self, int time, void* output);
    static void SampleUntilFinished(FEKeyTrack* self, int time, void* output);

    static void* NFS_THISCALL DeleteArrayOrObject(FEKeyTrack* self, unsigned flags)
        __attribute__((force_align_arg_pointer));

    static FEKeyTrack* NFS_THISCALL Initialize(FEKeyTrack* self);
    static void NFS_THISCALL Destroy(FEKeyTrack* self);
    static void NFS_THISCALL Assign(FEKeyTrack* self, const FEKeyTrack* source);
    void AssignBorrowed(const FEKeyTrack* volatile& source);

    static void* NFS_THISCALL LookupKey(FEKeyTrack* self, int time);
    static void* NFS_THISCALL LookupDeltaKey(FEKeyTrack* self, int time);
    static void* NFS_THISCALL FindOrCreateKey(FEKeyTrack* self, int time);
    static unsigned char NFS_THISCALL SetScalar(FEKeyTrack* self, int time,
                                               const unsigned* value);
    static unsigned char NFS_THISCALL SetQuaternion(FEKeyTrack* self, int time,
                                                   const float* value);
    static unsigned char NFS_THISCALL MaterializeKey(FEKeyTrack* self, int time);
    unsigned char SetScalarBorrowed(KeyValuePacket& incoming);
    unsigned char SetQuaternionBorrowed(KeyValuePacket& incoming);
    unsigned char MaterializeKeyBorrowed(volatile int& time);

    static unsigned char NFS_THISCALL SetVector3(FEKeyTrack* self, int time,
                                              const float* value);
    static unsigned char NFS_THISCALL SetVector2(FEKeyTrack* self, int time,
                                              const float* value);
    static unsigned char NFS_THISCALL SetWords4(FEKeyTrack* self, int time,
                                             const unsigned* value);
    void* LookupDeltaKeyBorrowed(volatile int& time);
    void* FindOrCreateKeyBorrowed(volatile int& time);
    unsigned char SetVector3Borrowed(KeyValuePacket& incoming);
    unsigned char SetVector2Borrowed(KeyValuePacket& incoming);
    unsigned char SetWords4Borrowed(KeyValuePacket& incoming);

private:
    unsigned PrepareInverseBasis(unsigned (&inverse)[4]);
    unsigned char FinishRetargeting();
    void* ResolveFirstKey();
    void* SelectWritableKey(int time, unsigned char& added);
    void ClearFinishedFlag();
    void CopyHeader(const FEKeyTrack* source);
    void CopyReferences(const FEKeyTrack* source);
};

static_assert(offsetof(FEKeyTrack, packed) == 4);
static_assert(offsetof(FEKeyTrack, keyTable) == 8);
static_assert(offsetof(FEKeyTrack, field_14) == 0x14);
static_assert(offsetof(FEKeyTrack, field_24) == 0x24);
static_assert(offsetof(FEKeyTrack, references) == 0x28);
static_assert(offsetof(FEKeyTrack, field_2c) == 0x2c);
static_assert(sizeof(FEKeyTrack) == 0x38);

}  // namespace nfs::frontend
