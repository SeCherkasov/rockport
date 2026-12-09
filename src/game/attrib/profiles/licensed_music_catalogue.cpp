#include "core/original_data/shared/mixed_record_tokens.h"
#include "game/attrib/profiles/licensed_music_context_token.h"
#include "game/attrib/profiles/licensed_music_catalogue.h"
#include "game/stl/original_data/low_rdata.h"
#include "game/attrib/profiles/licensed_track_count.h"

#include "core/hook.h"
#include "core/opaque.h"
#include "game/attrib/instances/attrib.h"
#include "game/containers/vector_storage.h"
#include "game/memory/legacy/memory.h"
#include "game/memory/runtime_memory.h"
#include "game/runtime/exit_registry.h"
#include "game/string/string.h"
#include "game/attrib/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::stl {
struct Vector;
void NFS_THISCALL Reserve_5ab070(void*, unsigned);
void NFS_THISCALL InsertNThroughPool_5aac30(Vector*, unsigned*, unsigned, const unsigned*);
}

namespace nfs::attrib {
// Existing generated handle owners. Their definitions and class traits remain
// in bind.cpp; only the exact callable declarations are needed here.
struct Lookup_4b8a10;
struct Bind_564e60;
template<class T> CollectionHandle* NFS_THISCALL
HandleBindByKey(CollectionHandle*, unsigned, unsigned, void*);
template<class T> CollectionHandle* NFS_THISCALL
HandleBind(CollectionHandle*, void*, unsigned, void*);

namespace {
template<class T> volatile T& Borrow(T& value) {
    typedef T Aliased __attribute__((may_alias));
    return *reinterpret_cast<volatile Aliased*>(&value);
}
template<class T> volatile T& Cell(void* base, unsigned offset) {
    typedef T Aliased __attribute__((may_alias));
    return *reinterpret_cast<volatile Aliased*>(static_cast<unsigned char*>(base) + offset);
}
int ElementDifference(const void* last, const void* first) {
    return static_cast<int>(reinterpret_cast<unsigned>(last) - reinterpret_cast<unsigned>(first)) >> 2;
}
const char* OrEmpty(const char* text) {
    return text != nullptr ? text : reinterpret_cast<const char*>(NFS_AT_INT(sharedZeroSentinel));
}

struct __attribute__((may_alias)) TrackAttributes {
    unsigned char unknown_00[0x0c];
    const char* string_0c;
    unsigned char unknown_10[0x0c];
    const char* string_1c;
    unsigned char unknown_20[0x0c];
    const char* string_2c;
    unsigned word_30;
};
struct __attribute__((may_alias)) TrackContext {
    unsigned char unknown_00[0x0c];
    const char* name;
};
static_assert(offsetof(TrackAttributes, string_0c) == 0x0c);
static_assert(offsetof(TrackAttributes, string_1c) == 0x1c);
static_assert(offsetof(TrackAttributes, string_2c) == 0x2c);
static_assert(offsetof(TrackAttributes, word_30) == 0x30);
static_assert(offsetof(TrackContext, name) == 0x0c);
}  // namespace

void detail::LicensedMusicStorage::Reset() volatile {
    first = nullptr;
    last = nullptr;
    end = nullptr;
}

void detail::LicensedMusicStorage::ReleaseArray() {
    reinterpret_cast<containers::VectorStorage*>(&first)->Release(2, "STL");
}

struct CatalogueStorageEntries {
    using Storage = LicensedMusicCatalogue::Storage;

    static Storage* NFS_THISCALL Construct(Storage* storage) {
        static_cast<volatile Storage*>(storage)->Reset();
        return storage;
    }

    static void NFS_THISCALL Release(Storage* storage) {
        storage->ReleaseArray();
    }

    static void ReleaseShared() {
        const_cast<Storage&>(LicensedMusicCatalogue::SharedStorage()).ReleaseArray();
    }

