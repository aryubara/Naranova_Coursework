#pragma once

class QLabel;
class QStatusBar;
class QTableWidget;
class QWidget;

void otkrytPoisk_po_Inn(QWidget* parent, QTableWidget* table, QLabel* viewTitleLabel, QStatusBar* statusBar);
void otkrytSortirovkuZapisey(QWidget* parent, QTableWidget* table, QLabel* viewTitleLabel, QStatusBar* statusBar);
void otkrytFiltratsiyuZapisey(QWidget* parent, QTableWidget* table, QLabel* viewTitleLabel, QStatusBar* statusBar);
void otkrytRaschetRiskov(QWidget* parent);
void otkrytFormirovanieAktaOtsenki(QWidget* parent, QTableWidget* table, QStatusBar* statusBar);

