#pragma once

#include <cstddef>
#include <cstdint>
#include <functional>
#include <string>
#include <vector>

#include "record.h"

using namespace std;

enum class PoleSortirovki { Inn, CompanyName, AuditDate, CountNarusheniy, summaShtrafov, IndexSootvetstviya };

enum class FilterType { Max_Index, Min_Narusheniya, Min_Shtraf };

struct StrokaRiska_vOtchete {
    KartochkaAudita zapis;
    double narusheniyNaDom = 0.0;
    string riskLevel;
};

struct ItogiRiskov {
    size_t totalCompanies = 0;
    double sredniyIndex = 0.0;
    double summaVsekhShtrafov = 0.0;
    size_t CountCompanies_sVysokimRiskom = 0;
    double protsentVysokogoRiska = 0.0;
    bool estKompaniyaDlyaProverki = false;
    KartochkaAudita kompaniyaDlyaProverki{};
    vector<StrokaRiska_vOtchete> spisokCompanies;
};

size_t obrabotatKazhduyuZapis(const string& fileName, const string& operationName,
                         const function<void(const KartochkaAudita&)>& callback);
size_t poluchitCountZapisey(const string& fileName);
bool naytiZapisPoNomeru(const string& fileName, size_t oneBasedIndex, KartochkaAudita& outRecord,
                       const string& operationName);

size_t dobavitZapisVFail_vEnd(const string& fileName, KartochkaAudita zapis);
void obnovitZapisVFaile(const string& fileName, size_t oneBasedIndex, const KartochkaAudita& updatedRecord);
void udalitZapisIzFaila(const string& fileName, size_t oneBasedIndex);

size_t naytiZapisiPoInn(const string& fileName, const string& inn, const function<void(const KartochkaAudita&)>& onMatch);
size_t naytiZapisiPoNazvaniyu(const string& fileName, const string& namePart,
                                const function<void(const KartochkaAudita&)>& onMatch);
size_t sformirovatFailRiska(const string& sourceFile, const string& targetFile);

vector<KartochkaAudita> poluchitOtsortirovannyeZapisi(const string& fileName, PoleSortirovki PoleSortirovki, bool ascending);
vector<KartochkaAudita> poluchitOtfiltrovannyeZapisi(const string& fileName, FilterType filterType, double threshold);

ItogiRiskov rasschitat_Riski(const string& fileName, uint32_t scoreThreshold);
void exportOtchetRiskovVTextFile(const string& filePath, uint32_t scoreThreshold, const ItogiRiskov& summary);
size_t exportZapisiVJsonFile(const string& sourceFile, const string& jsonFilePath);
size_t importZapisi_IzJsonFile(const string& jsonFilePath, const string& targetFile);

