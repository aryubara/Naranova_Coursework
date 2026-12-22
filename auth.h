#pragma once

#include <string>

using namespace std;

bool sozdalsyaParol();
bool proverkaNewLogin(const string& login, string& prichinaOshibki);
bool proverkaNewParol(const string& password, string& prichinaOshibki);
void sohranitParol(const string& login, const string& password);
bool proveritVhod(const string& login, const string& password);
string poluchitTekushchiyLogin();

