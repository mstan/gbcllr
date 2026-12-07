#include "native_data.hpp"
#include "mm1_runtime_data.hpp"
#include "mm2_runtime_data.hpp"
#include "mm3_runtime_data.hpp"
#include "mm4_runtime_data.hpp"
#include "mm5_runtime_data.hpp"
#include "yellow_species_tables.hpp"
#include "sml2_color.hpp"
#include "gen1_native_mods.hpp"
#include <gbcllr/diagnostics.hpp>
#include <gbcllr/title.hpp>
#include <algorithm>
#include <array>
#include <stdexcept>
#include <cstdlib>
#include <cstdio>
#include <mutex>
#ifdef _WIN32
#include <windows.h>
#else
#include <cerrno>
#include <unistd.h>
#include <sys/wait.h>
#endif

namespace gbcllr {
namespace {
struct NativeDataKind {
    std::string_view name,checksum,source_identity;
    void (*bind)(const NativeData&);
    std::string_view required_plugin;
    std::vector<uint8_t> (*legacy_battery)(std::string_view,std::span<const uint8_t>,std::span<const uint8_t>);
};
#include "native_data_registry.inc"
const NativeDataKind& data_kind(std::string_view name){
    for(const auto& kind:native_data_kinds)if(kind.name==name)return kind;
    throw std::runtime_error("Unsupported native game-data service: "+std::string(name));
}
std::string hex(std::span<const uint8_t> bytes){constexpr char digits[]="0123456789abcdef";std::string out;for(auto v:bytes){out+=digits[v>>4];out+=digits[v&15];}return out;}
std::string path_text(const std::filesystem::path& path){auto text=path.u8string();return {text.begin(),text.end()};}
uint64_t number(std::span<const uint8_t> data,size_t at,unsigned width){
    if(at>data.size()||width>data.size()-at)throw std::runtime_error("Truncated native presentation data");
    uint64_t value=0;for(unsigned i=0;i<width;++i)value|=uint64_t(data[at+i])<<(8*i);return value;
}
template<class T> std::vector<T> values(std::span<const uint8_t> bytes,size_t count){std::vector<T> out;out.reserve(count);for(size_t i=0;i<count;++i)out.push_back(T(number(bytes,i*sizeof(T),sizeof(T))));return out;}
struct Loaded {std::string rom;std::shared_ptr<const NativeData> data;};
std::map<std::string,Loaded,std::less<>> loaded;
std::map<std::string,std::string,std::less<>> failures; // Original cartridge -> this run's preparation failure.
std::mutex prepare_mutex;
std::map<std::string,std::filesystem::path,std::less<>> content_sources;
std::filesystem::path executable_root(){
#ifdef _WIN32
    std::wstring path(32768,L'\0');auto length=GetModuleFileNameW(nullptr,path.data(),DWORD(path.size()));
    if(!length||length==path.size())throw std::runtime_error("Cannot locate the game application");path.resize(length);return std::filesystem::path(path).parent_path();
#elif defined(__linux__)
    return std::filesystem::canonical("/proc/self/exe").parent_path();
#else
    throw std::runtime_error("Automatic game data preparation is unavailable on this platform");
#endif
}
void run_reader(const std::vector<std::filesystem::path>& args,const std::filesystem::path& log){
#ifdef _WIN32
    auto quote=[](const std::wstring& text){std::wstring out=L"\"";size_t slashes=0;for(auto ch:text){if(ch==L'\\'){++slashes;continue;}if(ch==L'\"'){out.append(slashes*2+1,L'\\');out+=ch;}else{out.append(slashes,L'\\');out+=ch;}slashes=0;}out.append(slashes*2,L'\\');return out+L'\"';};
    std::wstring command;for(const auto& arg:args){if(!command.empty())command+=L' ';command+=quote(arg.native());}
    SECURITY_ATTRIBUTES security{sizeof security,nullptr,TRUE};
    HANDLE output=CreateFileW(log.c_str(),GENERIC_WRITE,FILE_SHARE_READ,&security,CREATE_ALWAYS,FILE_ATTRIBUTE_NORMAL,nullptr);
    if(output==INVALID_HANDLE_VALUE)throw std::runtime_error("Cannot write the game-data preparation log");
    STARTUPINFOW startup{};startup.cb=sizeof startup;startup.dwFlags=STARTF_USESTDHANDLES;startup.hStdOutput=startup.hStdError=output;startup.hStdInput=GetStdHandle(STD_INPUT_HANDLE);
    PROCESS_INFORMATION process{};bool started=CreateProcessW(args.front().c_str(),command.data(),nullptr,nullptr,TRUE,CREATE_NO_WINDOW,nullptr,nullptr,&startup,&process);CloseHandle(output);
    if(!started)throw std::runtime_error("The application's game-data helper is missing or cannot start");
    CloseHandle(process.hThread);WaitForSingleObject(process.hProcess,INFINITE);DWORD code=1;GetExitCodeProcess(process.hProcess,&code);CloseHandle(process.hProcess);
    if(code)throw std::runtime_error("Could not prepare the game's extra graphics; see "+path_text(log));
#else
    auto child=fork();if(child<0)throw std::runtime_error("Cannot start game data preparation");
    if(!child){FILE* output=std::freopen(log.c_str(),"w",stdout);if(!output)_exit(127);dup2(fileno(output),STDERR_FILENO);
        auto libraries=(args.front().parent_path().parent_path()/"lib").string()+":"+(executable_root()/"lib").string();
        if(const char* inherited=std::getenv("LD_LIBRARY_PATH");inherited&&*inherited)libraries+=":"+std::string(inherited);
        if(setenv("LD_LIBRARY_PATH",libraries.c_str(),1))_exit(127);
        std::vector<std::string> strings;for(const auto& arg:args)strings.push_back(arg.string());std::vector<char*> argv;for(auto& arg:strings)argv.push_back(arg.data());argv.push_back(nullptr);execv(argv[0],argv.data());_exit(127);}
    int status=0;while(waitpid(child,&status,0)<0){if(errno!=EINTR)throw std::runtime_error("Cannot wait for game data preparation");}
    if(!WIFEXITED(status)||WEXITSTATUS(status))throw std::runtime_error("Could not prepare the game's extra graphics; see "+path_text(log));
#endif
}
}
NativeData::NativeData(std::span<const uint8_t> input,std::string_view original) {
    if(input.size()<108||input.size()>32*1024*1024+108||!std::equal(input.begin(),input.begin()+8,"GBCDAT01"))throw std::runtime_error("Invalid native presentation data");
    if(hex(input.subspan(8,32))!=original)throw std::runtime_error("Native presentation data belongs to a different cartridge");
    identity_=hex(input.subspan(40,32));auto body=input.subspan(108);
    checksum_=sha256(body);
    if(checksum_!=hex(input.subspan(72,32)))throw std::runtime_error("Damaged native presentation data");
    auto count=number(input,104,4);if(!count||count>2048)throw std::runtime_error("Invalid native presentation section count");
    size_t at=0;
    for(size_t n=0;n<count;++n){
        auto length=number(body,at,2),width=number(body,at+2,1),reserved=number(body,at+3,1),size=number(body,at+4,4),bytes=number(body,at+8,8);at+=16;
        if(!length||length>128||reserved||(width!=1&&width!=2&&width!=4&&width!=8)||size>16*1024*1024/width||bytes!=size*width||at>body.size()||length>body.size()-at)throw std::runtime_error("Invalid native presentation section");
        std::string name(reinterpret_cast<const char*>(body.data()+at),size_t(length));
        if(!std::all_of(name.begin(),name.end(),[](unsigned char c){return (c>='a'&&c<='z')||(c>='0'&&c<='9')||c=='_';}))throw std::runtime_error("Invalid native presentation table name");
        at=(at+size_t(length)+7)&~size_t(7);
        if(at>body.size()||bytes>body.size()-at)throw std::runtime_error("Truncated native presentation table");
        auto data=body.subspan(at,size_t(bytes));Values decoded;
        if(width==1)decoded=values<uint8_t>(data,size_t(size));else if(width==2)decoded=values<uint16_t>(data,size_t(size));else if(width==4)decoded=values<uint32_t>(data,size_t(size));else decoded=values<uint64_t>(data,size_t(size));
        if(!sections_.emplace(std::move(name),std::move(decoded)).second)throw std::runtime_error("Duplicate native presentation table");
        at=(at+size_t(bytes)+7)&~size_t(7);
    }
    if(at!=body.size())throw std::runtime_error("Unexpected native presentation data suffix");
}
std::string_view native_data_identity(std::string_view kind){auto found=loaded.find(kind);return found==loaded.end()?std::string_view{}:found->second.data->identity();}
std::span<const NativeDataSourceRequirement> native_data_source_requirements(std::string_view cartridge){auto title=title_variant(cartridge);return title?title->content_sources:std::span<const NativeDataSourceRequirement>{};}
std::string add_native_data_source(const std::filesystem::path& original,std::string_view expected_id){
    auto path=std::filesystem::absolute(original);auto identity=sha256(read_file(path));
    std::vector<std::string_view> names; // The cartridges this choice could have been.
    for(const auto& title:title_definition().variants)for(const auto& requirement:title.content_sources){
        if(!expected_id.empty()&&expected_id!=requirement.id)continue;
        if(identity==requirement.sha256){
            std::lock_guard guard(prepare_mutex);content_sources.insert_or_assign(std::string(requirement.id),path);failures.clear();return std::string(requirement.id);
        }
        if(std::find(names.begin(),names.end(),requirement.name)==names.end())names.push_back(requirement.name);
    }
    if(names.size()==1)throw std::runtime_error("That file is not "+std::string(names.front())+". Choose your original "+std::string(names.front())+" cartridge.");
    throw std::runtime_error("Choose the original cartridge listed for this mod.");
}
void remove_native_data_source(std::string_view id){std::lock_guard guard(prepare_mutex);content_sources.erase(std::string(id));failures.clear();}
bool native_data_source_selected(std::string_view id){
    std::lock_guard guard(prepare_mutex);auto found=content_sources.find(id);std::error_code error;
    return found!=content_sources.end()&&std::filesystem::is_regular_file(found->second,error);
}
std::string native_data_failure(std::string_view cartridge){
    std::lock_guard guard(prepare_mutex);auto found=failures.find(cartridge);return found==failures.end()?std::string{}:found->second;
}
std::vector<uint8_t> prepare_legacy_battery(std::string_view cartridge,std::span<const uint8_t> bytes,std::span<const uint8_t> original){
    if(auto* title=title_variant(cartridge);title&&!title->native_data.empty())
        if(auto import=data_kind(title->native_data).legacy_battery)return import(cartridge,bytes,original);
    return {bytes.begin(),bytes.end()};
}
void require_native_data(std::string_view cartridge,std::span<const NativeFeature> features,NativeDataStart start){
    const auto* title=title_variant(cartridge);if(!title||title->native_data.empty())return;
    const auto& kind=data_kind(title->native_data);
    const bool needed=std::any_of(features.begin(),features.end(),[&](const auto& feature){
        return kind.required_plugin.empty()?feature.colorization:feature.plugin==kind.required_plugin;
    });
    if(needed){
        // Name the control this player has: launcher Mods, or command-line options.
        const bool launcher=start==NativeDataStart::launcher;
        const std::string off=launcher?"Turn the mod off to play.":"Start without that --mod-package to play.";
        auto failure=native_data_failure(cartridge);
        if(!failure.empty())throw std::runtime_error(failure+". "+off);
        if(native_data_identity(title->native_data).empty()){
            if(!title->content_sources.empty()){
                const std::string name(title->content_sources.front().name);
                throw std::runtime_error(launcher?"Choose your original "+name+" cartridge in Mods, then choose Play.":
                    "Give your original "+name+" cartridge with --content-rom FILE.");
            }
            throw std::runtime_error("This mod's extra game data is unavailable. "+off);
        }
    }
}
void prepare_native_data(const std::filesystem::path& original,const std::filesystem::path& requested_cache){
    std::lock_guard guard(prepare_mutex);
    const auto identity=sha256(read_file(original));const auto* title=title_variant(identity);
    if(!title||title->native_data.empty())return;
    const auto& kind=data_kind(title->native_data);
    auto found=loaded.find(title->native_data);if(found!=loaded.end()&&found->second.rom==identity)return;
    // A failure is logged once and kept for this run; a new content source retries.
    if(auto failed=failures.find(identity);failed!=failures.end())throw std::runtime_error(failed->second);
    try {
    auto cache=requested_cache;
    if(cache.empty()){
#ifdef _WIN32
        const auto* path=_wgetenv(L"LOCALAPPDATA");if(!path||!*path)throw std::runtime_error("Cannot locate game-data storage");cache=std::filesystem::path(path)/"RetroPortingToolKit"/"gbcllr"/identity;
#else
        const char* path=std::getenv("XDG_CACHE_HOME");if(path&&*path)cache=std::filesystem::path(path)/"gbcllr"/identity;else{const char* home=std::getenv("HOME");if(!home||!*home)throw std::runtime_error("Cannot locate game-data storage");cache=std::filesystem::path(home)/".cache"/"gbcllr"/identity;}
#endif
    }
    cache/="native-data";std::filesystem::create_directories(cache);
    auto output=cache/(std::string(title->native_data)+"-"+std::string(title->native_data_revision)+".gbd");
    const auto root=executable_root()/"native-data";
    std::string expected;
    if(!title->dx_mod_package.empty())expected=read_mod_package(executable_root()/title->dx_mod_package,identity).feature.asset_input;
    if(!kind.source_identity.empty())expected=kind.source_identity;
    auto checksum=kind.checksum;
    auto load=[&]{auto data=std::make_shared<NativeData>(read_file(output),identity);if((!expected.empty()&&data->identity()!=expected)||data->checksum()!=checksum)throw std::runtime_error("Game presentation data identity differs");return data;};
    std::shared_ptr<const NativeData> data;
    if(std::filesystem::is_regular_file(output))try{data=load();}catch(const std::exception&){} // Rebuild only disposable derived data.
    if(!data){
        std::filesystem::path source;
        if(!title->content_sources.empty()){
            auto selected=content_sources.find(title->content_sources.front().id);if(selected!=content_sources.end()&&std::filesystem::is_regular_file(selected->second))source=selected->second;
            if(source.empty())return; // Stock Yellow does not require optional content.
        }
#ifdef _WIN32
        auto python=root/"python"/"python.exe";
#else
        auto python=root/"python"/"bin"/"python3";
#endif
        std::vector<std::filesystem::path> arguments{python,"-I","-B",root/"readers"/"prepare_native_data.py","--kind",std::string(title->native_data),"--original",std::filesystem::absolute(original),"--resources",root/"resources","--output",output};
        if(!source.empty()){arguments.emplace_back("--source");arguments.push_back(source);}
        run_reader(arguments,cache/"prepare.log");
        data=load();
    }
    // Each binder validates every typed bound before publishing any table.
    kind.bind(*data);
    loaded.insert_or_assign(std::string(title->native_data),Loaded{identity,std::move(data)});
    }catch(const std::exception& error) {
        // Stock play never needs this data; a mod that does reports this text.
        std::string text=error.what();
        const auto log=diagnostic_failure("Game data preparation failed: "+text);
        if(!log.empty()&&text.find("; see ")==std::string::npos){auto utf8=log.u8string();text+=" (log: "+std::string(utf8.begin(),utf8.end())+")";} // Reader failures already name theirs.
        failures.insert_or_assign(identity,text);
        throw std::runtime_error(text);
    }
}
}
