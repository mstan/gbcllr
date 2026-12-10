#pragma once
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <vector>

namespace gbcllr {
// The existing connected harness profile, shared with private desktop review.
// Each process samples only its ordered console's pad at the normal wire tick.
inline std::vector<uint8_t> parse_net_input_profile(std::istream& file,unsigned console) {
    if(console>1)throw std::runtime_error("network input profile console must be 0 or 1");
    std::vector<uint8_t> pads;std::string line;
    while(std::getline(file,line)) {
        std::istringstream in(line);std::string op;if(!(in>>op)||op.starts_with('#'))continue;
        uint64_t count=0;unsigned left=0,right=0;std::string extra;
        if(op!="frames"||!(in>>count>>left>>right)||in>>extra||left>255||right>255||count>1000000-pads.size())
            throw std::runtime_error("network profiles accept bounded frames COUNT LEFT_MASK RIGHT_MASK only");
        pads.insert(pads.end(),size_t(count),uint8_t(console?right:left));
    }
    return pads;
}
inline std::vector<uint8_t> read_net_input_profile(const std::filesystem::path& path,unsigned console) {
    std::ifstream file(path);if(!file)throw std::runtime_error("cannot read network input profile");
    return parse_net_input_profile(file,console);
}
}
