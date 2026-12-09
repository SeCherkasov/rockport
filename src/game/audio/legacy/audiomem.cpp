#include "game/audio/legacy/audiomem.h"

#include "core/hook.h"
#include "core/opaque.h"
#include "game/memory/allocation/heap.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::memory {
void bCloseMemoryPool(int index);
}  // namespace nfs::memory



// The audio pool: one of the general heap's sixteen, and the wrapper the whole
// mixer allocates through.
//
// Three things about the wrapper are worth stating before the code, because
// each of them looks like a mistake and none of them is.
//
// The flags word is not masked before it is used as an index. It is -1 until
// the pool exists, and the out-of-memory path passes it straight to
// HeapDumpPool, which indexes the pool table with it. That reads one dword
// below the table; the answer is zero and the dump returns. See HeapDumpPool.
//
// The size comparison is signed. A request of more than 2GB compares as
// negative and takes the fast path, where it is handed to the heap anyway and
// refused there. Nothing in the game asks for that much.
//
// The name argument is never loaded. The wrapper takes it, pushes nothing, and
// the block that comes back carries no label at all — HeapAlloc is the
// two-null form. Every one of the hundred and eighty call sites still pushes a
// string, which is why the seventy-odd distinct labels in .rdata are the best
// description of the mixer's memory that the retail build contains.

namespace nfs::audio {

constinit AudioPool audioPool{};

namespace {

// 0x00465240 and 0x00465280. Registering a range of memory as pool number
// `index`, and taking it back out. The pool object itself is not allocated:
// the sixteen of them are a static array at 0x0090DFF0, a hundred bytes apart,
// and creating one means initialising the array slot and pointing kPools at it.
void HeapPoolCreate(int index, void* block, unsigned size, const char* name) {
    using Fn = void(int, void*, unsigned, const char*);
    ::nfs::CodeAt<Fn>(0x00465240u)(index, block, size, name);
}

void HeapPoolDestroy(int index) {
    ::nfs::Named<void(int)>(&::nfs::memory::bCloseMemoryPool)(index);
}

// The flags the pool itself is carved with: 128-byte alignment, off the top.
constexpr unsigned kPoolBlockFlags = 0x2000;

// The base flags every allocation out of the pool carries: 64-byte alignment.
// The pool index is or-ed into the low nibble on the fast path and left out on
// the slow one — see AudioAlloc.
constexpr unsigned kBlockFlags = 0x1000;

// The pool's name, at 0x00896800 in the image -- the address the original
// pushes at 0x004ABFEE. MemoryPool::Init keeps the pointer itself
// (`mov DWORD PTR [esi],eax` at 0x00464DD7), so the record would otherwise
// hold the address of our .rdata for as long as the pool lives. That today's
// only reader, HeapFindPoolByName, compares text rather than addresses makes
// the difference latent, not absent.
constexpr auto kPoolName = NFS_DATA_LOCATION(rdata_00896800);

inline const char* Literal(unsigned address) {
    return ::nfs::OpaqueAt<const char>(address);
}

}  // namespace

void NFS_THISCALL AudioPoolCreate(AudioPool* self, unsigned already,
                                  unsigned size) {
    if (already != 0) {
        return;
    }
    self->size = size;
    self->block = memory::HeapAlloc(size, kPoolBlockFlags);
    *kPoolFlags = memory::HeapFindFreePool();
    HeapPoolCreate(*kPoolFlags, self->block, self->size, Literal(NFS_LOCATION_ADDRESS(kPoolName)));
}

void NFS_THISCALL AudioPoolDestroy(AudioPool* self) {
    if (self->block == nullptr) {
        return;
    }
    HeapPoolDestroy(*kPoolFlags);
    memory::HeapFree(self->block);
    self->block = nullptr;
    self->size = 0;
}

// The pool is asked first whether it could serve the request at all. If it
// could, the block comes off it — the index in the low nibble is what sends
// the heap there. If it could not, the index is dropped and the request goes
// to whichever pool the heap picks for a bare 0x1000, which in practice is
// pool 0, the main one. So running the audio pool dry does not fail: it spills
// into general memory, quietly.
void* NFS_THISCALL AudioAlloc(AudioPool*, unsigned size, const char*,
                              unsigned from_bottom) {
    const unsigned flags = static_cast<unsigned>(*kPoolFlags);
    const unsigned end =
        (from_bottom & 0xff) != 0 ? memory::kHeapFromBottom : 0u;

    if (static_cast<int>(size) >
        static_cast<int>(memory::HeapLargestFreeBlock(flags))) {
        memory::HeapDumpPool(static_cast<int>(flags), 0, 0x7fffffff);
        return memory::HeapAlloc(size, kBlockFlags | end);
    }
    return memory::HeapAlloc(size, (flags & 0xf) + (kBlockFlags | end));
}

// Eighteen bytes, and the pool it belongs to is not one of them: the block
// header remembers which pool it came from, so the free is the heap's plain
// one. The null test is the original's, and it is why a hundred and eleven
// call sites can free an unallocated field without checking it first.
void NFS_THISCALL AudioFree(AudioPool*, void* block) {
    if (block != nullptr) {
        memory::HeapFree(block);
    }
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x004abfc0, nfs::audio::AudioPoolCreate);
NFS_DIAGNOSTIC_CODE(0x004abfc0, nfs::audio::AudioPoolCreate);
NFS_BIND_CODE(0x004ac010, nfs::audio::AudioPoolDestroy);
NFS_DIAGNOSTIC_CODE(0x004ac010, nfs::audio::AudioPoolDestroy);
NFS_BIND_CODE(0x004ac040, nfs::audio::AudioAlloc);
NFS_DIAGNOSTIC_CODE(0x004ac040, nfs::audio::AudioAlloc);
NFS_BIND_CODE(0x004ac0e0, nfs::audio::AudioFree);
NFS_DIAGNOSTIC_CODE(0x004ac0e0, nfs::audio::AudioFree);

// 0x004D1EE0: `mov ecx,0x912840; jmp AudioFree`. The far end never reads the
// pool — the block header remembers where it came from — so the ecx the thunk
// sets is dead. It is passed on anyway, because passing it on is what the
// original did. Stdcall: the far end's `ret 4` cleans the one argument.
namespace nfs::audio {
void NFS_STDCALL Bind_4d1ee0(void* block) {
    AudioFree(::nfs::audio::kPool, block);
}
}  // namespace nfs::audio

NFS_BIND_CODE(0x004d1ee0, nfs::audio::Bind_4d1ee0);
NFS_DIAGNOSTIC_CODE(0x004d1ee0, nfs::audio::Bind_4d1ee0);
