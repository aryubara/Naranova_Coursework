#include "processor.h"

#include <cstring>
#include <fstream>
#include <iomanip>
#include <sstream>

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

static string ubratProbelyPoKrayam(const string &s) {
    size_t start = s.find_first_not_of(" \t\r\n");//первая буква которая не пробел,перенос
    if (start == string::npos) { //npos-ничего не найдено
        return "";
    }
    size_t end = s.find_last_not_of(" \t\r\n");//последняя буква которая не...
    return s.substr(start, end - start + 1);
}

size_t exportZapisiVTextFile(const string &file_istochik, const string &txtFilePath) {
    const string operation = "Экспорт записей в текст";
    if (txtFilePath.empty()) {
        throw ErrorZapisiFile(operation, txtFilePath);
    }

    ifstream in = otkrytDlyaChtenia(file_istochik, operation);
    ofstream out(txtFilePath, ios::out | ios::trunc);
    if (!out.is_open()) {
        throw ErrorZapisiFile(operation, txtFilePath);
    }

    out << "Отчет по проверкам управляющих компаний (АС \"Аудит-УК\")\n";
    out << "Формат строки: №. ИНН | Наименование УК | Дата аудита | Дома | Нарушения | Штрафы (руб.) | Индекс\n";
    out << "----------------------------------------------------------------------------------------------------\n";
    out << fixed << setprecision(2);

    size_t poryuadkoviy_nomer_str = 0;
    KartochkaAudita rec = {};
    while (prochitatOneZapis(in, rec, file_istochik, operation)) {
        poryuadkoviy_nomer_str++;
        out << poryuadkoviy_nomer_str << ". " << rec.inn << " | " << rec.companyName << " | " << rec.auditDate << " | "
            << rec.housesCount << " | " << rec.CountNarusheniy << " | " << rec.summaShtrafov << " | "
            << rec.IndexSootvetstviya << "\n";
    }

    out.flush();
    if (!out.good()) {
        out.close();
        throw ErrorZapisiFile(operation, txtFilePath);
    }
    out.close();
    return poryuadkoviy_nomer_str;
}

size_t importZapisi_IzTextFile(const string &txtFilePath, const string &itogoviy_file) {
    const string operation = "Импорт записей из текста";
    ifstream in(txtFilePath);
    if (!in.is_open()) {
        throw ErrorOtkrytiaFile(operation, txtFilePath);
    }

    const string tempImportFile = itogoviy_file + ".import.tmp";//это новый
    Deletefile(tempImportFile);//удаляем старый на всякий случай

    size_t zagruheno = 0;
    size_t nomerStroki = 0;
    string currentStroka;

    try {
        while (getline(in, currentStroka)) {
            nomerStroki++;
            string clean_stroka = ubratProbelyPoKrayam(currentStroka);

            if (clean_stroka.empty() || clean_stroka.find("Отчет") == 0 || clean_stroka.find("Формат") == 0 || clean_stroka[0] == '-') {
                continue;
            }

            // если в начале строки стоит номер, отрезаем егo
            size_t dot_probel = clean_stroka.find(". ");
            if (dot_probel != string::npos && dot_probel <= 6) {
                bool vse_tsifry = true;
                for (size_t i = 0; i < dot_probel; i++) {
                    if (clean_stroka[i] < '0' || clean_stroka[i] > '9') {
                        vse_tsifry = false;
                        break;
                    }
                }
                if (vse_tsifry) {
                    clean_stroka = ubratProbelyPoKrayam(clean_stroka.substr(dot_probel + 2));
                }
            }

            // разбиваем строку на части по символу |
            vector<string> parts;
            stringstream ss(clean_stroka);
            string kusok;
            while (getline(ss, kusok, '|')) {
                parts.push_back(ubratProbelyPoKrayam(kusok));
            }

            if (parts.size() != 7) {
                throw Obschaya_errorProgram("Строка " + to_string(nomerStroki) + ": ожидается 7 полей через разделитель '|'");
            }

            string prichina;
            if (!proveritInn(parts[0], prichina)) {
                throw Obschaya_errorProgram("Строка " + to_string(nomerStroki) + " (ИНН): " + prichina);
            }
            if (!proveritCompanyName(parts[1], prichina)) {
                throw Obschaya_errorProgram("Строка " + to_string(nomerStroki) + " (Наименование УК): " + prichina);
            }
            if (!proveritDatuAudita(parts[2], prichina)) {
                throw Obschaya_errorProgram("Строка " + to_string(nomerStroki) + " (Дата аудита): " + prichina);
            }

            uint32_t houses = 0;
            uint32_t narusheniya = 0;
            double shtrafy = 0.0;
            uint32_t index_sootvetstviya = 0;

            if (!prochitat_TseloeChislo(parts[3], houses)) {
                throw Obschaya_errorProgram("Строка " + to_string(nomerStroki) + ": неверное число домов");
            }
            if (!prochitat_TseloeChislo(parts[4], narusheniya)) {
                throw Obschaya_errorProgram("Строка " + to_string(nomerStroki) + ": неверное число нарушений");
            }
            if (!prochitatDrobnoeChislo(parts[5], shtrafy)) {
                throw Obschaya_errorProgram("Строка " + to_string(nomerStroki) + ": неверная сумма штрафа");
            }
            if (!prochitat_TseloeChislo(parts[6], index_sootvetstviya)) {
                throw Obschaya_errorProgram("Строка " + to_string(nomerStroki) + ": неверный индекс соответствия");
            }

            if (!proveritHousesCount(houses, prichina) || !proveritKolichestvoNarusheniy(narusheniya, prichina) ||
                !proveritSummuShtrafov(shtrafy, prichina) || !proverit_IndexSootvetstviya(index_sootvetstviya, prichina)) {
                throw Obschaya_errorProgram("Строка " + to_string(nomerStroki) + ": " + prichina);
            }

            KartochkaAudita rec = {};
            skopirovatStrokuVBufer(rec.inn, sizeof(rec.inn), parts[0]);
            skopirovatStrokuVBufer(rec.companyName, sizeof(rec.companyName), parts[1]);
            skopirovatStrokuVBufer(rec.auditDate, sizeof(rec.auditDate), parts[2]);
            rec.housesCount = houses;
            rec.CountNarusheniy = narusheniya;
            rec.summaShtrafov = shtrafy;
            rec.IndexSootvetstviya = index_sootvetstviya;

            // сначала записываем проверенные записи во временный файл
            dobavitZapisVFail_vEnd(tempImportFile, rec);
            zagruheno++;
        }

        if (zagruheno == 0) {
            throw Obschaya_errorProgram("В выбранном текстовом файле не найдено записей для импорта");
        }

        // если дошли до сюда то все строки прошли проверку поэтому переносим их в основной файл
        ifstream tempIn = otkrytDlyaChtenia(tempImportFile, operation);
        KartochkaAudita proverennaya_zapis = {};
        while (prochitatOneZapis(tempIn, proverennaya_zapis, tempImportFile, operation)) {
            dobavitZapisVFail_vEnd(itogoviy_file, proverennaya_zapis);
        }
        tempIn.close();
        Deletefile(tempImportFile);
    } catch (...) {
        Deletefile(tempImportFile);
        throw;
    }

    return zagruheno;
}
