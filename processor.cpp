#include "processor.h"

#include <cstring>
#include <fstream>
#include <iomanip>
#include <sstream>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>


#include "errors.h"
#include "storage.h"

#include "ui_dialogs.h"

using namespace std;

size_t obrabotatKazhduyuZapis(const string &fileName, const string &operationName,
                         const function<void(const KartochkaAudita &)> &action) {
    ifstream in = otkrytDlyaChtenia(fileName, operationName);

    size_t count_zapisei = 0;
    KartochkaAudita rec = {};
    //пока в файле не закончились записи
    while (prochitatOneZapis(in, rec, fileName, operationName)) {
        action(rec);//делает с каточкой что попросили при входе
        count_zapisei++;
    }
    return count_zapisei;
}

size_t poluchitCountZapisey(const string &fileName) {
    if (!fileSuschestvuet(fileName)) {
        return 0;
    }

    ifstream in = otkrytDlyaChtenia(fileName, "Подсчет записей");
    size_t count_zapisei = 0;
    KartochkaAudita rec = {};
    while (prochitatOneZapis(in, rec, fileName, "Подсчет записей")) {
        count_zapisei++;
    }
    return count_zapisei;
}

bool naytiZapisPoNomeru(const string &fileName, size_t nuzhniyIndex, KartochkaAudita &outZapis,
                       const string &operationName) {
    if (nuzhniyIndex == 0) {
        return false;
    }

    ifstream in = otkrytDlyaChtenia(fileName, operationName);
    size_t currentIndex = 0;
    KartochkaAudita rec = {};
    while (prochitatOneZapis(in, rec, fileName, operationName)) {
        currentIndex++;
        if (currentIndex == nuzhniyIndex) {
            outZapis = rec;
            return true;
        }
    }
    return false;
}

size_t dobavitZapisVFail_vEnd(const string &fileName, KartochkaAudita zapis) {
    const string operation = "Добавление записи";
    size_t count_zapisei = 0;
    uint32_t maxId = 0;

    if (fileSuschestvuet(fileName)) {
        ifstream in = otkrytDlyaChtenia(fileName, operation);
        KartochkaAudita rec = {};
        while (prochitatOneZapis(in, rec, fileName, operation)) {
            count_zapisei++;
            if (rec.id > maxId) {
                maxId = rec.id;
            }
        }
    }

    zapis.id = maxId + 1;

    ofstream out = otkrytDlyaDozapisi(fileName, operation);
    zapisatOneZapis(out, zapis, fileName, operation);
    out.flush();//сохранить карточку прямо сейчас в файл audits.bin
    if (!out.good()) {
        out.close();
        throw ErrorZapisiFile(operation, fileName);
    }
    out.close();

    return count_zapisei + 1;
}

void obnovitZapisVFaile(const string &fileName, size_t nyzhniyIndex, const KartochkaAudita &updatedZapis) {
    const string operation = "Изменение записи";
    const string tempFile = fileName + ".tmp";

    ifstream in = otkrytDlyaChtenia(fileName, operation);
    ofstream out = sozdatfile_s_Zagolovkom(tempFile, operation);

    bool found = false;
    size_t currentIndex = 0;
    KartochkaAudita rec = {};
    try {
        while (prochitatOneZapis(in, rec, fileName, operation)) {
            currentIndex++;
            if (currentIndex == nyzhniyIndex) {
                KartochkaAudita modified = updatedZapis;
                modified.id = rec.id; // Оставляем старый ID записи
                zapisatOneZapis(out, modified, tempFile, operation);
                found = true;
            } else {
                zapisatOneZapis(out, rec, tempFile, operation);
            }
        }
        out.flush();
        if (!out.good()) {
            throw ErrorZapisiFile(operation, tempFile);
        }
    } catch (...) { //поймать любую ошибку
        in.close();
        out.close();
        Deletefile(tempFile);
        throw;
    }

    in.close();
    out.close();

    if (!found) {
        Deletefile(tempFile);
        throw Obschaya_errorProgram("Запись № " + to_string(nyzhniyIndex) + " не найдена");
    }

    obnovit_file_s_newZapis(tempFile, fileName, operation);
}

