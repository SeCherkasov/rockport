#include "game/audio/mixer/nfsmixmaster.h"
#include "game/audio/state/audio_resource_names.h"
#include "game/audio/legacy/audiomem.h"
#include "game/memory/runtime_memory.h"
#include "core/hook.h"
#include "game/file/bfile_system.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::audio {
namespace {
constexpr unsigned kMainMapBytes = 0x1e0;
constexpr unsigned kMainMap = 0x28;
constexpr unsigned kOwnedMix = 0x20;
constexpr unsigned kCursor = 0x04;
constexpr unsigned kReady = 0x34;
constexpr unsigned kStateStorage = 0x5c;
constexpr unsigned kStateCount = 0x64;
constexpr unsigned kTargetGain = 0x1dc;
constexpr unsigned kCurrentGain = 0x1d8;
constexpr unsigned kUnityBits = 0x3f800000;

template <class T, class P>
volatile T& Field(P* base, unsigned offset = 0) {
    return *reinterpret_cast<volatile T*>(reinterpret_cast<unsigned>(base) + offset);
}

class MainMapCreation {
public:
    MainMapCreation(NFSMixMaster* owner, volatile unsigned* incoming)
        : owner_(owner), incoming_(incoming) {}

    void AllocateState() {
        Field<unsigned char>(owner_, kReady) = 0;
        void* const node = ::nfs::memory::runtime::Allocate(kMainMapBytes);
        if (node != nullptr) {
            Field<unsigned>(node) = NFS_AT(rdata_00898B98, 0x4);
            Field<unsigned>(node, kStateStorage) = 0;
            Field<unsigned>(node, kStateCount) = 0;
            Field<unsigned>(node, kTargetGain) = kUnityBits;
            Field<unsigned>(node, kCurrentGain) = kUnityBits;
        }
        Field<void*>(owner_, kMainMap) = node;
    }

    void OpenSelectedMix() {
        // Allocation and node publication precede this genuine incoming-cell
        // read. The allocator may have changed the original caller's slot.
        const unsigned slot = incoming_[0];
        const unsigned keyAddress = NFS_AT(data_008F0394) + slot * 4u;
        path_ = *reinterpret_cast<const char* volatile*>(keyAddress);
        bytes_ = file::GetSize(path_);
        mix_ = Alloc(static_cast<unsigned>(bytes_),
            ::nfs::audio::resource_names::MainMixMap(), 0);
        Field<void*>(owner_, kOwnedMix) = mix_;
        Field<unsigned>(owner_, kCursor) = 0;
    }

    void BindSelectedStream() {
        auto* const stream = file::BFileSystem::Open(path_, 1, 1);
        if (stream == nullptr) return;
        file::Read(stream, mix_, bytes_);
        file::Close(stream);
    }

private:
    NFSMixMaster* owner_;
    volatile unsigned* incoming_;
    const char* path_ = nullptr;
    int bytes_ = 0;
    void* mix_ = nullptr;
};
}  // namespace

__attribute__((noipa, force_align_arg_pointer))
void NFSMixMaster::CreateMainMapIncoming(NFSMixMaster* self, volatile unsigned* incoming) {
    MainMapCreation creation(self, incoming);
    creation.AllocateState();
    creation.OpenSelectedMix();
    creation.BindSelectedStream();
}

__attribute__((naked, noipa))
void NFS_THISCALL NFSMixMaster::CreateMainMap(NFSMixMaster*, int) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %c0\n\t"
        "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
        : : "i"(&NFSMixMaster::CreateMainMapIncoming) : "memory");
}
}  // namespace nfs::audio

NFS_BIND_CODE(0x004f1ec0, nfs::audio::NFSMixMaster::CreateMainMap);
NFS_DIAGNOSTIC_CODE(0x004f1ec0, nfs::audio::NFSMixMaster::CreateMainMap);
