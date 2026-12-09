#pragma once

namespace nfs::frontend {
struct GarageMainScreen;
struct RideInfo;

// Static CarViewer package/ride publication protocol; no object layout is implied.
struct CarViewer final {
    static void ShowCarScreen();
    static RideInfo* PendingRide();
    static void SetRideInfo(void* ride, int flag, int unused);

private:
    static GarageMainScreen* FindOpenScreen(const char* package);
    static void StorePendingRide(void* ride, int flag);
};
}  // namespace nfs::frontend