void udalitZapisIzFaila(const string &fileName, size_t nyzhniyIndex) {
    const string operation = "Удаление записи";
    const string tempFile = fileName + ".tmp";

    ifstream in = otkrytDlyaChtenia(fileName, operation);
    ofstream out = sozdatfile_s_Zagolovkom(tempFile, operation);

    bool found = false;
    size_t currentIndex = 0;
    KartochkaAudita rec = {};
    try {
        while (prochitatOneZapis(in, rec, fileName, operation)) {
            currentIndex++;
            if (currentIndex == nyzhniyIndex) {
                found = true;
                continue; 
            }
            zapisatOneZapis(out, rec, tempFile, operation);
        }
        out.flush();
        if (!out.good()) {
            throw ErrorZapisiFile(operation, tempFile);
        }
    } catch (...) {
        in.close();
        out.close();
        Deletefile(tempFile);
        throw;
    }

    in.close();
    out.close();

    if (!found) {
        Deletefile(tempFile);
        throw Obschaya_errorProgram("Запись № " + to_string(nyzhniyIndex) + " не найдена");
    }

    obnovit_file_s_newZapis(tempFile, fileName, operation);
}
size_t naytiZapisiPoInn(const string &fileName, const string &inn,
                          const function<void(const KartochkaAudita &)> &prisovpadeniy) {
    ifstream in = otkrytDlyaChtenia(fileName, "Поиск по ИНН");
    size_t sovpadeniy = 0;
    KartochkaAudita rec = {};

    while (prochitatOneZapis(in, rec, fileName, "Поиск по ИНН")) {
        if (strcmp(rec.inn, inn.c_str()) == 0) {
            prisovpadeniy(rec);
            sovpadeniy++;
        }
    }
    return sovpadeniy;
}
size_t naytiZapisiPoNazvaniyu(const string &fileName, const string &namePart,
                                const function<void(const KartochkaAudita &)> &onMatch) {
    ifstream in = otkrytDlyaChtenia(fileName, "Поиск по названию");
    size_t matched = 0;
    KartochkaAudita rec = {};
    QString query = vStrokuQt(namePart).toLower();

    while (prochitatOneZapis(in, rec, fileName, "Поиск по названию")) {
        QString company = vStrokuQt(rec.companyName).toLower();
        if (company.contains(query)) {
            onMatch(rec);
            matched++;
        }
    }
    return matched;
}


size_t sformirovatFailRiska(const string &file_istochik, const string &itogoviy_file) {
    const string operation = "Формирование файла риска";
    const string tempFile = itogoviy_file + ".tmp";

    ifstream in = otkrytDlyaChtenia(file_istochik, operation);
    ofstream out = sozdatfile_s_Zagolovkom(tempFile, operation);

    size_t otobrano_companys = 0;
    KartochkaAudita rec = {};
    try {
        while (prochitatOneZapis(in, rec, file_istochik, operation)) {
            if (rec.IndexSootvetstviya < 60 || rec.CountNarusheniy >= 5) {
                zapisatOneZapis(out, rec, tempFile, operation);
                otobrano_companys++;
            }
        }
        out.flush();
        if (!out.good()) {
            throw ErrorZapisiFile(operation, tempFile);
        }
    } catch (...) {
        in.close();
        out.close();
        Deletefile(tempFile);
        throw;
    }

    in.close();
    out.close();

    obnovit_file_s_newZapis(tempFile, itogoviy_file, operation);
    return otobrano_companys;
}

static vector<KartochkaAudita> zagruzitVseZapisi_vMassiv(const string &fileName, const string &operation) {
    ifstream in = otkrytDlyaChtenia(fileName, operation);
    vector<KartochkaAudita> list;
    KartochkaAudita rec = {};
    while (prochitatOneZapis(in, rec, fileName, operation)) {
        list.push_back(rec);
    }
    return list;
}

