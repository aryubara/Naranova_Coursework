#include "ui_dialogs.h"

#include <QAbstractItemView>
#include <QDialog>
#include <QFont>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QVBoxLayout>
#include <QWidget>

#include "auth.h"
#include "processor.h"
#include "record.h"

using namespace std;

QString vStrokuQt(const string &text) {
    return QString::fromUtf8(text.c_str());
}

string izStrokiQt(const QString &text) {
    return text.trimmed().toUtf8().toStdString();
}

static QTableWidgetItem *sozdatYacheykuTablitsy(const QString &value, Qt::Alignment vyravnivanie = Qt::AlignCenter) {
    QTableWidgetItem *item = new QTableWidgetItem(value);
    item->setTextAlignment(vyravnivanie);
    return item;
}

static void obrabotatOshibkuPolya(QDialog &dialog, const string &field, const string &reason, QLineEdit *edit) {
    bool retry = zaprositPodtverzhdenie(&dialog, "Ошибка ввода", field + ": " + reason + ".\n\nПовторить ввод или отменить?",
                               "Повторить", "Отмена");
    if (retry) {
        edit->setFocus();
        edit->selectAll();
    } else {
        dialog.reject();
    }
}

bool prochitat_TseloeChislo(const string &text, uint32_t &outValue) {
    if (text.empty() || text[0] == '-' || text[0] == '+') {
        return false;
    }
    bool ok = false;
    uint32_t val = vStrokuQt(text).toUInt(&ok);
    if (!ok) {
        return false;
    }
    outValue = val;
    return true;
}

bool prochitatNomerZapisi(const string &text, size_t &outValue) {
    if (text.empty() || text[0] == '-' || text[0] == '+') {
        return false;
    }
    bool ok = false;
    unsigned long long val = vStrokuQt(text).toULongLong(&ok);
    if (!ok) {
        return false;
    }
    outValue = (size_t)val;
    return true;
}

bool prochitatDrobnoeChislo(const string &text, double &outValue) {
    if (text.empty()) {
        return false;
    }
    QString str = vStrokuQt(text).replace(',', '.');
    bool ok = false;
    double val = str.toDouble(&ok);
    if (!ok) {
        return false;
    }
    outValue = val;
    return true;
}

void pokazatSoobshchenieInfo(QWidget *parent, const string &title, const string &text) {
    QMessageBox box(QMessageBox::Information, vStrokuQt(title), vStrokuQt(text), QMessageBox::NoButton, parent);
    box.addButton("ОК", QMessageBox::AcceptRole);
    box.exec();
}

void pokazatPreduprezhdenie(QWidget *parent, const string &title, const string &text) {
    QMessageBox box(QMessageBox::Warning, vStrokuQt(title), vStrokuQt(text), QMessageBox::NoButton, parent);
    box.addButton("ОК", QMessageBox::AcceptRole);
    box.exec();
}

void pokazatOshibku(QWidget *parent, const string &title, const string &text) {
    QMessageBox box(QMessageBox::Critical, vStrokuQt(title), vStrokuQt(text), QMessageBox::NoButton, parent);
    box.addButton("ОК", QMessageBox::AcceptRole);
    box.exec();
}

bool zaprositPodtverzhdenie(QWidget *parent, const string &title, const string &text, const string &yesText,
                   const string &noText) {
    QMessageBox box(QMessageBox::Question, vStrokuQt(title), vStrokuQt(text), QMessageBox::NoButton, parent);
    QPushButton *yesBtn = box.addButton(vStrokuQt(yesText), QMessageBox::YesRole);
    QPushButton *noBtn = box.addButton(vStrokuQt(noText), QMessageBox::NoRole);
    box.setDefaultButton(noBtn);
    box.exec();
    return box.clickedButton() == yesBtn;
}

void nastroitTablitsuAudita(QTableWidget *table) {
    table->setColumnCount(8);
    table->setHorizontalHeaderLabels(
        {"№", "ИНН", "Наименование УК", "Дата аудита", "Дома", "Наруш.", "Штрафы (руб.)", "Индекс"});

    table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table->setSelectionBehavior(QAbstractItemView::SelectRows);
    table->setSelectionMode(QAbstractItemView::SingleSelection);
    table->setAlternatingRowColors(true);
    table->verticalHeader()->setVisible(false);
    table->horizontalHeader()->setStretchLastSection(false);
    table->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
    table->horizontalHeader()->setSectionResizeMode(2, QHeaderView::Stretch);
}

