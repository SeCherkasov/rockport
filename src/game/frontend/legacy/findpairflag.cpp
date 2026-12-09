#include "game/frontend/legacy/eastereggs.h"

#include "core/hook.h"
#include "core/original.h"

namespace nfs::frontend {

// 0x00653050. A search through the table at +0x10, whose length is at +0x14 and
// whose rows are fifty-two bytes: the pair to match sits at +0x20 and +0x24 of a
// row, and the byte answered on a hit at +0x30. No row matching answers false.
bool NFS_THISCALL FindPairFlag_653050(void* self, unsigned first, unsigned second) {
    const auto* const flags = static_cast<const EasterEggs*>(self);
    const unsigned count = flags->codeCount;
    if (count == 0u) {
        return false;
    }
    const volatile auto* const rows = flags->codes;
    for (unsigned index = 0; index < count; ++index) {
        const auto& code = rows[index];
        if (code.action == first && code.variant == second) {
            return code.active != 0;
        }
    }
    return false;
}
NFS_BIND_CODE(0x00653050, nfs::frontend::FindPairFlag_653050);
NFS_DIAGNOSTIC_CODE(0x00653050, nfs::frontend::FindPairFlag_653050);

bool EasterEggs::HasFlag(unsigned key) {
    return FindPairFlag_653050(CurrentEasterEggs(), key, 0);
}

}  // namespace nfs::frontend
