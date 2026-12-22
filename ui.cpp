#include "ui.h"

#include <QApplication>
#include <QFileDialog>
#include <QPainter>
#include <QPixmap>
#include <QFile>
#include <QFont>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QMainWindow>
#include <QMenu>
#include <QMenuBar>
#include <QPushButton>
#include <QStatusBar>
#include <QTableWidget>
#include <QVBoxLayout>
#include <QWidget>
#include <string>

#include "errors.h"
#include "auth.h"
#include "processor.h"
#include "record.h"
#include "storage.h"
#include "ui_analysis.h"
#include "ui_dialogs.h"

using namespace std;

class GlavnoeOknoAudita : public QMainWindow {
private:
    QLabel *viewTitleLabel;
    QTableWidget *table;
    QLabel *avatarLabel;
    QLabel *userLoginLabel;
       
    QString poluchitPutKAvatarke() const {
    string login = poluchitTekushchiyLogin();
    return vStrokuQt(PoluchitPut("avatar_" + login + ".png").string());
    }

    void obnovitKartochkuProfilya() {
        QString loginQt = vStrokuQt(poluchitTekushchiyLogin());
        userLoginLabel->setText("Аудитор: " + loginQt);

        QPixmap pix(48, 48);
        pix.fill(Qt::transparent);

        QString avatarPath = poluchitPutKAvatarke();
        QPixmap loaded;
        if (QFile::exists(avatarPath) && loaded.load(avatarPath)) {
            QPixmap scaled = loaded.scaled(48, 48, Qt::KeepAspectRatioByExpanding, Qt::SmoothTransformation);
            int x = (scaled.width() - 48) / 2;
            int y = (scaled.height() - 48) / 2;
            pix = scaled.copy(x, y, 48, 48);
        } else {
            // Рисуем аккуратную иконку с первой буквой логина, если фото не выбрано
            QPainter p(&pix);
            p.setRenderHint(QPainter::Antialiasing);
            p.setBrush(QColor(43, 108, 176));
            p.setPen(Qt::NoPen);
            p.drawRoundedRect(0, 0, 48, 48, 24, 24);

            p.setPen(Qt::white);
            QFont f = font();
            f.setBold(true);
            f.setPointSize(16);
            p.setFont(f);
            QString firstLetter = loginQt.isEmpty() ? "A" : loginQt.left(1).toUpper();
            p.drawText(pix.rect(), Qt::AlignCenter, firstLetter);
        }

        avatarLabel->setPixmap(pix);
    }

