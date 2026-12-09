#include "game/audio/streams/word_stream_native.h"
#if defined(__i386__)
#include "game/audio/voices/voice_description_table.h"
#include "game/audio/streams/stream_callback_registry.h"
namespace nfs::audio {
template<unsigned Door> void* CodecAlloc(unsigned);
template<unsigned Door> void* CodecFree(void*);
void ZeroFill_822050(void*, int);
}
namespace nfs::video { int FindSlotByIdentifier_826838(int); }
namespace nfs::audio {
namespace {
void* Allocate(void*, unsigned bytes) { return CodecAlloc<0x00828af7u>(bytes); }
void* Release(void*, void* block) { return CodecFree<0x00828afdu>(block); }
void Zero(void*, void* destination, int bytes) { ZeroFill_822050(destination, bytes); }
int Linked(void*, int identifier) { return VoiceDescriptionTable::LinkedOrSelf(identifier); }
int Find(void*, int linked) { return video::FindSlotByIdentifier_826838(linked); }
int Position(void*, int identifier) { return VoiceDescriptionTable::PositionInParent(identifier); }
const void* Take(void*, int channel, int entry, int* length, int* flag) {
    return reinterpret_cast<const void*>(StreamCallbackRegistry::Take(channel, entry, length, flag));
}
void Refund(void*, int channel, int entry, int amount) { StreamCallbackRegistry::Refund(channel, entry, amount); }
}
WordStreamServices OriginalWordStreamServices() { return {nullptr, Allocate, Release, Zero, Linked, Find, Position, Take, Refund}; }
}
#endif
