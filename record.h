#pragma once

#include <cstddef>
#include <cstdint>
#include <string>

using namespace std;

struct KartochkaAudita {
    uint32_t id = 0;
    char inn[16] = {};
    char companyName[256] = {};
    char auditDate[16] = {};
    uint32_t housesCount = 0;
    uint32_t CountNarusheniy = 0;
    double summaShtrafov = 0.0;
    uint32_t IndexSootvetstviya = 0;

    // Флажки проверки документов и систем ИБ
    bool estReglamentIB = false;
    bool estKontrolBitrix24 = false;
    bool estSredstvaZashchity = false;
    bool estZhurnalIncidentov = false;
};

size_t poschitatSimvolyUtf8(const string& text);
void skopirovatStrokuVBufer(char* dest, size_t destSize, const string& src);

bool proveritId(uint32_t id, string& errorReason);
bool proveritInn(const string& inn, string& errorReason);
bool proveritCompanyName(const string& name, string& errorReason);
bool proveritDatuAudita(const string& date, string& errorReason);
bool proveritHousesCount(uint32_t houses, string& errorReason);
bool proveritKolichestvoNarusheniy(uint32_t violations, string& errorReason);
bool proveritSummuShtrafov(double fine, string& errorReason);
bool proverit_IndexSootvetstviya(uint32_t score, string& errorReason);

uint32_t poschitatIndexPoFlazhkam(const KartochkaAudita& zapis);
int poschitatVypolnennyeFlazhki(const KartochkaAudita& zapis);

bool zapisKorrektna(const KartochkaAudita& zapis);
