#pragma once
#include "colors.h"
#include <string.h>

using namespace std;

struct Coach {
    int   coachID;
    char  type[32];    // Economy / Business / VIP / Sleeper
    int   capacity;
    Coach* prev;
    Coach* next;

    Coach(int id, const char* t, int cap)
        : coachID(id), capacity(cap), prev(nullptr), next(nullptr)
    {
        strncpy_s(type, t, 31);
        type[31] = '\0';
    }
};

// Doubly linked list of coaches belonging to one train.
class CoachList {
private:
    Coach* head;
    Coach* tail;
    int    count;

    void printCoach(Coach* c, int pos) {
        cout << "  " << FG_YELLOW << "Pos[" << pos << "]" << RESET
            << " Coach#" << BOLD << c->coachID << RESET
            << " | Type: " << FG_MAGENTA << c->type << RESET
            << " | Capacity: " << c->capacity << "\n";
    }

    Coach* getAt(int pos) {
        if (pos < 1 || pos > count) return nullptr;

        Coach* cur = head;
        for (int i = 1; i < pos; i++)
            cur = cur->next;

        return cur;
    }

public:
    CoachList() : head(nullptr), tail(nullptr), count(0) {}

    ~CoachList() {
        Coach* cur = head;
        while (cur) {
            Coach* nxt = cur->next;
            delete cur;
            cur = nxt;
        }
    }

    int getCount() { return count; }

    void attachFront(int id, const char* type, int cap) {
        Coach* c = new Coach(id, type, cap);

        if (!head) {
            head = tail = c;
        }
        else {
            c->next = head;
            head->prev = c;
            head = c;
        }

        count++;
        printSuccess("Coach attached at front.");
    }

    void attachEnd(int id, const char* type, int cap) {
        Coach* c = new Coach(id, type, cap);

        if (!tail) {
            head = tail = c;
        }
        else {
            c->prev = tail;
            tail->next = c;
            tail = c;
        }

        count++;
        printSuccess("Coach attached at end.");
    }

    // pos is 1-based; out-of-range values clamp to front/end.
    void insertAt(int pos, int id, const char* type, int cap) {
        if (pos <= 1) {
            attachFront(id, type, cap);
            return;
        }

        if (pos > count) {
            attachEnd(id, type, cap);
            return;
        }

        Coach* prev = getAt(pos - 1);
        Coach* c = new Coach(id, type, cap);

        c->next = prev->next;
        c->prev = prev;

        if (prev->next)
            prev->next->prev = c;

        prev->next = c;

        if (c->next == nullptr)
            tail = c;

        count++;
        printSuccess("Coach inserted at position.");
    }

    void deleteCoach(int id) {
        Coach* cur = head;

        while (cur && cur->coachID != id)
            cur = cur->next;

        if (!cur) {
            printError("Coach not found.");
            return;
        }

        if (cur->prev)
            cur->prev->next = cur->next;
        else
            head = cur->next;

        if (cur->next)
            cur->next->prev = cur->prev;
        else
            tail = cur->prev;

        delete cur;
        count--;

        printSuccess("Coach removed.");
    }

    void traverseForward() {
        if (!head) {
            printWarning("No coaches on this train.");
            return;
        }

        printInfo("Traversal: Engine ──► Caboose");

        Coach* cur = head;
        int pos = 1;

        while (cur) {
            printCoach(cur, pos++);
            cur = cur->next;
        }
    }

    void traverseBackward() {
        if (!tail) {
            printWarning("No coaches on this train.");
            return;
        }

        printInfo("Traversal: Caboose ──► Engine");

        Coach* cur = tail;
        int pos = count;

        while (cur) {
            printCoach(cur, pos--);
            cur = cur->prev;
        }
    }

