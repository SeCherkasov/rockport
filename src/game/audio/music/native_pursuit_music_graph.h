#pragma once

#include <array>
#include <cstdint>
#include <span>
#include <string>
#include <vector>

namespace nfs::audio {

// Serialized PFData graph only. The caller owns the map and supplies the
// existing SoundAI Control value; police heat is not this control.
class NativePursuitMusicGraph final {
public:
    bool Load(std::span<const std::uint8_t> map, std::string& error);
    bool Begin(unsigned arrangement, std::string& error);
    void SetControl(std::int8_t control);
    bool Event(unsigned key, std::string& error);
    // Returns a zero-based MUS segment, or -1 after the authored graph ends.
    bool NextSegment(int& segment, std::string& error);
    // Active channel level of the authored Ambience event, before device gain.
    float VolumeAt(double elapsedMilliseconds) const;
    int CurrentNode() const { return node_; }
    unsigned Revision() const { return revision_; }
    struct Signal { unsigned key; int first, second; };
    std::vector<Signal> TakeSignals();
private:
    std::span<const std::uint8_t> map_;
    std::vector<int> named_;
    int node_=-1, repeatNode_=-1;
    unsigned packed_=0x01f00000u, revision_=0;
    int volumeStart_=127, volumeTarget_=127;
    unsigned volumeDuration_=0;
    std::uint8_t control_=0;
    std::int8_t receivedControl_=0;
    bool firstSegment_=false,loaded_=false;
    std::vector<Signal> signals_;
    std::vector<unsigned> pendingEvents_;
    bool FlushEvents(std::string& error);
    bool Range(std::size_t offset,std::size_t bytes) const;
    unsigned Word(std::size_t offset) const;
    unsigned Half(std::size_t offset) const;
    bool Node(int id,std::size_t& offset,std::string& error) const;
    bool Property(int property,unsigned kind,int& value,std::string& error) const;
    bool Lookup(int id,int control,int& result,std::string& error);
    bool Remap(int previous,int wanted,int& result,std::string& error) const;
    bool Walk(int previous,int wanted,int& result,std::string& error);
    bool Dispatch(unsigned key,std::string& error);
};
} // namespace nfs::audio
