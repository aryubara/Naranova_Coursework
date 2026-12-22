#include "record.h"

#include <QString>
#include <cstring>

using namespace std;

size_t poschitatSimvolyUtf8(const string& text) {
    const char* bytes = text.c_str();
    QString qtText = QString::fromUtf8(bytes);
    size_t count = (size_t)qtText.size();
    return count;
}

void skopirovatStrokuVBufer(char* dest, size_t destSize, const string& src) {
    if (destSize == 0) {
        return;
    }

    for (size_t i = 0; i < destSize; i++) {
        dest[i] = '\0';
    }

    size_t maxLen = destSize - 1;
    size_t count = src.size();
    if (count > maxLen) {
        count = maxLen;
    }
    
    for (size_t i = 0; i < count; i++) {
        dest[i] = src[i];
    }
}


bool proveritId(uint32_t id, string& prichinaOshibki) {
    if (id == 0) {
        prichinaOshibki = "ID должен быть больше 0";
        return false;
    }
    return true;
}

bool proveritInn(const string& inn, string& errorReason) {
    if (inn.size() != 10) {
        errorReason = "ИНН должен состоять из 10 цифр";
        return false;
    }
    for (size_t i = 0; i < inn.size(); i++) {
        if (inn[i] < '0' || inn[i] > '9') {
            errorReason = "ИНН должен содержать только цифры";
            return false;
        }
    }

    // Проверка контрольной суммы ИНН по алгоритму ФНС (10-я цифра)
    int weights[9] = {2, 4, 10, 3, 5, 9, 4, 6, 8};
    int sum = 0;
    for (int i = 0; i < 9; i++) {
        sum += (inn[i] - '0') * weights[i];
    }
    int controlDigit = (sum % 11) % 10;
    int lastDigit = inn[9] - '0';

    if (controlDigit != lastDigit) {
        errorReason = "неверная контрольная сумма ИНН (не прошел проверку ФНС)";
        return false;
    }

    return true;
}

bool proveritCompanyName(const string& name, string& errorReason) {
    size_t len = poschitatSimvolyUtf8(name);
    if (len == 0) {
        errorReason = "название УК не может быть пустым";
        return false;
    }
    if (len > 120 || name.size() >= 256) {
        errorReason = "название УК не должно превышать 120 символов";
        return false;
    }
    return true;
}

bool proveritDatuAudita(const string& date, string& prichinaOshibki) {
    if (date.size() != 10 || date[4] != '-' || date[7] != '-') {
        prichinaOshibki = "неверный формат даты (нужно ГГГГ-ММ-ДД)";
        return false;
    }
    for (size_t i = 0; i < date.size(); i++) {
        if (i == 4 || i == 7) {
            continue;
        }
        if (date[i] < '0' || date[i] > '9') {
            prichinaOshibki = "дата должна содержать только цифры и дефисы";
            return false;
        }
    }

    int year = stoi(date.substr(0, 4));
    int month = stoi(date.substr(5, 2));
    int day = stoi(date.substr(8, 2));

    if (year < 2000 || year > 2100) {
        prichinaOshibki = "год должен быть от 2000 до 2100";
        return false;
    }
    if (month < 1 || month > 12) {
        prichinaOshibki = "некорректный месяц";
        return false;
    }

    int daysInMonth[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    // Проверка на високосный год
    if ((year % 4 == 0 && year % 100 != 0) || (year % 400 == 0)) {
        daysInMonth[1] = 29;
    }

    if (day < 1 || day > daysInMonth[month - 1]) {
        prichinaOshibki = "некорректный день месяца";
        return false;
    }
    return true;
}

bool proveritHousesCount(uint32_t houses, string& prichinaOshibki) {
    if (houses < 1 || houses > 10000) {
        prichinaOshibki = "количество домов должно быть от 1 до 10000";
        return false;
    }
    return true;
}

bool proveritKolichestvoNarusheniy(uint32_t violations, string& prichinaOshibki) {
    if (violations > 1000) {
        prichinaOshibki = "количество нарушений не может превышать 1000";
        return false;
    }
    return true;
}

bool proveritSummuShtrafov(double fine, string& prichinaOshibki) {
    if (fine < 0.0 || fine > 1000000000000.0) {
        prichinaOshibki = "некорректная сумма штрафа";
        return false;
    }
    return true;
}

bool proverit_IndexSootvetstviya(uint32_t score, string& prichinaOshibki) {
    if (score > 100) {
        prichinaOshibki = "индекс соответствия должен быть от 0 до 100";
        return false;
    }
    return true;
}
int poschitatVypolnennyeFlazhki(const KartochkaAudita& zapis) {
    int count = 0;
    if (zapis.estReglamentIB) count++;
    if (zapis.estKontrolBitrix24) count++;
    if (zapis.estSredstvaZashchity) count++;
    if (zapis.estZhurnalIncidentov) count++;
    return count;
}

uint32_t poschitatIndexPoFlazhkam(const KartochkaAudita& zapis) {
    int score = poschitatVypolnennyeFlazhki(zapis) * 20;

    // Дополнительно до 20 баллов за отсутствие нарушений
    int bonusZaNarusheniya = 20 - (int)(zapis.CountNarusheniy * 4);
    if (bonusZaNarusheniya > 0) {
        score += bonusZaNarusheniya;
    }

    if (score < 0) score = 0;
    if (score > 100) score = 100;
    return (uint32_t)score;
}

bool zapisKorrektna(const KartochkaAudita& zapis) {
    string reason;
    if (!proveritId(zapis.id, reason)) return false;
    if (!proveritInn(zapis.inn, reason)) return false;
    if (!proveritCompanyName(zapis.companyName, reason)) return false;
    if (!proveritDatuAudita(zapis.auditDate, reason)) return false;
    if (!proveritHousesCount(zapis.housesCount, reason)) return false;
    if (!proveritKolichestvoNarusheniy(zapis.CountNarusheniy, reason)) return false;
    if (!proveritSummuShtrafov(zapis.summaShtrafov, reason)) return false;
    if (!proverit_IndexSootvetstviya(zapis.IndexSootvetstviya, reason)) return false;
    return true;
}