static bool sravnitZapisi_pravilno_stoyat(const KartochkaAudita &a, const KartochkaAudita &b, PoleSortirovki kriteriy, bool poVozrastaniyu) {
    /*если a < b -> -1
      если a > b -> 1
      если a = b -> 0*/
    int resultat = 0;
    switch (kriteriy) {
    case PoleSortirovki::Inn:
        resultat = strcmp(a.inn, b.inn);
        break;
    case PoleSortirovki::CompanyName:
        resultat = strcmp(a.companyName, b.companyName);
        break;
    case PoleSortirovki::AuditDate:
        resultat = strcmp(a.auditDate, b.auditDate);
        break;
    case PoleSortirovki::CountNarusheniy:
        if (a.CountNarusheniy < b.CountNarusheniy)
            resultat = -1;
        else if (a.CountNarusheniy > b.CountNarusheniy)
            resultat = 1;
        break;
    case PoleSortirovki::summaShtrafov:
        if (a.summaShtrafov < b.summaShtrafov)
            resultat = -1;
        else if (a.summaShtrafov > b.summaShtrafov)
            resultat = 1;
        break;
    case PoleSortirovki::IndexSootvetstviya:
        if (a.IndexSootvetstviya < b.IndexSootvetstviya)
            resultat = -1;
        else if (a.IndexSootvetstviya > b.IndexSootvetstviya)
            resultat = 1;
        break;
    }

    if (poVozrastaniyu == true) {
        return resultat < 0;
    } else {
        return resultat > 0;
    }
}

vector<KartochkaAudita> poluchitOtsortirovannyeZapisi(const string &fileName, PoleSortirovki kriteriy, bool poVozrastaniyu) {
    vector<KartochkaAudita> zapisi = zagruzitVseZapisi_vMassiv(fileName, "Сортировка записей");

    for (size_t i = 0; i < zapisi.size(); i++) {//фиксирует строчку
        for (size_t j = i + 1; j < zapisi.size(); j++) {/*сравнивает текущ строчку с фиксированной
                                                           (меняет местами если нужно)*/
            if (!sravnitZapisi_pravilno_stoyat(zapisi[i], zapisi[j], kriteriy, poVozrastaniyu)) {
                KartochkaAudita temp = zapisi[i];
                zapisi[i] = zapisi[j];
                zapisi[j] = temp;
            }
        }
    }

    return zapisi;
}
vector<KartochkaAudita> poluchitOtfiltrovannyeZapisi(const string &fileName, FilterType filterType, double porog) {
    vector<KartochkaAudita> all = zagruzitVseZapisi_vMassiv(fileName, "Фильтрация записей");
    vector<KartochkaAudita> result;

    for (size_t i = 0; i < all.size(); i++) {
        KartochkaAudita rec = all[i];
        bool sovpadenie = false;

        switch (filterType) {
        case FilterType::Max_Index:
            if (rec.IndexSootvetstviya <= porog) {
                sovpadenie = true;
            }
            break;
        case FilterType::Min_Narusheniya:
            if (rec.CountNarusheniy >= porog) {
                sovpadenie = true;
            }
            break;
        case FilterType::Min_Shtraf:
            if (rec.summaShtrafov >= porog) {
                sovpadenie = true;
            }
            break;
        }

        if (sovpadenie == true) {
            result.push_back(rec);
        }
    }

    return result;
}

