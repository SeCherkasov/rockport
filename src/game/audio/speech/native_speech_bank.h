#pragma once
#include "game/audio/nis/native_nis_start_stream.h"
#include "game/audio/speech/native_speech_random.h"
#include <array>
#include <functional>
#include <map>

namespace nfs::audio {
// Owned serialized CSI/EVT/IDX data. No pointer from an archive is executable.
class NativeSpeechBank final {
public:
    struct Request {
        unsigned id=0;
        std::vector<NativeNisStreamSelection> samples;
    };
    using Draw=std::function<unsigned(unsigned,int)>;
    bool Load(const std::filesystem::path& root,std::string_view bank,std::string&);
    bool Prepare(std::string_view event,std::span<const unsigned> masks,const Draw&,
                 Request&,std::string&);
private:
    std::filesystem::path root_;
    std::string bank_;
    std::vector<unsigned char> csi_,evt_,idx_;
    struct Recent {std::vector<unsigned char> values;unsigned cursor=0;};
    std::map<unsigned,Recent> recent_;
};
}
