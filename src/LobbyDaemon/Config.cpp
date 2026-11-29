// Generated from the original PrintAll log by analysis/gen_config.py. DO NOT EDIT.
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
    { 132, 'H', L"", L"==== path ====" },
    { 156, 'S', L"root-path", L"" },
    { 156, 'S', L"log-path", L"" },
    { 156, 'S', L"config-path", L"" },
    { 156, 'S', L"data-path", L"" },
    { 132, 'H', L"", L"==== certification ====" },
    { 164, 'C', L"cert", L"" },
    { 132, 'H', L"", L"==== system configuration ====" },
    { 141, 'I', L"worker-thread", L"" },
    { 141, 'I', L"dump-type", L"" },
    { 141, 'I', L"timer-interval", L"" },
    { 141, 'I', L"timer-max-time", L"" },
    { 141, 'I', L"wait-time-for-reuse-pool-object", L"" },
    { 141, 'I', L"reserved-lobby-gate-wid-range-min", L"" },
    { 141, 'I', L"reserved-lobby-gate-wid-range-max", L"" },
    { 141, 'I', L"reserved-game-world-wid-range-min", L"" },
    { 141, 'I', L"reserved-game-world-wid-range-max", L"" },
    { 141, 'I', L"type-for-failed-event-object-log", L"" },
    { 132, 'H', L"", L"==== session configuration ====" },
    { 141, 'I', L"max-np-session-count", L"" },
    { 141, 'I', L"max-lobby-gate-session-count", L"" },
    { 141, 'I', L"max-info-gate-session-count", L"" },
    { 141, 'I', L"max-game-world-session-count", L"" },
    { 141, 'I', L"max-management-session-count", L"" },
    { 141, 'I', L"max-postoffice-session-count", L"" },
    { 132, 'H', L"", L"==== network configuration ====" },
    { 141, 'I', L"np-program-id", L"" },
    { 156, 'S', L"np-game-code", L"" },
    { 156, 'S', L"np-app-id", L"" },
    { 156, 'S', L"np-client-app-id", L"" },
    { 148, 'A', L"np-address", L"" },
    { 141, 'I', L"np-port", L"" },
    { 141, 'I', L"world-port", L"" },
    { 141, 'I', L"lobby-gate-port", L"" },
    { 141, 'I', L"manage-port", L"" },
    { 148, 'A', L"post-office-address", L"" },
    { 141, 'I', L"post-office-port", L"" },
    { 132, 'H', L"", L"==== locale configuration ====" },
    { 156, 'S', L"support-languages", L"" },
    { 132, 'H', L"", L"==== lobby configuration ====" },
    { 141, 'I', L"lobby-world-id", L"" },
    { 141, 'I', L"cli-session-hash-count", L"" },
    { 141, 'I', L"init-client-session-count", L"" },
    { 141, 'I', L"lobby-job-hash-count", L"" },
    { 141, 'I', L"init-lobby-job-count", L"" },
    { 141, 'I', L"account-hash-count", L"" },
    { 141, 'I', L"lobby-job-transaction-life-time", L"" },
    { 141, 'I', L"lobby-token-life-time", L"" },
    { 141, 'I', L"world-info-list-update-period", L"" },
    { 141, 'I', L"stop-play-game-world-timeout", L"" },
    { 144, 'B', L"check-ip-mismatch", L"" },
    { 144, 'B', L"store-user-ip-address", L"" },
    { 144, 'B', L"store-game-account-name", L"" },
    { 144, 'B', L"enable-friend-message-notification", L"" },
    { 156, 'S', L"friend-message-recipient-app-id-list", L"" },
    { 144, 'B', L"enable-second-password", L"" },
    { 141, 'I', L"second-password-type", L"" },
    { 144, 'B', L"enable-activity-status", L"" },
    { 141, 'I', L"activity-resting-status-period", L"" },
    { 141, 'I', L"activity-pre-resting-status-period", L"" },
    { 144, 'B', L"enable-np-get-user-info", L"" },
    { 144, 'B', L"enable-content-ban", L"" },
    { 144, 'B', L"enable-rms-inquiry", L"" },
    { 141, 'I', L"content-ban-id-for-jumping-character", L"" },
    { 144, 'B', L"enable-game-time-schedule", L"" },
    { 141, 'I', L"teen-age-boundary", L"" },
    { 144, 'B', L"enable-np-recv-completion-log", L"" },
    { 132, 'H', L"", L"==== character configuration ====" },
    { 141, 'I', L"allowed-min-character-name-length", L"" },
    { 141, 'I', L"allowed-max-character-name-length", L"" },
    { 141, 'I', L"allowed-character-name-space-amount", L"" },
    { 141, 'I', L"character-name-reuse-limit-duration", L"" },
    { 144, 'B', L"wait-character-deletion", L"" },
    { 141, 'I', L"short-term-character-deletion-time", L"" },
    { 141, 'I', L"long-term-character-deletion-time", L"" },
    { 141, 'I', L"long-term-character-deletion-criteria-level", L"" },
    { 141, 'I', L"character-deletion-scheduler-period", L"" },
    { 141, 'I', L"character-deletion-scheduler-concurrent-processing-count", L"" },
    { 141, 'I', L"max-slot-count", L"" },
    { 144, 'B', L"enable-numeric-for-character-name", L"" },
    { 144, 'B', L"force-sentence-case-for-character-name", L"" },
    { 144, 'B', L"enable-multilingual-for-character-name", L"" },
    { 156, 'S', L"forbidden-characters-for-character-name", L"" },
    { 144, 'B', L"enable-jumping-character-creation", L"" },
    { 144, 'B', L"use-jumping-character-creation-quota", L"" },
    { 132, 'H', L"", L"==== guild configuration ====" },
    { 141, 'I', L"allowed-min-guild-name-length", L"" },
    { 141, 'I', L"allowed-max-guild-name-length", L"" },
    { 141, 'I', L"allowed-guild-name-space-amount", L"" },
    { 141, 'I', L"guild-name-reuse-limit-duration", L"" },
    { 144, 'B', L"enable-numeric-for-guild-name", L"" },
    { 144, 'B', L"force-sentence-case-for-guild-name", L"" },
    { 144, 'B', L"enable-multilingual-for-guild-name", L"" },
    { 156, 'S', L"forbidden-characters-for-guild-name", L"" },
    { 132, 'H', L"", L"==== user-name configuration ====" },
    { 144, 'B', L"initial-user-name-enable", L"" },
    { 156, 'S', L"initial-user-name-prefix-list", L"" },
    { 141, 'I', L"allowed-min-user-name-length", L"" },
    { 141, 'I', L"allowed-max-user-name-length", L"" },
    { 144, 'B', L"force-sentence-case-for-user-name", L"" },
    { 144, 'B', L"enable-multilingual-for-user-name", L"" },
    { 132, 'H', L"", L"==== account inventory configuration ====" },
    { 144, 'B', L"use-account-inventory", L"" },
    { 148, 'A', L"account-inventory-adress", L"" },
    { 141, 'I', L"account-inventory-port", L"" },
    { 141, 'I', L"account-inventory-max-session-count", L"" },
    { 132, 'H', L"", L"==== info-gate configuration ====" },
    { 144, 'B', L"use-info-gate", L"" },
    { 141, 'I', L"info-gate-port", L"" },
    { 148, 'A', L"info-gate-public-address", L"" },
    { 141, 'I', L"info-gate-public-port", L"" },
    { 132, 'H', L"", L"==== charge configuration ====" },
    { 144, 'B', L"apply-charge", L"" },
    { 141, 'I', L"free-play-type", L"" },
    { 141, 'I', L"trial-play-limit-level", L"" },
    { 144, 'B', L"limit-not-charge-pc-cafe", L"" },
    { 132, 'H', L"", L"==== grade configuration ====" },
    { 144, 'B', L"use-grade", L"" },
    { 144, 'B', L"use-grade-level", L"" },
    { 141, 'I', L"grade-level-group-id", L"" },
    { 141, 'I', L"game-grade-key-for-get-level", L"" },
    { 144, 'B', L"use-grade-priority-queue", L"" },
    { 141, 'I', L"grade-priority-queue-game-grade-key", L"" },
    { 144, 'B', L"enable-reload-grade-while-return-to-lobby", L"" },
    { 132, 'H', L"", L"==== service configuration ====" },
    { 141, 'I', L"min-lobby-service-item-data-id", L"" },
    { 141, 'I', L"max-lobby-service-item-data-id", L"" },
    { 156, 'S', L"change-character-appearance-item-data-ids", L"" },
    { 156, 'S', L"change-character-sex-item-data-ids", L"" },
    { 156, 'S', L"change-character-race-item-data-ids", L"" },
    { 144, 'B', L"permit-enter-world-in-change-character-appearance", L"" },
    { 156, 'S', L"rename-character-item-data-ids", L"" },
    { 156, 'S', L"rename-character-by-system-item-data-ids", L"" },
    { 156, 'S', L"add-slot-item-data-ids", L"" },
    { 144, 'B', L"enable-change-user-name-service", L"" },
    { 156, 'S', L"change-user-name-item-data-ids", L"" },
    { 144, 'B', L"check-slot-capacity", L"" },
    { 144, 'B', L"enable-auction-escrow-service", L"" },
    { 141, 'I', L"auction-escrow-unit-money", L"" },
    { 156, 'S', L"auction-escrow-money-item-key", L"" },
    { 156, 'S', L"extend-jumping-character-creation-quota-item-data-ids", L"" },
    { 132, 'H', L"", L"==== mileage configuration ====" },
    { 144, 'B', L"enable-mileage", L"" },
    { 141, 'I', L"mileage-deposit-request-code", L"" },
    { 141, 'I', L"mileage-deposit-reason", L"" },
    { 141, 'I', L"mileage-deposit-period", L"" },
    { 141, 'I', L"mileage-schedule-week-count", L"" },
    { 144, 'B', L"enable-mileage-deposit-notification", L"" },
    { 144, 'B', L"enable-mileage-batch-retry-on-startup", L"" },
    { 141, 'I', L"mileage-batch-retry-concurrent-count", L"" },
    { 144, 'B', L"enable-game-mileage", L"" },
    { 141, 'I', L"game-mileage-virtual-currency-id", L"" },
    { 141, 'I', L"game-mileage-deposit-request-code", L"" },
    { 141, 'I', L"game-mileage-deposit-reason-code", L"" },
    { 141, 'I', L"game-mileage-effective-duration-in-days", L"" },
    { 132, 'H', L"", L"==== F2P configuration ====" },
    { 141, 'I', L"game-cash-virtual-currency-id", L"" },
    { 132, 'H', L"", L"==== misc. configuration ====" },
    { 141, 'I', L"export-lobby-stats-file-period", L"" },
    { 156, 'S', L"export-lobby-stats-file-path", L"" },
    { 144, 'B', L"use-perf-monitor", L"" },
    { 132, 'H', L"", L"==== tencent uic ====" },
    { 144, 'B', L"tencent-uic-enable", L"" },
    { 156, 'S', L"tencent-uic-config", L"" },
    { 141, 'I', L"tencent-uic-inverval", L"" },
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
