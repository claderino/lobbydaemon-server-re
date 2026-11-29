#!/usr/bin/env python3
"""Generate LobbyDaemon Config.h/.cpp from the captured original PrintAll log.
The log gives the exact order, per-option log line number and value type."""
import re, os, sys

LOG = sys.argv[1] if len(sys.argv) > 1 else r'C:\serverside_re\lobby\tests\orig_run\analysis_startup.log'
OUT = sys.argv[2] if len(sys.argv) > 2 else r'C:\serverside_re\lobby\src\LobbyDaemon'

def wstr(s):
    return '"' + s.replace('\\', '\\\\').replace('"', '\\"') + '"'

entries = []
for line in open(LOG, encoding='utf-8', errors='replace'):
    m = re.match(r'^[^,]+,DaemonConfig\.cpp,(\d+),\([^)]*\),\[config\], (.*)$', line.rstrip('\n'))
    if not m:
        continue
    lineno, text = int(m.group(1)), m.group(2)
    if text.startswith('====') and text.endswith('===='):
        entries.append(('SECTION', text, lineno))
    else:
        mm = re.match(r'^([^:]+) : (.*)$', text)
        if mm:
            entries.append((lineno, mm.group(1).strip(), mm.group(2)))

TYPE = {141: 'I', 144: 'B', 148: 'A', 156: 'S', 164: 'C'}
rows = []
for e in entries:
    if e[0] == 'SECTION':
        rows.append(('H', '', e[1], e[2]))
    else:
        rows.append((TYPE.get(e[0], 'S'), e[1], e[2], e[0]))

HEADER = r'''// Generated from the original PrintAll log by analysis/gen_config.py. DO NOT EDIT.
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
'''

