#include "game/audio/speech/speech_event_list.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// GetHeadField8OrDefault, zSpeech.obj.

namespace nfs::sweep03 {

namespace {
template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}
template <class T>
const T& At(const void* base, unsigned offset) {
    return *reinterpret_cast<const T*>(static_cast<const unsigned char*>(base) + offset);
}
}  // namespace

// 0x0070c420
unsigned GetHeadField8OrDefault() {
    unsigned flag = *reinterpret_cast<unsigned*>(NFS_ADDR(::nfs::audio::SharedSpeechEvents().events.size));
    if (flag == 0) {
        return 0x108u;
    }
    void* base = *reinterpret_cast<void**>(NFS_ADDR(::nfs::audio::SharedSpeechEvents().events.head));
    void* first = At<void*>(base, 0);
    return At<unsigned>(first, 8);
}

}  // namespace nfs::sweep03

NFS_BIND_CODE(0x0070c420, nfs::sweep03::GetHeadField8OrDefault);
NFS_DIAGNOSTIC_CODE(0x0070c420, nfs::sweep03::GetHeadField8OrDefault);
