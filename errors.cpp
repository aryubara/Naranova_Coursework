#include "errors.h"

using namespace std;

static string sobratTextOshibki(const string& operation, const string& fileName, const string& details) {
    string msg = operation + ": файл \"" + fileName + "\" ";
    if (details.empty()) {
        msg += "не найден";
    } else {
        msg += details;
    }
    return msg;
}

Obschaya_errorProgram::Obschaya_errorProgram(const string& message) : runtime_error(message) {}

ErrorOtkrytiaFile::ErrorOtkrytiaFile(const string& operation, const string& fileName, const string& details)
    : Obschaya_errorProgram(sobratTextOshibki(operation, fileName, details)) {}

ErrorFormataFile::ErrorFormataFile(const string& operation, const string& fileName)
    : Obschaya_errorProgram(operation + ": ошибка чтения или неверный формат файла \"" + fileName + "\"") {}

ErrorZapisiFile::ErrorZapisiFile(const string& operation, const string& fileName)
    : Obschaya_errorProgram(operation + ": не удалось записать файл \"" + fileName + "\"") {}
