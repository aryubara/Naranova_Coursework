#pragma once

#include <stdexcept>
#include <string>

using namespace std;

class Obschaya_errorProgram : public runtime_error {
   public:
    explicit Obschaya_errorProgram(const string& message);
};

class ErrorOtkrytiaFile : public Obschaya_errorProgram {
   public:
    ErrorOtkrytiaFile(const string& operation, const string& fileName, const string& details = "");
};

class ErrorFormataFile : public Obschaya_errorProgram {
   public:
    ErrorFormataFile(const string& operation, const string& fileName);
};

class ErrorZapisiFile : public Obschaya_errorProgram {
   public:
    ErrorZapisiFile(const string& operation, const string& fileName);
};
