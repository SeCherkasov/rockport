#pragma once

#include "game/attrib/collections/collection.h"
#include "core/original.h"

namespace nfs::attrib {

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
extern Collection* surfaceFallbackCollection __asm__("surfaceFallbackCollection");
#endif

struct CollectionHandle;
struct EntryCursor;
struct CollectionRef;
struct CollectionIter;

// Native entries shared by callers with embedded or borrowed storage.
CollectionHandle* NFS_THISCALL HandleInit(CollectionHandle* self, Collection* collection,
                                          unsigned extra, void* context);
unsigned NFS_THISCALL HandleGetCollectionKey(CollectionHandle* self);
void NFS_THISCALL CursorRelease(EntryCursor* cursor);
void NFS_THISCALL HandleRelease(CollectionHandle* self);
unsigned NFS_THISCALL ReleaseWorldNodeHandle(void* node);
unsigned NFS_THISCALL HandleReleaseWithReply(CollectionHandle* self);
EntryCursor* NFS_THISCALL HandleFindCursor(CollectionHandle* self, EntryCursor* result,
                                           unsigned key);

// A handle onto a collection, 20 bytes. This is what the rest of the game
// holds: the whole binary calls through these four functions rather than
// touching a Collection directly. Creating one takes a reference and caches
// the collection's base; releasing one drops the reference and frees the
// collection when the last handle goes away.
//
// The name in the EA sources is unknown, and it is not Attrib::RefSpec: that
// string belongs to the twelve-byte reference type below, which the value
// handler at 0x00626A10 clones at exactly that size. The name here is
// descriptive.
struct CollectionHandle {
    void*          unknown_00;  // +0x00
    Collection*    collection;  // +0x04
    unsigned       base;        // +0x08  copy of collection->base
    unsigned       unknown_0c;  // +0x0c
    unsigned short flags;       // +0x10  see kHandleFlag* below
    unsigned short cursor_count;// +0x12  live cursors standing on this handle

    // Explicit reference operations: embedded handles are also copied as raw
    // records, so construction/destruction must not add implicit side effects.
    CollectionHandle* Initialize(Collection* source, unsigned extra, void* context);
    CollectionHandle* CopyFrom(const CollectionHandle& other);
    // Copy a pvehicle handle; missing data uses its default 0x50-byte record.
    static CollectionHandle* NFS_THISCALL CopyPhysicsVehicle(
        CollectionHandle* self, const CollectionHandle* source)
        __attribute__((force_align_arg_pointer));
    CollectionHandle* AssignFrom(const CollectionHandle& other);
    void Release();
    unsigned ReleaseWithReply();
    // Native array storage uses a 0x1c stride, not sizeof this observed prefix.
    static void* NFS_THISCALL DeleteArrayOrObject(CollectionHandle* self, unsigned flags)
        __attribute__((force_align_arg_pointer));
    void StepToParent();
    // Writable gate keeps the incoming key cell for the parent replacement tail.
    static void NFS_THISCALL __attribute__((naked, noipa))
        SetParentIfWritable(CollectionHandle* receiver, unsigned key);
    static void NFS_THISCALL CopyAttributesFrom(
        CollectionHandle* receiver, CollectionHandle* source);
    static void NFS_THISCALL SetReference(
        CollectionHandle* receiver, CollectionRef* source);
    void SetCollection(Collection* source);
    unsigned Key() const;
    unsigned ParentKey() const;
    bool AddAttribute(unsigned key, unsigned count);
    // Native writable gate; the successful path forwards the incoming key cell.
    static bool NFS_THISCALL RemoveAttributeIfWritable(CollectionHandle* self, unsigned key);
    static bool NFS_THISCALL ContainsAttribute(
        const CollectionHandle* self, unsigned key);
    CollectionHandle* BindByKey(unsigned classKey, unsigned collectionKey,
                                unsigned recordSize, unsigned extra = 0,
                                void* context = nullptr);
    CollectionHandle* InitializeFromRef(CollectionRef* reference, unsigned extra,
                                        void* context)
        __attribute__((noipa, force_align_arg_pointer));
    // Native TC3 retains the actual S8 cell across reference resolution.
    static CollectionHandle* NFS_THISCALL __attribute__((naked, noipa))
        InitializeFromRefStorage(CollectionHandle*, CollectionRef*, unsigned, void*);
    EntryCursor* FindCursor(EntryCursor* result, unsigned key);
    bool TryFindCursor(unsigned key, EntryCursor* result);
    void* ValuePointer(unsigned key, int index) const;
    CollectionIter* Begin(CollectionIter* result);

