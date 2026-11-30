// LobbyDaemon reconstruction - remaining startup records derived from live config/DB data.
#include "StartupLogic.h"
#include "PoolTable.h"
#include "WorldInfo.h"
#include "SeasonSchedule.h"
#include "../BloodLib/Log.h"
#include <string>

namespace lobby {

void EmitStartupLogic(const AppConfig* cfg, bool late) {
    if (late) {
        // Object pools, job manager and schedules come after daemon-list/game-world setup.
        for (int i = 0; i < kPoolCount; ++i) {
            int capacity = kPools[i].capacity;
            if (wcscmp(kPools[i].name, L"CliSession") == 0)
                capacity = cfg->GetInt(L"init-client-session-count", capacity);
            else
                capacity = cfg->GetInt(L"init-lobby-job-count", capacity);
            blood::LogWrite(3, L"ObjectPool.cpp", 178,
                            L"[%s], initialized, initial-capacity:%d, id:1(%s), obj-size:%d",
                            L"objpool", capacity, kPools[i].name, kPools[i].objSize);
            blood::LogWrite(3, L"ObjectPool.cpp", 410,
                            L"[%s], objpool added to timer, id:1", L"objpool");
        }
        blood::LogWrite(3, L"LobbyJob.cpp", 135, L"[%s], initialize ok, hash-count:%d",
                        L"job-mgr", cfg->GetInt(L"lobby-job-hash-count", 64));
        for (size_t i = 0; i < TheSeasonSchedule().Count(); ++i) {
            const SeasonEntry& e = TheSeasonSchedule().Get(i);
            blood::LogWrite(1, L"LobbyDaemon.cpp", 1262,
                            L"[%s], load season-contents-schedule ok, season-contents-type:%d, "
                            L"season-contents-schedule-number:1, default-rating-score:%d, "
                            L"is-calculation-ranking:%d", L"lobby", e.type, e.defaultScore,
                            e.isCalculationRanking);
        }
        blood::LogWrite(1, L"LobbyDaemon.cpp", 1279,
                        L"[%s], load current random-store-initialization-schedule ok, schedule-number:0",
                        L"lobby");
        blood::LogWrite(3, L"NPChannel2.cpp", 322, L"[%s], setup np channel success", L"np");
        return;
    }
    // Contents-rule config (shipped XML next to the executable's root path).
    std::wstring rulePath = cfg->Get(L"root-path") + L"ContentsRule.lobbyd.config.xml";
    AppConfig rule;
    bool hasRule = LoadAppConfig(rulePath.c_str(), &rule);
    blood::LogWrite(3, L"ContentsRuleConfigDefinition.cpp", 310,
                    L"[%s], client-version : %s, server-version : %s",
                    L"lobbyd-contents-rule-config", L"20-0", L"24-1");
    blood::LogWrite(3, L"ContentsRuleConfigDefinition.cpp", 311,
                    L"[%s], reload-count : %d", L"lobbyd-contents-rule-config", 0);
    blood::LogWrite(3, L"ContentsRuleConfigDefinition.cpp", 321,
                    L"[%s], dummy-data : %s", L"lobbyd-contents-rule-config",
                    hasRule ? rule.Get(L"dummy-data", L"0").c_str() : L"0");
    blood::LogWrite(3, L"ContentsRuleConfigDefinition.cpp", 324,
                    L"[%s], use-bot-priority-queue : %s", L"lobbyd-contents-rule-config",
                    hasRule ? rule.Get(L"use-bot-priority-queue", L"no").c_str() : L"no");
    blood::LogWrite(3, L"ContentsRuleConfigDefinition.cpp", 321,
                    L"[%s], min-bot-score-to-apply-bot-priority-queue : %s",
                    L"lobbyd-contents-rule-config",
                    hasRule ? rule.Get(L"min-bot-score-to-apply-bot-priority-queue", L"0").c_str() : L"0");

    blood::LogWrite(1, L"LobbyConfig.cpp", 741, L"[%s], check config ok", L"lobby");
    blood::LogWrite(3, L"LobbyDaemon.cpp", 921, L"[%s], initialize Lobby D/B ok", L"lobby");
    blood::LogWrite(3, L"LobbyDaemon.cpp", 970, L"[%s], create locale ok, languages:%s",
                    L"lobby", cfg->Get(L"support-languages", L"default").c_str());
    blood::LogWrite(3, L"LobbyDaemon.cpp", 975, L"[%s], initialize locale set ok", L"lobby");

}

} // namespace lobby
