#pragma once

#include <cstddef>
#include "core/original.h"
#include "game/frontend/screens/menuscreen.h"

namespace nfs::frontend {

// Storage witnessed by the 0x512350 constructor and the 0x791820 factory.
struct __attribute__((may_alias)) WebOfferScreen {
    MenuScreen base;
    struct OfferStorage {
        unsigned table;
        unsigned char unk_4[0x72c];
        unsigned response;
        unsigned unk_734;
        WebOfferScreen* owner;
        unsigned char unk_73c[8];
    } offer;
    unsigned recipientWord;

    static WebOfferScreen* __attribute__((naked, noipa)) NFS_THISCALL Initialize(void*, void*);
    WebOfferScreen* __attribute__((force_align_arg_pointer))
    InitializeDerived(void* setup, unsigned derivedTable);
    static void NFS_THISCALL Destroy(WebOfferScreen*);
    static void __attribute__((naked, noipa)) NFS_THISCALL Notify(
        WebOfferScreen*, unsigned message, unsigned, unsigned, unsigned);
    static WebOfferScreen* __attribute__((naked, noipa)) Create(void*);
    static WebOfferScreen* __attribute__((naked, noipa)) NFS_THISCALL Delete(WebOfferScreen*, unsigned);

private:
    struct Lifetime;
    struct Creation;
    struct TailDispatch;
    static WebOfferScreen* InitializeArguments(WebOfferScreen*, const volatile unsigned*);
    static void ConstructStorage(void*);
    static void DestroyStorage(void*);
    static void ReleaseBase(void*);
    static void ReleaseOffer(void*);
    static void ReleaseRemaining(void*);
    static void StartOffer(WebOfferScreen*);
    static void StopOffer(WebOfferScreen*);
    static bool RouteNotification(WebOfferScreen*, volatile unsigned*, TailDispatch*);
    static WebOfferScreen* CreateArguments(const volatile unsigned*);
    static void CreateStorage(void*);
    static void ReleaseCreation(void*);
    static WebOfferScreen* DeleteArguments(WebOfferScreen*, const volatile unsigned char*);
};

static_assert(offsetof(WebOfferScreen, base) == 0);
static_assert(offsetof(WebOfferScreen, offer) == 0x2c);
static_assert(offsetof(WebOfferScreen::OfferStorage, response) == 0x730);
static_assert(offsetof(WebOfferScreen::OfferStorage, unk_734) == 0x734);
static_assert(offsetof(WebOfferScreen::OfferStorage, owner) == 0x738);
static_assert(offsetof(WebOfferScreen::OfferStorage, unk_73c) == 0x73c);
static_assert(sizeof(WebOfferScreen::OfferStorage) == 0x744);
static_assert(offsetof(WebOfferScreen, recipientWord) == 0x770);
static_assert(sizeof(WebOfferScreen) == 0x774);

}  // namespace nfs::frontend
