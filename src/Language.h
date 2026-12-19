#pragma once
#include <cstdio>
#include <string_view>

namespace nativefocus {
enum Language { Automatic=0, English=1, Chinese=2 };

inline int languageChoice(int value) {
    return value==English || value==Chinese ? value : Automatic;
}
inline bool useChinese(int choice,bool hostChinese) {
    return choice==Chinese || (languageChoice(choice)==Automatic && hostChinese);
}

inline std::string_view trimSetting(std::string_view s) {
    const auto first=s.find_first_not_of(" \t\r\n");
    if (first==s.npos) return {};
    return s.substr(first,s.find_last_not_of(" \t\r\n")-first+1);
}

// Kerosene writes a flat UTF-8 file, not a sectioned Windows profile.
// Read once at initialization. The host applies language changes on reload.
inline bool readHostLanguage(std::FILE* file) {
    if (!file) return false;
    bool chinese=false,first=true;
    char line[1024];
    while (std::fgets(line,sizeof(line),file)) {
        std::string_view entry(line);
        if (entry.find('\n')==entry.npos && !std::feof(file)) {
            int c;
            do { c=std::fgetc(file); } while (c!='\n' && c!=EOF);
            first=false;
            continue;
        }
        if (first && entry.substr(0,3)=="\xEF\xBB\xBF") entry.remove_prefix(3);
        first=false;
        const auto eq=entry.find('=');
        if (eq!=entry.npos && trimSetting(entry.substr(0,eq))=="language")
            chinese=trimSetting(entry.substr(eq+1))=="zh-CN";
    }
    return chinese;
}
} // namespace nativefocus
