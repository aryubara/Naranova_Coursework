#include "ui_analysis.h"

#include <QAbstractItemView>
#include <QColor>
#include <QComboBox>
#include <QDialog>
#include <QFile>
#include <QTextBrowser>
#include <QFileDialog>
#include <QFormLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QStatusBar>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QVBoxLayout>
#include <QWidget>
#include <string>
#include <vector>

#include "processor.h"
#include "record.h"
#include "storage.h"
#include "ui_dialogs.h"

using namespace std;

static QTableWidgetItem *sozdatYacheykuRiska(const QString &text, Qt::Alignment align = Qt::AlignCenter) {
    QTableWidgetItem *item = new QTableWidgetItem(text);
    item->setTextAlignment(align);
    return item;
}

void otkrytPoisk_po_Inn(QWidget *parent, QTableWidget *table, QLabel *viewTitleLabel, QStatusBar *statusBar) {
    QDialog dialog(parent);
    dialog.setWindowTitle("Поиск компании");
    dialog.setMinimumWidth(420);

    QVBoxLayout *layout = new QVBoxLayout(&dialog);
    QFormLayout *form = new QFormLayout();

    QComboBox *modeBox = new QComboBox();
    modeBox->addItem("По ИНН (10 цифр)", 1);
    modeBox->addItem("По наименованию компании", 2);

    QLineEdit *queryEdit = new QLineEdit();
    queryEdit->setPlaceholderText("Введите ИНН или часть названия");

    form->addRow("Критерий поиска:", modeBox);
    form->addRow("Запрос:", queryEdit);
    layout->addLayout(form);

    QHBoxLayout *btns = new QHBoxLayout();
    QPushButton *findBtn = new QPushButton("Найти");
    QPushButton *cancelBtn = new QPushButton("Отмена");
    findBtn->setDefault(true);
    btns->addStretch();
    btns->addWidget(findBtn);
    btns->addWidget(cancelBtn);
    layout->addLayout(btns);

    int searchMode = 1;
    string searchQuery;
    QObject::connect(cancelBtn, &QPushButton::clicked, &dialog, &QDialog::reject);
    QObject::connect(findBtn, &QPushButton::clicked, &dialog, [&]() {
        string val = izStrokiQt(queryEdit->text());
        int mode = modeBox->currentData().toInt();

        if (mode == 1) {
            string reason;
            if (!proveritInn(val, reason)) {
                pokazatPreduprezhdenie(&dialog, "Неверный ИНН", "Ошибка: " + reason);
                queryEdit->setFocus();
                return;
            }
        } else {
            if (val.empty()) {
                pokazatPreduprezhdenie(&dialog, "Пустой запрос", "Введите хотя бы один символ названия.");
                queryEdit->setFocus();
                return;
            }
        }

        searchMode = mode;
        searchQuery = val;
        dialog.accept();
    });

    if (dialog.exec() != QDialog::Accepted) {
        return;
    }

    try {
        table->setRowCount(0);
        size_t found = 0;

        if (searchMode == 1) {
            found = naytiZapisiPoInn(MAIN_DATA_FILE, searchQuery, [&](const KartochkaAudita &rec) {
                dobavitStrokuVTablitsu(table, rec);
            });
            viewTitleLabel->setText(vStrokuQt("Поиск по ИНН: " + searchQuery));
        } else {
            found = naytiZapisiPoNazvaniyu(MAIN_DATA_FILE, searchQuery, [&](const KartochkaAudita &rec) {
                dobavitStrokuVTablitsu(table, rec);
            });
            viewTitleLabel->setText(vStrokuQt("Поиск по названию: \"" + searchQuery + "\""));
        }

        if (found == 0) {
            statusBar->showMessage("Совпадений не найдено");
            pokazatSoobshchenieInfo(parent, "Поиск", "Подходящие записи не найдены.");
        } else {
            statusBar->showMessage(vStrokuQt("Найдено записей: " + to_string(found)));
        }
    } catch (const exception &ex) {
        pokazatOshibku(parent, "Ошибка поиска", ex.what());
    }
}
void otkrytSortirovkuZapisey(QWidget *parent, QTableWidget *table, QLabel *viewTitleLabel, QStatusBar *statusBar) {
    QDialog dialog(parent);
    dialog.setWindowTitle("Сортировка записей");
    dialog.setMinimumWidth(380);

    QVBoxLayout *layout = new QVBoxLayout(&dialog);
    QFormLayout *form = new QFormLayout();

    QComboBox *fieldBox = new QComboBox();
    fieldBox->addItem("ИНН УК", (int)PoleSortirovki::Inn);
    fieldBox->addItem("Наименование УК", (int)PoleSortirovki::CompanyName);
    fieldBox->addItem("Дата аудита", (int)PoleSortirovki::AuditDate);
    fieldBox->addItem("Количество нарушений", (int)PoleSortirovki::CountNarusheniy);
    fieldBox->addItem("Сумма штрафов", (int)PoleSortirovki::summaShtrafov);
    fieldBox->addItem("Индекс соответствия", (int)PoleSortirovki::IndexSootvetstviya);

    QComboBox *dirBox = new QComboBox();
    dirBox->addItem("По возрастанию", 1);
    dirBox->addItem("По убыванию", 2);

    form->addRow("Поле:", fieldBox);
    form->addRow("Порядок:", dirBox);
    layout->addLayout(form);

    QHBoxLayout *btns = new QHBoxLayout();
    QPushButton *applyBtn = new QPushButton("Сортировать");
    QPushButton *cancelBtn = new QPushButton("Отмена");
    applyBtn->setDefault(true);
    btns->addStretch();
    btns->addWidget(applyBtn);
    btns->addWidget(cancelBtn);
    layout->addLayout(btns);

    QObject::connect(cancelBtn, &QPushButton::clicked, &dialog, &QDialog::reject);
    QObject::connect(applyBtn, &QPushButton::clicked, &dialog, &QDialog::accept);

    if (dialog.exec() != QDialog::Accepted) {
        return;
    }

    PoleSortirovki field = (PoleSortirovki)fieldBox->currentData().toInt();
    bool asc = (dirBox->currentData().toInt() == 1);

    try {
        vector<KartochkaAudita> sorted = poluchitOtsortirovannyeZapisi(MAIN_DATA_FILE, field, asc);
        table->setRowCount(0);
        if (sorted.empty()) {
            viewTitleLabel->setText("Сортировка записей");
            statusBar->showMessage("Файл пуст");
            pokazatSoobshchenieInfo(parent, "Пустой файл", "В файле \"" + MAIN_DATA_FILE + "\" нет записей.");
            return;
        }

        for (size_t i = 0; i < sorted.size(); i++) {
            dobavitStrokuVTablitsu(table, sorted[i]);
        }

        viewTitleLabel->setText("Сортировка: " + fieldBox->currentText() + " (" + dirBox->currentText().toLower() + ")");
        statusBar->showMessage(vStrokuQt("Записей: " + to_string(sorted.size())));
    } catch (const exception &ex) {
        pokazatOshibku(parent, "Ошибка сортировки", ex.what());
    }
}