    void priOtkrytiiProfilya() {
        QDialog dlg(this);
        dlg.setWindowTitle("Профиль аудитора ИБ");
        dlg.setMinimumWidth(380);

        QVBoxLayout *layout = new QVBoxLayout(&dlg);

        QLabel *previewAvatar = new QLabel();
        previewAvatar->setFixedSize(96, 96);
        previewAvatar->setAlignment(Qt::AlignCenter);
        previewAvatar->setStyleSheet("border: 1px solid #cbd2d9; border-radius: 6px; background: #f8fafc;");

        auto updatePreview = [&]() {
            QString avatarPath = poluchitPutKAvatarke();
            QPixmap loaded;
            if (QFile::exists(avatarPath) && loaded.load(avatarPath)) {
                previewAvatar->setPixmap(loaded.scaled(92, 92, Qt::KeepAspectRatio, Qt::SmoothTransformation));
            } else {
                previewAvatar->setPixmap(avatarLabel->pixmap(Qt::ReturnByValue).scaled(92, 92, Qt::KeepAspectRatio, Qt::SmoothTransformation));
            }
        };
        updatePreview();

        QHBoxLayout *topBox = new QHBoxLayout();
        topBox->addWidget(previewAvatar);

        QVBoxLayout *infoCol = new QVBoxLayout();
        QLabel *loginInfo = new QLabel("<b>Логин:</b> " + vStrokuQt(poluchitTekushchiyLogin()));
        QLabel *roleInfo = new QLabel("<b>Роль:</b> Аудитор ИБ (ГЖИ)");
        QLabel *secInfo = new QLabel("<b>Защита:</b> SHA-256 + 16-байт соль");
        infoCol->addWidget(loginInfo);
        infoCol->addWidget(roleInfo);
        infoCol->addWidget(secInfo);
        infoCol->addStretch();
        topBox->addLayout(infoCol);
        layout->addLayout(topBox);

        QHBoxLayout *photoBtns = new QHBoxLayout();
        QPushButton *uploadBtn = new QPushButton("Загрузить аватарку...");
        QPushButton *resetBtn = new QPushButton("Сбросить фото");
        photoBtns->addWidget(uploadBtn);
        photoBtns->addWidget(resetBtn);
        layout->addLayout(photoBtns);

        QPushButton *closeBtn = new QPushButton("Закрыть");
        closeBtn->setDefault(true);
        layout->addWidget(closeBtn);

        QObject::connect(uploadBtn, &QPushButton::clicked, &dlg, [&]() {
            QString imgPath = QFileDialog::getOpenFileName(&dlg, "Выберите изображение для аватарки", "",
                                                           "Изображения (*.png *.jpg *.jpeg *.bmp);;Все файлы (*)");
            if (imgPath.isEmpty()) {
                return;
            }
            QPixmap img;
            if (!img.load(imgPath)) {
                pokazatOshibku(&dlg, "Ошибка", "Не удалось открыть выбранное изображение.");
                return;
            }
            QString savePath = poluchitPutKAvatarke();
            if (!img.save(savePath, "PNG")) {
                pokazatOshibku(&dlg, "Ошибка", "Не удалось сохранить аватарку.");
                return;
            }
            obnovitKartochkuProfilya();
            updatePreview();
            statusBar()->showMessage("Аватарка профиля обновлена");
        });

        QObject::connect(resetBtn, &QPushButton::clicked, &dlg, [&]() {
            QString savePath = poluchitPutKAvatarke();
            if (QFile::exists(savePath)) {
                QFile::remove(savePath);
            }
            obnovitKartochkuProfilya();
            updatePreview();
            statusBar()->showMessage("Аватарка сброшена");
        });

        QObject::connect(closeBtn, &QPushButton::clicked, &dlg, &QDialog::accept);
        dlg.exec();
    }

    size_t poluchitNomerVybrannoyStroki() const {
        int row = table->currentRow();
        if (row < 0) {
            return 0;
        }
        return (size_t)(row + 1);
    }

    void pokazatSoderzhimoeFaila(const string &fileName, const string &heading, bool showEmptyAlert) {
        table->setRowCount(0);
        size_t count = obrabotatKazhduyuZapis(fileName, "Просмотр файла", [&](const KartochkaAudita &rec) {
            dobavitStrokuVTablitsu(table, rec);
        });

        viewTitleLabel->setText(vStrokuQt(heading));
        if (count == 0) {
            statusBar()->showMessage(vStrokuQt("Файл \"" + fileName + "\" пуст"));
            if (showEmptyAlert) {
                pokazatSoobshchenieInfo(this, "Пустой файл", "В файле \"" + fileName + "\" нет записей.");
            }
        } else {
            statusBar()->showMessage(vStrokuQt("Записей в файле \"" + fileName + "\": " + to_string(count)));
        }
    }

