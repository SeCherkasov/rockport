#pragma once

namespace nfs::net {

struct RecordCell;
struct NetworkNameTable;

class ChannelRecordTable final {
public:
    static void* KeyTable(const void* session, unsigned channel);
    static void* MemberList(const void* session, unsigned channel);

    // Returns the borrowed cell, not its record. Channel zero compares the
    // room names; other channels use their existing string-keyed table.
    static RecordCell* FindByName(const void* session, int channel, const char* name)
        __attribute__((naked, noipa));

private:
    static RecordCell* FindBorrowed(const volatile unsigned* arguments)
        __attribute__((noipa, force_align_arg_pointer));
    static RecordCell* FindRoomName(NetworkNameTable* table, const volatile unsigned* name)
        __attribute__((noipa, force_align_arg_pointer));
};

}  // namespace nfs::net