ItogiRiskov rasschitat_Riski(const string &fileName, uint32_t index_sootvetstviyaporog) {
    vector<KartochkaAudita> zapisi = zagruzitVseZapisi_vMassiv(fileName, "Расчет рисков УК");

    ItogiRiskov itogo = {};
    itogo.totalCompanies = zapisi.size();
    if (zapisi.empty()) {
        return itogo;
    }

    double summaIndexov = 0.0;

    for (size_t i = 0; i < zapisi.size(); i++) {
        KartochkaAudita rec = zapisi[i];
        StrokaRiska_vOtchete otchet;
        otchet.zapis = rec;
        otchet.narusheniyNaDom = (double)rec.CountNarusheniy / rec.housesCount;

        if (rec.IndexSootvetstviya < index_sootvetstviyaporog || rec.CountNarusheniy >= 5) {
            otchet.riskLevel = "Высокий";
            itogo.CountCompanies_sVysokimRiskom++;
        } else if (rec.IndexSootvetstviya < 80) {
            otchet.riskLevel = "Средний";
        } else {
            otchet.riskLevel = "Низкий";
        }

        itogo.spisokCompanies.push_back(otchet);
        summaIndexov += rec.IndexSootvetstviya;
        itogo.summaVsekhShtrafov += rec.summaShtrafov;

        if (!itogo.estKompaniyaDlyaProverki) {
            itogo.kompaniyaDlyaProverki = rec;
            itogo.estKompaniyaDlyaProverki = true;
        } else {
            KartochkaAudita samayaHudshaya = itogo.kompaniyaDlyaProverki;
            bool current_huzhe = false; //текущ карточка НЕ ХУЖЕ самой худшей

            if (rec.IndexSootvetstviya != samayaHudshaya.IndexSootvetstviya) {
                current_huzhe = rec.IndexSootvetstviya < samayaHudshaya.IndexSootvetstviya;/*хуже та компания у которой 
                                                                                  индекс соответсвия меньше*/
            } else if (rec.CountNarusheniy != samayaHudshaya.CountNarusheniy) {
                current_huzhe = rec.CountNarusheniy > samayaHudshaya.CountNarusheniy;
            } else {
                current_huzhe = rec.summaShtrafov > samayaHudshaya.summaShtrafov;
            }

            if (current_huzhe==true) { //текущ карточка оказаласт ХУЖЕ самой худшей
                itogo.kompaniyaDlyaProverki = rec;
            }
        }
    }

    itogo.sredniyIndex = summaIndexov / zapisi.size();
    itogo.protsentVysokogoRiska = (double)itogo.CountCompanies_sVysokimRiskom / zapisi.size() * 100.0;
    return itogo;
}
void exportOtchetRiskovVTextFile(const string &filePath, uint32_t index_sootvetstviyaporog, const ItogiRiskov &itogo) {
    const string operation = "Экспорт отчета";
    if (filePath.empty()) {
        throw ErrorZapisiFile(operation, filePath);
    }

    ofstream out(filePath, ios::out | ios::trunc);
    if (!out.is_open()) {
        throw ErrorZapisiFile(operation, filePath);
    }

    out << fixed << setprecision(2); //обычные числа без степеней, с 2 знаками после запятой
    out << "Сводный расчет рисков УК (порог индекса: " << index_sootvetstviyaporog << ")\n";
    out << "Всего проверено УК: " << itogo.totalCompanies << "\n";
    out << "Средний индекс соответствия: " << itogo.sredniyIndex << "\n";
    out << "Суммарная величина штрафов: " << itogo.summaVsekhShtrafov << " руб.\n";
    out << "УК в зоне высокого риска: " << itogo.CountCompanies_sVysokimRiskom << " (" << itogo.protsentVysokogoRiska << "%)\n";

    if (itogo.estKompaniyaDlyaProverki) {
        KartochkaAudita kandidat_na_proverku = itogo.kompaniyaDlyaProverki;
        out << "Внеплановая проверка: " << kandidat_na_proverku.companyName << " (ИНН " << kandidat_na_proverku.inn << ", индекс " << kandidat_na_proverku.IndexSootvetstviya
            << ", нарушений " << kandidat_na_proverku.CountNarusheniy << ")\n";
    }

    out << "\nПеречень управляющих компаний:\n";
    for (size_t i = 0; i < itogo.spisokCompanies.size(); i++) {
        StrokaRiska_vOtchete otchet = itogo.spisokCompanies[i];
        out << (i + 1) << ". " << otchet.zapis.companyName << ", ИНН " << otchet.zapis.inn << ", индекс "
            << otchet.zapis.IndexSootvetstviya << ", наруш./дом " << setprecision(3) << otchet.narusheniyNaDom
            << setprecision(2) << ", риск: " << otchet.riskLevel << "\n";
    }

    out.flush();
    if (!out.good()) {
        out.close();
        throw ErrorZapisiFile(operation, filePath);
    }
    out.close();
}