    // Swap each node's prev/next pointers, then flip head/tail.
    void reverse() {
        if (!head) {
            printWarning("No coaches.");
            return;
        }

        Coach* cur = head;

        while (cur) {
            Coach* tmp = cur->next;
            cur->next = cur->prev;
            cur->prev = tmp;
            cur = tmp;
        }

        Coach* tmp = head;
        head = tail;
        tail = tmp;

        printSuccess("Train reversed for return journey.");
    }

    void saveToFile(ofstream& f, int trainID) {
        f << "TRAIN_ID=" << trainID << " COACHES=" << count << "\n";

        Coach* cur = head;
        while (cur) {
            f << cur->coachID << "|" << cur->type << "|" << cur->capacity << "\n";
            cur = cur->next;
        }

        f << "---\n";
    }

    void loadFromStream(ifstream& f, int numCoaches) {
        // Wipe anything previously held.
        Coach* cur = head;
        while (cur) {
            Coach* nxt = cur->next;
            delete cur;
            cur = nxt;
        }

        head = tail = nullptr;
        count = 0;

        for (int i = 0; i < numCoaches; i++) {
            string line;
            if (!getline(f, line))
                break;

            char toks[3][64] = {};
            splitLine(line.c_str(), '|', toks, 3);

            int id  = atoi(toks[0]);
            int cap = 0;
            char tp[32] = {};

            strncpy_s(tp, toks[1], 31);
            cap = atoi(toks[2]);

            attachEnd(id, tp, cap);
        }
    }
};

struct TrainCoachEntry {
    int trainID;
    CoachList coaches;
    TrainCoachEntry* next;

    TrainCoachEntry(int id) : trainID(id), next(nullptr) {}
};

class CoachManager {
private:
    TrainCoachEntry* head;

    TrainCoachEntry* findEntry(int trainID) {
        TrainCoachEntry* cur = head;

        while (cur) {
            if (cur->trainID == trainID)
                return cur;
            cur = cur->next;
        }

        return nullptr;
    }

public:
    CoachManager() : head(nullptr) {}

    ~CoachManager() {
        while (head) {
            TrainCoachEntry* nxt = head->next;
            delete head;
            head = nxt;
        }
    }

    void registerTrain(int id) {
        if (findEntry(id))
            return;

        TrainCoachEntry* e = new TrainCoachEntry(id);
        e->next = head;
        head = e;
    }

    void removeTrain(int id) {
        TrainCoachEntry* cur = head;
        TrainCoachEntry* prev = nullptr;

        while (cur && cur->trainID != id) {
            prev = cur;
            cur = cur->next;
        }

        if (!cur)
            return;

        if (prev)
            prev->next = cur->next;
        else
            head = cur->next;

        delete cur;
    }

    CoachList* getCoaches(int trainID) {
        TrainCoachEntry* e = findEntry(trainID);
        return e ? &e->coaches : nullptr;
    }

    void saveToFile(const char* filename) {
        ofstream f(filename);

        if (!f) {
            printError("Cannot open coach file.");
            return;
        }

        f << "# CoachManager Data\n";

        TrainCoachEntry* cur = head;
        while (cur) {
            cur->coaches.saveToFile(f, cur->trainID);
            cur = cur->next;
        }

        f.close();
        printSuccess("Coach data saved.");
    }

    void loadFromFile(const char* filename) {
        ifstream f(filename);

        if (!f) {
            printError("Coach file not found.");
            return;
        }

        string line;

        while (getline(f, line)) {
            if (line.empty() || line[0] == '#')
                continue;

            if (line.find("TRAIN_ID=") != string::npos) {
                int tid = 0, nc = 0;

                sscanf_s(line.c_str(), "TRAIN_ID=%d COACHES=%d", &tid, &nc);

                registerTrain(tid);

                TrainCoachEntry* e = findEntry(tid);
                if (e)
                    e->coaches.loadFromStream(f, nc);

                // Skip the "---" separator.
                getline(f, line);
            }
        }

        printSuccess("Coach data loaded.");
    }
};