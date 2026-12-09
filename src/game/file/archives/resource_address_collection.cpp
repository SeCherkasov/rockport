#include "game/file/archives/resource_address_collection.h"
#include "game/file/archives/stream_pack_loader_state.h"

#include "core/opaque.h"
#include "game/file/archives/stream_pack_registry.h"
#include "game/file/legacy/streampack.h"
#include "game/render/geometry/buffer_allocation.h"
#include "core/original_data/shared/objects.h"

namespace nfs::file {
namespace {
template<class T> volatile T& Cell(const void* object, unsigned offset) {
    typedef T Aliased __attribute__((may_alias));
    return *reinterpret_cast<volatile Aliased*>(Opaque(
        static_cast<unsigned char*>(const_cast<void*>(object)) + offset));
}

struct ResourceReferenceView {
    void* reference;
    bool IsResident() const { return Cell<unsigned char>(reference, 0xe) == 2; }
    unsigned Key() const { return Cell<unsigned>(reference, 8); }
};

struct ResidentAddressWindow {
    void* window;
    bool Contains(unsigned address) const {
        const unsigned base = Cell<unsigned>(window, 0x60);
        if (base == 0 || address < base) return false;
        const unsigned bytes = Cell<unsigned>(window, 0x64);
        return address < base + bytes;
    }
};

struct AddressOutput {
    unsigned* output;
    int Append(unsigned address, int index) const {
        // Native indexing and INC operate on wrapping 32-bit words.
        const unsigned target = reinterpret_cast<unsigned>(output) +
                                static_cast<unsigned>(index) * 4u;
        Cell<unsigned>(reinterpret_cast<void*>(target), 0) = address;
        return static_cast<int>(static_cast<unsigned>(index) + 1u);
    }
};

unsigned ResolveResidentAddress(ResourceReferenceView reference) {
    StreamEntryPrefix* const entry = StreamPackRegistry::FindEnabledRecordByKey(
        Opaque(StreamPackLoaderState::Texture()), reference.Key());
    if (entry == nullptr) return 0u;
    return reinterpret_cast<unsigned>(Cell<void*>(entry, offsetof(StreamEntryPrefix, data)));
}

unsigned ResolveOptionalReference(void* reference) {
    if (reference == nullptr) return 0;
    const ResourceReferenceView view{reference};
    if (!view.IsResident()) return 0;
    return ResolveResidentAddress(view);
}

int AppendFourReferences(void* owner, unsigned offset,
                         AddressOutput output, int index) {
    auto* slot = static_cast<unsigned char*>(owner) + offset;
    for (unsigned remaining = 4; remaining != 0; --remaining, slot += 4) {
        const unsigned address = ResolveOptionalReference(Cell<void*>(slot, 0));
        if (address != 0) index = output.Append(address, index);
    }
    return index;
}

struct LiveReferenceList {
    void* holder;
    unsigned countOffset;
    unsigned entriesOffset;

    int Append(const ResourceAddressArguments* arguments, int written) const {
        if (Cell<int>(holder, countOffset) <= 0) return written;
        auto* slot = static_cast<unsigned char*>(holder) + entriesOffset;
        unsigned index = 0;
        do {
            const unsigned address = ResolveOptionalReference(Cell<void*>(slot, 0));
            if (address != 0) {
                AddressOutput output{Cell<unsigned*>(arguments, 4)};
                written = output.Append(address, written);
            }
            // Every step, including skipped entries, observes the current count.
            const int count = Cell<int>(holder, countOffset);
            ++index;
            slot += 4;
            if (static_cast<int>(index) >= count) break;
        } while (true);
        return written;
    }
};
}  // namespace

int ResourceAddressCollection::AppendReferenceBorrowed(
        const ResourceAddressArguments* arguments) {
    const unsigned address = ResolveOptionalReference(Cell<void*>(arguments, 0));
    const int index = Cell<int>(arguments, 8);
    if (address == 0) return index;
    AddressOutput output{Cell<unsigned*>(arguments, 4)};
    return output.Append(address, index);
}

int NFS_THISCALL ResourceAddressCollection::ContainsReference(
        void* window, void* reference) {
    void* const heldWindow = Opaque(window);
    const ResourceReferenceView view{reference};
    if (!view.IsResident()) return 0;
    const unsigned address = ResolveResidentAddress(view);
    if (address == 0) return 1;
    return ResidentAddressWindow{heldWindow}.Contains(address) ? 1 : 0;
}

int ResourceAddressCollection::AppendTwoBanksBorrowed(
        const ResourceAddressArguments* arguments) {
    const AddressOutput output{Cell<unsigned*>(arguments, 4)};
    int index = Cell<int>(arguments, 8);
    void* owner = Cell<void*>(arguments, 0);
    index = AppendFourReferences(owner, 0x54, output, index);
    owner = Cell<void*>(arguments, 0);
    index = AppendFourReferences(owner, 0x64, output, index);
    owner = Cell<void*>(arguments, 0);
    return StreamPackRegistry::AppendLoadedDataByKeys(
        Opaque(StreamPackLoaderState::Solid()),
        reinterpret_cast<const unsigned*>(static_cast<unsigned char*>(owner) + 0x20),
        5, output.output, index);
}

int ResourceAddressCollection::AppendOwnedListsBorrowed(
        const ResourceAddressArguments* arguments) {
    int written = Cell<int>(arguments, 8);
    void* const holder = Opaque(Cell<void*>(arguments, 0));
    void* const childContainer = Cell<void*>(holder, 0x18);
    auto* const child = Cell<render::BufferAllocation*>(childContainer, 0x14);
    if (child != nullptr) {
        unsigned* const output = Cell<unsigned*>(arguments, 4);
        written = child->AppendAddresses(output, written);
    }
    written = LiveReferenceList{holder, 0x20, 0x24}.Append(arguments, written);
    return LiveReferenceList{holder, 0x180, 0x184}.Append(arguments, written);
}

}  // namespace nfs::file
