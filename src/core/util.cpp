#include "util.h"
#include <iostream>
#include <cstdlib>
using namespace std;

int clampInt(int val, int minVal, int maxVal) {
    if (val < minVal) return minVal;
    if (val > maxVal) return maxVal;
    return val;
}

int stringLength(const char* str) {
    int len = 0;
    while (str[len] != '\0') len++;
    return len;
}

bool isDigitChar(char c) {
    return c >= '0' && c <= '9';
}

bool isSpaceChar(char c) {
    return c == ' ' || c == '\t' || c == '\r' || c == '\n';
}

void trimWhitespace(char* str) {
    int len = stringLength(str);
    while (len > 0 && isSpaceChar(str[len - 1])) len--;
    str[len] = '\0';

    int start = 0;
    while (isSpaceChar(str[start])) start++;
    if (start > 0) {
        int i = 0;
        while (str[start + i] != '\0') {
            str[i] = str[start + i];
            i++;
        }
        str[i] = '\0';
    }
}

bool stringEquals(const char* a, const char* b) {
    int i = 0;
    while (a[i] != '\0' && b[i] != '\0') {
        if (a[i] != b[i]) return false;
        i++;
    }
    return a[i] == b[i];
}

void copyString(char* dest, const char* src, int destSize) {
    if (destSize <= 0) return;
    int i = 0;
    while (i < destSize - 1 && src[i] != '\0') {
        dest[i] = src[i];
        i++;
    }
    dest[i] = '\0';
}

void toUpperCase(char* str) {
    for (int i = 0; str[i] != '\0'; i++) {
        if (str[i] >= 'a' && str[i] <= 'z') str[i] = (char)(str[i] - 'a' + 'A');
    }
}

bool parseInt(const char* str, int& outValue) {
    int i = 0;
    bool negative = false;
    if (str[i] == '-' || str[i] == '+') {
        negative = (str[i] == '-');
        i++;
    }
    if (!isDigitChar(str[i])) return false;

    int value = 0;
    int digits = 0;
    while (isDigitChar(str[i])) {
        if (digits >= 8) return false;
        value = value * 10 + (str[i] - '0');
        digits++;
        i++;
    }
    if (str[i] != '\0') return false;

    outValue = negative ? -value : value;
    return true;
}

bool readLine(istream& in, char* buffer, int bufferSize) {
    if (bufferSize <= 0) return false;
    buffer[0] = '\0';

    in.getline(buffer, bufferSize);
    if (in.fail()) {
        if (in.eof()) return false;
        in.clear();
        in.ignore(100000, '\n');
    }

    int len = stringLength(buffer);
    if (len > 0 && buffer[len - 1] == '\r') buffer[len - 1] = '\0';
    return true;
}

void printHeader(const char* title) {
    const int WIDTH = 60;
    int len = stringLength(title);
    int pad = (WIDTH - len) / 2;
    if (pad < 0) pad = 0;

    for (int i = 0; i < WIDTH; i++) cout << '=';
    cout << '\n';
    for (int i = 0; i < pad; i++) cout << ' ';
    cout << title << '\n';
    for (int i = 0; i < WIDTH; i++) cout << '=';
    cout << '\n';
}

void clearScreen() {
#ifdef _WIN32
    system("cls");
#else
    cout << "\033[2J\033[H";
    cout.flush();
#endif
}
