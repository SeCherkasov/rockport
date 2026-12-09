#include "game/time/published_clock_ticks.h"
#include "game/audio/speech/speech_sample_load_request.h"

#include "game/audio/speech/speech_speechsampledata.h"
#include "game/file/async/queued_file_service.h"
#include "game/memory/runtime_memory.h"
#include "core/hook.h"
#include "core/original_data/shared/objects.h"

namespace nfs::audio {
namespace {

using SourceName = const char* NFS_THISCALL(void* source);

}  // namespace

void SpeechSampleLoadRequest::Queue(Speech_SpeechSampleData* heldSample,
    void* heldSource, unsigned offset, volatile unsigned& offsetHome) {
    auto* const sampleFields = static_cast<volatile Speech_SpeechSampleData*>(heldSample);
    sampleFields->field_28 = offset;
    auto* const request = static_cast<SpeechSampleLoadRequest*>(
        memory::runtime::Allocate(sizeof(SpeechSampleLoadRequest)));
    request->sample = heldSample;
    request->source = heldSource;

    // These reads precede the caller's public offset-word publication.
    const unsigned heldOffset = sampleFields->field_28;
    auto* const heldTable = *static_cast<void* volatile*>(heldSource);
    const unsigned heldBytes = sampleFields->field_0;
    offsetHome = heldOffset;

    // Resolve the target through the held table after publishing offsetHome.
    auto* const name = *reinterpret_cast<SourceName* volatile*>(
        static_cast<unsigned char*>(heldTable) + 0x24);
    const char* const filename = name(heldSource);
    const unsigned lateOffset = offsetHome;
    file::QueuedFileService::Queue(
        reinterpret_cast<unsigned char*>(heldSample) + 0x40, filename,
        lateOffset, heldBytes, reinterpret_cast<unsigned>(&Retire_7000f0),
        request, nullptr);
}

void SpeechSampleLoadRequest::Complete() {
    // Each write can alias the request's sample slot, so reload it each time.
    auto* current = static_cast<volatile Speech_SpeechSampleData*>(sample);
    current->field_4 = 1;
    current = static_cast<volatile Speech_SpeechSampleData*>(sample);
    const unsigned previous = current->field_8;
    current->field_8 = previous + 1u;
    current = static_cast<volatile Speech_SpeechSampleData*>(sample);
    const unsigned tick = *reinterpret_cast<volatile unsigned*>(NFS_AT(publishedWorldClockTicks));
    current->field_20 = tick;
    memory::runtime::Release(this);
}

void Retire_7000f0(void* context) {
    static_cast<SpeechSampleLoadRequest*>(context)->Complete();
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x007000f0, nfs::audio::Retire_7000f0);
NFS_DIAGNOSTIC_CODE(0x007000f0, nfs::audio::Retire_7000f0);
