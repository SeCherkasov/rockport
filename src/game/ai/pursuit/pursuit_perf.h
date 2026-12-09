#pragma once

namespace nfs::ai::pursuit_perf {

// Owner-thread observations only. Values come from the existing pursuit task;
// no live interface lookup, floating-point conversion or object ownership here.
void Observe(const void* owner, bool player, bool heatKnown, int heat, unsigned reason);
void Inactive(const void* owner, unsigned reason);
void End(const void* owner);
void Flush();

}  // namespace nfs::ai::pursuit_perf
