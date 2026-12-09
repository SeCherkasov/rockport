#include "game/audio/speech/speech_module.h"

#include "core/hook.h"
#include "game/audio/legacy/audiomem.h"

namespace nfs::audio {
namespace {

unsigned FreePendingRequest(void* request) {
    AudioPool* pool = kPool;
    unsigned reply;
    // Keep AudioFree's proven void signature and boundary while transporting
    // its complete physical EAX, as the native cancellation entry does.
    asm volatile("push %%edx\n\t.cfi_adjust_cfa_offset 4\n\tcall %c[target]\n\t"
                 ".cfi_adjust_cfa_offset -4"
        : "=a"(reply), "+c"(pool), "+d"(request)
        : [target] "i"(&AudioFree)
        : "cc", "memory", "st", "st(1)", "st(2)", "st(3)",
          "st(4)", "st(5)", "st(6)", "st(7)");
    return reply;
}

}  // namespace

unsigned SpeechModule::CancelPendingRequest() {
    auto& storage = *static_cast<volatile SpeechModule*>(this);
    void* const request = storage.field_7c;
    if (request == nullptr) {
        return 0;
    }
    // 6ffde0 clears precisely the word before FreeMemory; the pending pointer
    // remains published during the call, then is cleared even if replaced.
    storage.field_8c = 0;
    const unsigned reply = FreePendingRequest(request);
    storage.field_7c = nullptr;
    return reply;
}

unsigned NFS_THISCALL SpeechModule::CancelPendingRequestEntry(SpeechModule* self) {
    return self->CancelPendingRequest();
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x006ffdd0, nfs::audio::SpeechModule::CancelPendingRequestEntry);
NFS_DIAGNOSTIC_CODE(0x006ffdd0, nfs::audio::SpeechModule::CancelPendingRequestEntry);