    void priSozdaniiNovogoFaila() {
        try {
            if (fileSuschestvuet(MAIN_DATA_FILE)) {
                if (!zaprositPodtverzhdenie(this, "Перезапись файла",
                                   "Файл \"" + MAIN_DATA_FILE + "\" уже существует. Перезаписать его?")) {
                    return;
                }
            }

            const string tempFile = MAIN_DATA_FILE + ".tmp";
            const string operation = "Создание файла";
            size_t written = 0;

            try {
                ofstream headerFile = sozdatfile_s_Zagolovkom(tempFile, operation);
                headerFile.close();

                if (zaprositPodtverzhdenie(this, "Создание файла", "Добавить записи сейчас или создать пустой файл?",
                                  "Ввести запись", "Пустой файл")) {
                    while (true) {
                        KartochkaAudita rec = {};
                        string title = "Новая запись № " + to_string(written + 1);
                        if (!pokazatFormuZapisi(this, title, rec, false)) {
                            Deletefile(tempFile);
                            return;
                        }

                        rec.id = (uint32_t)(written + 1);
                        ofstream out = otkrytDlyaDozapisi(tempFile, operation);
                        zapisatOneZapis(out, rec, tempFile, operation);
                        out.flush();
                        if (!out.good()) {
                            out.close();
                            throw ErrorZapisiFile(operation, tempFile);
                        }
                        out.close();
                        written++;

                        if (!zaprositPodtverzhdenie(this, "Продолжить?",
                                           "Запись № " + to_string(written) + " добавлена. Ввести еще одну?")) {
                            break;
                        }
                    }
                }

                obnovit_file_s_newZapis(tempFile, MAIN_DATA_FILE, operation);
                pokazatSoobshchenieInfo(this, "Готово",
                            "Файл \"" + MAIN_DATA_FILE + "\" создан (записей: " + to_string(written) + ").");
                pokazatSoderzhimoeFaila(MAIN_DATA_FILE, "Файл: " + MAIN_DATA_FILE, false);
            } catch (...) {
                Deletefile(tempFile);
                throw;
            }
        } catch (const exception &ex) {
            pokazatOshibku(this, "Ошибка создания файла", ex.what());
        }
    }

    void priProsmotreOsnovnogoFaila() {
        try {
            pokazatSoderzhimoeFaila(MAIN_DATA_FILE, "Файл: " + MAIN_DATA_FILE, true);
        } catch (const exception &ex) {
            pokazatOshibku(this, "Ошибка чтения файла", ex.what());
        }
    }

    void priDobavleniiZapisi() {
        try {
            KartochkaAudita rec = {};
            if (!pokazatFormuZapisi(this, "Добавление записи", rec, false)) {
                return;
            }

            size_t num = dobavitZapisVFail_vEnd(MAIN_DATA_FILE, rec);
            statusBar()->showMessage(vStrokuQt("Добавлена запись № " + to_string(num)));
            pokazatSoderzhimoeFaila(MAIN_DATA_FILE, "Файл: " + MAIN_DATA_FILE, false);
        } catch (const exception &ex) {
            pokazatOshibku(this, "Ошибка добавления", ex.what());
        }
    }

    void priIzmeneniiZapisi() {
        try {
            if (!fileSuschestvuet(MAIN_DATA_FILE)) {
                throw ErrorOtkrytiaFile("Изменение записи", MAIN_DATA_FILE);
            }

            size_t total = poluchitCountZapisey(MAIN_DATA_FILE);
            if (total == 0) {
                pokazatSoobshchenieInfo(this, "Пустой файл", "В файле \"" + MAIN_DATA_FILE + "\" нет записей.");
                return;
            }

            size_t target = 0;
            if (!zaprositNomerZapisi(this, "Изменение записи", "Номер записи (1-" + to_string(total) + "):",
                                       poluchitNomerVybrannoyStroki(), total, target)) {
                return;
            }

            KartochkaAudita rec = {};
            if (!naytiZapisPoNomeru(MAIN_DATA_FILE, target, rec, "Изменение записи")) {
                pokazatPreduprezhdenie(this, "Не найдено", "Запись № " + to_string(target) + " не найдена.");
                return;
            }

            if (!pokazatFormuZapisi(this, "Редактирование записи № " + to_string(target), rec, true)) {
                return;
            }

            string msg = "Сохранить изменения для записи № " + to_string(target) + " (" + string(rec.companyName) +
                         ", ИНН " + string(rec.inn) + ")?";
            if (!zaprositPodtverzhdenie(this, "Подтверждение", msg)) {
                return;
            }
            obnovitZapisVFaile(MAIN_DATA_FILE, target, rec);
            statusBar()->showMessage(vStrokuQt("Запись № " + to_string(target) + " изменена"));
            pokazatSoderzhimoeFaila(MAIN_DATA_FILE, "Файл: " + MAIN_DATA_FILE, false);
        } catch (const exception &ex) {
            pokazatOshibku(this, "Ошибка изменения", ex.what());
        }
    }