void dobavitStrokuVTablitsu(QTableWidget *table, const KartochkaAudita &rec) {
    int row = table->rowCount();
    table->insertRow(row);

    table->setItem(row, 0, sozdatYacheykuTablitsy(QString::number(row + 1)));
    table->setItem(row, 1, sozdatYacheykuTablitsy(rec.inn));
    table->setItem(row, 2, sozdatYacheykuTablitsy(rec.companyName, Qt::AlignLeft | Qt::AlignVCenter));
    table->setItem(row, 3, sozdatYacheykuTablitsy(rec.auditDate));
    table->setItem(row, 4, sozdatYacheykuTablitsy(QString::number(rec.housesCount)));
    table->setItem(row, 5, sozdatYacheykuTablitsy(QString::number(rec.CountNarusheniy)));
    table->setItem(row, 6, sozdatYacheykuTablitsy(QString::number(rec.summaShtrafov, 'f', 2), Qt::AlignRight | Qt::AlignVCenter));
    table->setItem(row, 7, sozdatYacheykuTablitsy(QString::number(rec.IndexSootvetstviya)));
}

bool pokazatOknoRegistratsii() {
    QDialog dialog;
    dialog.setWindowTitle("АС \"Аудит-УК\" - создание учетной записи");
    dialog.setMinimumWidth(420);

    QVBoxLayout *mainLayout = new QVBoxLayout(&dialog);

    QLabel *titleLabel = new QLabel("АС \"Аудит-УК\"");
    titleLabel->setAlignment(Qt::AlignCenter);
    QFont titleFont = titleLabel->font();
    titleFont.setBold(true);
    titleFont.setPointSize(12);
    titleLabel->setFont(titleFont);
    mainLayout->addWidget(titleLabel);

    QLabel *hintLabel = new QLabel("Задайте логин и пароль для входа в систему:");
    hintLabel->setWordWrap(true);
    mainLayout->addWidget(hintLabel);

    QFormLayout *form = new QFormLayout();
    QLineEdit *loginEdit = new QLineEdit();
    loginEdit->setPlaceholderText("3-31 символ (латиница, цифры, _ или -)");

    QLineEdit *passEdit = new QLineEdit();
    passEdit->setEchoMode(QLineEdit::Password);
    passEdit->setPlaceholderText("Минимум 6 символов");

    QLineEdit *confirmEdit = new QLineEdit();
    confirmEdit->setEchoMode(QLineEdit::Password);
    confirmEdit->setPlaceholderText("Повторите пароль");

    form->addRow("Логин:", loginEdit);
    form->addRow("Пароль:", passEdit);
    form->addRow("Повтор пароля:", confirmEdit);
    mainLayout->addLayout(form);

    QHBoxLayout *btnLayout = new QHBoxLayout();
    QPushButton *saveBtn = new QPushButton("Сохранить");
    QPushButton *exitBtn = new QPushButton("Выход");
    saveBtn->setDefault(true);
    btnLayout->addStretch();
    btnLayout->addWidget(saveBtn);
    btnLayout->addWidget(exitBtn);
    mainLayout->addLayout(btnLayout);

    QObject::connect(exitBtn, &QPushButton::clicked, &dialog, &QDialog::reject);
    QObject::connect(saveBtn, &QPushButton::clicked, &dialog, [&]() {
        string login = izStrokiQt(loginEdit->text());
        string password = passEdit->text().toUtf8().toStdString();
        string confirm = confirmEdit->text().toUtf8().toStdString();
        string reason;

        if (!proverkaNewLogin(login, reason)) {
            pokazatPreduprezhdenie(&dialog, "Ошибка", "Логин: " + reason);
            loginEdit->setFocus();
            return;
        }
        if (!proverkaNewParol(password, reason)) {
            pokazatPreduprezhdenie(&dialog, "Ошибка", "Пароль: " + reason);
            passEdit->setFocus();
            return;
        }
        if (password != confirm) {
            pokazatPreduprezhdenie(&dialog, "Ошибка", "Пароли не совпадают.");
            confirmEdit->clear();
            confirmEdit->setFocus();
            return;
        }

        try {
            sohranitParol(login, password);
            pokazatSoobshchenieInfo(&dialog, "Готово", "Учетные данные сохранены. Теперь войдите в систему.");
            dialog.accept();
        } catch (const exception &ex) {
            pokazatOshibku(&dialog, "Ошибка сохранения", ex.what());
        }
    });

    return dialog.exec() == QDialog::Accepted;
}

