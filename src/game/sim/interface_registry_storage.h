#pragma once

namespace nfs::sim {
struct InterfaceRecord;
namespace detail {
void ReleaseInterfaceRecords(InterfaceRecord* records, unsigned count);
}
}  // namespace nfs::sim
