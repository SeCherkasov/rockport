#pragma once
#include "core/original.h"
#include <cstddef>

namespace nfs::audio {
// Proven base prefix of table 8C5E08, shared by the two derived voice owners.
// This prefix is not an allocation-size claim.
struct VoiceDescription {
    unsigned table;
    int handle;
    unsigned unk08;
    unsigned configuration;
    unsigned position,level,enabled,unk1c,changed;
    void* descriptionHeader;
    int format,channel;
    unsigned blockCount,unk34,unk38,complete;
    unsigned length,perChannel,perBlock,offset,channelRemainder,blockRemainder;
    unsigned unk58,unk5c;
    void* channels;
    unsigned unk64,unk68;
    unsigned settings[4];
    unsigned char flags7c;
    unsigned char unk7d[0x7f];
    void* header;
    int savedLevel;

    // Shared native base-prefix operations; no derived inheritance is assumed.
    static VoiceDescription* NFS_THISCALL InitializeBase(void* receiver);
    static void RestoreBaseDispatch(volatile unsigned& dispatch);
    static VoiceDescription* NFS_THISCALL DeleteBase(VoiceDescription*, unsigned flags);
    static unsigned NFS_THISCALL ChannelCount(const void* receiver);
    VoiceDescription* Construct();
    unsigned Destroy();
    VoiceDescription* Delete(volatile unsigned* words);
    void Refresh();
    unsigned Update();
    int Describe(volatile unsigned* words);
    unsigned HeaderLevel() const;
    unsigned HeaderPosition() const;
    int CheckChannel(int requested);
    int CheckGroupLevel(int requested);
    int CheckRate(int requested);
    unsigned SetSettings(const volatile unsigned* source);
    int ResetLevel(volatile unsigned* words);
};
static_assert(offsetof(VoiceDescription,position)==0x10);
static_assert(offsetof(VoiceDescription,unk5c)==0x5c);
static_assert(offsetof(VoiceDescription,channels)==0x60);
static_assert(offsetof(VoiceDescription,descriptionHeader)==0x24);
static_assert(offsetof(VoiceDescription,format)==0x28);
static_assert(offsetof(VoiceDescription,complete)==0x3c);
static_assert(offsetof(VoiceDescription,length)==0x40);
static_assert(offsetof(VoiceDescription,settings)==0x6c);
static_assert(offsetof(VoiceDescription,flags7c)==0x7c);
static_assert(offsetof(VoiceDescription,header)==0xfc);
static_assert(offsetof(VoiceDescription,savedLevel)==0x100);

// Keep accepted derived-owner signatures stable.
void* NFS_THISCALL Construct_82a280(void*);
void NFS_THISCALL Destruct_82a2d0(void*);
void* NFS_THISCALL Destroy_82b8c0(void*,unsigned);
int NFS_THISCALL Describe_82a310(void*,void*);
unsigned NFS_THISCALL Update_82a420(void*);
unsigned NFS_THISCALL LoadWord_82a2f0(void*);
unsigned NFS_THISCALL LoadWord_82a300(void*);
int NFS_THISCALL CheckChannel_82a460(void*,int);
int NFS_THISCALL Check_82a4c0(void*,int);
int NFS_THISCALL CheckSize_82a500(void*,int);
void NFS_THISCALL StoreQuad_82a550(void*,const unsigned*);
int NFS_THISCALL ResetLevel_82a580(void*,int);
}
