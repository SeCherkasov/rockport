#include "game/audio/banks/sound_selection.h"
#include "game/audio/banks/message_bank_directory_lookup.h"
#include "core/hook.h"
#include "game/audio/original_data/objects.h"
#include <cstddef>

namespace nfs::audio {
// Accepted cdecl2 function-handle boundary; its lock/EH implementation stays
// with its existing owner rather than being duplicated in this protocol.
int Guarded_831a2a(void* function, void* parameters);

namespace {
struct SelectionPair {
    volatile unsigned eaxWord;
    volatile unsigned ecxWord;
};
struct SelectionTriple {
    volatile unsigned eaxWord;
    volatile unsigned ecxWord;
    volatile unsigned edxWord;
};
static_assert(sizeof(unsigned) == 4);
static_assert(sizeof(SelectionPair) == 8);
static_assert(offsetof(SelectionPair, eaxWord) == 0);
static_assert(offsetof(SelectionPair, ecxWord) == 4);
static_assert(sizeof(SelectionTriple) == 12);
static_assert(offsetof(SelectionTriple, eaxWord) == 0);
static_assert(offsetof(SelectionTriple, ecxWord) == 4);
static_assert(offsetof(SelectionTriple, edxWord) == 8);

int DispatchCached(void* function, const void* descriptor, void* parameters) {
    const int firstReply = Guarded_831a2a(function, parameters);
    if (firstReply >= 0) {
        return firstReply;
    }
    // Binding failure does not suppress the native second dispatch. The first
    // callback may have changed the packet, so do not rebuild it before retry.
    MessageBankDirectoryLookup::FindFunctionLocked(function, descriptor);
    return Guarded_831a2a(function, parameters);
}

int DispatchTriple(void* function, const void* descriptor,
                   unsigned eaxWord, unsigned edxWord, unsigned ecxWord) {
    SelectionTriple parameters;
    parameters.eaxWord = eaxWord;
    parameters.ecxWord = ecxWord;
    parameters.edxWord = edxWord;
    return DispatchCached(function, descriptor, &parameters);
}
} // namespace

__attribute__((noipa, force_align_arg_pointer)) int NFS_REGPARM3
SoundSelection::Start(unsigned eaxWord, unsigned edxWord, unsigned ecxWord) {
    return DispatchTriple(reinterpret_cast<void*>(NFS_AT(bss_00914864)),
        reinterpret_cast<const void*>(NFS_AT(data_008F0360)),
        eaxWord, edxWord, ecxWord);
}

__attribute__((noipa, force_align_arg_pointer)) int NFS_REGPARM3
SoundSelection::SoundEffect(unsigned eaxWord, unsigned, unsigned ecxWord) {
    SelectionPair parameters;
    parameters.eaxWord = eaxWord;
    parameters.ecxWord = ecxWord;
    return DispatchCached(reinterpret_cast<void*>(NFS_AT(bss_00914A54)),
        reinterpret_cast<const void*>(NFS_AT(data_008F0368)), &parameters);
}

__attribute__((noipa, force_align_arg_pointer)) int NFS_REGPARM3
SoundSelection::Blacklist(unsigned eaxWord, unsigned edxWord, unsigned ecxWord) {
    return DispatchTriple(reinterpret_cast<void*>(NFS_AT(bss_00914834)),
        reinterpret_cast<const void*>(NFS_AT(data_008F0370)),
        eaxWord, edxWord, ecxWord);
}

__attribute__((noipa, force_align_arg_pointer)) int NFS_REGPARM3
SoundSelection::End(unsigned eaxWord, unsigned edxWord, unsigned ecxWord) {
    return DispatchTriple(reinterpret_cast<void*>(NFS_AT(bss_009148C4)),
        reinterpret_cast<const void*>(NFS_AT(data_008F0378)),
        eaxWord, edxWord, ecxWord);
}

} // namespace nfs::audio
NFS_BIND_CODE(0x004d2070, nfs::audio::SoundSelection::Start);
NFS_DIAGNOSTIC_CODE(0x004d2070, nfs::audio::SoundSelection::Start);
NFS_BIND_CODE(0x004d20c0, nfs::audio::SoundSelection::SoundEffect);
NFS_DIAGNOSTIC_CODE(0x004d20c0, nfs::audio::SoundSelection::SoundEffect);
NFS_BIND_CODE(0x004d2110, nfs::audio::SoundSelection::Blacklist);
NFS_DIAGNOSTIC_CODE(0x004d2110, nfs::audio::SoundSelection::Blacklist);
NFS_BIND_CODE(0x004d2160, nfs::audio::SoundSelection::End);
NFS_DIAGNOSTIC_CODE(0x004d2160, nfs::audio::SoundSelection::End);
