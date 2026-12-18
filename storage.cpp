#include "storage.h"

#include <filesystem>

#include "errors.h"

using namespace std;

static const char MAGIC[4] = {'U', 'K', 'A', 'U'};
static const uint32_t FORMAT_VER = 1;
static filesystem::path baseDir = ".";

void Naiti_gde_we_nakhodimsya(const char* argv0) {
    if (argv0 != nullptr && argv0[0] != '\0') {
        error_code ec;
        filesystem::path exeDir = filesystem::path(argv0).parent_path();
        if (!exeDir.empty() && filesystem::is_directory(exeDir, ec)) {
            baseDir = exeDir;
        }
    }
}

filesystem::path PoluchitPut(const string& fileName) {
    return baseDir / fileName;
}

bool fileSuschestvuet(const string& fileName) {
    error_code ec;
    return filesystem::exists(PoluchitPut(fileName), ec);
}

ofstream sozdatfile_s_Zagolovkom(const string& fileName, const string& operationName) {
    ofstream out(PoluchitPut(fileName), ios::binary | ios::trunc);
    if (!out.is_open()) {
        throw ErrorZapisiFile(operationName, fileName);
    }

    ZagolovokFile header = {};
    for (int i = 0; i < 4; i++) {
        header.magic[i] = MAGIC[i];
    }
    header.version = FORMAT_VER;

    out.write((const char*)&header, sizeof(header));
    if (!out.good()) {
        out.close();
        throw ErrorZapisiFile(operationName, fileName);
    }
    return out;
}

ifstream otkrytDlyaChtenia(const string& fileName, const string& operationName) {
    if (!fileSuschestvuet(fileName)) {
        throw ErrorOtkrytiaFile(operationName, fileName);
    }

    ifstream in(PoluchitPut(fileName), ios::binary);
    ZagolovokFile header = {};
    if (!in.is_open() || !in.read((char*)&header, sizeof(header))) {
        throw ErrorFormataFile(operationName, fileName);
    }

    for (int i = 0; i < 4; i++) {
        if (header.magic[i] != MAGIC[i]) {
            throw ErrorFormataFile(operationName, fileName);
        }
    }
    if (header.version != FORMAT_VER) {
        throw ErrorFormataFile(operationName, fileName);
    }

    return in;
}

ofstream otkrytDlyaDozapisi(const string& fileName, const string& operationName) {
    if (!fileSuschestvuet(fileName)) {
        return sozdatfile_s_Zagolovkom(fileName, operationName);
    }

    ifstream checkStream = otkrytDlyaChtenia(fileName, operationName);
    checkStream.close();

    ofstream out(PoluchitPut(fileName), ios::binary | ios::app);
    if (!out.is_open()) {
        throw ErrorZapisiFile(operationName, fileName);
    }
    return out;
}

bool prochitatOneZapis(ifstream& in, KartochkaAudita& zapis, const string& fileName, 
    const string& operationName) {
    zapis = {};
    in.read((char*)&zapis, sizeof(KartochkaAudita));

    if (in.eof() && in.gcount() == 0) {
        return false;
    }

    if (!in.good() || in.gcount() != sizeof(KartochkaAudita) || !zapisKorrektna(zapis)) {
        throw ErrorFormataFile(operationName, fileName);
    }

    return true;
}

void zapisatOneZapis(ofstream& out, const KartochkaAudita& zapis, const string& fileName, const string& operationName) {
    out.write((const char*)&zapis, sizeof(KartochkaAudita));
    if (!out.good()) {
        throw ErrorZapisiFile(operationName, fileName);
    }
}

void obnovit_file_s_newZapis(const string& tempFile, const string& targetFile, const string& operationName) {
    error_code ec;
    filesystem::rename(PoluchitPut(tempFile), PoluchitPut(targetFile), ec);
    if (ec) {
        Deletefile(tempFile);
        throw ErrorZapisiFile(operationName, targetFile);
    }
}

void Deletefile(const string& fileName) {
    error_code ec;
    filesystem::remove(PoluchitPut(fileName), ec);
}