size_t exportZapisiVJsonFile(const string &sourceFile, const string &jsonFilePath) {
    const string operation = "Экспорт записей в JSON";
    if (jsonFilePath.empty()) {
        throw ErrorZapisiFile(operation, jsonFilePath);
    }

    ifstream in = otkrytDlyaChtenia(sourceFile, operation);
    QJsonArray companiesArray;
    size_t count = 0;

    KartochkaAudita rec = {};
    while (prochitatOneZapis(in, rec, sourceFile, operation)) {
        count++;
        QJsonObject obj;
        obj["inn"] = vStrokuQt(rec.inn);
        obj["companyName"] = vStrokuQt(rec.companyName);
        obj["auditDate"] = vStrokuQt(rec.auditDate);
        obj["housesCount"] = (int)rec.housesCount;
        obj["violationsCount"] = (int)rec.CountNarusheniy;
        obj["fineAmount"] = rec.summaShtrafov;
        obj["complianceScore"] = (int)rec.IndexSootvetstviya;

        // Вложенный объект с чек-листом документов и систем защиты ИБ
        QJsonObject checksObj;
        checksObj["hasRegulationIB"] = rec.estReglamentIB;
        checksObj["hasBitrix24Control"] = rec.estKontrolBitrix24;
        checksObj["hasSecurityTools"] = rec.estSredstvaZashchity;
        checksObj["hasIncidentJournal"] = rec.estZhurnalIncidentov;
        obj["auditChecklist"] = checksObj;

        companiesArray.append(obj);
    }

    QJsonObject rootObj;
    rootObj["system"] = "АС Аудит-УК (Аудит ИБ)";
    rootObj["standard"] = "Приказ ФСТЭК / ГОСТ Р 57580";
    rootObj["totalRecords"] = (int)count;
    rootObj["records"] = companiesArray;

    QJsonDocument doc(rootObj);
    QFile outFile(vStrokuQt(jsonFilePath));
    if (!outFile.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        throw ErrorZapisiFile(operation, jsonFilePath);
    }

    outFile.write(doc.toJson(QJsonDocument::Indented));
    outFile.close();
    return count;
}