    void priUdaleniiZapisi() {
        try {
            if (!fileSuschestvuet(MAIN_DATA_FILE)) {
                throw ErrorOtkrytiaFile("Удаление записи", MAIN_DATA_FILE);
            }

            size_t total = poluchitCountZapisey(MAIN_DATA_FILE);
            if (total == 0) {
                pokazatSoobshchenieInfo(this, "Пустой файл", "В файле \"" + MAIN_DATA_FILE + "\" нет записей.");
                return;
            }

            size_t target = 0;
            if (!zaprositNomerZapisi(this, "Удаление записи", "Номер записи (1-" + to_string(total) + "):",
                                       poluchitNomerVybrannoyStroki(), total, target)) {
                return;
            }

            KartochkaAudita rec = {};
            if (!naytiZapisPoNomeru(MAIN_DATA_FILE, target, rec, "Удаление записи")) {
                pokazatPreduprezhdenie(this, "Не найдено", "Запись № " + to_string(target) + " не найдена.");
                return;
            }

            string msg = "Удалить запись № " + to_string(target) + " (" + string(rec.companyName) + ", ИНН " +
                         string(rec.inn) + ")?";
            if (!zaprositPodtverzhdenie(this, "Удаление", msg)) {
                return;
            }

            udalitZapisIzFaila(MAIN_DATA_FILE, target);
            statusBar()->showMessage(vStrokuQt("Запись № " + to_string(target) + " удалена"));
            pokazatSoderzhimoeFaila(MAIN_DATA_FILE, "Файл: " + MAIN_DATA_FILE, false);
        } catch (const exception &ex) {
            pokazatOshibku(this, "Ошибка удаления", ex.what());
        }
    }

    void priPoiskePoInn() { otkrytPoisk_po_Inn(this, table, viewTitleLabel, statusBar()); }
    void priSortirovkeZapisey() { otkrytSortirovkuZapisey(this, table, viewTitleLabel, statusBar()); }
    void priFiltratsiiZapisey() { otkrytFiltratsiyuZapisey(this, table, viewTitleLabel, statusBar()); }
    void priRascheteRiskov() { otkrytRaschetRiskov(this); }
    void priFormirovaniiAkta() { otkrytFormirovanieAktaOtsenki(this, table, statusBar()); }


    void priFormirovaniiFailaRiska() {
        try {
            size_t selected = sformirovatFailRiska(MAIN_DATA_FILE, RISK_DATA_FILE);
            string msg = "Файл \"" + RISK_DATA_FILE +
                         "\" сформирован.\n"
                         "Критерий: индекс < 60 или нарушений >= 5.\n"
                         "Отобрано записей: " +
                         to_string(selected) + ".";
            pokazatSoobshchenieInfo(this, "Готово", msg);
            statusBar()->showMessage(
                vStrokuQt("Сформирован \"" + RISK_DATA_FILE + "\" (" + to_string(selected) + " зап.)"));
        } catch (const exception &ex) {
            pokazatOshibku(this, "Ошибка формирования файла", ex.what());
        }
    }

    void priProsmotreFailaRiska() {
        try {
            pokazatSoderzhimoeFaila(RISK_DATA_FILE, "Файл высокого риска: " + RISK_DATA_FILE, true);
        } catch (const exception &ex) {
            pokazatOshibku(this, "Ошибка чтения файла", ex.what());
        }
    }

