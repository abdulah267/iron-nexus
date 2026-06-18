#pragma once
#include "colors.h"
#include "seat_manager.h"

using namespace std;

struct RouteStop {
    char       station[64];
    RouteStop* next;
    RouteStop(const char* s) : next(nullptr) {
        strncpy_s(station, s, 63); station[63] = '\0';
    }
};

class Route {
public:
    RouteStop* head;
    int        count;

    Route() : head(nullptr), count(0) {}
    ~Route() { clear(); }

    void clear() {
        while (head) {
            RouteStop* n = head->next;
            delete head;
            head = n;
        }
        count = 0;
    }

    void addStop(const char* s) {
        RouteStop* n = new RouteStop(s);
        if (!head) head = n;
        else {
            RouteStop* c = head;
            while (c->next) c = c->next;
            c->next = n;
        }
        count++;
    }

    bool contains(const char* s) const {
        for (RouteStop* c = head; c; c = c->next)
            if (strcmp(c->station, s) == 0) return true;
        return false;
    }

    // A train serves a trip if its route contains both endpoints.
    // Direction is ignored - trains run both ways.
    bool serves(const char* from, const char* to) const {
        if (strcmp(from, to) == 0) return false;
        return contains(from) && contains(to);
    }

    void display() const {
        if (!head) {
            cout << DIM << "(no route assigned)" << RESET << "\n";
            return;
        }

        bool first = true;
        for (RouteStop* c = head; c; c = c->next) {
            if (!first) cout << FG_CYAN << " -> " << RESET;
            cout << FG_YELLOW << c->station << RESET;
            first = false;
        }
        cout << "\n";
    }

    void saveToStream(ofstream& f) const {
        f << "ROUTE_LEN|" << count << "\n";
        for (RouteStop* c = head; c; c = c->next)
            f << "STOP|" << c->station << "\n";
    }
};

// Per-train route + seat state, chained in a singly linked list.
struct TrainSvcEntry {
    int            trainID;
    Route          route;
    SeatManager    seats;
    TrainSvcEntry* next;

    TrainSvcEntry(int id) : trainID(id), next(nullptr) {}
};

class TrainServiceManager {
private:
    TrainSvcEntry* head;

public:
    TrainServiceManager() : head(nullptr) {}

    ~TrainServiceManager() {
        while (head) {
            TrainSvcEntry* n = head->next;
            delete head;
            head = n;
        }
    }

    TrainSvcEntry* find(int id) {
        for (TrainSvcEntry* c = head; c; c = c->next)
            if (c->trainID == id) return c;
        return nullptr;
    }

    void registerTrain(int id) {
        if (find(id)) return;

        TrainSvcEntry* e = new TrainSvcEntry(id);
        e->next = head;
        head = e;
    }

    void removeTrain(int id) {
        TrainSvcEntry* prev = nullptr;
        TrainSvcEntry* c = head;

        while (c && c->trainID != id) {
            prev = c;
            c = c->next;
        }

        if (!c) return;

        if (prev) prev->next = c->next;
        else head = c->next;

        delete c;
    }

    // Fills outIds with train IDs that serve this trip and returns the total
    // match count (even if it exceeds max).
    int findTrainsServing(const char* from, const char* to, int* outIds, int max) {
        int cnt = 0;

        for (TrainSvcEntry* c = head; c; c = c->next) {
            if (c->route.serves(from, to)) {
                if (cnt < max) outIds[cnt] = c->trainID;
                cnt++;
            }
        }

        return cnt;
    }

    void listAll() {
        if (!head) {
            printWarning("No train services registered.");
            return;
        }

        printSeparator();
        cout << "  " << BOLD << FG_CYAN << "Train Services & Routes" << RESET << "\n\n";

        for (TrainSvcEntry* c = head; c; c = c->next) {
            cout << "  Train [" << FG_YELLOW << c->trainID << RESET << "]  ";
            c->route.display();
        }

        printSeparator();
    }

    void saveToFile(const char* filename) {
        ofstream f(filename);

        if (!f) {
            printError("Cannot open train-service file.");
            return;
        }

        f << "# TrainService Data\n";

        for (TrainSvcEntry* c = head; c; c = c->next) {
            f << "TRAIN|" << c->trainID << "\n";
            c->route.saveToStream(f);

            f << "SEATS_BEGIN\n";
            c->seats.saveToStream(f);
            f << "SEATS_END\n";
        }

        f.close();
        printSuccess("Train service data saved.");
    }

    void loadFromFile(const char* filename) {
        ifstream f(filename);

        if (!f) {
            printError("Train-service file not found.");
            return;
        }

        // Drop existing entries first.
        while (head) {
            TrainSvcEntry* n = head->next;
            delete head;
            head = n;
        }

        string line;
        TrainSvcEntry* cur = nullptr;

        while (getline(f, line)) {
            if (line.empty() || line[0] == '#') continue;

            char toks[2][64] = {};
            splitLine(line.c_str(), '|', toks, 2);
            const char* tag = toks[0];

            if (strcmp(tag, "TRAIN") == 0) {
                int id = atoi(toks[1]);
                registerTrain(id);
                cur = find(id);
            }
            else if (strcmp(tag, "STOP") == 0) {
                if (cur)
                    cur->route.addStop(toks[1]);
            }
            else if (strcmp(tag, "SEATS_BEGIN") == 0) {
                if (cur)
                    cur->seats.loadFromStream(f);
            }

            // ROUTE_LEN is informational only; ignore it.
        }

        printSuccess("Train service data loaded.");
    }
};