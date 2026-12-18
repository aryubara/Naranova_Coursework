#pragma once

#include <cstddef>
#include <cstdint>
#include <string>

using namespace std;

struct KartochkaAudita {
    uint32_t id = 0;
    char inn[16] = {};
    char companyName[128] = {};
    char auditDate[16] = {};
    uint32_t housesCount = 0;
    uint32_t CountNarusheniy = 0;
    double summaShtrafov = 0.0;
    uint32_t IndexSootvetstviya = 0;
};

size_t poschitatSimvolyUtf8(const string& text);
void skopirovatStrokuVBufer(char* dest, size_t destSize, const string& src);

bool proveritId(uint32_t id, string& prichinaOshibki);
bool proveritInn(const string& inn, string& prichinaOshibki);
bool proveritCompanyName(const string& name, string& prichinaOshibki);
bool proveritDatuAudita(const string& date, string& prichinaOshibki);
bool proveritHousesCount(uint32_t houses, string& prichinaOshibki);
bool proveritKolichestvoNarusheniy(uint32_t violations, string& prichinaOshibki);
bool proveritSummuShtrafov(double fine, string& prichinaOshibki);
bool proverit_IndexSootvetstviya(uint32_t score, string& prichinaOshibki);

bool zapisKorrektna(const KartochkaAudita& zapis);
