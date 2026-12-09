#include "game/audio/speech/speech_event_list.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// CdeclFindByField8, zSpeech.obj.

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

// 0x00709c80: genuine search, global head at 0x9933e8, field+8 equality.
bool CdeclFindByField8(unsigned key) {
    void* self = *reinterpret_cast<void**>(NFS_ADDR(::nfs::audio::SharedSpeechEvents().events.head));
    void* node = At<void*>(self, 0);
    while (node != self) {
        if (At<unsigned>(node, 8) == key) return true;
        node = At<void*>(node, 0);
    }
    return false;
}

}  // namespace nfs::sweep03

NFS_BIND_CODE(0x00709c80, nfs::sweep03::CdeclFindByField8);
NFS_DIAGNOSTIC_CODE(0x00709c80, nfs::sweep03::CdeclFindByField8);
