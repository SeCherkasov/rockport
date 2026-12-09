#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

namespace {

template <class T>
inline T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
inline const T& At(const void* base, unsigned offset) {
    return *reinterpret_cast<const T*>(static_cast<const unsigned char*>(base) +
                                       offset);
}

}  // namespace

namespace nfs::audio {

// 0x004D96B0 -- the first node of the chain at +0x10 whose word at +0x1C is
// the key. The chain is walked through +0x4 and ends at zero.
void* NFS_THISCALL FindNodeByKey_4d96b0(void* self, void* key) {
    void* node = At<void*>(self, 0x10u);
    while (node != nullptr) {
        if (At<void*>(node, 0x1cu) == key) {
            return node;
        }
        node = At<void*>(node, 0x04u);
    }
    return nullptr;
}



}  // namespace nfs::audio

NFS_BIND_CODE(0x004d96b0, nfs::audio::FindNodeByKey_4d96b0);
NFS_DIAGNOSTIC_CODE(0x004d96b0, nfs::audio::FindNodeByKey_4d96b0);
