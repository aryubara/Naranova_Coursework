#pragma once

#include <QString>
#include <cstddef>
#include <cstdint>
#include <string>

#include "record.h"

using namespace std;

class QTableWidget;
class QWidget;

QString vStrokuQt(const string& text);
string izStrokiQt(const QString& text);

bool prochitat_TseloeChislo(const string& text, uint32_t& outValue);
bool prochitatNomerZapisi(const string& text, size_t& outValue);
bool prochitatDrobnoeChislo(const string& text, double& outValue);

void pokazatSoobshchenieInfo(QWidget* parent, const string& title, const string& text);
void pokazatPreduprezhdenie(QWidget* parent, const string& title, const string& text);
void pokazatOshibku(QWidget* parent, const string& title, const string& text);
bool zaprositPodtverzhdenie(QWidget* parent, const string& title, const string& text, const string& yesText = "Да",
                   const string& noText = "Отмена");

void nastroitTablitsuAudita(QTableWidget* table);
void dobavitStrokuVTablitsu(QTableWidget* table, const KartochkaAudita& rec);

bool pokazatOknoRegistratsii();
bool pokazatOknoVkhoda();
bool pokazatFormuZapisi(QWidget* parent, const string& windowTitle, KartochkaAudita& zapis, bool isEditMode);
bool zaprositNomerZapisi(QWidget* parent, const string& title, const string& prompt, size_t preselectedNumber,
                           size_t maxNumber, size_t& outNumber);
