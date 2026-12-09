#pragma once

namespace nfs::sim {

struct SimTask;

// Owns the global priority queue, live count and monotonically issued tokens.
// Task callbacks may mutate membership; each walk chooses when to borrow next.
class TaskQueue {
public:
    static unsigned Count();
    static void Link(SimTask* task);
    static void Unlink(SimTask* task);
    static void Release(SimTask* task);
    static SimTask* FindToken(unsigned identifier);
    static void CancelToken(unsigned identifier);
    static SimTask* SetPeriodEncoded(unsigned identifier, unsigned periodBits);
    static void RunAllEncoded(unsigned amountBits, unsigned weightBits);
    static void Shutdown();
    static void Collect();

private:
    friend struct SimTask;
    friend struct TaskLookupEntry;
    friend struct TaskQueueEntry;
    static SimTask* volatile& Head();
    static SimTask* First();
    static unsigned short CompareLevelAndCount(unsigned levelBits);
    static void AssignIdentifier(SimTask* task);
    static void UnlinkRegisters(SimTask* task, unsigned* registers);
    static void RunFromEncoded(SimTask* first, unsigned amountBits, unsigned weightBits);
    static SimTask* SetPeriodArguments(const unsigned& identifier,
                                      const unsigned& periodBits, unsigned* registers);
};

}  // namespace nfs::sim