void otkrytFiltratsiyuZapisey(QWidget *parent, QTableWidget *table, QLabel *viewTitleLabel, QStatusBar *statusBar) {
    QDialog dialog(parent);
    dialog.setWindowTitle("Фильтрация записей");
    dialog.setMinimumWidth(400);

    QVBoxLayout *layout = new QVBoxLayout(&dialog);
    QFormLayout *form = new QFormLayout();

    QComboBox *criteriaBox = new QComboBox();
    criteriaBox->addItem("Индекс соответствия <= X", (int)FilterType::Max_Index);
    criteriaBox->addItem("Количество нарушений >= X", (int)FilterType::Min_Narusheniya);
    criteriaBox->addItem("Сумма штрафов >= X", (int)FilterType::Min_Shtraf);

    QLineEdit *thresholdEdit = new QLineEdit();
    thresholdEdit->setPlaceholderText("Например, 60");

    form->addRow("Условие:", criteriaBox);
    form->addRow("Значение X:", thresholdEdit);
    layout->addLayout(form);

    QHBoxLayout *btns = new QHBoxLayout();
    QPushButton *applyBtn = new QPushButton("Применить");
    QPushButton *cancelBtn = new QPushButton("Отмена");
    applyBtn->setDefault(true);
    btns->addStretch();
    btns->addWidget(applyBtn);
    btns->addWidget(cancelBtn);
    layout->addLayout(btns);

    double threshold = 0.0;
    QObject::connect(cancelBtn, &QPushButton::clicked, &dialog, &QDialog::reject);
    QObject::connect(applyBtn, &QPushButton::clicked, &dialog, [&]() {
        if (!prochitatDrobnoeChislo(izStrokiQt(thresholdEdit->text()), threshold) || threshold < 0.0) {
            pokazatPreduprezhdenie(&dialog, "Неверный ввод", "Введите неотрицательное число.");
            thresholdEdit->setFocus();
            return;
        }
        dialog.accept();
    });

    if (dialog.exec() != QDialog::Accepted) {
        return;
    }

    FilterType filterType = (FilterType)criteriaBox->currentData().toInt();

    try {
        vector<KartochkaAudita> filtered = poluchitOtfiltrovannyeZapisi(MAIN_DATA_FILE, filterType, threshold);
        table->setRowCount(0);
        viewTitleLabel->setText("Фильтр: " + criteriaBox->currentText() + ", X = " + thresholdEdit->text());

        if (filtered.empty()) {
            statusBar->showMessage("Подходящих записей не найдено");
            pokazatSoobshchenieInfo(parent, "Фильтрация", "Подходящих записей не найдено.");
            return;
        }

        for (size_t i = 0; i < filtered.size(); i++) {
            dobavitStrokuVTablitsu(table, filtered[i]);
        }
        statusBar->showMessage(vStrokuQt("Найдено записей: " + to_string(filtered.size())));
    } catch (const exception &ex) {
        pokazatOshibku(parent, "Ошибка фильтрации", ex.what());
    }
}

