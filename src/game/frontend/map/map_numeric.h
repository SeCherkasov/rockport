#pragma once
#include "game/camera/controllers/camera_motion_curves.h"
#include "game/math/calculation.h"
namespace nfs::frontend {
// Live FE outputs: binary32 data with process-width links. Publication binds
// these records to the element/texture owners; no legacy pointer words occur.
struct MapArt {
    unsigned flags = 0;
    unsigned textureHash = 0;
    float lower[2]{}, upper[2]{}, corners[4]{};
    float position[3]{}, arrow[3]{};
    void Vector(unsigned kind, const float* pair);
};
struct MapTrack {
    volatile float originX, originY, span;
};
struct MinimapVehicle {
    virtual ~MinimapVehicle() = default;
    virtual const float* Position() = 0;
    virtual const float* Facing() = 0;
    virtual bool Speed(math::Calculation& result) = 0;
};
struct MinimapPlayer {
    virtual ~MinimapPlayer() = default;
    virtual MinimapVehicle* Vehicle() = 0;
};
struct MinimapNumeric;
struct MinimapServices {
    virtual ~MinimapServices() = default;
    virtual MapTrack* FindTrack() = 0;
    virtual void ReconcileTiles(const short* cells, unsigned count) = 0;
    virtual unsigned TileTexture(int cell, char* text, unsigned capacity) = 0;
    virtual void UpdateTrackArt(MinimapNumeric&) = 0;
    virtual void UpdateArt(MinimapNumeric&, MinimapVehicle* moving, MinimapPlayer*) = 0;
};
struct MinimapEnvironment {
    const volatile int& userMode;
    const volatile unsigned& inRace;
    const volatile unsigned char& raceRotates;
    const volatile unsigned char& freeRoamRotates;
    const volatile float& maximumSpeed;
    const volatile float& arrowX;
    const volatile float& arrowY;
};
struct MinimapNumeric {
    volatile unsigned flagsLow = 0, flagsHigh = 0, enabledLow = 0, enabledHigh = 0;
    MapArt* volatile tiles[4]{};
    MapArt* volatile art = nullptr;
    MapTrack* volatile track = nullptr;
    volatile float originX = 0, originY = 0;
    volatile unsigned depthWord = 0;
    volatile float zoom = 1, heading = 0, normalizedX = 0, normalizedY = 0;
    volatile unsigned rotate = 0;
    float tileCorners[4][4]{};
    MinimapServices& services;
    MinimapEnvironment& environment;
    MinimapNumeric(MinimapServices& source, MinimapEnvironment& controls)
        : services(source), environment(controls) {}
    static void ProjectVehicleVectors(float* const volatile& position,
                                       float* const volatile& facing,
                                       MinimapVehicle&);
    void PlaceTiles(MinimapPlayer* const volatile& player);
    void UpdateFrame(MinimapPlayer* const volatile& player, volatile unsigned& speedWord);
};
struct MapTransformPart {
    camera::CameraMotionCurve axis[2];
    void Read(float* pair) const;
    void Publish(const float* pair);
    unsigned Freeze(bool reset, bool keep);
};
struct TrackMapBounds {
    virtual ~TrackMapBounds() = default;
    virtual void Read(float* low, float* high) = 0;
};
struct TrackMapTransform {
    MapArt* volatile target = nullptr;
    TrackMapBounds* volatile bounds = nullptr;
    MapTransformPart scale{}, pan{};
    volatile unsigned char keep = 0;
    static void CalculateSquare(const float* size, const float* place, float* corners);
    void UpdateMap();
    void CalculateBounds(float* const volatile& low, float* const volatile& high);
    void InitializeParts(unsigned stepWord);
    math::Calculation ReciprocalScale();
    void ReadPan(float* pair);
    void Reflow(bool panPart);
    void Commit(const float* pair, bool panPart);
    unsigned Reset(unsigned char retain, bool panPart);
};
}
