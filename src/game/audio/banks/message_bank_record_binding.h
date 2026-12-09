#pragma once
#include "core/original.h"

namespace nfs::audio {
// Relocation and attachment of a mapped bank's three record tables.
class MessageBankRecordBinding final {
public:
    static unsigned short NextTicket();
    static int Attach(void* record);
    static int Detach(void* record);
};
} // namespace nfs::audio