    void priOtkrytiiSpravki() {
        pokazatSoobshchenieInfo(this, "О программе", "АС \"Аудит-УК\" - учет и анализ проверок управляющих компаний");
    }

    
    void priEksporteVJson() {
        try {
            if (!fileSuschestvuet(MAIN_DATA_FILE)) {
                throw ErrorOtkrytiaFile("Экспорт записей", MAIN_DATA_FILE);
            }

            QString path = QFileDialog::getSaveFileName(this, "Экспорт записей в JSON", "audits_export.json",
                                                        "JSON файлы (*.json);;Все файлы (*)");
            if (path.isEmpty()) {
                return;
            }
            if (!path.endsWith(".json")) {
                path += ".json";
            }

            size_t count = exportZapisiVJsonFile(MAIN_DATA_FILE, path.toStdString());
            pokazatSoobshchenieInfo(this, "Экспорт в JSON завершен",
                        "Выгружено записей: " + to_string(count) + "\nФайл: " + path.toStdString());
            statusBar()->showMessage(vStrokuQt("Экспортировано в JSON: " + to_string(count)));
        } catch (const exception &ex) {
            pokazatOshibku(this, "Ошибка экспорта JSON", ex.what());
        }
    }

    void priImporteIzJson() {
        try {
            QString path = QFileDialog::getOpenFileName(this, "Импорт записей из JSON", "",
                                                        "JSON файлы (*.json);;Все файлы (*)");
            if (path.isEmpty()) {
                return;
            }

            size_t imported = importZapisi_IzJsonFile(path.toStdString(), MAIN_DATA_FILE);
            pokazatSoobshchenieInfo(this, "Импорт из JSON завершен", "Добавлено записей из файла: " + to_string(imported));
            statusBar()->showMessage(vStrokuQt("Импортировано из JSON: " + to_string(imported)));
            pokazatSoderzhimoeFaila(MAIN_DATA_FILE, "Файл: " + MAIN_DATA_FILE, false);
        } catch (const exception &ex) {
            pokazatOshibku(this, "Ошибка импорта JSON", ex.what());
        }
    }

    void priVykhodeIzProgrammy() {
        if (zaprositPodtverzhdenie(this, "Выход", "Выйти из программы?")) {
            close();
        }
    }

    void dobavitZagolovokPaneli(QVBoxLayout *sideLayout, const QString &text) {
        QLabel *lbl = new QLabel(text);
        QFont f = lbl->font();
        f.setBold(true);
        lbl->setFont(f);
        sideLayout->addWidget(lbl);
    }

    QPushButton *dobavitKnopkuPaneli(QVBoxLayout *sideLayout, const QString &label, void (GlavnoeOknoAudita::*slot)()) {
        QPushButton *btn = new QPushButton(label);
        btn->setMinimumHeight(26);
        connect(btn, &QPushButton::clicked, this, slot);
        sideLayout->addWidget(btn);
        return btn;
    }

