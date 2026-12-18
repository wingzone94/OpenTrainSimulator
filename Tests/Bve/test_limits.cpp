#include "OTBveSecureFs.h"
#include "OTBveImporter.h"
#include <chrono>
#include <filesystem>
#include <fstream>
#include <iostream>
namespace fs=std::filesystem;
using namespace ot::bve;

int main() {
    const auto base=fs::temp_directory_path()/("ot_limits_"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    if (!fs::create_directory(base)) return 2;
    const auto u=base.u8string();
    const std::string root(reinterpret_cast<const char*>(u.data()),u.size());
    int passed=0, failed=0;
    auto check=[&](bool ok,const char* name) {
        if (ok) ++passed;
        else { ++failed; std::cerr<<"FAIL "<<name<<"\n"; }
    };
    auto write=[&](const std::string& path,const std::string& bytes) {
        std::ofstream file(base/path,std::ios::binary);
        file<<bytes;
    };
    ImportLimits lim;
    std::vector<BveDiagnostic> d;
    SecureRootReader reader;
    std::string out;
    auto read=[&](const std::string& path){return reader.readTextFile(path,out,{path,1,1},d);};
    write("scenario.txt","BveTs Scenario 2.00\nRoute = map.txt\n");
    auto preview=[&](const char* code,bool accept) {
        auto result=importBveScenario({root,"scenario.txt"});
        if(result.candidate) return false;
        if(accept) return result.status==ImportStatus::PreviewOnly;
        for(const auto& error:result.diagnostics)
            if(error.code==code && result.status==ImportStatus::Rejected) return true;
        return false;
    };
    for(int delta : {-1,0,1}) {
        bool ok=delta<=0;
        if (!reader.openRoot(root,lim,d)) return 2;
        write("one.txt",std::string(lim.maxSingleFileBytes+delta,'a'));
        check(read("one.txt")==ok,"8 MiB");
        reader.close();
        if (!reader.openRoot(root,lim,d)) return 2;
        write("big.txt",std::string(lim.maxSingleFileBytes,'b'));
        write("part.txt",std::string(lim.maxSingleFileBytes/2,'c'));
        write("last.txt",std::string(lim.maxSingleFileBytes/2+delta,'d'));
        bool prefix=true;
        for(int i=0;i<7;++i) prefix &= read("big.txt");
        prefix &= read("part.txt");
        check(prefix && read("last.txt")==ok,"64 MiB");
        if (!reader.openRoot(root,lim,d)) return 2;
        std::string path="map.txt",norm;
        for(size_t i=1;i<lim.maxDepth+delta;++i) path="a/"+path;
        check(reader.resolveRelative("",path,norm,{},d)==ok,"depth 16");
        write("map.txt","BveTs Map 2.02\n#"+std::string(lim.maxLineBytes-1+delta,'a')+"\n");
        check(preview("E_LIMIT_LINE_LEN",ok),"line 64 KiB");
        std::string commands="BveTs Map 2.02\n";
        for(size_t i=0;i<lim.maxCommands+delta;++i) commands+=i%1000==999?"0;\n":"0;";
        write("map.txt",commands);
        check(preview("E_LIMIT_COMMANDS",ok),"500k commands");
    }
    if (!reader.openRoot(root,lim,d)) return 2;
    for(size_t i=1;i<=lim.maxFiles+1;++i) {
        std::string path=std::to_string(i)+".txt";
        write(path,"test");
        const auto success=read(path);
        if(i>=lim.maxFiles-1) check(success==(i<=lim.maxFiles),"256 files");
    }
    check(!decodeTextToUtf8("\x82","cp932",out,{},d),"truncated CP932");
    check(!decodeTextToUtf8("\xe3\x81","utf-8",out,{},d),"truncated UTF-8");
    check(!decodeTextToUtf8("\x81\x30","shift_jis",out,{},d),"invalid Shift_JIS");
    check(!decodeTextToUtf8("\xc0\xaf","utf-8",out,{},d),"invalid UTF-8");
    reader.close();
    fs::remove_all(base);
    std::cout<<"M5 BVE limits: "<<passed<<" passed, "<<failed<<" failed\n";
    return failed?1:0;
}
