#include "auth.h"

#include <QByteArray>
#include <QCryptographicHash>
#include <QRandomGenerator>
#include <filesystem>
#include <fstream>

#include "errors.h"
#include "storage.h"

using namespace std;

static const char MAGIC[4] = {'U', 'K', 'A', 'T'};
static const uint32_t FORMAT_VER = 1;
static string tekushchiyLogin = "auditor";

struct KartochkaAvtorizatsii {
    char magic[4];
    uint32_t version;
    char login[32];
    uint8_t salt[16];
    uint8_t hash[32];
};

// Вычисление SHA-256 от связки (соль + пароль)
static void makeHash(const uint8_t salt[16], const string& password, uint8_t outHash[32]) {
    QByteArray buf;
    buf.append((const char*)salt, 16);
    buf.append(password.c_str(), (int)password.size());

    QByteArray digest = QCryptographicHash::hash(buf, QCryptographicHash::Sha256);
    const char* rawDigest = digest.constData();
    for (int i = 0; i < 32; i++) {
        outHash[i] = (uint8_t)rawDigest[i];
    }
}

bool sozdalsyaParol() {
    return fileSuschestvuet(AUTH_DATA_FILE);
}

bool proverkaNewLogin(const string& login, string& prichinaOshibki) {
    if (login.size() < 3 || login.size() > 31) {
        prichinaOshibki = "Логин должен быть от 3 до 31 символа";
        return false;
    }

    for (size_t i = 0; i < login.size(); i++) {
        char c = login[i];
        bool ok = (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
                  (c >= '0' && c <= '9') || c == '_' || c == '-';
        if (!ok) {
            prichinaOshibki = "Допустимы только латинские буквы, цифры, '_' и '-'";
            return false;
        }
    }
    return true;
}

bool proverkaNewParol(const string& password, string& prichinaOshibki) {
    if (password.size() < 6 || password.size() > 64) {
        prichinaOshibki = "Пароль должен быть от 6 до 64 символов";
        return false;
    }
    return true;
}

void sohranitParol(const string& login, const string& password) {
    KartochkaAvtorizatsii rec = {};
    for (int i = 0; i < 4; i++) {
        rec.magic[i] = MAGIC[i];
    }
    rec.version = FORMAT_VER;
    skopirovatStrokuVBufer(rec.login, sizeof(rec.login), login);

    // Генерируем случайную соль побайтово (16 байт)
    for (int i = 0; i < 16; i++) {
        rec.salt[i] = (uint8_t)QRandomGenerator::system()->bounded(256);
    }
    makeHash(rec.salt, password, rec.hash);

    string tempName = AUTH_DATA_FILE + ".tmp";
    filesystem::path tempPath = PoluchitPut(tempName);

    ofstream out(tempPath, ios::binary | ios::trunc);
    if (!out.is_open()) {
        throw ErrorZapisiFile("Ошибка записи auth.bin", AUTH_DATA_FILE);
    }

    out.write((const char*)&rec, sizeof(rec));
    if (!out.good()) {
        out.close();
        Deletefile(tempName);
        throw ErrorZapisiFile("Ошибка записи auth.bin", AUTH_DATA_FILE);
    }
    out.close();

    obnovit_file_s_newZapis(tempName, AUTH_DATA_FILE, "Ошибка сохранения auth.bin");
}

bool proveritVhod(const string& login, const string& password) {
    if (!fileSuschestvuet(AUTH_DATA_FILE)) {
        throw ErrorOtkrytiaFile("Файл авторизации не найден", AUTH_DATA_FILE);
    }

    filesystem::path path = PoluchitPut(AUTH_DATA_FILE);
    error_code ec;
    if (!filesystem::is_regular_file(path, ec) || filesystem::file_size(path, ec) != sizeof(KartochkaAvtorizatsii)) {
        throw ErrorFormataFile("Неверный формат файла", AUTH_DATA_FILE);
    }

    ifstream in(path, ios::binary);
    KartochkaAvtorizatsii rec = {};
    if (!in.is_open() || !in.read((char*)&rec, sizeof(rec))) {
        throw ErrorFormataFile("Ошибка чтения файла", AUTH_DATA_FILE);
    }

    // Проверяем сигнатуру и версию файла
    for (int i = 0; i < 4; i++) {
        if (rec.magic[i] != MAGIC[i]) {
            throw ErrorFormataFile("Поврежденный файл авторизации", AUTH_DATA_FILE);
        }
    }
    if (rec.version != FORMAT_VER) {
        throw ErrorFormataFile("Поврежденный файл авторизации", AUTH_DATA_FILE);
    }

    rec.login[sizeof(rec.login) - 1] = '\0';

    uint8_t checkHash[32] = {};
    makeHash(rec.salt, password, checkHash);

    if (string(rec.login) != login) {
        return false;
    }

    for (int i = 0; i < 32; i++) {
        if (rec.hash[i] != checkHash[i]) {
            return false;
        }
    }
    tekushchiyLogin = login;
    return true;
    
}
string poluchitTekushchiyLogin() {
    return tekushchiyLogin;
}