bool pokazatOknoVkhoda() {
    if (!sozdalsyaParol() && !pokazatOknoRegistratsii()) {
        return false;
    }

    QDialog dialog;
    dialog.setWindowTitle("АС \"Аудит-УК\" - вход");
    dialog.setMinimumWidth(400);

    QVBoxLayout *mainLayout = new QVBoxLayout(&dialog);

    QLabel *titleLabel = new QLabel("Авторизация в системе \"Аудит-УК\"");
    titleLabel->setAlignment(Qt::AlignCenter);
    QFont titleFont = titleLabel->font();
    titleFont.setBold(true);
    titleFont.setPointSize(12);
    titleLabel->setFont(titleFont);
    mainLayout->addWidget(titleLabel);

    QFormLayout *form = new QFormLayout();
    QLineEdit *loginEdit = new QLineEdit();
    loginEdit->setPlaceholderText("Логин");

    QLineEdit *passEdit = new QLineEdit();
    passEdit->setEchoMode(QLineEdit::Password);
    passEdit->setPlaceholderText("Пароль");

    form->addRow("Логин:", loginEdit);
    form->addRow("Пароль:", passEdit);
    mainLayout->addLayout(form);

    QHBoxLayout *btnLayout = new QHBoxLayout();
    QPushButton *loginBtn = new QPushButton("Войти");
    QPushButton *exitBtn = new QPushButton("Выход");
    loginBtn->setDefault(true);
    btnLayout->addStretch();
    btnLayout->addWidget(loginBtn);
    btnLayout->addWidget(exitBtn);
    mainLayout->addLayout(btnLayout);

    QObject::connect(exitBtn, &QPushButton::clicked, &dialog, &QDialog::reject);
    QObject::connect(loginBtn, &QPushButton::clicked, &dialog, [&]() {
        string login = izStrokiQt(loginEdit->text());
        string password = passEdit->text().toUtf8().toStdString();

        try {
            if (proveritVhod(login, password)) {
                dialog.accept();
            } else {
                pokazatPreduprezhdenie(&dialog, "Ошибка входа", "Неверный логин или пароль.");
                passEdit->clear();
                passEdit->setFocus();
            }
        } catch (const exception &ex) {
            pokazatOshibku(&dialog, "Ошибка", ex.what());
        }
    });

    return dialog.exec() == QDialog::Accepted;
}

bool pokazatFormuZapisi(QWidget *parent, const string &windowTitle, KartochkaAudita &zapis, bool isEditMode) {
    QDialog dialog(parent);
    dialog.setWindowTitle(vStrokuQt(windowTitle));
    dialog.setMinimumWidth(460);

    QVBoxLayout *mainLayout = new QVBoxLayout(&dialog);
    mainLayout->addWidget(new QLabel("Заполните данные о проверке УК:"));

    QFormLayout *form = new QFormLayout();

    QLineEdit *innEdit = new QLineEdit();
    innEdit->setPlaceholderText("10 цифр (например, 5406123456)");
    QLineEdit *nameEdit = new QLineEdit();
    nameEdit->setPlaceholderText("От 1 до 63 символов");
    QLineEdit *dateEdit = new QLineEdit();
    dateEdit->setPlaceholderText("ГГГГ-ММ-ДД (например, 2026-10-15)");
    QLineEdit *housesEdit = new QLineEdit();
    housesEdit->setPlaceholderText("От 1 до 10000");
    QLineEdit *violationsEdit = new QLineEdit();
    violationsEdit->setPlaceholderText("От 0 до 1000");
    QLineEdit *fineEdit = new QLineEdit();
    fineEdit->setPlaceholderText("Например, 150000.00");
    QLineEdit *scoreEdit = new QLineEdit();
    scoreEdit->setPlaceholderText("От 0 до 100");

    if (isEditMode) {
        innEdit->setText(zapis.inn);
        nameEdit->setText(zapis.companyName);
        dateEdit->setText(zapis.auditDate);
        housesEdit->setText(QString::number(zapis.housesCount));
        violationsEdit->setText(QString::number(zapis.CountNarusheniy));
        fineEdit->setText(QString::number(zapis.summaShtrafov, 'f', 2));
        scoreEdit->setText(QString::number(zapis.IndexSootvetstviya));
    }

    form->addRow("ИНН УК:", innEdit);
    form->addRow("Наименование УК:", nameEdit);
    form->addRow("Дата аудита:", dateEdit);
    form->addRow("Количество домов:", housesEdit);
    form->addRow("Количество нарушений:", violationsEdit);
    form->addRow("Сумма штрафов (руб.):", fineEdit);
    form->addRow("Индекс соответствия:", scoreEdit);
    mainLayout->addLayout(form);

    QHBoxLayout *btnLayout = new QHBoxLayout();
    QString okText = "Добавить";
    if (isEditMode) {
        okText = "Сохранить";
    }
    QPushButton *okBtn = new QPushButton(okText);
    QPushButton *cancelBtn = new QPushButton("Отмена");
    okBtn->setDefault(true);
    btnLayout->addStretch();
    btnLayout->addWidget(okBtn);
    btnLayout->addWidget(cancelBtn);
    mainLayout->addLayout(btnLayout);

    QObject::connect(cancelBtn, &QPushButton::clicked, &dialog, &QDialog::reject);

    QObject::connect(okBtn, &QPushButton::clicked, &dialog, [&]() {
        KartochkaAudita tmp = {};
        if (isEditMode) {
            tmp.id = zapis.id;
        } else {
            tmp.id = 1;
        }

        string inn = izStrokiQt(innEdit->text());
        string name = izStrokiQt(nameEdit->text());
        string date = izStrokiQt(dateEdit->text());
        string reason;

        if (!proveritInn(inn, reason)) {
            obrabotatOshibkuPolya(dialog, "ИНН УК", reason, innEdit);
            return;
        }
        if (!proveritCompanyName(name, reason)) {
            obrabotatOshibkuPolya(dialog, "Наименование УК", reason, nameEdit);
            return;
        }
        if (!proveritDatuAudita(date, reason)) {
            obrabotatOshibkuPolya(dialog, "Дата аудита", reason, dateEdit);
            return;
        }
        skopirovatStrokuVBufer(tmp.inn, sizeof(tmp.inn), inn);
        skopirovatStrokuVBufer(tmp.companyName, sizeof(tmp.companyName), name);
        skopirovatStrokuVBufer(tmp.auditDate, sizeof(tmp.auditDate), date);

        uint32_t houses = 0;
        if (!prochitat_TseloeChislo(izStrokiQt(housesEdit->text()), houses) || !proveritHousesCount(houses, reason)) {
            if (reason.empty()) {
                reason = "введите целое число от 1 до 10000";
            }
            obrabotatOshibkuPolya(dialog, "Количество домов", reason, housesEdit);
            return;
        }
        tmp.housesCount = houses;

        uint32_t violations = 0;
        if (!prochitat_TseloeChislo(izStrokiQt(violationsEdit->text()), violations) ||
            !proveritKolichestvoNarusheniy(violations, reason)) {
            if (reason.empty()) {
                reason = "введите целое число от 0 до 1000";
            }
            obrabotatOshibkuPolya(dialog, "Количество нарушений", reason, violationsEdit);
            return;
        }
        tmp.CountNarusheniy = violations;

        double fine = 0.0;
        if (!prochitatDrobnoeChislo(izStrokiQt(fineEdit->text()), fine) || !proveritSummuShtrafov(fine, reason)) {
            if (reason.empty()) {
                reason = "введите корректное число";
            }
            obrabotatOshibkuPolya(dialog, "Сумма штрафов", reason, fineEdit);
            return;
        }
        tmp.summaShtrafov = fine;

        uint32_t score = 0;
        if (!prochitat_TseloeChislo(izStrokiQt(scoreEdit->text()), score) || !proverit_IndexSootvetstviya(score, reason)) {
            if (reason.empty()) {
                reason = "введите целое число от 0 до 100";
            }
            obrabotatOshibkuPolya(dialog, "Индекс соответствия", reason, scoreEdit);
            return;
        }
        tmp.IndexSootvetstviya = score;

        zapis = tmp;
        dialog.accept();
    });

    return dialog.exec() == QDialog::Accepted;
}

