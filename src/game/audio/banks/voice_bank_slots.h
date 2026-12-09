#pragma once

namespace nfs::audio {

// Publishes the new slot through handle and returns the library's status code.
int RegisterVoiceBankSlot(unsigned* handle, void* object);

}  // namespace nfs::audio
