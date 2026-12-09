#include "game/audio/music/music_request_storage.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/audio/original_data/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::str {
unsigned Hash(const char* text);
}  // namespace nfs::str



namespace nfs::audio {

namespace {

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// A string constant of the image, read and never written, at exactly the
// address the original names.
const char* Text(unsigned address) {
    return reinterpret_cast<const char*>(address);
}

}  // namespace

// ------------------------------------------------------- static initialisers
//
// Five of the game's own C++ initialisers, the ones the CRT walks before main.
// Each fills a block of file-scope variables with the hash of a name, and the
// pattern MSVC emitted for them is the same throughout: the store of one hash
// stands after the push of the next name, so read as written they look shifted
// by one. They are not -- each global takes the hash of the name pushed one
// step earlier, and that is what stands below.

// 0x0088B680. Twelve audio compression markers.
void HashAudioMarkers_88b680() {
    using HashFn = unsigned(const char*);
    HashFn* const hash = ::nfs::Named<HashFn>(&::nfs::str::Hash);

    NFS_OBJ(bss_009B3640) = hash(Text(NFS_AT(rdata_008B5790)));
    NFS_OBJ(bss_009B3644) = hash(Text(NFS_AT(rdata_008B577C)));
    NFS_OBJ(bss_009B3648) = hash(Text(NFS_AT(rdata_008B5768)));
    NFS_OBJ(bss_009B364C) = hash(Text(NFS_AT(rdata_008B5754)));
    NFS_OBJ(bss_009B3650) = hash(Text(NFS_AT(rdata_008B5740)));
    NFS_OBJ(bss_009B3654) = hash(Text(NFS_AT(rdata_008B572C)));
    NFS_OBJ(bss_009B3658) = hash(Text(NFS_AT(rdata_008B5718)));
    NFS_OBJ(bss_009B365C) = hash(Text(NFS_AT(rdata_008B5704)));
    NFS_OBJ(bss_009B3660) = hash(Text(NFS_AT(rdata_008B56F0)));
    NFS_OBJ(bss_009B3664) = hash(Text(NFS_AT(rdata_008B56DC)));
    NFS_OBJ(bss_009B3668) = hash(Text(NFS_AT(rdata_008B56C4)));
    NFS_OBJ(bss_009B366C) = hash(Text(NFS_AT(rdata_008B56AC)));
}

// 0x00885BC0. Keep the final marker publication in its original startup slot.
void SeedTestEntries_885bc0() {
    using CopyFn = char*(char*, const char*);
    CopyFn* const copy = CodeAt<CopyFn>(0x00460c70u);
    copy(MusicRequests().testMarkerName, &NFS_OBJ(rdata_00899BD8, .field_00[0]));
}
}  // namespace nfs::audio

NFS_BIND_CODE(0x0088b680, nfs::audio::HashAudioMarkers_88b680);
NFS_DIAGNOSTIC_CODE(0x0088b680, nfs::audio::HashAudioMarkers_88b680);
NFS_BIND_CODE(0x00885bc0, nfs::audio::SeedTestEntries_885bc0);
NFS_DIAGNOSTIC_CODE(0x00885bc0, nfs::audio::SeedTestEntries_885bc0);
