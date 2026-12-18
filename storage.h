#pragma once

#include <cstdint>
#include <filesystem>
#include <fstream>
#include <string>

#include "record.h"

using namespace std;

const string MAIN_DATA_FILE = "audits.bin";
const string RISK_DATA_FILE = "risk_audits.bin";
const string AUTH_DATA_FILE = "auth.bin";

struct ZagolovokFile {
    char magic[4];
    uint32_t version;
};

void Naiti_gde_we_nakhodimsya(const char* argv0);
filesystem::path PoluchitPut(const string& fileName);
bool fileSuschestvuet(const string& fileName);
ofstream sozdatfile_s_Zagolovkom(const string& fileName, const string& operationName);
ifstream otkrytDlyaChtenia(const string& fileName, const string& operationName);
ofstream otkrytDlyaDozapisi(const string& fileName, const string& operationName);
bool prochitatOneZapis(ifstream& in, KartochkaAudita& zapis, const string& fileName, const string& operationName);
void zapisatOneZapis(ofstream& out, const KartochkaAudita& zapis, const string& fileName, const string& operationName);
void obnovit_file_s_newZapis(const string& tempFile, const string& targetFile, const string& operationName);
void Deletefile(const string& fileName);

