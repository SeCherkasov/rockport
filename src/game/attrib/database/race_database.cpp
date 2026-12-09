#include "game/race/status/race_publication.h"
#include "game/attrib/database/race_database.h"
#include "game/race/database/race_database.h"
#include "game/memory/runtime_memory.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

namespace nfs::attrib {
namespace {
template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}
}  // namespace

void* CreateRaceDatabase() {
    void* const block = memory::runtime::Allocate(sizeof(race::RaceDatabase));
    void* const built = block == nullptr ? nullptr : race::RaceDatabase::Construct(block);
    Global<void*>(::nfs::race::PublishedRaceDatabase::Address()) = built;
    return built;
}

}  // namespace nfs::attrib

NFS_BIND_CODE(0x00603a40, nfs::attrib::CreateRaceDatabase);
NFS_DIAGNOSTIC_CODE(0x00603a40, nfs::attrib::CreateRaceDatabase);