void otkrytRaschetRiskov(QWidget *parent) {
    QDialog askDlg(parent);
    askDlg.setWindowTitle("Расчет рисков УК");
    askDlg.setMinimumWidth(380);

    QVBoxLayout *askLayout = new QVBoxLayout(&askDlg);
    askLayout->addWidget(new QLabel("Пороговый индекс соответствия T (0-100):"));

    QLineEdit *thresholdEdit = new QLineEdit("60");
    askLayout->addWidget(thresholdEdit);

    QHBoxLayout *askBtns = new QHBoxLayout();
    QPushButton *calcBtn = new QPushButton("Рассчитать");
    QPushButton *cancelBtn = new QPushButton("Отмена");
    calcBtn->setDefault(true);
    askBtns->addStretch();
    askBtns->addWidget(calcBtn);
    askBtns->addWidget(cancelBtn);
    askLayout->addLayout(askBtns);

    uint32_t threshold = 60;
    QObject::connect(cancelBtn, &QPushButton::clicked, &askDlg, &QDialog::reject);
    QObject::connect(calcBtn, &QPushButton::clicked, &askDlg, [&]() {
        string raw = izStrokiQt(thresholdEdit->text());
        if (raw.empty()) {
            threshold = 60;
            askDlg.accept();
            return;
        }
        uint32_t val = 0;
        if (!prochitat_TseloeChislo(raw, val) || val > 100) {
            pokazatPreduprezhdenie(&askDlg, "Неверный ввод", "Введите целое число от 0 до 100.");
            thresholdEdit->setFocus();
            return;
        }
        threshold = val;
        askDlg.accept();
    });

    if (askDlg.exec() != QDialog::Accepted) {
        return;
    }
    try {
        ItogiRiskov summary = rasschitat_Riski(MAIN_DATA_FILE, threshold);
        if (summary.totalCompanies == 0) {
            pokazatSoobshchenieInfo(parent, "Пустой файл", "В файле \"" + MAIN_DATA_FILE + "\" нет записей.");
            return;
        }

        QDialog reportDlg(parent);
        reportDlg.setWindowTitle(vStrokuQt("Сводный расчет рисков (порог T = " + to_string(threshold) + ")"));
        reportDlg.resize(840, 480);

        QVBoxLayout *reportLayout = new QVBoxLayout(&reportDlg);

        QTableWidget *riskTable = new QTableWidget();
        riskTable->setColumnCount(6);
        riskTable->setHorizontalHeaderLabels(
            {"№", "ИНН", "Наименование УК", "Индекс", "Наруш./дом (K)", "Уровень риска"});
        riskTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
        riskTable->setSelectionBehavior(QAbstractItemView::SelectRows);
        riskTable->setAlternatingRowColors(true);
        riskTable->verticalHeader()->setVisible(false);
        riskTable->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
        riskTable->horizontalHeader()->setSectionResizeMode(2, QHeaderView::Stretch);

        for (size_t i = 0; i < summary.spisokCompanies.size(); i++) {
            StrokaRiska_vOtchete item = summary.spisokCompanies[i];
            int row = riskTable->rowCount();
            riskTable->insertRow(row);

            riskTable->setItem(row, 0, sozdatYacheykuRiska(QString::number(i + 1)));
            riskTable->setItem(row, 1, sozdatYacheykuRiska(item.zapis.inn));
            riskTable->setItem(row, 2, sozdatYacheykuRiska(item.zapis.companyName, Qt::AlignLeft | Qt::AlignVCenter));
            riskTable->setItem(row, 3, sozdatYacheykuRiska(QString::number(item.zapis.IndexSootvetstviya)));
            riskTable->setItem(row, 4, sozdatYacheykuRiska(QString::number(item.narusheniyNaDom, 'f', 3)));

            QTableWidgetItem *riskCell = sozdatYacheykuRiska(vStrokuQt(item.riskLevel));
            if (item.riskLevel == "Высокий") {
                riskCell->setBackground(QColor(255, 220, 220));
                riskCell->setForeground(QColor(160, 20, 20));
            } else if (item.riskLevel == "Средний") {
                riskCell->setBackground(QColor(255, 243, 205));
                riskCell->setForeground(QColor(140, 95, 0));
            } else {
                riskCell->setBackground(QColor(218, 245, 222));
                riskCell->setForeground(QColor(20, 110, 40));
            }
            riskTable->setItem(row, 5, riskCell);
        }
        reportLayout->addWidget(riskTable);

        QString stats = QString("Всего УК: %1 | Средний индекс: %2 | Сумма штрафов: %3 руб. | Высокий риск: %4 (%5%)")
                            .arg(summary.totalCompanies)
                            .arg(summary.sredniyIndex, 0, 'f', 2)
                            .arg(summary.summaVsekhShtrafov, 0, 'f', 2)
                            .arg(summary.CountCompanies_sVysokimRiskom)
                            .arg(summary.protsentVysokogoRiska, 0, 'f', 2);

        if (summary.estKompaniyaDlyaProverki) {
            KartochkaAudita p = summary.kompaniyaDlyaProverki;
            stats += QString("\nВнеплановая проверка: %1 (ИНН %2, индекс %3, нарушений %4)")
                         .arg(p.companyName)
                         .arg(p.inn)
                         .arg(p.IndexSootvetstviya)
                         .arg(p.CountNarusheniy);
        }

        QGroupBox *summaryBox = new QGroupBox("Итоги");
        QVBoxLayout *summaryLayout = new QVBoxLayout(summaryBox);
        QLabel *summaryLabel = new QLabel(stats);
        summaryLabel->setWordWrap(true);
        summaryLabel->setTextInteractionFlags(Qt::TextSelectableByMouse);
        summaryLayout->addWidget(summaryLabel);
        reportLayout->addWidget(summaryBox);

        QHBoxLayout *closeRow = new QHBoxLayout();
        QPushButton *saveBtn = new QPushButton("Сохранить отчет...");
        QPushButton *closeBtn = new QPushButton("Закрыть");
        closeBtn->setDefault(true);
        closeRow->addWidget(saveBtn);
        closeRow->addStretch();
        closeRow->addWidget(closeBtn);
        reportLayout->addLayout(closeRow);

        QObject::connect(saveBtn, &QPushButton::clicked, &reportDlg, [&]() {
            QString path = QFileDialog::getSaveFileName(&reportDlg, "Сохранить отчет", "risk_report.txt",
                                                        "Текстовые файлы (*.txt);;Все файлы (*)");
            if (path.isEmpty()) {
                return;
            }
            if (!path.endsWith(".txt")) {
                path += ".txt";
            }

            try {
                exportOtchetRiskovVTextFile(path.toStdString(), threshold, summary);
                pokazatSoobshchenieInfo(&reportDlg, "Сохранено", "Отчет сохранен в \"" + path.toStdString() + "\"");
            } catch (const exception &ex) {
                pokazatOshibku(&reportDlg, "Ошибка сохранения", ex.what());
            }
        });

        QObject::connect(closeBtn, &QPushButton::clicked, &reportDlg, &QDialog::accept);
        reportDlg.exec();
    } catch (const exception &ex) {
        pokazatOshibku(parent, "Ошибка расчета", ex.what());
    }
}
void otkrytFormirovanieAktaOtsenki(QWidget *parent, QTableWidget *table, QStatusBar *statusBar) {
    int selectedRow = table->currentRow();
    if (selectedRow < 0) {
        pokazatPreduprezhdenie(parent, "Выбор компании",
                               "Сначала выделите нужную компанию в таблице, для которой нужно сформировать акт.");
        return;
    }

    QTableWidgetItem *innItem = table->item(selectedRow, 1);
    if (!innItem) {
        return;
    }

    string targetInn = izStrokiQt(innItem->text());
    KartochkaAudita foundRec = {};
    bool isFound = false;

    try {
        naytiZapisiPoInn(MAIN_DATA_FILE, targetInn, [&](const KartochkaAudita &rec) {
            if (!isFound) {
                foundRec = rec;
                isFound = true;
            }
        });
    } catch (const exception &ex) {
        pokazatOshibku(parent, "Ошибка чтения данных", ex.what());
        return;
    }

    if (!isFound) {
        pokazatOshibku(parent, "Ошибка", "Не удалось загрузить карточку выбранной компании из файла.");
        return;
    }

    QDialog setupDlg(parent);
    setupDlg.setWindowTitle("Формирование акта оценки аудита ИБ");
    setupDlg.setMinimumWidth(440);

    QVBoxLayout *setupLayout = new QVBoxLayout(&setupDlg);
    QFormLayout *setupForm = new QFormLayout();

    QLineEdit *auditorEdit = new QLineEdit();
    auditorEdit->setPlaceholderText("Например: Иванов И.И., специалист по ИБ");
    QComboBox *standardBox = new QComboBox();
    standardBox->addItem("Приказ ФСТЭК России № 239 и ГОСТ Р 57580.1-2017");
    standardBox->addItem("Приказ ФСТЭК России № 17 и ФЗ-152 «О персональных данных»");

    setupForm->addRow("Аудитор (ФИО, должность):", auditorEdit);
    setupForm->addRow("Нормативный стандарт:", standardBox);
    setupLayout->addLayout(setupForm);

    QHBoxLayout *setupBtns = new QHBoxLayout();
    QPushButton *createBtn = new QPushButton("Сформировать документ");
    QPushButton *cancelBtn = new QPushButton("Отмена");
    createBtn->setDefault(true);
    setupBtns->addStretch();
    setupBtns->addWidget(createBtn);
    setupBtns->addWidget(cancelBtn);
    setupLayout->addLayout(setupBtns);

    QObject::connect(cancelBtn, &QPushButton::clicked, &setupDlg, &QDialog::reject);
    QObject::connect(createBtn, &QPushButton::clicked, &setupDlg, &QDialog::accept);

    if (setupDlg.exec() != QDialog::Accepted) {
        return;
    }

    QString auditorName = auditorEdit->text().trimmed();
    if (auditorName.isEmpty()) {
        auditorName = "Дежурный аудитор ИБ (АС «Аудит-УК»)";
    }
    QString standardName = standardBox->currentText();

    int doneFlags = poschitatVypolnennyeFlazhki(foundRec);
    QString verdictText;
    QString verdictColor;
    if (foundRec.IndexSootvetstviya >= 80 && foundRec.CountNarusheniy == 0 && doneFlags == 4) {
        verdictText = "СООТВЕТСТВУЕТ ТРЕБОВАНИЯМ ИБ (Высокий уровень защищенности)";
        verdictColor = "#1b5e20";
    } else if (foundRec.IndexSootvetstviya >= 60 && foundRec.CountNarusheniy < 5) {
        verdictText = "ОГРАНИЧЕННО СООТВЕТСТВУЕТ (Требуется устранение замечаний в плановом порядке)";
        verdictColor = "#e65100";
    } else {
        verdictText = "НЕ СООТВЕТСТВУЕТ ТРЕБОВАНИЯМ (Критический риск ИБ, назначена внеплановая проверка)";
        verdictColor = "#b71c1c";
    }

    QString recommendationsHtml = "<ul>";
    if (!foundRec.estReglamentIB) {
        recommendationsHtml += "<li>Разработать и утвердить внутренний регламент ИБ и политику парольной защиты.</li>";
    }
    if (!foundRec.estKontrolBitrix24) {
        recommendationsHtml += "<li>Настроить разграничение прав доступа и аудит действий в портале Битрикс24.</li>";
    }
    if (!foundRec.estSredstvaZashchity) {
        recommendationsHtml += "<li>Внедрить средства защиты информации (СЗИ) и регулярное резервное копирование.</li>";
    }
    if (!foundRec.estZhurnalIncidentov) {
        recommendationsHtml += "<li>Ввести обязательный журнал регистрации и расследования инцидентов ИБ.</li>";
    }
    if (foundRec.CountNarusheniy > 0) {
        recommendationsHtml += QString("<li>Устранить выявленные нарушения в количестве %1 шт.</li>").arg(foundRec.CountNarusheniy);
    }
    if (doneFlags == 4 && foundRec.CountNarusheniy == 0) {
        recommendationsHtml += "<li>Нарушений не выявлено. Проводить плановый аудит 1 раз в год.</li>";
    }
    recommendationsHtml += "</ul>";

    QString htmlDoc = QString(
        "<html><head><meta charset='utf-8'>"
        "<style>"
        "body { font-family: 'Times New Roman', serif; font-size: 14px; color: #111; margin: 20px; }"
        "h2 { text-align: center; margin-bottom: 4px; text-transform: uppercase; }"
        ".sub { text-align: center; font-size: 12px; color: #444; margin-bottom: 18px; }"
        "table { width: 100%; border-collapse: collapse; margin-top: 10px; margin-bottom: 14px; }"
        "th, td { border: 1px solid #333; padding: 6px 8px; text-align: left; }"
        "th { background-color: #f0f2f5; }"
        ".verdict { padding: 10px; border: 2px solid %1; color: %1; font-weight: bold; text-align: center; margin: 12px 0; }"
        ".signs { margin-top: 24px; }"
        "</style></head><body>"
        "<h2>Акт оценки соответствия требованиям информационной безопасности № %2</h2>"
        "<div class='sub'>Сформировано в АС «Аудит-УК» на основании: %3</div>"
        "<table>"
        "<tr><th width='40%'>Наименование проверяемой организации</th><td><b>%4</b></td></tr>"
        "<tr><th>ИНН организации (подтвержден по ЕГРЮЛ ФНС)</th><td>%5</td></tr>"
        "<tr><th>Дата проведения аудита</th><td>%6</td></tr>"
        "<tr><th>Количество обслуживаемых объектов (домов)</th><td>%7</td></tr>"
        "<tr><th>Выявлено нарушений / Назначено штрафов</th><td>%8 нарушений / %9 руб.</td></tr>"
        "<tr><th>Интегральный индекс соответствия ИБ</th><td><b>%10 из 100 баллов</b> (выполнено критериев: %11 из 4)</td></tr>"
        "</table>"
        "<b>Результаты проверки организационно-технических мер (чек-лист):</b>"
        "<table>"
        "<tr><th>Критерий проверки</th><th width='25%'>Статус выполнения</th></tr>"
        "<tr><td>1. Внутренний регламент информационной безопасности</td><td>%12</td></tr>"
        "<tr><td>2. Контроль доступа и действий пользователей в системе Битрикс24</td><td>%13</td></tr>"
        "<tr><td>3. Внедрение средств защиты информации (СЗИ) и резервного копирования</td><td>%14</td></tr>"
        "<tr><td>4. Ведение журнала регистрации инцидентов ИБ</td><td>%15</td></tr>"
        "</table>"
        "<div class='verdict'>ЗАКЛЮЧЕНИЕ АУДИТА: %16</div>"
        "<b>Рекомендации по устранению несоответствий:</b>"
        "%17"
        "<div class='signs'>"
        "<p>Аудитор: _________________________ / %18 /</p>"
        "<p>Представитель проверяемой организации: _________________________ / ________________ /</p>"
        "</div>"
        "</body></html>"
    )
    .arg(verdictColor)
    .arg(foundRec.id)
    .arg(standardName.toHtmlEscaped())
    .arg(vStrokuQt(foundRec.companyName).toHtmlEscaped())
    .arg(foundRec.inn)
    .arg(foundRec.auditDate)
    .arg(foundRec.housesCount)
    .arg(foundRec.CountNarusheniy)
    .arg(QString::number(foundRec.summaShtrafov, 'f', 2))
    .arg(foundRec.IndexSootvetstviya)
    .arg(doneFlags)
    .arg(foundRec.estReglamentIB ? "<b>Выполнено [✓]</b>" : "<span style='color:#b71c1c;'>Не выполнено [✗]</span>")
    .arg(foundRec.estKontrolBitrix24 ? "<b>Выполнено [✓]</b>" : "<span style='color:#b71c1c;'>Не выполнено [✗]</span>")
    .arg(foundRec.estSredstvaZashchity ? "<b>Выполнено [✓]</b>" : "<span style='color:#b71c1c;'>Не выполнено [✗]</span>")
    .arg(foundRec.estZhurnalIncidentov ? "<b>Выполнено [✓]</b>" : "<span style='color:#b71c1c;'>Не выполнено [✗]</span>")
    .arg(verdictText)
    .arg(recommendationsHtml)
    .arg(auditorName.toHtmlEscaped());

    QDialog previewDlg(parent);
    previewDlg.setWindowTitle("Предпросмотр Акта оценки ИБ");
    previewDlg.resize(760, 620);

    QVBoxLayout *prevLayout = new QVBoxLayout(&previewDlg);
    QTextBrowser *browser = new QTextBrowser();
    browser->setHtml(htmlDoc);
    prevLayout->addWidget(browser);

    QHBoxLayout *prevBtns = new QHBoxLayout();
    QPushButton *saveHtmlBtn = new QPushButton("Сохранить акт в файл (.html)");
    QPushButton *closeBtn = new QPushButton("Закрыть");
    saveHtmlBtn->setDefault(true);
    prevBtns->addStretch();
    prevBtns->addWidget(saveHtmlBtn);
    prevBtns->addWidget(closeBtn);
    prevLayout->addLayout(prevBtns);

    QObject::connect(closeBtn, &QPushButton::clicked, &previewDlg, &QDialog::accept);
    QObject::connect(saveHtmlBtn, &QPushButton::clicked, &previewDlg, [&]() {
        QString defaultName = QString("Akt_Otsenki_IB_%1.html").arg(foundRec.inn);
        QString filePath = QFileDialog::getSaveFileName(&previewDlg, "Сохранить акт оценки", defaultName,
                                                        "HTML документ (*.html);;Все файлы (*)");
        if (filePath.isEmpty()) {
            return;
        }
        if (!filePath.endsWith(".html")) {
            filePath += ".html";
        }

        QFile outFile(filePath);
        if (!outFile.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
            pokazatOshibku(&previewDlg, "Ошибка сохранения", "Не удалось записать файл акта.");
            return;
        }
        outFile.write(htmlDoc.toUtf8());
        outFile.close();

        pokazatSoobshchenieInfo(&previewDlg, "Акт сохранен",
                                "Официальный акт оценки успешно сохранен в файл:\n" + filePath.toStdString());
        statusBar->showMessage("Сформирован акт оценки для ИНН " + QString(foundRec.inn));
    });

    previewDlg.exec();
}
