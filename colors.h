#pragma once
#include <iostream>
#include <fstream>
#include <cstring>
#include <cmath>
#include <string>
#include <climits>
#include <cstdio>

#include <string.h>

// MSVC provides the *_s "safe" functions; MinGW/g++ do not, so map them
// to their standard equivalents when not compiling with MSVC.
#ifndef _MSC_VER
    #define strncpy_s(dst, src, n)  (strncpy((dst), (src), (n)), (dst)[(n)] = '\0')
    #define sscanf_s    sscanf
    #define sprintf_s   snprintf
    #define fopen_s(pfp, name, mode)  ((*(pfp) = fopen((name), (mode))) == nullptr)
#endif

using namespace std;

// ANSI color codes
#define RESET       "\033[0m"
#define BOLD        "\033[1m"
#define DIM         "\033[2m"

#define FG_BLACK    "\033[30m"
#define FG_RED      "\033[31m"
#define FG_GREEN    "\033[32m"
#define FG_YELLOW   "\033[33m"
#define FG_BLUE     "\033[34m"
#define FG_MAGENTA  "\033[35m"
#define FG_CYAN     "\033[36m"
#define FG_WHITE    "\033[37m"

#define BG_BLACK    "\033[40m"
#define BG_RED      "\033[41m"
#define BG_GREEN    "\033[42m"
#define BG_YELLOW   "\033[43m"
#define BG_BLUE     "\033[44m"
#define BG_MAGENTA  "\033[45m"
#define BG_CYAN     "\033[46m"
#define BG_WHITE    "\033[47m"

// Splits a delimited line like "TRAIN|101|Express" into fixed-size tokens.
// Returns the number of tokens produced.
inline int splitLine(const char* line, char delim,
                     char tokens[][64], int maxTokens, int tokenBufSize = 64) {
    int tokIdx = 0;
    int charIdx = 0;

    if (tokIdx < maxTokens)
        tokens[tokIdx][0] = '\0';

    for (int i = 0; line[i] != '\0' && tokIdx < maxTokens; i++) {
        if (line[i] == delim) {
            tokens[tokIdx][charIdx] = '\0';
            tokIdx++;
            charIdx = 0;
            if (tokIdx < maxTokens)
                tokens[tokIdx][0] = '\0';
        } else {
            if (charIdx < tokenBufSize - 1) {
                tokens[tokIdx][charIdx] = line[i];
                charIdx++;
            }
        }
    }

    if (tokIdx < maxTokens) {
        tokens[tokIdx][charIdx] = '\0';
        tokIdx++;
    }

    return tokIdx;
}

inline void printHeader(const char* text) {
    cout << "\n" << BOLD << BG_BLUE << FG_WHITE
        << "  🚂 " << text << "  "
        << RESET << "\n\n";
}

inline void printSuccess(const char* text) {
    cout << FG_GREEN << BOLD << "  ✔  "
        << RESET << FG_GREEN << text
        << RESET << "\n";
}

inline void printError(const char* text) {
    cout << FG_RED << BOLD << "  ✘  "
        << RESET << FG_RED << text
        << RESET << "\n";
}

inline void printInfo(const char* text) {
    cout << FG_CYAN << "  ➤  "
        << RESET << text << "\n";
}

inline void printWarning(const char* text) {
    cout << FG_YELLOW << "  ⚠  "
        << RESET << FG_YELLOW << text
        << RESET << "\n";
}

inline void printSeparator() {
    cout << FG_BLUE
        << "  ─────────────────────────────────────────────────────\n"
        << RESET;
}

inline void printMenuTitle(const char* text) {
    cout << "\n"
        << BOLD << FG_CYAN
        << "╔══════════════════════════════════════════╗\n";

    cout << "║  " << FG_WHITE << text;

    int pad = 40 - (int)strlen(text);
    for (int i = 0; i < pad; i++)
        cout << " ";

    cout << FG_CYAN << "║\n";

    cout << "╚══════════════════════════════════════════╝"
        << RESET << "\n\n";
}

inline void printMenuItem(int num, const char* text) {
    cout << "  "
        << FG_YELLOW << "[" << num << "]"
        << RESET << " "
        << text << "\n";
}
