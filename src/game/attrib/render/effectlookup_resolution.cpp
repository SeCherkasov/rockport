#include "game/attrib/collections/shared_surface_storage.h"
#include "game/attrib/collections/collection_handle.h"
#include "game/attrib/render/effectlookup.h"
#include "game/attrib/instances/attrib.h"
#include "core/hook.h"
#include "core/original_data/shared/objects.h"

namespace nfs::attrib {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}
template <class T>
T Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}
using CursorReleaseFn = decltype(::nfs::attrib::CursorRelease);

} // namespace

bool EffectLookup::Matches(CollectionHandle* context, CollectionHandle* subject,
                           unsigned key) const {
    return HandleGetCollectionKey(subject) == field_c && field_10 == key &&
           HandleGetCollectionKey(context) == field_14;
}

void EffectLookup::ResetAnswer(CollectionRef& empty) {
    auto* const answer = reinterpret_cast<CollectionRef*>(this);
    answer->AssignFrom(&empty);
    if (empty.collection != nullptr) {
        empty.Release();
    }
    field_18 = 0;
    field_1c = 0;
}

void EffectLookup::AssignMatch(void* found) {
    auto* const answer = reinterpret_cast<CollectionRef*>(this);
    answer->AssignFrom(reinterpret_cast<const CollectionRef*>(
                          static_cast<unsigned char*>(found) + 0x0c));
    field_18 = At<unsigned>(found, 0x18);
    field_1c = At<unsigned>(found, 0x1c);
}

void NFS_THISCALL EffectLookup::Resolve(EffectLookup* self, CollectionHandle* context,
                                      CollectionHandle* subject, unsigned key) {
    if (self->Matches(context, subject, key)) {
        return;
    }

    self->field_c = HandleGetCollectionKey(subject);
    self->field_14 = HandleGetCollectionKey(context);
    self->field_10 = key;
    auto* const answer = reinterpret_cast<CollectionRef*>(self);
    answer->Release();

    // Keep all borrowed reference/cursor/handle storage in this operation.
    CollectionRef empty = {0u, 0u, nullptr};
    self->ResetAnswer(empty);

    EntryCursor cursor;
    HandleFindCursor(subject, &cursor, key);
    if (CursorHasEntry(&cursor)) {
        CollectionHandle walk;
        CollectionHandle::BindSurfaceCollection(&walk, context->collection, 0u, nullptr);

        void* found = EntryCursor::FindBySecondWord(
            0xeec2271au, &cursor);
        if (found != nullptr) {
            self->AssignMatch(found);
        }

        // A default match may still be replaced by the first ancestry match.
        while (walk.collection != Global<Collection*>(::nfs::attrib::SharedSurfaceCollectionAddress())) {
            found = EntryCursor::FindBySecondWord(
                HandleGetCollectionKey(&walk), &cursor);
            if (found != nullptr) {
                self->AssignMatch(found);
                break;
            }

            CollectionHandle parent;
            CollectionHandle* const stepped =
                CollectionHandle::BindParentSurface(&walk, &parent);
            HandleSetCollection(&walk, stepped->collection);
            HandleRelease(&parent);
        }

        HandleRelease(&walk);
    }
    ::nfs::Named<CursorReleaseFn>(&::nfs::attrib::CursorRelease)(&cursor);
}

} // namespace nfs::attrib

NFS_BIND_CODE(0x006a7820, nfs::attrib::EffectLookup::Resolve);
NFS_DIAGNOSTIC_CODE(0x006a7820, nfs::attrib::EffectLookup::Resolve);
