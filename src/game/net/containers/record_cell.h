#pragma once

namespace nfs::net {

// Borrowed cell returned by record lookups. It carries a pointer, not the
// record itself, and neither a null cell nor a null record owns storage.
struct __attribute__((packed, may_alias)) RecordCell {
    static const RecordCell* Borrow(const void* cell) {
        return static_cast<const RecordCell*>(cell);
    }

    static void* Read(const RecordCell* cell);

private:
    void* record;
};

static_assert(sizeof(RecordCell) == 4);

}  // namespace nfs::net
