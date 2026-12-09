#include "game/audio/memory/codec_allocator.h"

#include "core/hook.h"
#include "core/original.h"
#include "game/audio/original_data/objects.h"

namespace nfs::audio {
namespace {

CodecAllocator::AllocateCallback* volatile& AllocationCallbackCell() {
    return *reinterpret_cast<CodecAllocator::AllocateCallback* volatile*>(
        NFS_AT(bss_009C253C));
}

CodecAllocator::ReleaseCallback* volatile& ReleaseCallbackCell() {
    return *reinterpret_cast<CodecAllocator::ReleaseCallback* volatile*>(
        NFS_AT(bss_009C2544));
}

}  // namespace

CodecAllocator::AllocateCallback* CodecAllocator::SetAllocateCallback(AllocateCallback* callback) {
    AllocationCallbackCell() = callback;
    return callback;
}

CodecAllocator::ReleaseCallback* CodecAllocator::SetReleaseCallback(ReleaseCallback* callback) {
    // The native provider takes the address as one raw stack word.
    ReleaseCallbackCell() = callback;
    return callback;
}

// The codec has two call sites for each shared callback cell.
template <unsigned Door>
void* CodecAlloc(unsigned size) {
    return AllocationCallbackCell()(__builtin_bit_cast(int, size));
}

template <unsigned Door>
void* CodecFree(void* block) {
    return ReleaseCallbackCell()(reinterpret_cast<unsigned>(block));
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x00827ac3, nfs::audio::CodecAlloc<0x00827ac3u>);
NFS_DIAGNOSTIC_CODE(0x00827ac3, nfs::audio::CodecAlloc<0x00827ac3u>);
NFS_BIND_CODE(0x00827ac9, nfs::audio::CodecFree<0x00827ac9u>);
NFS_DIAGNOSTIC_CODE(0x00827ac9, nfs::audio::CodecFree<0x00827ac9u>);
NFS_BIND_CODE(0x00828af7, nfs::audio::CodecAlloc<0x00828af7u>);
NFS_DIAGNOSTIC_CODE(0x00828af7, nfs::audio::CodecAlloc<0x00828af7u>);
NFS_BIND_CODE(0x00828afd, nfs::audio::CodecFree<0x00828afdu>);
NFS_DIAGNOSTIC_CODE(0x00828afd, nfs::audio::CodecFree<0x00828afdu>);
NFS_BIND_CODE(0x00825b08, nfs::audio::CodecAllocator::SetAllocateCallback);
NFS_DIAGNOSTIC_CODE(0x00825b08, nfs::audio::CodecAllocator::SetAllocateCallback);
NFS_BIND_CODE(0x00825b12, nfs::audio::CodecAllocator::SetReleaseCallback);
NFS_DIAGNOSTIC_CODE(0x00825b12, nfs::audio::CodecAllocator::SetReleaseCallback);
