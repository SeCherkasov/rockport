#include "game/memory/runtime_memory.h"
#include "game/runtime/thread_errors.h"
#include "game/runtime/thread_record.h"
#include "game/thread/thread_entry.h"
#include "platform/threads.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/preserve.h"
#include "core/field.h"
#include "game/thread/original_data/objects.h"

namespace nfs::thread {

// 0x0085D600. The CRT's thread starter -- the file name it reports on a failed
// allocation is "threadex.c" at 0x008C7AF0, and the shape is _beginthreadex's
// down to the argument order.
//
// A null start address is refused before anything is taken: 0x007CB270 answers
// the address of this thread's errno and 22 (EINVAL) is put there.
//
// Otherwise a 0x8C-byte per-thread block is asked for from 0x007C6B60 with the
// file and line the original passes, initialised by 0x007CD0E0, and filled in
// with the start address at +0x4C, its argument at +0x50, and -1 at +0x04.
//
// The sixth argument is a place to put the thread id, and a null one is
// answered with the address of a local -- the original writes that address back
// into its own argument slot, which is legal because the slot is the callee's,
// and is written here as an assignment to the parameter.
//
// Then CreateThread through the import at 0x0089015C, with 0x0085D6E0 as the
// entry rather than the caller's address: the block goes in as the argument and
// that entry is what unpacks it. A non-zero handle is the answer and the block
// stays. A zero one means the block has to go: GetLastError through 0x00890188
// is kept, the block is given back through 0x007C7290, and only then is the
// error handed to 0x007CB1D0 -- the CRT's map from a Windows error to an errno
// -- because that call would otherwise overwrite what the free reports. The
// answer in that case is zero.
//
// The allocation failing takes the same exit, with a zero error, so the block
// that is given back is a null one and nothing is mapped.
unsigned StartThread_85d600(void* attributes, unsigned stackSize, void* start,
                            void* argument, unsigned flags, unsigned* threadId) {
    unsigned lastError = 0;

    if (start == nullptr) {
        ::nfs::runtime::ThreadErrors::Number() = 22;
        return 0;
    }

    auto* const block = static_cast<runtime::ThreadRecord*>(
        memory::runtime::AllocateZeroed(1, sizeof(runtime::ThreadRecord)));

    unsigned handle = 0;
    if (block != nullptr) {
        block->InitializeDefaults();
        ::nfs::StoreWord(block, 0x4c, start);
        ::nfs::StoreWord(block, 0x50, argument);
        ::nfs::StoreWord(block, 0x04, 0xffffffffu);

        unsigned spare = 0;
        if (threadId == nullptr) {
            threadId = &spare;
        }

        handle = ::nfs::platform::CreateThread(attributes, stackSize,
            reinterpret_cast<unsigned>(&RunStartedThread), block, flags, threadId);

        if (handle != 0) {
            return handle;
        }

        lastError = ::nfs::platform::LastSystemError();
    }

    ::nfs::memory::runtime::Release(block);
    if (lastError != 0) {
        ::nfs::runtime::ThreadErrors::RecordSystemError(lastError);
    }
    return 0;
}

}  // namespace nfs::thread

NFS_BIND_CODE(0x0085d600, nfs::thread::StartThread_85d600);
NFS_DIAGNOSTIC_CODE(0x0085d600, nfs::thread::StartThread_85d600);
