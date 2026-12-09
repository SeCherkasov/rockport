#pragma once
#include "core/original.h"
#include <cstddef>
namespace nfs::audio {
// Timer-driven file services, table8C5FD8 and asynchronous table8C600C.
struct AudioFileDevice {
    unsigned table;
    unsigned openCallback,completionCallback,callbackContext,asynchronous;
    static AudioFileDevice* NFS_THISCALL InitializeBase(AudioFileDevice*);
    static void NFS_THISCALL RestoreRetiredBase(AudioFileDevice*) __attribute__((naked, noipa));
    AudioFileDevice* Construct(bool async);
    unsigned Destroy();
    AudioFileDevice* Delete(volatile unsigned* words);
    unsigned SetOpen(unsigned word);
    unsigned SetCompletion(unsigned word);
    unsigned SetContext(unsigned word);
    unsigned SetAsynchronous(unsigned word);
    unsigned Asynchronous() const;
    static void Install(bool async);
    void* LoadAsync(volatile unsigned* words);
    static void* Load(volatile unsigned* words);
    static void* Query(volatile unsigned* words);
    static int Resolve(volatile unsigned* words);
    static unsigned Offset(unsigned record);
    static unsigned long long NFS_STDCALL ExistsNative(const char* path);
    static unsigned FileSize(unsigned name);
    static unsigned long long MillisecondsRaw();
};
static_assert(sizeof(AudioFileDevice)==0x14);
static_assert(offsetof(AudioFileDevice,asynchronous)==0x10);
void* NFS_THISCALL Construct_82bb90(void*);
void* NFS_THISCALL Construct_82bc00(void*);
void* NFS_THISCALL Destroy_82bde0(void*,unsigned);
void Install_82bce0();
void InstallAsync_82bd50();
void* NFS_STDCALL Load_82ba50(const char*,int*,unsigned);
void* NFS_THISCALL LoadAsync_82bc70(void*,const char*,unsigned*,int);
}
