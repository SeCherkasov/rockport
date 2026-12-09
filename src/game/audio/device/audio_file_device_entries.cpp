#include "game/audio/device/audio_file_device.h"
#include "core/hook.h"
namespace nfs::audio {
unsigned NFS_THISCALL SetOpen_82b960(void* self,unsigned word) { return static_cast<AudioFileDevice*>(self)->SetOpen(word); }
unsigned NFS_THISCALL SetCompletion_82b970(void* self,unsigned word) { return static_cast<AudioFileDevice*>(self)->SetCompletion(word); }
unsigned NFS_THISCALL SetContext_82b980(void* self,unsigned word) { return static_cast<AudioFileDevice*>(self)->SetContext(word); }
unsigned NFS_THISCALL SetAsynchronous_82bdc0(void* self,unsigned word) { return static_cast<AudioFileDevice*>(self)->SetAsynchronous(word); }
unsigned NFS_THISCALL GetFileAsynchronous_82bdd0(void* self) { return static_cast<AudioFileDevice*>(self)->Asynchronous(); }
void* NFS_THISCALL Construct_82bb90(void* self) { return static_cast<AudioFileDevice*>(self)->Construct(false); }
void* NFS_THISCALL Construct_82bc00(void* self) { return static_cast<AudioFileDevice*>(self)->Construct(true); }
unsigned NFS_THISCALL DestroyFileDevice_82bbd0(void* self) { return static_cast<AudioFileDevice*>(self)->Destroy(); }
unsigned NFS_THISCALL DestroyFileDevice_82bc40(void* self) { return static_cast<AudioFileDevice*>(self)->Destroy(); }
unsigned NFS_STDCALL Offset_82b9c0(int record) { return AudioFileDevice::Offset(static_cast<unsigned>(record)); }
unsigned NFS_STDCALL Forward_82ba30(unsigned name) { return AudioFileDevice::FileSize(name); }
__attribute__((naked,noipa))
int Milliseconds_82b9e0() { asm volatile("jmp %P[body]" : : [body] "i"(&AudioFileDevice::MillisecondsRaw) : "memory"); }
void* Destroy_82bde0Arguments(void* self,volatile unsigned* words) { return static_cast<AudioFileDevice*>(self)->Delete(words); }
__attribute__((naked,noipa))
void* NFS_THISCALL Destroy_82bde0(void*,unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\tpush %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[body]\n\tadd $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
      : : [body] "i"(&Destroy_82bde0Arguments) : "memory");
}
void* DeleteAsyncFileDevice_82be30Arguments(void* self,volatile unsigned* words) { return static_cast<AudioFileDevice*>(self)->Delete(words); }
__attribute__((naked,noipa))
void* NFS_THISCALL DeleteAsyncFileDevice_82be30(void*,unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\tpush %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[body]\n\tadd $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
      : : [body] "i"(&DeleteAsyncFileDevice_82be30Arguments) : "memory");
}
void* Load_82ba50Arguments(volatile unsigned* words) { return AudioFileDevice::Load(words); }
__attribute__((naked,noipa))
void* NFS_STDCALL Load_82ba50(const char*,int*,unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[body]\n\tadd $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret $12"
      : : [body] "i"(&Load_82ba50Arguments) : "memory");
}
unsigned Query_82bac0Arguments(volatile unsigned* words) { return reinterpret_cast<unsigned>(AudioFileDevice::Query(words)); }
__attribute__((naked,noipa))
unsigned NFS_STDCALL Query_82bac0(unsigned,unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[body]\n\tadd $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret $8"
      : : [body] "i"(&Query_82bac0Arguments) : "memory");
}
// The synchronous device completes its read before returning from Load.
int NFS_STDCALL ResolveSynchronousFileRequest(unsigned, unsigned) { return 1; }