    static CollectionHandle& SharedSurface();
    [[gnu::always_inline]] static inline Collection*& SurfaceFallbackSlot() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
        return surfaceFallbackCollection;
#else
        return *reinterpret_cast<Collection**>(0x00988e18u);
#endif
    }
    void InitializeDefaultSurface();
    static CollectionHandle* NFS_THISCALL ConstructDefaultSurface(CollectionHandle* self)
        __attribute__((force_align_arg_pointer));
    static CollectionHandle* NFS_THISCALL CopySurfaceCollection(
        CollectionHandle* self, const CollectionHandle* source)
        __attribute__((force_align_arg_pointer));

    // A resolved surface collection owns a retained handle.
    static CollectionHandle* NFS_THISCALL BindSurfaceCollection(
        CollectionHandle* self, Collection* source, unsigned extra, void* context)
        __attribute__((force_align_arg_pointer));
    static CollectionHandle* NFS_THISCALL BindSurfaceOrFallback(
        CollectionHandle* self, Collection* source) __attribute__((force_align_arg_pointer));
    static CollectionHandle* NFS_THISCALL BindParentSurface(
        CollectionHandle* self, CollectionHandle* destination)
        __attribute__((force_align_arg_pointer));

    // Surface-profile bindings retain the existing 0xfc-byte fallback policy.
    static CollectionHandle* NFS_THISCALL BindSurfaceByName(
        CollectionHandle* self, const char* name) __attribute__((force_align_arg_pointer));
    static CollectionHandle* NFS_THISCALL BindSurfaceReference(
        CollectionHandle* self, CollectionRef* source) __attribute__((force_align_arg_pointer));
    static CollectionHandle* NFS_THISCALL BindSurfaceKey(
        CollectionHandle* self, const unsigned* key) __attribute__((force_align_arg_pointer));
    // Bind the frontend class; a missing base uses the standard frontend record.
    static CollectionHandle* NFS_THISCALL BindFrontendReference(
        CollectionHandle* self, CollectionRef* source, unsigned extra = 0,
        void* context = nullptr);
    // Resolve a cached reference using the class default, then replace this handle.
    static void NFS_THISCALL ResolveReference(
        CollectionHandle* self, CollectionRef* source);
    static unsigned NFS_THISCALL MakeUpgradeKey(
        CollectionHandle* self, const char* label, unsigned rehash);
    static bool NFS_THISCALL CreateOwnedCollection(
        CollectionHandle* self, unsigned classKey, unsigned key, unsigned capacityHint);
    static bool NFS_THISCALL BindUpgradeKey(
        CollectionHandle* self, unsigned key, unsigned capacityHint);
    static void NFS_THISCALL RenameJunkmanCollection(
        CollectionHandle* self, unsigned key, unsigned extraCapacity);
    // The material class retains a 0x90-byte default record when data is absent.
    static CollectionHandle* NFS_THISCALL BindMaterial(
        CollectionHandle* self, unsigned key, unsigned extra = 0, void* context = nullptr);
    static CollectionHandle* NFS_THISCALL CopyMaterial(
        CollectionHandle* self, const CollectionHandle* source);
    static CollectionHandle* NFS_THISCALL BindFrontend(
        CollectionHandle* self, unsigned key, unsigned extra = 0, void* context = nullptr);
    static CollectionHandle* NFS_THISCALL BindSpeech(
        CollectionHandle* self, unsigned key, unsigned extra = 0, void* context = nullptr);
    // The physics vehicle constructor retains the native state-0 unwind frame.
    static CollectionHandle* NFS_THISCALL __attribute__((naked, noipa)) BindPhysicsVehicle(
        CollectionHandle* self, unsigned key, unsigned extra = 0, void* context = nullptr);
    static CollectionHandle* NFS_THISCALL BindGameplay(
        CollectionHandle* self, unsigned key, unsigned extra = 0, void* context = nullptr);
    static CollectionHandle* NFS_THISCALL BindEnvironmentEffects(
        CollectionHandle* self, unsigned key, unsigned extra = 0, void* context = nullptr);
    static unsigned __attribute__((force_align_arg_pointer))
        FrontendBaseCollectionKey(unsigned collectionKey);
    static unsigned __attribute__((force_align_arg_pointer))
        FrontendScreenCollectionKey(const char* screen, int variant);