SOURCE = r'''// Generated from the original PrintAll log by analysis/gen_config.py. DO NOT EDIT.
#include "Config.h"
#include "../BloodLib/Daemon.h"
#include "../BloodLib/Log.h"
#include <shlwapi.h>
#include <stdio.h>

namespace lobby {
SOURCE_FILE("DaemonConfig.cpp");

namespace {
std::wstring AtoW(const std::string& s) {
    if (s.empty()) return std::wstring();
    int n = MultiByteToWideChar(CP_ACP, 0, s.c_str(), (int)s.size(), NULL, 0);
    std::wstring w(n, L'\0');
    if (n > 0) MultiByteToWideChar(CP_ACP, 0, s.c_str(), (int)s.size(), &w[0], n);
    return w;
}
std::string WtoA(const std::wstring& w) {
    if (w.empty()) return std::string();
    int n = WideCharToMultiByte(CP_ACP, 0, w.c_str(), (int)w.size(), NULL, 0, NULL, NULL);
    std::string s(n, '\0');
    if (n > 0) WideCharToMultiByte(CP_ACP, 0, w.c_str(), (int)w.size(), &s[0], n, NULL, NULL);
    return s;
}
bool IsTrue(const std::wstring& v) {
    return _wcsicmp(v.c_str(), L"yes") == 0 || _wcsicmp(v.c_str(), L"true") == 0 || v == L"1";
}
// first single or double quote at/after pos
size_t FindQuote(const std::string& line, size_t pos, char* quoteOut) {
    size_t a = line.find('\'', pos), b = line.find('"', pos);
    if (a == std::string::npos) { *quoteOut = '"'; return b; }
    if (b == std::string::npos) { *quoteOut = '\''; return a; }
    if (a < b) { *quoteOut = '\''; return a; }
    *quoteOut = '"'; return b;
}
}

std::wstring AppConfig::Get(const wchar_t* n, const wchar_t* def) const {
    std::map<std::wstring, std::wstring>::const_iterator it = values.find(n);
    return it == values.end() ? std::wstring(def) : it->second;
}
int AppConfig::GetInt(const wchar_t* n, int def) const {
    std::map<std::wstring, std::wstring>::const_iterator it = values.find(n);
    return it == values.end() ? def : _wtoi(it->second.c_str());
}
bool AppConfig::GetBool(const wchar_t* n, bool def) const {
    std::map<std::wstring, std::wstring>::const_iterator it = values.find(n);
    return it == values.end() ? def : IsTrue(it->second);
}
std::string AppConfig::GetA(const wchar_t* n, const char* def) const {
    std::map<std::wstring, std::wstring>::const_iterator it = values.find(n);
    return it == values.end() ? std::string(def) : WtoA(it->second);
}

static const ConfigEntry kEntries[] = {
__ROWS__
};
static const int kEntryCount = sizeof(kEntries) / sizeof(kEntries[0]);

bool ResolveConfigFile(const wchar_t* configPathOrFile, wchar_t* output, size_t capacity) {
    if (!configPathOrFile || !*configPathOrFile) return false;
    wchar_t path[MAX_PATH * 2];
    wcscpy_s(path, configPathOrFile);
    const wchar_t* ext = PathFindExtensionW(path);
    if (ext && _wcsicmp(ext, L".xml") == 0) { wcscpy_s(output, capacity, path); return true; }
    if (path[wcslen(path) - 1] != L'\\') wcscat_s(path, L"\\");
    wcscat_s(path, L"lobbyd.config.xml");
    wcscpy_s(output, capacity, path);
    return true;
}

bool LoadAppConfig(const wchar_t* file, AppConfig* out) {
    FILE* fp = _wfopen(file, L"rb");
    if (!fp) return false;
    char buffer[8192];
    std::wstring section;
    while (fgets(buffer, sizeof(buffer), fp)) {
        std::string line(buffer);
        size_t p = line.find("<!--");
        if (p != std::string::npos) {
            size_t e = line.find("-->", p + 4);
            if (e != std::string::npos) {
                std::string c = line.substr(p + 4, e - p - 4);
                if (c.find("====") != std::string::npos) section = AtoW(c);
            }
        }
        size_t np = line.find("name");
        if (np == std::string::npos) continue;
        char q;
        size_t q1 = FindQuote(line, np, &q);
        if (q1 == std::string::npos) continue;
        char quote = line[q1++];
        size_t q2 = line.find(quote, q1);
        if (q2 == std::string::npos) continue;
        std::wstring name = AtoW(line.substr(q1, q2 - q1));
        size_t vp = line.find("value", q2);
        if (vp == std::string::npos) continue;
        q1 = FindQuote(line, vp, &q);
        if (q1 == std::string::npos) continue;
        quote = line[q1++];
        q2 = line.find(quote, q1);
        if (q2 == std::string::npos) continue;
        std::wstring value = AtoW(line.substr(q1, q2 - q1));
        out->values[name] = value;
        out->order.push_back(name);
        out->sections.push_back(section);
    }
    fclose(fp);
    for (int i = 0; i < kEntryCount; ++i) {
        const ConfigEntry& e = kEntries[i];
        if (e.type != 'S') { out->lineNos[e.name] = e.lineNo; out->types[e.name] = e.type; }
    }
    return !out->values.empty();
}

void PrintAllConfig(const AppConfig& cfg) {
    for (int i = 0; i < kEntryCount; ++i) {
        const ConfigEntry& e = kEntries[i];
        if (e.type == 'H') {
            blood::LogWrite(1, L"DaemonConfig.cpp", e.lineNo, L"[%s], %s", L"config", e.section.c_str());
            continue;
        }
        std::map<std::wstring, std::wstring>::const_iterator it = cfg.values.find(e.name);
        if (it == cfg.values.end()) continue;
        const wchar_t* shown = it->second.empty() ? L"N/A" : it->second.c_str();
        blood::LogWrite(1, L"DaemonConfig.cpp", e.lineNo, L"[%s], %s : %s", L"config", e.name.c_str(), shown);
    }
}

} // namespace lobby
'''

rowlines = []
for typ, name, value, lineno in rows:
    if typ == 'H':
        rowlines.append('    { %d, \'H\', L"", L%s },' % (lineno, wstr(value)))
    else:
        rowlines.append('    { %d, \'%s\', L%s, L"" },' % (lineno, typ, wstr(name)))

os.makedirs(OUT, exist_ok=True)
open(os.path.join(OUT, 'Config.h'), 'w', encoding='utf-8').write(HEADER)
open(os.path.join(OUT, 'Config.cpp'), 'w', encoding='utf-8').write(SOURCE.replace('__ROWS__', '\n'.join(rowlines)))
print('generated', len(rows), 'entries (', sum(1 for r in rows if r[0] != 'S'), 'options )')