int Resolve_82bb20Arguments(volatile unsigned* words) { return AudioFileDevice::Resolve(words); }
__attribute__((naked,noipa))
int NFS_STDCALL Resolve_82bb20(unsigned,unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[body]\n\tadd $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret $8"
      : : [body] "i"(&Resolve_82bb20Arguments) : "memory");
}
void* LoadAsync_82bc70Arguments(void* self,volatile unsigned* words) { return static_cast<AudioFileDevice*>(self)->LoadAsync(words); }
__attribute__((naked,noipa))
void* NFS_THISCALL LoadAsync_82bc70(void*,const char*,unsigned*,int) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\tpush %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[body]\n\tadd $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $12"
      : : [body] "i"(&LoadAsync_82bc70Arguments) : "memory");
}
void Install_82bce0() { AudioFileDevice::Install(false); }
void InstallAsync_82bd50() { AudioFileDevice::Install(true); }
}
NFS_BIND_CODE(0x0082b960,nfs::audio::SetOpen_82b960);
NFS_DIAGNOSTIC_CODE(0x0082b960,nfs::audio::SetOpen_82b960);
NFS_BIND_CODE(0x0082b970,nfs::audio::SetCompletion_82b970);
NFS_DIAGNOSTIC_CODE(0x0082b970,nfs::audio::SetCompletion_82b970);
NFS_BIND_CODE(0x0082b980,nfs::audio::SetContext_82b980);
NFS_DIAGNOSTIC_CODE(0x0082b980,nfs::audio::SetContext_82b980);
NFS_BIND_CODE(0x0082bdc0,nfs::audio::SetAsynchronous_82bdc0);
NFS_DIAGNOSTIC_CODE(0x0082bdc0,nfs::audio::SetAsynchronous_82bdc0);
NFS_BIND_CODE(0x0082bdd0,nfs::audio::GetFileAsynchronous_82bdd0);
NFS_DIAGNOSTIC_CODE(0x0082bdd0,nfs::audio::GetFileAsynchronous_82bdd0);
NFS_BIND_CODE(0x0082bb90,nfs::audio::Construct_82bb90);
NFS_DIAGNOSTIC_CODE(0x0082bb90,nfs::audio::Construct_82bb90);
NFS_BIND_CODE(0x0082bc00,nfs::audio::Construct_82bc00);
NFS_DIAGNOSTIC_CODE(0x0082bc00,nfs::audio::Construct_82bc00);
NFS_BIND_CODE(0x0082bbd0,nfs::audio::DestroyFileDevice_82bbd0);
NFS_DIAGNOSTIC_CODE(0x0082bbd0,nfs::audio::DestroyFileDevice_82bbd0);
NFS_BIND_CODE(0x0082bc40,nfs::audio::DestroyFileDevice_82bc40);
NFS_DIAGNOSTIC_CODE(0x0082bc40,nfs::audio::DestroyFileDevice_82bc40);
NFS_BIND_CODE(0x0082b9c0,nfs::audio::Offset_82b9c0);
NFS_DIAGNOSTIC_CODE(0x0082b9c0,nfs::audio::Offset_82b9c0);
NFS_BIND_CODE(0x0082ba10,nfs::audio::AudioFileDevice::ExistsNative);
NFS_DIAGNOSTIC_CODE(0x0082ba10,nfs::audio::AudioFileDevice::ExistsNative);
NFS_BIND_CODE(0x0082ba30,nfs::audio::Forward_82ba30);
NFS_DIAGNOSTIC_CODE(0x0082ba30,nfs::audio::Forward_82ba30);
NFS_BIND_CODE(0x0082b9e0,nfs::audio::Milliseconds_82b9e0);
NFS_DIAGNOSTIC_CODE(0x0082b9e0,nfs::audio::Milliseconds_82b9e0);
NFS_BIND_CODE(0x0082bde0,nfs::audio::Destroy_82bde0);
NFS_DIAGNOSTIC_CODE(0x0082bde0,nfs::audio::Destroy_82bde0);
NFS_BIND_CODE(0x0082be30,nfs::audio::DeleteAsyncFileDevice_82be30);
NFS_DIAGNOSTIC_CODE(0x0082be30,nfs::audio::DeleteAsyncFileDevice_82be30);
NFS_BIND_CODE(0x0082ba50,nfs::audio::Load_82ba50);
NFS_DIAGNOSTIC_CODE(0x0082ba50,nfs::audio::Load_82ba50);
NFS_BIND_CODE(0x0082bac0,nfs::audio::Query_82bac0);
NFS_DIAGNOSTIC_CODE(0x0082bac0,nfs::audio::Query_82bac0);
NFS_BIND_CODE(0x0082bb20,nfs::audio::Resolve_82bb20);
NFS_DIAGNOSTIC_CODE(0x0082bb20,nfs::audio::Resolve_82bb20);
NFS_BIND_CODE(0x0082bc70,nfs::audio::LoadAsync_82bc70);
NFS_DIAGNOSTIC_CODE(0x0082bc70,nfs::audio::LoadAsync_82bc70);
NFS_BIND_CODE(0x0082bce0,nfs::audio::Install_82bce0);
NFS_DIAGNOSTIC_CODE(0x0082bce0,nfs::audio::Install_82bce0);
NFS_BIND_CODE(0x0082bd50,nfs::audio::InstallAsync_82bd50);
NFS_DIAGNOSTIC_CODE(0x0082bd50,nfs::audio::InstallAsync_82bd50);
NFS_BIND_CODE(0x0082baf0, nfs::audio::ResolveSynchronousFileRequest);
NFS_DIAGNOSTIC_CODE(0x0082baf0, nfs::audio::ResolveSynchronousFileRequest);