size_t importZapisi_IzJsonFile(const string &jsonFilePath, const string &targetFile) {
    const string operation = "Импорт записей из JSON";
    QFile inFile(vStrokuQt(jsonFilePath));
    if (!inFile.open(QIODevice::ReadOnly)) {
        throw ErrorOtkrytiaFile(operation, jsonFilePath);
    }

    QByteArray rawData = inFile.readAll();
    inFile.close();

    QJsonParseError parseError;
    QJsonDocument doc = QJsonDocument::fromJson(rawData, &parseError);
    if (parseError.error != QJsonParseError::NoError || !doc.isObject()) {
        throw Obschaya_errorProgram("Ошибка разбора JSON-файла: " + parseError.errorString().toStdString());
    }

    QJsonObject rootObj = doc.object();
    if (!rootObj.contains("records") || !rootObj["records"].isArray()) {
        throw Obschaya_errorProgram("Неверная структура JSON: отсутствует массив \"records\".");
    }

    QJsonArray recordsArray = rootObj["records"].toArray();
    if (recordsArray.isEmpty()) {
        throw Obschaya_errorProgram("В выбранном JSON-файле нет записей для импорта.");
    }

    const string tempImportFile = targetFile + ".import.tmp";
    Deletefile(tempImportFile);
    size_t imported = 0;

    try {
        for (int i = 0; i < recordsArray.size(); i++) {
            if (!recordsArray[i].isObject()) {
                throw Obschaya_errorProgram("Запись №" + to_string(i + 1) + " в JSON должна быть объектом.");
            }

            QJsonObject obj = recordsArray[i].toObject();
            string inn = izStrokiQt(obj.value("inn").toString());
            string name = izStrokiQt(obj.value("companyName").toString());
            string date = izStrokiQt(obj.value("auditDate").toString());

            string reason;
            if (!proveritInn(inn, reason)) {
                throw Obschaya_errorProgram("Запись №" + to_string(i + 1) + " (ИНН): " + reason);
            }
            if (!proveritCompanyName(name, reason)) {
                throw Obschaya_errorProgram("Запись №" + to_string(i + 1) + " (Наименование): " + reason);
            }
            if (!proveritDatuAudita(date, reason)) {
                throw Obschaya_errorProgram("Запись №" + to_string(i + 1) + " (Дата аудита): " + reason);
            }

            int housesInt = obj.value("housesCount").toInt(-1);
            int violationsInt = obj.value("violationsCount").toInt(-1);
            double fine = obj.value("fineAmount").toDouble(-1.0);
            int scoreInt = obj.value("complianceScore").toInt(-1);

            if (housesInt < 0 || violationsInt < 0 || scoreInt < 0) {
                throw Obschaya_errorProgram("Запись №" + to_string(i + 1) + ": некорректные числовые поля.");
            }

            uint32_t houses = (uint32_t)housesInt;
            uint32_t violations = (uint32_t)violationsInt;
            uint32_t score = (uint32_t)scoreInt;

            if (!proveritHousesCount(houses, reason) || !proveritKolichestvoNarusheniy(violations, reason) ||
                !proveritSummuShtrafov(fine, reason) || !proverit_IndexSootvetstviya(score, reason)) {
                throw Obschaya_errorProgram("Запись №" + to_string(i + 1) + ": " + reason);
            }

            KartochkaAudita rec = {};
            skopirovatStrokuVBufer(rec.inn, sizeof(rec.inn), inn);
            skopirovatStrokuVBufer(rec.companyName, sizeof(rec.companyName), name);
            skopirovatStrokuVBufer(rec.auditDate, sizeof(rec.auditDate), date);
            rec.housesCount = houses;
            rec.CountNarusheniy = violations;
            rec.summaShtrafov = fine;
            rec.IndexSootvetstviya = score;

            // Читаем флажки проверки ИБ, если они есть в JSON
            if (obj.contains("auditChecklist") && obj["auditChecklist"].isObject()) {
                QJsonObject checksObj = obj["auditChecklist"].toObject();
                rec.estReglamentIB = checksObj.value("hasRegulationIB").toBool(false);
                rec.estKontrolBitrix24 = checksObj.value("hasBitrix24Control").toBool(false);
                rec.estSredstvaZashchity = checksObj.value("hasSecurityTools").toBool(false);
                rec.estZhurnalIncidentov = checksObj.value("hasIncidentJournal").toBool(false);
            }

            dobavitZapisVFail_vEnd(tempImportFile, rec);
            imported++;
        }

        // Все записи прошли проверку — переносим их в основной файл
        ifstream tempIn = otkrytDlyaChtenia(tempImportFile, operation);
        KartochkaAudita validRec = {};
        while (prochitatOneZapis(tempIn, validRec, tempImportFile, operation)) {
            dobavitZapisVFail_vEnd(targetFile, validRec);
        }
        tempIn.close();
        Deletefile(tempImportFile);
    } catch (...) {
        Deletefile(tempImportFile);
        throw;
    }

    return imported;
}