    void sozdatVerkhneeMenyu() {
        QMenu *fileMenu = menuBar()->addMenu("Файл");
        fileMenu->addAction("Создать исходный файл...", this, &GlavnoeOknoAudita::priSozdaniiNovogoFaila);
        fileMenu->addAction("Просмотреть исходный файл", this, &GlavnoeOknoAudita::priProsmotreOsnovnogoFaila);
        fileMenu->addSeparator();
        fileMenu->addAction("Сформировать файл риска", this, &GlavnoeOknoAudita::priFormirovaniiFailaRiska);
        fileMenu->addAction("Просмотреть файл риска", this, &GlavnoeOknoAudita::priProsmotreFailaRiska);
        fileMenu->addSeparator();
        fileMenu->addAction("Экспорт записей в JSON (.json)...", this, &GlavnoeOknoAudita::priEksporteVJson);
        fileMenu->addAction("Импорт записей из JSON (.json)...", this, &GlavnoeOknoAudita::priImporteIzJson);
        fileMenu->addSeparator();
        fileMenu->addAction("Выход", this, &GlavnoeOknoAudita::priVykhodeIzProgrammy);

        QMenu *recordsMenu = menuBar()->addMenu("Записи");
        recordsMenu->addAction("Добавить...", this, &GlavnoeOknoAudita::priDobavleniiZapisi);
        recordsMenu->addAction("Изменить...", this, &GlavnoeOknoAudita::priIzmeneniiZapisi);
        recordsMenu->addAction("Удалить...", this, &GlavnoeOknoAudita::priUdaleniiZapisi);
        recordsMenu->addSeparator();
        recordsMenu->addAction("Поиск по ИНН...", this, &GlavnoeOknoAudita::priPoiskePoInn);

        QMenu *analysisMenu = menuBar()->addMenu("Анализ");
        analysisMenu->addAction("Сортировка...", this, &GlavnoeOknoAudita::priSortirovkeZapisey);
        analysisMenu->addAction("Фильтрация...", this, &GlavnoeOknoAudita::priFiltratsiiZapisey);
        analysisMenu->addSeparator();
        analysisMenu->addAction("Расчет рисков УК...", this, &GlavnoeOknoAudita::priRascheteRiskov);
        analysisMenu->addAction("Сформировать акт оценки ИБ...", this, &GlavnoeOknoAudita::priFormirovaniiAkta);

        QMenu *helpMenu = menuBar()->addMenu("Справка");
        helpMenu->addAction("О программе", this, &GlavnoeOknoAudita::priOtkrytiiSpravki);
    }

public:
    GlavnoeOknoAudita() {
        setWindowTitle("АС \"Аудит-УК\"");
        setMinimumSize(820, 500);
        resize(1024, 600);
        sozdatVerkhneeMenyu();

        QWidget *central = new QWidget(this);
        setCentralWidget(central);

        QHBoxLayout *rootLayout = new QHBoxLayout(central);
        rootLayout->setContentsMargins(8, 8, 8, 8);
        rootLayout->setSpacing(8);

        QFrame *sidePanel = new QFrame();
        sidePanel->setFixedWidth(255);
        sidePanel->setFrameShape(QFrame::StyledPanel);

        QVBoxLayout *sideLayout = new QVBoxLayout(sidePanel);
        sideLayout->setContentsMargins(6, 6, 6, 6);
        sideLayout->setSpacing(4);

        QFrame *profileCard = new QFrame();
        profileCard->setMinimumHeight(62);
    profileCard->setFrameShape(QFrame::StyledPanel);
        profileCard->setStyleSheet("QFrame { background: #eef2f7; border-radius: 5px; }");
        QHBoxLayout *profileLayout = new QHBoxLayout(profileCard);
        profileLayout->setContentsMargins(6, 6, 6, 6);

        avatarLabel = new QLabel();
        avatarLabel->setFixedSize(48, 48);
        profileLayout->addWidget(avatarLabel);

        QVBoxLayout *profileTextCol = new QVBoxLayout();
        userLoginLabel = new QLabel("Аудитор");
        QFont userFont = userLoginLabel->font();
        userFont.setBold(true);
        userLoginLabel->setFont(userFont);

        QPushButton *profileBtn = new QPushButton("Профиль / Аватар");
        profileBtn->setMinimumHeight(22);
        connect(profileBtn, &QPushButton::clicked, this, &GlavnoeOknoAudita::priOtkrytiiProfilya);

        profileTextCol->addWidget(userLoginLabel);
        profileTextCol->addWidget(profileBtn);
        profileLayout->addLayout(profileTextCol);

        sideLayout->addWidget(profileCard);
        obnovitKartochkuProfilya();


        dobavitZagolovokPaneli(sideLayout, "Файлы данных");
        dobavitKnopkuPaneli(sideLayout, "1. Создать исходный файл", &GlavnoeOknoAudita::priSozdaniiNovogoFaila);
        dobavitKnopkuPaneli(sideLayout, "2. Просмотреть исходный файл", &GlavnoeOknoAudita::priProsmotreOsnovnogoFaila);

        dobavitZagolovokPaneli(sideLayout, "Записи");
        dobavitKnopkuPaneli(sideLayout, "3. Добавить запись", &GlavnoeOknoAudita::priDobavleniiZapisi);
        dobavitKnopkuPaneli(sideLayout, "4. Изменить запись", &GlavnoeOknoAudita::priIzmeneniiZapisi);
        dobavitKnopkuPaneli(sideLayout, "5. Удалить запись", &GlavnoeOknoAudita::priUdaleniiZapisi);
        dobavitKnopkuPaneli(sideLayout, "6. Поиск по ИНН", &GlavnoeOknoAudita::priPoiskePoInn);

        dobavitZagolovokPaneli(sideLayout, "Обработка и анализ");
        dobavitKnopkuPaneli(sideLayout, "7. Сортировка записей", &GlavnoeOknoAudita::priSortirovkeZapisey);
        dobavitKnopkuPaneli(sideLayout, "8. Фильтрация записей", &GlavnoeOknoAudita::priFiltratsiiZapisey);
        dobavitKnopkuPaneli(sideLayout, "9. Сформировать файл риска", &GlavnoeOknoAudita::priFormirovaniiFailaRiska);
        dobavitKnopkuPaneli(sideLayout, "10. Просмотреть файл риска", &GlavnoeOknoAudita::priProsmotreFailaRiska);

        QPushButton *riskBtn = dobavitKnopkuPaneli(sideLayout, "11. Расчет рисков УК", &GlavnoeOknoAudita::priRascheteRiskov);
        riskBtn->setObjectName("primaryButton");
        dobavitKnopkuPaneli(sideLayout, "12. Сформировать акт оценки", &GlavnoeOknoAudita::priFormirovaniiAkta);


        sideLayout->addStretch();

        QPushButton *exitBtn = dobavitKnopkuPaneli(sideLayout, "Выход", &GlavnoeOknoAudita::priVykhodeIzProgrammy);
        exitBtn->setObjectName("dangerButton");

        rootLayout->addWidget(sidePanel);

        QVBoxLayout *contentLayout = new QVBoxLayout();
        viewTitleLabel = new QLabel("Выберите действие в меню слева");
        QFont headFont = viewTitleLabel->font();
        headFont.setBold(true);
        headFont.setPointSize(11);
        viewTitleLabel->setFont(headFont);
        contentLayout->addWidget(viewTitleLabel);

        table = new QTableWidget();
        nastroitTablitsuAudita(table);
        contentLayout->addWidget(table);

        rootLayout->addLayout(contentLayout, 1);
        statusBar()->showMessage("Готово к работе");

        if (fileSuschestvuet(MAIN_DATA_FILE)) {
            try {
                pokazatSoderzhimoeFaila(MAIN_DATA_FILE, "Файл: " + MAIN_DATA_FILE, false);
            } catch (const exception &ex) {
                statusBar()->showMessage(vStrokuQt(ex.what()));
            }
        }
    }
};

int zapustitPrilozhenie(int argc, char *argv[]) {
    if (argc > 0) {
        Naiti_gde_we_nakhodimsya(argv[0]);
    }
    QApplication::setAttribute(Qt::AA_EnableHighDpiScaling);
    QApplication app(argc, argv);
    app.setStyle("Fusion");
    app.setStyleSheet(
        "QPushButton { padding: 3px 6px; border: 1px solid #b5bec7; border-radius: 3px; background: #f3f5f7; }"
        "QPushButton:hover { background: #e3ecf7; border-color: #3b7ddd; }"
        "QPushButton#primaryButton { background: #2b6cb0; color: white; font-weight: bold; border-color: #2c5282; }"
        "QPushButton#primaryButton:hover { background: #2c5282; }"
        "QPushButton#dangerButton { background: #fbd5d5; color: #8b1e1e; border-color: #f8b4b4; }"
        "QPushButton#dangerButton:hover { background: #f8b4b4; }"
        "QHeaderView::section { background: #e5e9f0; font-weight: bold; padding: 5px; border: 1px solid #cbd2d9; }");

    if (!pokazatOknoVkhoda()) {
        return 0;
    }

    GlavnoeOknoAudita window;
    window.showMaximized();
    return app.exec();
}
