#include "game/file/cache/bfile_cache.h"
#include "game/memory/runtime_memory.h"
#include "game/script/speedscript.h"

#include <bit>
#include "core/hook.h"
#include "game/file/bfile_system.h"
#include "platform/runtime_cleanup.h"
#include "game/script/original_data/objects.h"

namespace nfs::memory {
void HeapFree(void* block);
}

namespace nfs::script {
namespace {
// 0x465BB0 borrows a 0x268-byte temporary: 0x54-byte commands and 12-byte rows.
template <class T>
inline T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(reinterpret_cast<char*>(self) + offset);
}

template <class T>
inline const T& At(const void* self, unsigned offset) {
    return *reinterpret_cast<const T*>(
        reinterpret_cast<const char*>(self) + offset);
}

// 0x0065F860 File_ReadIntoMemory, 0x004655F0 Heap_Free, 0x00461D00
// SpeedScript::Init, 0x00464A70 SpeedScript::GetPositionName -- all four are
// the database's names. The rest are still numbers.
using HeapFreeFn = void(void* block);

// A script holds two arrays. Commands are 0x54 bytes each and start at +0x04,
// with how many at +0x00; rows are twelve bytes each in a block whose address
// is at +0x15C, with how many at +0x154 and room for how many at +0x158. The
// word at +0x264 is a callback and is set to 0x00461B30 -- two bytes of `int3;
// ret` -- before the script is read.
constexpr unsigned kCommandSize = 0x54u;
constexpr unsigned kRowSize = 0xcu;

// 0x54 bytes, and the original moves them with `rep movsd`. A plain loop here
// is turned into a memcpy call by GCC at -O3, and the original makes
// no call there, so the two cursors go through a barrier.
inline void CopyCommand(unsigned char* to, const unsigned char* from) {
    unsigned* out = reinterpret_cast<unsigned*>(to);
    const unsigned* in = reinterpret_cast<const unsigned*>(from);
    asm("" : "+r"(out), "+r"(in));
    for (int word = 0; word < 21; ++word) {
        *out = *in;
        ++out;
        ++in;
        asm("" : "+r"(out), "+r"(in));
    }
}

int SignedWord(unsigned word) { return std::bit_cast<int>(word); }

void MergeIncludedRows(void* self, unsigned char* script) {
    auto* const included = reinterpret_cast<SpeedScript*>(script);
    int rows = included->field_154;
    if (rows > 0) {
        int index = 0;
        do {
            unsigned char* const row = static_cast<unsigned char*>(
                SpeedScript::AppendZeroedEntry(self));

            const unsigned char* const from =
                reinterpret_cast<const unsigned char*>(
                    At<unsigned>(script, 0x15c)) +
                static_cast<unsigned>(index) * kRowSize;
            At<unsigned>(row, 0x0) = At<unsigned>(from, 0x0);
            At<unsigned>(row, 0x4) = At<unsigned>(from, 0x4);
            At<unsigned>(row, 0x8) = At<unsigned>(from, 0x8);

            At<unsigned char>(row, 0x0) = static_cast<unsigned char>(
                At<unsigned char>(row, 0x0) + At<unsigned char>(self, 0x0));

            rows = included->field_154;
            index = SignedWord(static_cast<unsigned>(index) + 1u);
        } while (index < rows);
    }
}

void AppendIncludedCommands(void* self, unsigned char* script) {
    int commands = At<int>(script, 0x0);
    if (commands > 0) {
        int index = 0;
        do {
            unsigned char* const to =
                reinterpret_cast<unsigned char*>(self) +
                (static_cast<unsigned>(At<int>(self, 0x0)) + static_cast<unsigned>(index)) *
                    kCommandSize +
                0x4u;
            const unsigned char* const from =
                script + 0x4u + static_cast<unsigned>(index) * kCommandSize;
            CopyCommand(to, from);

            commands = At<int>(script, 0x0);
            index = SignedWord(static_cast<unsigned>(index) + 1u);
        } while (index < commands);
    }

    At<int>(self, 0x0) = SignedWord(
        static_cast<unsigned>(At<int>(self, 0x0)) + static_cast<unsigned>(commands));
    At<int>(script, 0x0) = 0;
}

void ReleaseIncludedBuffers(unsigned char* script) {
    int left = At<int>(script, 0x0);
    if (left > 0) {
        int index = 0;
        do {
            ::nfs::memory::runtime::Release(reinterpret_cast<void*>(At<unsigned>(
                script, 0x54u + static_cast<unsigned>(index) * kCommandSize)));
            left = At<int>(script, 0x0);
            index = SignedWord(static_cast<unsigned>(index) + 1u);
        } while (index < left);
    }

    const unsigned block = At<unsigned>(script, 0x15c);
    if (block != 0) {
        ::nfs::memory::runtime::Release(reinterpret_cast<void*>(block));
    }
}

struct IncludeMerge {
    void* owner;
    unsigned char* script;
    bool tooDeep;
    volatile bool completed = false;

    static void Run(void* payload) {
        auto& merge = *static_cast<IncludeMerge*>(payload);
        if (merge.tooDeep) {
            const char* const where = SpeedScript::GetPositionName(merge.owner);
            SpeedScript::LogFormat(merge.owner,
                reinterpret_cast<const char*>(NFS_AT(rdata_00894528)), where);
        } else {
            MergeIncludedRows(merge.owner, merge.script);
            AppendIncludedCommands(merge.owner, merge.script);
        }
        ReleaseIncludedBuffers(merge.script);
        merge.completed = true;
    }

    static void Unwind(void* payload) {
        auto& merge = *static_cast<IncludeMerge*>(payload);
        if (!merge.completed) {
            // State0/action86A090: release this temporary, not the input file.
            SpeedScript::ReleaseBuffers(merge.script);
        }
    }
};
}  // namespace

void NFS_THISCALL SpeedScript::LoadIncluded(void* self, const char* name) {
    alignas(unsigned) unsigned char script[0x268];
    auto* const included = reinterpret_cast<SpeedScript*>(script);
    int size = 0;
    included->field_264 = BreakpointCallbackWord();

    void* const data = file::ReadWhole(name, &size, 0);
    file::BFileCache::EvictUnused();
    SpeedScript::Init(script, name, data, size);
    ::nfs::Named<HeapFreeFn>(&::nfs::memory::HeapFree)(data);

    // Native arms state0 only after Init, file release and the depth sum/CMP.
    const int total = SignedWord(static_cast<unsigned>(At<int>(self, 0x0)) +
                                 static_cast<unsigned>(At<int>(script, 0x0)));
    IncludeMerge merge{self, script, total > 4};
    ::nfs::platform::RunWithRuntimeCleanup(IncludeMerge::Run, IncludeMerge::Unwind, &merge);
}

}  // namespace nfs::script

NFS_BIND_CODE(0x00465bb0, nfs::script::SpeedScript::LoadIncluded);
NFS_DIAGNOSTIC_CODE(0x00465bb0, nfs::script::SpeedScript::LoadIncluded);