bool zaprositNomerZapisi(QWidget *parent, const string &title, const string &prompt, size_t preselectedNumber,
                           size_t maxNumber, size_t &outNumber) {
    QDialog dialog(parent);
    dialog.setWindowTitle(vStrokuQt(title));
    dialog.setMinimumWidth(360);

    QVBoxLayout *layout = new QVBoxLayout(&dialog);
    layout->addWidget(new QLabel(vStrokuQt(prompt)));

    QLineEdit *numEdit = new QLineEdit();
    if (preselectedNumber >= 1 && preselectedNumber <= maxNumber) {
        numEdit->setText(QString::number(preselectedNumber));
    }
    numEdit->setPlaceholderText(vStrokuQt("От 1 до " + to_string(maxNumber)));
    layout->addWidget(numEdit);

    QHBoxLayout *btns = new QHBoxLayout();
    QPushButton *okBtn = new QPushButton("Выбрать");
    QPushButton *cancelBtn = new QPushButton("Отмена");
    okBtn->setDefault(true);
    btns->addStretch();
    btns->addWidget(okBtn);
    btns->addWidget(cancelBtn);
    layout->addLayout(btns);

    QObject::connect(cancelBtn, &QPushButton::clicked, &dialog, &QDialog::reject);
    QObject::connect(okBtn, &QPushButton::clicked, &dialog, [&]() {
        size_t val = 0;
        if (!prochitatNomerZapisi(izStrokiQt(numEdit->text()), val) || val < 1 || val > maxNumber) {
            pokazatPreduprezhdenie(&dialog, "Неверный номер", "Введите число от 1 до " + to_string(maxNumber) + ".");
            numEdit->setFocus();
            return;
        }
        outNumber = val;
        dialog.accept();
    });

    return dialog.exec() == QDialog::Accepted;
}