    static int InitializeShared() {
        LicensedMusicCatalogue::SharedStorage().Reset();
        return runtime::ExitRegistry::RegisterAtExit(&ReleaseShared);
    }
};

volatile LicensedMusicCatalogue::Storage& LicensedMusicCatalogue::SharedStorage() {
    return detail::licensedMusicStorage;
}

volatile int& LicensedMusicCatalogue::Count() {
    return *reinterpret_cast<volatile int*>(LicensedTrackCountSignedAddress());
}

bool LicensedMusicCatalogue::BindMusic() {
    memory::AttributeAllocation::AdjustAccountedBytes(0x14u, 1);
    auto* const source = static_cast<CollectionHandle*>(memory::Alloc(0x14u, nullptr));
    arguments_[0] = reinterpret_cast<unsigned>(source);
    credit_ = 0;
    CollectionHandle* bound = nullptr;
    if (source != nullptr) {
        bound = HandleBindByKey<Lookup_4b8a10>(source, 0x7e4b0ed2u, 0, nullptr);
    }
    // The accepted native operation reads the constructor reply even on null.
    Collection* const collection = Cell<Collection*>(Opaque(bound), 4);
    credit_ = -1;
    if (collection == nullptr) {
        return false;
    }
    void* reference = bound->ValuePointer(0x5611db83u, 0);
    if (reference == nullptr) reference = DefaultValuePtr(0xc);
    HandleBind<Bind_564e60>(&music_, reference, 0, nullptr);
    credit_ = 1;
    Count() = static_cast<int>(ValueCount<0x737714deu>(&music_));
    return true;
}

LicensedMusicCatalogue::Track** LicensedMusicCatalogue::ReleaseTracks() {
    int taken = 0;
    Track** first = nullptr;
    for (;;) {
        first = SharedStorage().first;
        const int held = first != nullptr
            ? ElementDifference(SharedStorage().last, first) : 0;
        if (taken >= held) break;
        memory::runtime::Release(first[taken]);
        ++taken;
    }
    return first;
}

void LicensedMusicCatalogue::PrepareStorage() {
    Track** const first = ReleaseTracks();
    if (first != nullptr) {
        const unsigned capacity = static_cast<unsigned>(ElementDifference(SharedStorage().end, first));
        memory::FastMemFree(memory::kFastMem, first, capacity * 4u,
                           reinterpret_cast<const char*>(NFS_AT_INT(stlPoolTag)));
    }
    const int wanted = Count();
    SharedStorage().Reset();
    if (wanted > 0) {
        stl::Reserve_5ab070(&const_cast<Storage&>(SharedStorage()),
                          static_cast<unsigned>(wanted));
    }
}

LicensedMusicCatalogue::Track* LicensedMusicCatalogue::BeginTrack() {
    auto* const record = static_cast<Track*>(memory::runtime::Allocate(0x14u));
    arguments_[0] = reinterpret_cast<unsigned>(record);
    referenced_.Initialize(nullptr, 0, nullptr);
    const unsigned heldBase = Borrow(referenced_.base);
    credit_ = 2;
    if (heldBase == 0) {
        Borrow(referenced_.base) = reinterpret_cast<unsigned>(DefaultValuePtr(0x38));
    }
    return record;
}

void LicensedMusicCatalogue::ReadTrack(Track* record, int slot) {
    credit_ = 3;
    void* spec = music_.ValuePointer(0x737714deu, slot);
    if (spec == nullptr) spec = DefaultValuePtr(0xc);
    CollectionHandle::ResolveReference(&referenced_, static_cast<CollectionRef*>(spec));

    // Each field observes a fresh handle base. Preserve native write order.
    static_cast<volatile Track*>(record)->artist = OrEmpty(
        reinterpret_cast<volatile TrackAttributes*>(Borrow(referenced_.base))->string_1c);
    static_cast<volatile Track*>(record)->album = OrEmpty(
        reinterpret_cast<volatile TrackAttributes*>(Borrow(referenced_.base))->string_2c);
    static_cast<volatile Track*>(record)->title = OrEmpty(
        reinterpret_cast<volatile TrackAttributes*>(Borrow(referenced_.base))->string_0c);
    void* context = referenced_.ValuePointer(0x58f80e5eu, 0);
    if (context == nullptr) context = DefaultValuePtr(0x10);
    static_cast<volatile Track*>(record)->context = OrEmpty(
        static_cast<volatile TrackContext*>(context)->name);
    static_cast<volatile Track*>(record)->previewValue =
        reinterpret_cast<volatile TrackAttributes*>(Borrow(referenced_.base))->word_30;
}

void LicensedMusicCatalogue::AppendTrack(Track* record) {
    Track** const base = SharedStorage().first;
    Track** const last = SharedStorage().last;
    if (base != nullptr &&
        static_cast<unsigned>(ElementDifference(last, base)) <
            static_cast<unsigned>(ElementDifference(SharedStorage().end, base))) {
        *last = record;
        SharedStorage().last = last + 1;
    } else {
        stl::InsertNThroughPool_5aac30(
            reinterpret_cast<stl::Vector*>(&const_cast<Storage&>(SharedStorage())),
            reinterpret_cast<unsigned*>(last), 1, const_cast<unsigned*>(arguments_));
    }
}

void LicensedMusicCatalogue::Rebuild() {
    if (!BindMusic()) return;
    PrepareStorage();
    int slot = 0;
    while (slot < Count()) {
        Track* const record = BeginTrack();
        ReadTrack(record, slot);
        AppendTrack(record);
        credit_ = 1;
        referenced_.Release();
        ++slot;
    }
    credit_ = -1;
    music_.Release();
}

void LicensedMusicCatalogue::PublishKinds(LicensedMusicSlot* slots) const {
    volatile LicensedMusicSlot* const entries = slots;
    int at = 0;
    while (at < Count()) {
        entries[at].index = static_cast<unsigned>(at);
        volatile Track* const record = SharedStorage().first[at];
        unsigned char kind = 0;
        if (record != nullptr) {
            if (str::Compare(record->context, reinterpret_cast<const char*>(NFS_AT_INT(sharedFrontEndToken))) == 0) {
                kind = 1;
            } else if (str::Compare(record->context, reinterpret_cast<const char*>(NFS_AT_INT(sharedInGameToken))) == 0) {
                kind = 2;
            } else if (str::Compare(record->context, reinterpret_cast<const char*>(NFS_AT_INT(licensedMusicAllContextsToken))) == 0) {
                kind = 3;
            }
        }
        entries[at].kind = kind;
        ++at;
    }
    RebuildEntryMasks(1);
}

void LicensedMusicCatalogue::Unwind() {
    // Accepted map8D5EA8: 0->-1, 1->-1, 2->1, 3->1.
    while (credit_ != -1) {
        const int active = credit_;
        credit_ = active >= 2 ? 1 : -1;
        if (active == 0) {
            memory::AttributeAllocation::FreeAccounted(
                reinterpret_cast<void*>(arguments_[0]), 0x14u);
        } else if (active == 1) {
            music_.Release();
        } else {
            referenced_.Release();
        }
    }
}

}  // namespace nfs::attrib

NFS_BIND_CODE(0x004cee20, nfs::attrib::CatalogueStorageEntries::Construct);
NFS_DIAGNOSTIC_CODE(0x004cee20, nfs::attrib::CatalogueStorageEntries::Construct);
NFS_BIND_CODE(0x004ccb70, nfs::attrib::CatalogueStorageEntries::Release);
NFS_DIAGNOSTIC_CODE(0x004ccb70, nfs::attrib::CatalogueStorageEntries::Release);
NFS_BIND_CODE(0x00885830, nfs::attrib::CatalogueStorageEntries::InitializeShared);
NFS_DIAGNOSTIC_CODE(0x00885830, nfs::attrib::CatalogueStorageEntries::InitializeShared);
