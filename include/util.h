#ifndef UTIL_H
#define UTIL_H

#include <istream>
using namespace std;

int clampInt(int val, int minVal, int maxVal);
void trimWhitespace(char* str);
bool stringEquals(const char* a, const char* b);
void printHeader(const char* title);
void clearScreen();

int stringLength(const char* str);
void copyString(char* dest, const char* src, int destSize);
void toUpperCase(char* str);
bool isDigitChar(char c);
bool isSpaceChar(char c);
bool parseInt(const char* str, int& outValue);

bool readLine(istream& in, char* buffer, int bufferSize);

#endif
