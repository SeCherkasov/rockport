#pragma once

namespace nfs::sim {

// The three service factory lists share a keyed link prefix. Their factories
// consume inline creation words, a posted request pointer or a fired packet.
class ServiceFactoryRegistry {
public:
    __attribute__((naked)) static void* MakeByKey(
        unsigned key, unsigned first, unsigned second, unsigned third);
    __attribute__((naked)) static void* Post(
        unsigned hash, void* owner, const void* description);
    __attribute__((naked)) static void* Fire(unsigned ignored, void* packet);

private:
    friend struct ServiceFactoryRegistryStartup;
    struct FactoryRecord;
    struct PostedRequest;
    static FactoryRecord* Find(FactoryRecord* first, unsigned key);
    static FactoryRecord* PrepareCreation(volatile unsigned* arguments,
                                          volatile unsigned* packet);
    static void* PostArguments(volatile unsigned* arguments);
    static void* FireArguments(volatile unsigned* arguments);
};

}  // namespace nfs::sim