    // Build a separately named upgrade collection from endpoints or a factor table.
    static CollectionHandle* NFS_THISCALL BlendUpgradeAttributes(
        CollectionHandle* self, CollectionRef* low, CollectionRef* high,
        float amount) __attribute__((force_align_arg_pointer));
    static CollectionHandle* NFS_THISCALL ScaleUpgradeAttributes(
        CollectionHandle* self, CollectionRef* source, CollectionHandle* table,
        unsigned tableKey) __attribute__((force_align_arg_pointer));

    // Write typed arrays through a retained cursor, then release it normally.
    static bool NFS_THISCALL WriteWords(
        CollectionHandle* self, unsigned key, const unsigned* source,
        unsigned count) __attribute__((force_align_arg_pointer));
    static bool NFS_THISCALL WriteReferences(
        CollectionHandle* self, unsigned key, const CollectionRef* source,
        unsigned count) __attribute__((force_align_arg_pointer));

    // Obtain an editable cursor, carrying inherited words into local storage.
    static EntryCursor* NFS_THISCALL MakeAttributeLocal(
        CollectionHandle* self, EntryCursor* result, unsigned key)
        __attribute__((force_align_arg_pointer));

    // Only the two established keyed-word profiles are instantiated by this policy.
    template <unsigned key>
    static unsigned char NFS_THISCALL WriteLocalWord(
        CollectionHandle* self, const unsigned* source)
        __attribute__((force_align_arg_pointer));

    // Materialize inherited values while retaining the parent during the copy.
    static void NFS_THISCALL CopyParentAttributes(CollectionHandle* self)
        __attribute__((force_align_arg_pointer));

private:
    struct __attribute__((may_alias)) ReferenceParameters {
        CollectionRef* reference;
        unsigned extra;
        void* context;
    };
    static_assert(offsetof(ReferenceParameters, reference) == 0);
    static_assert(offsetof(ReferenceParameters, extra) == 4);
    static_assert(offsetof(ReferenceParameters, context) == 8);
    static_assert(sizeof(ReferenceParameters) == 12);
    CollectionHandle* InitializeResolvedReference(Collection* resolved, unsigned extra);
    static CollectionHandle* __attribute__((noipa, force_align_arg_pointer))
        InitializeReferenceArguments(CollectionHandle*, const volatile ReferenceParameters*);
    static bool PrepareArrayWrite(CollectionHandle* self, unsigned key, unsigned count);
    static void NameUpgradeCollection(CollectionHandle* self, const char* label);
    static void ScaleUpgradeFactors(CollectionHandle* self, EntryCursor& factors);
    static bool CopyScreenStem(char* name, const char* screen);
    static void BuildModeScreenName(
        char* built, const char* name, void* state, unsigned flags);
    void CompleteDefaultBase(unsigned recordSize);
    static void FinishSurfaceBinding(CollectionHandle* self);
    static unsigned ReadFrontendBaseKey(CollectionHandle& named,
                                         CollectionHandle& onBase);
    static Collection* ClaimParentForCopy(CollectionHandle* self,
                                          CollectionHandle& cursor);
    static void ReleaseParentAfterCopy(CollectionHandle& cursor);
};

