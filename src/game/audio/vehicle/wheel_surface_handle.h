#pragma once

#include "game/attrib/collections/collection_handle.h"

namespace nfs::audio::handles {

void InitializeWithFallback(attrib::CollectionHandle& handle, attrib::Collection* source, unsigned recordSize);
void CopyWithFallback(attrib::CollectionHandle& handle, const attrib::CollectionHandle& source, unsigned recordSize);
void InitializeReferenceWithFallback(attrib::CollectionHandle& handle, attrib::CollectionRef* source, unsigned recordSize);

}  // namespace nfs::audio::handles

namespace nfs::audio::wheel {

// The wheel surface instance has a 0xfc-byte fallback record.
void InitializeSurface(attrib::CollectionHandle& handle);
void CopySurface(attrib::CollectionHandle& handle,
                 const attrib::CollectionHandle& source);

}  // namespace nfs::audio::wheel
