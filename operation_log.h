#pragma once
#include "colors.h"
using namespace std;

// Minimal int->string helper; avoids pulling in snprintf/itoa.
static char* intToStr(int val, char* buf, int bufSize) {
    if (bufSize < 2) return buf;

    if (val == 0) {
        buf[0] = '0';
        buf[1] = '\0';
        return buf;
    }

    bool negative = (val < 0);
    if (negative) val = -val;

    int i = 0;
    char tmp[32];

    while (val > 0 && i < 30) {
        tmp[i++] = '0' + (val % 10);
        val /= 10;
    }

    if (negative) tmp[i++] = '-';

    int j = 0;
    while (i > 0 && j < bufSize - 1)
        buf[j++] = tmp[--i];

    buf[j] = '\0';
    return buf;
}

// Concatenates up to four strings into dest without overflowing it.
static void buildMsg(char* dest, int destSize,
    const char* a, const char* b = "",
    const char* c = "", const char* d = "") {
    dest[0] = '\0';
    int len = 0;

    const char* parts[4] = { a, b, c, d };

    for (int p = 0; p < 4; p++) {
        const char* src = parts[p];
        while (*src && len < destSize - 1)
            dest[len++] = *src++;
    }

    dest[len] = '\0';
}

struct LogEntry {
    int       sequenceNo;
    char      operation[128];
    LogEntry* next;

    LogEntry(const char* op, int seq)
        : sequenceNo(seq), next(nullptr) {
        strncpy_s(operation, op, 127);
        operation[127] = '\0';
    }
};

// Stack of recent operations. Also tracks which train IDs currently exist so
// we can reject log entries that reference a deleted train.
class OperationLog {
private:
    LogEntry* top;
    int totalOps;

    int activeTrains[500];
    int activeCount;

    bool trainIsActive(int id) {
        for (int i = 0; i < activeCount; i++)
            if (activeTrains[i] == id)
                return true;
        return false;
    }

    void markActive(int id) {
        if (!trainIsActive(id) && activeCount < 500)
            activeTrains[activeCount++] = id;
    }

    void markInactive(int id) {
        for (int i = 0; i < activeCount; i++) {
            if (activeTrains[i] == id) {
                activeTrains[i] = activeTrains[--activeCount];
                return;
            }
        }
    }

    // fgets-based line reader; strips trailing CR/LF.
    bool readLine(FILE* f, char* buf, int bufSize) {
        if (!fgets(buf, bufSize, f))
            return false;

        int len = 0;
        while (buf[len]) len++;

        if (len > 0 && buf[len - 1] == '\n')
            buf[len - 1] = '\0';

        if (len > 1 && buf[len - 2] == '\r')
            buf[len - 2] = '\0';

        return true;
    }

public:
    OperationLog() : top(nullptr), totalOps(0), activeCount(0) {}

    ~OperationLog() {
        while (top) {
            LogEntry* nxt = top->next;
            delete top;
            top = nxt;
        }
    }

    void log(const char* operation) {
        LogEntry* entry = new LogEntry(operation, ++totalOps);
        entry->next = top;
        top = entry;
    }

    void logTrainCreated(int id, const char* name) {
        markActive(id);

        char idBuf[16];
        intToStr(id, idBuf, 16);

        char msg[128];
        buildMsg(msg, 128,
            "Train CREATED | ID:", idBuf,
            " | Name:", name);

        log(msg);
    }

    void logTrainDeleted(int id) {
        if (!trainIsActive(id))
            printWarning("Logical inconsistency: train was not active.");

        markInactive(id);

        char idBuf[16];
        intToStr(id, idBuf, 16);

        char msg[128];
        buildMsg(msg, 128,
            "Train DELETED | ID:", idBuf);

        log(msg);
    }

    // Blocks operations against non-existent trains; logs the rest.
    bool logCoachOp(int trainID, const char* opDesc) {
        if (!trainIsActive(trainID)) {
            printWarning("Logical inconsistency: operation on non-existent train blocked.");
            return false;
        }

        char idBuf[16];
        intToStr(trainID, idBuf, 16);

        char msg[128];
        buildMsg(msg, 128,
            "Coach ", opDesc,
            " | TrainID:", idBuf);

        log(msg);
        return true;
    }

    // Called after loading data so the active-train check is in sync again.
    void registerActiveTrain(int id) {
        markActive(id);
    }

    void logGeneric(const char* module, const char* action) {
        char msg[128];
        buildMsg(msg, 128,
            "[", module,
            "] ", action);

        log(msg);
    }

    void displayRecent(int n = 20) {
        printSeparator();
        cout << "  " << BOLD << FG_CYAN
            << "Operation Log (Most Recent First)" << RESET << "\n\n";

        LogEntry* cur = top;
        int shown = 0;

        while (cur && shown < n) {
            cout << "  " << FG_YELLOW << "#"
                << cur->sequenceNo << RESET
                << "  " << cur->operation << "\n";
            cur = cur->next;
            shown++;
        }

        if (!shown)
            printWarning("Log is empty.");

        printSeparator();
    }

    void popLog() {
        if (!top) {
            printWarning("Log is empty.");
            return;
        }

        LogEntry* old = top;
        top = top->next;

        cout << FG_RED << "  Removed: "
            << RESET << old->operation << "\n";

        delete old;
        totalOps--;
    }

    // Writes entries oldest-first so a later load recreates the original order.
    void saveToFile(const char* filename) {
        FILE* f = nullptr;
        fopen_s(&f, filename, "w");

        if (!f) {
            printError("Cannot open log file.");
            return;
        }

        int cnt = 0;
        LogEntry* cur = top;
        while (cur) {
            cnt++;
            cur = cur->next;
        }

        LogEntry** arr = new LogEntry * [cnt];
        cur = top;

        for (int i = 0; i < cnt; i++) {
            arr[cnt - 1 - i] = cur;
            cur = cur->next;
        }

        fprintf(f, "# OperationLog\n");

        for (int i = 0; i < cnt; i++) {
            char seqBuf[16];
            intToStr(arr[i]->sequenceNo, seqBuf, 16);

            fputs(seqBuf, f);
            fputc('|', f);
            fputs(arr[i]->operation, f);
            fputc('\n', f);
        }

        delete[] arr;
        fclose(f);

        printSuccess("Operation log saved.");
    }

    void loadFromFile(const char* filename) {
        while (top) {
            LogEntry* nxt = top->next;
            delete top;
            top = nxt;
        }

        totalOps = 0;

        FILE* f = nullptr;
        fopen_s(&f, filename, "r");

        if (!f) {
            printError("Log file not found.");
            return;
        }

        char line[256];

        while (readLine(f, line, 256)) {
            if (line[0] == '#' || line[0] == '\0')
                continue;

            int sep = -1;
            for (int i = 0; line[i]; i++) {
                if (line[i] == '|') {
                    sep = i;
                    break;
                }
            }

            if (sep == -1)
                continue;

            log(line + sep + 1);
        }

        fclose(f);
        printSuccess("Log loaded.");
    }

    int getCount() {
        return totalOps;
    }
};