// Walking a collection's keys. Twelve bytes; the key is zero once the walk is
// over. The phase says which of the two tables the walk is in — the
// collection's own, or the fallback table of its class.
struct CollectionIter {
    unsigned    key;         // +0x00
    Collection* collection;  // +0x04
    bool        phase;       // +0x08

    CollectionIter* Initialize(Collection* source);
    bool Advance();
};

// Set while the handle points at a collection that owns its own instance data
// — that is, one whose data_owner is null. Two things read it: stepping up to
// the parent, which also clears it, so a handle can be promoted exactly once;
// and adding an attribute, which a collection whose data is borrowed cannot
// do. Written as a whole word on creation and as a single byte afterwards; the
// other bits are never touched.
inline constexpr unsigned short kHandleFlagOwnsData = 0x0001;

// A cursor onto one entry, 16 bytes. Creating one bumps the handle's cursor
// count and caches the value pointer for a scalar; arrays are resolved later
// because they still need an index.
struct EntryCursor {
    CollectionHandle* handle;      // +0x00
    Collection*       owner;       // +0x04  where the entry was actually found
    Entry*            entry;       // +0x08
    void*             value;       // +0x0c  null for an array or an empty slot

    EntryCursor* Initialize(CollectionHandle* handle, Collection* owner, Entry* entry);
    EntryCursor* InitializeEmpty();
    EntryCursor* CopyFrom(const EntryCursor* source);
    EntryCursor* AssignFrom(const EntryCursor* source);
    void Release();
    void* ValuePointer(int index);
    unsigned Count() const;
    bool HasEntry() const;
    unsigned TypeKey() const;
    static unsigned NFS_THISCALL ValueSize(EntryCursor* cursor);
    bool ResizeArray(unsigned count);

    // Search array payloads by their second raw word; preserve the native word order.
    static void* NFS_STDCALL FindBySecondWord(unsigned wanted, EntryCursor* cursor)
        __attribute__((force_align_arg_pointer));

    // Element arithmetic re-resolves each read and final write independently.
    static void __attribute__((force_align_arg_pointer))
        ScaleFloat(EntryCursor* cursor, int index, float factor);
    static void __attribute__((force_align_arg_pointer))
        ScaleInteger(EntryCursor* cursor, int index, float factor);
    static void __attribute__((force_align_arg_pointer))
        ScalePair(EntryCursor* cursor, int index, float factor);
    static void __attribute__((force_align_arg_pointer))
        InterpolateFloat(EntryCursor* low, EntryCursor* high, int index,
                         float amount, EntryCursor* out);
    static void __attribute__((force_align_arg_pointer))
        InterpolateInteger(EntryCursor* low, EntryCursor* high, int index,
                           float amount, EntryCursor* out);
    static void __attribute__((force_align_arg_pointer))
        InterpolatePair(EntryCursor* low, EntryCursor* high, int index,
                        float amount, EntryCursor* out);

private:
    static void* ResolveArithmeticElement(EntryCursor* cursor, int index);
};

// A collection named but not yet looked up: the pair of keys plus a cache of
// the collection they resolve to. The cache holds a reference of its own, so a
// resolved reference keeps its collection alive until it is released.
//
// Confirmed as a distinct 12-byte type from four directions: the destructor at
// 0x0045A8A0 takes the collection from +0x08, where a handle instead keeps its
// base; a compound object at 0x00626B50 destroys two of these back to back at a
// stride of 12; the assignment at 0x0045BEB0 copies exactly three dwords; and
// 0x0045BF10 builds one from a collection, taking class_key from the class
// object and collection_key from Collection::name_key.
//
// On the name: this is Attrib::RefSpec, and the question the earlier comment
// left open is closed. The value-type table at 0x008F66E4 keys its handlers by
// the hash of the type name; the first key is 0x2B936EB7, which is the hash of
// "Attrib::RefSpec", and the handler it selects clones twelve bytes through
// RefCopy and destroys them through RefRelease — this layout and no other.
// "GCollectionKey", the other candidate, hashes to 0x6CD4B70A and is not in
// the table at all. The struct keeps its descriptive name because it is spelt
// out across a dozen files; the EA name is recorded here.
struct __attribute__((may_alias)) CollectionRef {
    unsigned    class_key;       // +0x00
    unsigned    collection_key;  // +0x04
    Collection* collection;      // +0x08  null until resolved

