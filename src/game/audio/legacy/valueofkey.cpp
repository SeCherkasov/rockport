#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/attrib/legacy/speech_speechhashidmap.h"

// ValueOfKey, zEAXSound.obj.

namespace nfs::audio {
namespace {

template <class T>
inline T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(reinterpret_cast<char*>(self) + offset);
}

template <class T>
inline const T& At(const void* self, unsigned offset) {
    return *reinterpret_cast<const T*>(reinterpret_cast<const char*>(self) + offset);
}

}  // namespace

// 0x004BA9B0. The value stored against a key in the table of eight-byte pairs
// the object holds at +0x04, its length at +0x0C. A key that is not there
// answers 0x108.
unsigned NFS_THISCALL ValueOfKey(void* self, unsigned key) {
    auto* const obj = static_cast<::nfs::attrib::SpeechHashIDMap*>(self);
    auto* entry = reinterpret_cast<unsigned*>(obj->pairs);
    unsigned* const end = entry + obj->count * 2u;
    if (entry != end) {
        do {
            if (entry[0] == key) {
                return entry[1];
            }
            entry += 2;
        } while (entry != end);
    }
    return 0x108u;
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x004ba9b0, nfs::audio::ValueOfKey);
NFS_DIAGNOSTIC_CODE(0x004ba9b0, nfs::audio::ValueOfKey);
