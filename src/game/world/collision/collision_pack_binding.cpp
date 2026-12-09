#include "game/containers/packed_group_relocation.h"
#include "game/world/collision/wcollisionpack.h"

#include "core/hook.h"
#include "game/attrib/collections/ugroup.h"

namespace nfs::world {
namespace {

using Word = unsigned __attribute__((may_alias));

volatile Word& Cell(void* owner, unsigned offset) {
    return *reinterpret_cast<volatile Word*>(
        static_cast<unsigned char*>(owner) + offset);
}

unsigned Address(const void* pointer) {
    return reinterpret_cast<unsigned>(pointer);
}

unsigned char Flags(void* group) {
    return *reinterpret_cast<volatile unsigned char*>(
        static_cast<unsigned char*>(group) + 8);
}

// Native exposes two adjacent private homes: data first, then the group word.
struct RelocationPacket {
    void* data;
    unsigned word;
};
static_assert(sizeof(RelocationPacket) == 8);
static_assert(offsetof(RelocationPacket, word) == 4);

}  // namespace

struct WCollisionPack::LoadedGroupBinding {
    void* const owner;

    void* CurrentHeader() const {
        return reinterpret_cast<void*>(Cell(owner, 0x14));
    }

    void SampleLoadedFlag() const {
        // The native unloaded arm calls the accepted empty Nothing_45D760.
        // Keep its flag sample and the following fresh header read, without
        // introducing an observable action for that empty call.
        const unsigned char loaded = Flags(CurrentHeader());
        (void)loaded;
    }

    void* PrepareContents(void* header) const {
        Cell(owner, 0) = Cell(header, 4);
        RelocationPacket packet;
        packet.data = reinterpret_cast<void*>(Address(header) + 0x10u);
        packet.word = Cell(header, 0);

        int relocation = 0;
        if ((Flags(header) & 1u) != 0) {
            relocation = static_cast<int>(Address(header) - Cell(header, 12));
        }
        // Sample the base again for the relocation decision. The private
        // packet addresses remain distinct and visible to the accepted call.
        if (Address(header) != Cell(header, 12)) {
            return containers::PackedGroupRelocation::Apply(
                1u, &packet.word, &packet.data, static_cast<unsigned>(relocation));
        }
        return packet.data;
    }

    void ResolveContents(void* contents) const {
        void* const articles =
            static_cast<attrib::UGroup*>(contents)->LocateFirst(0x41727469u);
        WCollisionPack::ResolveSections(owner, articles, 0);
    }

    void PublishLoadedBase() const {
        void* const header = CurrentHeader();
        Cell(header, 12) = Address(header);
        // The store can overlap owner+14. Fetch its new reached header only
        // after publishing the base, then preserve the full-word flag RMW.
        void* const reached = CurrentHeader();
        Cell(reached, 8) |= 1u;
    }
};

__attribute__((noipa, force_align_arg_pointer)) void NFS_THISCALL
WCollisionPack::BindLoadedGroup(void* owner, int) {
    // Native retains ECX; the physical incoming word is never read, RET4.
    asm volatile("" : "+r"(owner) : : "memory");
    LoadedGroupBinding binding{owner};
    binding.SampleLoadedFlag();
    void* const header = binding.CurrentHeader();
    void* const contents = binding.PrepareContents(header);
    binding.ResolveContents(contents);
    binding.PublishLoadedBase();
}

}  // namespace nfs::world

NFS_BIND_CODE(0x0076c780, nfs::world::WCollisionPack::BindLoadedGroup);
NFS_DIAGNOSTIC_CODE(0x0076c780, nfs::world::WCollisionPack::BindLoadedGroup);
