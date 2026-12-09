#pragma once

namespace nfs::lua {
class ScriptRaceCompletion {
public:
    static void NotifyFinished(void* driver);
private:
    static void NotifyFinishedIncoming(volatile unsigned* driver);
    struct PendingEvent;
    static void ConstructEvent(void*);
    static void CancelEvent(void*);
    static void PostSourceEvent(void* source);
    static void PostCollectionEvent(void* collection, unsigned index);
};
} // namespace nfs::lua
