#pragma once
#include <gbcllr/machine.hpp>
#include <gbcllr/title.hpp>
#include <filesystem>
#include <map>
#include <memory>
#include <span>
#include <stdexcept>
#include <string>
#include <variant>
#include <vector>

namespace gbcllr {
template<class T> struct NativeDataArray {
    std::span<const T> values;
    operator const T*()const{return values.data();}
    const T& operator[](size_t i)const{return values[i];}
    const T* begin()const{return values.data();}
    const T* end()const{return values.data()+values.size();}
    size_t size()const{return values.size();}
    const T* data()const{return values.data();}
};
class NativeData {
    using Values=std::variant<std::vector<uint8_t>,std::vector<uint16_t>,std::vector<uint32_t>,std::vector<uint64_t>>;
    std::map<std::string,Values,std::less<>> sections_;
    std::string identity_,checksum_;
public:
    NativeData(std::span<const uint8_t>,std::string_view original);
    std::string_view identity()const{return identity_;}
    std::string_view checksum()const{return checksum_;}
    template<class T> NativeDataArray<T> array(std::string_view name,size_t count)const {
        auto found=sections_.find(name);
        if(found==sections_.end())throw std::runtime_error("Missing native presentation table: "+std::string(name));
        const auto* values=std::get_if<std::vector<T>>(&found->second);
        if(!values||values->size()!=count)throw std::runtime_error("Invalid native presentation table: "+std::string(name));
        return {std::span<const T>(*values)};
    }
};
// The application prepares data from the selected original before constructing
// a machine. Runtime tables are immutable and never part of speculative saves.
void prepare_native_data(const std::filesystem::path& original,const std::filesystem::path& cache);
// This run's preparation failure for an original (empty when none). Stock play
// never needs the data; only a mod that does is refused with this text.
std::string native_data_failure(std::string_view cartridge);
// Original donor cartridges supplied through the shared noninteractive interface.
using NativeDataSourceRequirement=TitleContentSource;
std::span<const NativeDataSourceRequirement> native_data_source_requirements(std::string_view cartridge);
std::string add_native_data_source(const std::filesystem::path& original,std::string_view expected_id={});
void remove_native_data_source(std::string_view id);
// Whether this profile's choice for <id> passed the identity check and is still there.
bool native_data_source_selected(std::string_view id);
std::vector<uint8_t> prepare_legacy_battery(std::string_view cartridge,std::span<const uint8_t> bytes,std::span<const uint8_t> original);
std::string_view native_data_identity(std::string_view kind);
// All entry points enforce the same selected-mod failure contract; the text
// names the control the player has (launcher Mods or command-line options).
enum class NativeDataStart {launcher,command_line};
void require_native_data(std::string_view cartridge,std::span<const NativeFeature> features,
    NativeDataStart start=NativeDataStart::launcher);
}
