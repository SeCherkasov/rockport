#include "game/ai/controllers/pid_error.h"

#include "core/hook.h"
#include "core/original.h"
#include "game/memory/legacy/memory.h"

namespace nfs::ai {

void* NFS_THISCALL Construct_403e50(void* self, unsigned capacity,
                                   unsigned derivativeCapacity, unsigned scaleWord) {
    return static_cast<PidError*>(self)->Initialize(capacity, derivativeCapacity, scaleWord);
}

// Keep this physical symbol for the remaining named destruction clients.
void NFS_THISCALL Destroy_403ed0(void* self) {
    static_cast<PidError*>(self)->Destroy();
}

long double NFS_THISCALL Integral_403f40(void* self) {
    return static_cast<PidError*>(self)->Integral();
}

void NFS_THISCALL Record_653e20(void* self, unsigned sampleWord, unsigned stepWord,
                               unsigned char disableDerivative,
                               unsigned char disableIntegral) {
    static_cast<PidError*>(self)->Record(sampleWord, stepWord,
                                        disableDerivative, disableIntegral);
}

PidError* NFS_THISCALL PidError::Delete(PidError* self, unsigned flags) {
    self->Destroy();
    if ((flags & 1) != 0 && self != nullptr) {
        memory::FastMemFree(memory::kFastMem, self, 0x84, nullptr);
    }
    return self;
}

}  // namespace nfs::ai

NFS_BIND_CODE(0x00403e50, nfs::ai::Construct_403e50);
NFS_DIAGNOSTIC_CODE(0x00403e50, nfs::ai::Construct_403e50);
NFS_BIND_CODE(0x00403ed0, nfs::ai::Destroy_403ed0);
NFS_DIAGNOSTIC_CODE(0x00403ed0, nfs::ai::Destroy_403ed0);
NFS_BIND_CODE(0x00403f40, nfs::ai::Integral_403f40);
NFS_DIAGNOSTIC_CODE(0x00403f40, nfs::ai::Integral_403f40);
NFS_BIND_CODE(0x00653e20, nfs::ai::Record_653e20);
NFS_DIAGNOSTIC_CODE(0x00653e20, nfs::ai::Record_653e20);

NFS_BIND_CODE(0x00408e00, nfs::ai::PidError::Delete);
NFS_DIAGNOSTIC_CODE(0x00408e00, nfs::ai::PidError::Delete);
