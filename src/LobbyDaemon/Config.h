// Generated from the original PrintAll log by analysis/gen_config.py. DO NOT EDIT.
#pragma once
#include "../BloodLib/BloodLib.h"
#include <map>
#include <string>
#include <vector>

namespace lobby {

struct ConfigEntry { int lineNo; char type; std::wstring name; std::wstring section; };

struct AppConfig {
    std::map<std::wstring, std::wstring> values;
    std::vector<std::wstring> order;
    std::vector<std::wstring> sections;
    std::map<std::wstring, int> lineNos;
    std::map<std::wstring, char> types;
    bool Has(const wchar_t* n) const { return values.find(n) != values.end(); }
    std::wstring Get(const wchar_t* n, const wchar_t* def = L"") const;
    int GetInt(const wchar_t* n, int def = 0) const;
    bool GetBool(const wchar_t* n, bool def = false) const;
    std::string GetA(const wchar_t* n, const char* def = "") const;
};
bool ResolveConfigFile(const wchar_t* configPathOrFile, wchar_t* output, size_t capacity);
bool LoadAppConfig(const wchar_t* file, AppConfig* out);
void PrintAllConfig(const AppConfig& cfg);
}
