// Compile from build/tests with MSVC; executes the production translation.cpp.
#include <cassert>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>
#include "translation_under_test.cpp"

static std::string testRoot;
std::string GetCurrentModulePath(){ return testRoot; }
void write_text_to_log_file(const std::string&){ }

static void put(const std::string& bytes){
    std::ofstream f(testRoot + "Enhanced Native Trainer/translation.ini", std::ios::binary);
    f << bytes;
}

int main(int argc, char** argv){
    assert(argc == 3);
    testRoot = std::string(argv[1]) + "/";
    std::filesystem::create_directories(testRoot + "Enhanced Native Trainer");
    const auto iniPath = testRoot + "Enhanced Native Trainer/translation.ini";
    assert(tr("Early", "Before load") == "Before load");
    assert(!std::filesystem::exists(iniPath));

    put("\xef\xbb\xbf; comment\r\n [ignored section]\r\n"
        " Key =  prefix \r\nEmpty=\r\nWhitespace=   \r\n"
        "Equals=a=b\r\nHash=#literal;value\r\n"
        "A.Normal=regular\r\nB.Normal=standard\r\n");
    load_translations();
    assert(tr("Key", "wrong") == "  prefix ");
    assert(tr("Empty", "fallback") == "fallback");
    assert(tr("Whitespace", "fallback") == "fallback");
    assert(tr("Equals", "wrong") == "a=b");
    assert(tr("Hash", "wrong") == "#literal;value");
    const std::vector<std::string> original{ "Normal", "Untranslated" };
    auto a = tr_captions("A",original);
    auto b = tr_captions("B",original);
    assert(a[0] == "regular" && b[0] == "standard");
    assert(a[1] == "Untranslated" && original[0] == "Normal");
    // Discovering another key rewrites the INI: whitespace/empty entries survive.
    assert(tr("Added", " leading and trailing ") == " leading and trailing ");
    load_translations();
    assert(tr("Key", "wrong") == "  prefix ");
    assert(tr("Added", "wrong") == " leading and trailing ");
    assert(tr("Empty", "fallback") == "fallback");

    std::filesystem::copy_file(argv[2],iniPath,std::filesystem::copy_options::overwrite_existing);
    load_translations();
    const std::pair<const char*,const char*> expected[] = {
#include "expected.inc"
    };
    for(const auto& e:expected) assert(tr(e.first,"MISSING") == e.second);
    assert(tr("AnimsMenu.LoadingClipsetPrefix", "wrong").back() == ' ');
    assert(tr_caption("Options.WORLD_RADAR_MAP_CAPTIONS", "Normal") == u8"标准");
    assert(tr_caption("InteriorCustomizationMenu", "Normal") == u8"普通");
    assert(tr("VehModMenu.Front", "wrong") == u8"前轮");
    // Missing file after a reload must clear old translations and fall back.
    std::filesystem::remove(iniPath);
    load_translations();
    assert(tr("VehModMenu.Front", "Front") == "Front");
    assert(std::filesystem::exists(iniPath));
    std::cout << "PASS: production loader, all " << std::size(expected)
              << " translations, UTF-8, BOM/CRLF, whitespace, persistence, "
                 "context separation, owned lists, missing-file and blank fallback\n";
}
