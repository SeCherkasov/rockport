#pragma once

#include <cstddef>

namespace nfs::render {

enum class ProfileTextureState { Empty, Loading, Ready, Failed };

// Main/render thread only, after ResourceLoading initialization. Preparation
// parses derived [source,replacement,role] metadata and queues its standard TPK through the
// existing ResourceFile owner. It does not activate the overlay or pump I/O.
// A new request after Failed discards completed owners and re-reads the files.
// primary-image entries never enter the overlay. Missing/unknown roles fail
// preparation; source TexWizard two-column metadata is not activated directly.
bool PrepareProfileTextures(const char* metadataPath, const char* packPath);
// Append an additional private pack before activation. Every supplemental
// mapping must resolve inside that pack; missing files/records fail explicitly.
bool PrepareSupplementalProfileTextures(const char* metadataPath, const char* packPath);
// Poll after ResourceLoading::Service. A missing shared baseline target is
// retried on later polls; a partial mapping never becomes active.
ProfileTextureState ProfileTexturesState();
std::size_t ProfileTextureMappingCount();
// Current ResourceFile image bytes only; excludes backend/GPU allocations.
std::size_t ProfileTextureResourceBytes();

// Call only between scene submissions, after borrowed draw arguments drain.
// Activation succeeds only after every mapped replacement is resident. The
// resource remains resident across profile changes, preserving borrowed records.
bool SetProfileTexturesActive(bool enabled);
bool ProfileTexturesActive();

// Persistent bindings retain their baseline records. Apply this only to the
// transient draw arguments, using the selected baseline record's key (or the
// requested key when the baseline is missing). No shared record is modified.
void* ResolveProfileTexture(unsigned baselineKey, void* baselineRecord);
// Candidate-resource lookup before activation. Returns null until all private
// mappings are resident; a mapped missing record never falls back to baseline.
void* ResolvePreparedProfileTexture(unsigned baselineKey, void* baselineRecord);
void* ResolveProfileTextureRecord(void* baselineRecord);

// Baseline lookup excludes these private packs, including cache hits. Both
// checks return immediately until preparation publishes a pack identity set.
bool IsProfileTexturePack(const void* pack);
bool IsProfileTextureRecord(const void* record);

// Shutdown/reload boundary only: disable, drain all borrowed arguments, then
// release. The resource must not be unloaded by another owner while in use.
void ReleaseProfileTextures();

}  // namespace nfs::render
