#include "ui_analysis.h"

#include <QAbstractItemView>
#include <QColor>
#include <QComboBox>
#include <QDialog>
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
    dialog.setWindowTitle("Поиск по ИНН");
    dialog.setMinimumWidth(380);

    QVBoxLayout *layout = new QVBoxLayout(&dialog);
    layout->addWidget(new QLabel("Введите ИНН УК (10 цифр):"));

    QLineEdit *innEdit = new QLineEdit();
    innEdit->setPlaceholderText("5406123456");
    layout->addWidget(innEdit);

    QHBoxLayout *btns = new QHBoxLayout();
    QPushButton *findBtn = new QPushButton("Найти");
    QPushButton *cancelBtn = new QPushButton("Отмена");
    findBtn->setDefault(true);
    btns->addStretch();
    btns->addWidget(findBtn);
    btns->addWidget(cancelBtn);
    layout->addLayout(btns);

    string keyInn;
    QObject::connect(cancelBtn, &QPushButton::clicked, &dialog, &QDialog::reject);
    QObject::connect(findBtn, &QPushButton::clicked, &dialog, [&]() {
        string val = izStrokiQt(innEdit->text());
        string reason;
        if (!proveritInn(val, reason)) {
            pokazatPreduprezhdenie(&dialog, "Неверный ИНН", "Ошибка: " + reason);
            innEdit->setFocus();
            return;
        }
        keyInn = val;
        dialog.accept();
    });

    if (dialog.exec() != QDialog::Accepted) {
        return;
    }

    try {
        table->setRowCount(0);
        size_t found = naytiZapisiPoInn(MAIN_DATA_FILE, keyInn, [&](const KartochkaAudita &rec) {
            dobavitStrokuVTablitsu(table, rec);
        });

        viewTitleLabel->setText(vStrokuQt("Поиск по ИНН " + keyInn));
        if (found == 0) {
            statusBar->showMessage("Совпадений не найдено");
            pokazatSoobshchenieInfo(parent, "Поиск", "Записи с ИНН " + keyInn + " не найдены.");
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
