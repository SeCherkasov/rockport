#pragma once

#include "core/original.h"

namespace nfs::message {

// Unsubscribe from the process-wide observer table; zero is a no-op.
void Unsubscribe(unsigned handler);

// 0x006613A0: port message in ECX, one raw handler ID, ret 4.
void NFS_THISCALL Unregister_6613a0(void* self, unsigned handler);

}  // namespace nfs::message
