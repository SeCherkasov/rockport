#pragma once

#include <cstddef>
#include "core/original.h"

namespace nfs::sim {

struct SimConnectionEntries;
struct SimConnection;
struct ConnectionService;

struct __attribute__((may_alias)) ConnectionServiceTable {
    void* unknown00;
    using ServiceEntry = unsigned NFS_THISCALL(ConnectionService*, SimConnection*,
                                              unsigned);
    ServiceEntry* volatile service;
};

struct __attribute__((may_alias)) ConnectionService {
    ConnectionServiceTable* volatile table;
};

// The connection base does not own the service. Derived connections retain
// their own storage and replace this base table after initialization.
struct __attribute__((may_alias)) SimConnection {
    unsigned volatile vtable;
    unsigned unknown04;
    ConnectionService* volatile service;
    unsigned char volatile unknown0c;
    unsigned char unknown0d[3];

    static SimConnection* Initialize(void* storage, const void* source);
    void Destroy();
    unsigned Service(unsigned word);
    static int NFS_THISCALL ActiveWithoutLoading(const SimConnection*);

    static SimConnection* RegisterInstance(void* storage);
    static void UnregisterInstance();

private:
    friend struct SimConnectionEntries;
    static SimConnection* InitializeArgument(void* storage,
                                             const void* const& source);
    unsigned ServiceArgument(const unsigned& word);
};

static_assert(offsetof(SimConnection, vtable) == 0x00);
static_assert(offsetof(SimConnection, unknown04) == 0x04);
static_assert(offsetof(SimConnection, service) == 0x08);
static_assert(offsetof(SimConnection, unknown0c) == 0x0c);
static_assert(sizeof(SimConnection) == 0x10);
static_assert(offsetof(ConnectionServiceTable, service) == 0x04);

}  // namespace nfs::sim
