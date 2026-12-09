#pragma once

#include <cstddef>
#include <cstdint>

namespace nfs::frontend {
struct MemoryCard;
struct MainMenuRequestStorage;

// Shared request for the main menu and save dialogs. The unnamed payload
// words keep their native bit representation across those consumers.
struct __attribute__((may_alias)) MainMenuTransition {
    unsigned flags;
    unsigned firstWord;
    unsigned secondWord;
    const char* package;
    unsigned unk_10;
    unsigned unk_14;
    unsigned unk_18;
    unsigned previousMode;
    unsigned unk_20;
    unsigned unk_24;
    unsigned unk_28;

    static MainMenuTransition& RequestState();
    static unsigned& PendingValue();
    static std::uint8_t& AcceptedProfile();

    static unsigned Request(void* first, void* second, unsigned flags,
                            void* fourth, void* fifth, void* sixth, void* seventh);
    static unsigned RequestWords(unsigned first, unsigned second, unsigned flags,
                                 unsigned fourth, unsigned fifth,
                                 unsigned sixth, unsigned seventh);
    // The physical entry borrows the seven original cells. Reads and request
    // publications interleave, so an eager value snapshot changes aliasing.
    static unsigned RequestBorrowed(volatile unsigned* incoming);

private:
    static MainMenuRequestStorage& Storage();
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    static MainMenuRequestStorage storage_;
#endif
    struct PublishedRequest { MemoryCard* card; unsigned heldFlags; };
    static volatile MainMenuTransition* Current();
    static PublishedRequest PublishRequest(volatile unsigned* incoming);
    static void PrepareStorage(PublishedRequest request);
    static const char* SelectPackage();
    static unsigned OpenPackage(unsigned route, const char* name);
    static unsigned PublishPending(unsigned route, unsigned reply);
};
static_assert(offsetof(MainMenuTransition, package) == 0xc);
static_assert(offsetof(MainMenuTransition, unk_24) == 0x24);
static_assert(offsetof(MainMenuTransition, unk_28) == 0x28);
static_assert(sizeof(MainMenuTransition) == 0x2c);

struct MainMenuRequestStorage {
    MainMenuTransition request;
    unsigned pendingValue;
    std::uint8_t acceptedProfile;
};
static_assert(offsetof(MainMenuRequestStorage, pendingValue) == 0x2c);
static_assert(offsetof(MainMenuRequestStorage, acceptedProfile) == 0x30);
static_assert(sizeof(MainMenuRequestStorage) == 0x34);

inline MainMenuRequestStorage& MainMenuTransition::Storage() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return storage_;
#else
    return *reinterpret_cast<MainMenuRequestStorage*>(0x0091cbacu);
#endif
}

inline MainMenuTransition& MainMenuTransition::RequestState() {
    return Storage().request;
}

inline unsigned& MainMenuTransition::PendingValue() {
    return Storage().pendingValue;
}

inline std::uint8_t& MainMenuTransition::AcceptedProfile() {
    return Storage().acceptedProfile;
}
}  // namespace nfs::frontend