    Class* GetClass() __attribute__((noipa, force_align_arg_pointer));
    Collection* Resolve() __attribute__((noipa, force_align_arg_pointer));
    Collection* ResolveOrDefault() __attribute__((noipa, force_align_arg_pointer));
    void Release() __attribute__((noipa, force_align_arg_pointer));
    CollectionRef* CopyFrom(const CollectionRef* source) __attribute__((noipa, force_align_arg_pointer));
    CollectionRef* AssignFrom(const CollectionRef* source) __attribute__((noipa, force_align_arg_pointer));
    void SetCollection(Collection* collection) __attribute__((noipa, force_align_arg_pointer));

    // Ordinary operations above take values. Native assignment/build entries
    // borrow their original S4 cell until release has completed.
    static Class* NFS_THISCALL __attribute__((noipa, force_align_arg_pointer, optimize("no-optimize-sibling-calls")))
        GetClassStorage(CollectionRef*);
    static Collection* NFS_THISCALL __attribute__((noipa, force_align_arg_pointer, optimize("no-optimize-sibling-calls")))
        ResolveStorage(CollectionRef*);
    static Collection* NFS_THISCALL __attribute__((noipa, force_align_arg_pointer, optimize("no-optimize-sibling-calls")))
        ResolveOrDefaultStorage(CollectionRef*);
    static void NFS_THISCALL __attribute__((noipa, force_align_arg_pointer, optimize("no-optimize-sibling-calls")))
        ReleaseStorage(CollectionRef*);
    static CollectionRef* NFS_THISCALL __attribute__((noipa, force_align_arg_pointer, optimize("no-optimize-sibling-calls")))
        CopyStorage(CollectionRef*, const CollectionRef*);
    static CollectionRef* NFS_THISCALL __attribute__((naked, noipa))
        AssignStorage(CollectionRef*, const CollectionRef*);
    static void NFS_THISCALL __attribute__((naked, noipa))
        SetCollectionStorage(CollectionRef*, Collection*);
    static void NFS_THISCALL __attribute__((noipa, force_align_arg_pointer, optimize("no-optimize-sibling-calls")))
        ReleaseIfHeldStorage(CollectionRef*);
private:
    void AttachCollection(Collection* value);
    static CollectionRef* __attribute__((noipa, force_align_arg_pointer))
        AssignArguments(CollectionRef*, const CollectionRef* const volatile*);
    static Collection* __attribute__((noipa, force_align_arg_pointer))
        SetCollectionArguments(CollectionRef*, Collection* const volatile*);
};

static_assert(offsetof(CollectionHandle, collection) == 0x04);
static_assert(offsetof(CollectionHandle, base) == 0x08);
static_assert(offsetof(CollectionHandle, unknown_0c) == 0x0c);
static_assert(offsetof(CollectionHandle, flags) == 0x10);
static_assert(offsetof(CollectionHandle, cursor_count) == 0x12);
static_assert(sizeof(CollectionHandle) == 0x14, "a handle must be 20 bytes");
static_assert(offsetof(EntryCursor, owner) == 0x04);
static_assert(offsetof(EntryCursor, entry) == 0x08);
static_assert(offsetof(EntryCursor, value) == 0x0c);
static_assert(sizeof(EntryCursor) == 0x10, "a cursor must be 16 bytes");
static_assert(offsetof(CollectionRef, class_key) == 0x00);
static_assert(offsetof(CollectionRef, collection_key) == 0x04);
static_assert(offsetof(CollectionRef, collection) == 0x08);
static_assert(sizeof(CollectionRef) == 12, "a collection reference must be 12 bytes");

}  // namespace nfs::attrib
