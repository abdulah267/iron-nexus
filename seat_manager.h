#pragma once
#include "colors.h"
#include <string.h>

using namespace std;

struct HashEntry {
    int  seatNo;
    bool booked;
    char passengerName[64];
    bool occupied;   // slot in use?

    HashEntry() : seatNo(-1), booked(false), occupied(false) {
        passengerName[0] = '\0';
    }
};

// Open-addressing hash table for seat lookup.
class SeatHashTable {
private:
    static const int TABLE_SIZE = 211; // prime -> fewer clusters

    HashEntry table[TABLE_SIZE];

    // Knuth multiplicative hash on the seat number.
    int hash(int seatNo) {
        return ((seatNo * 2654435761u) >> 16) % TABLE_SIZE;
    }

    // Quadratic probing: index = h(k) + i^2 mod TABLE_SIZE.
    int probe(int seatNo, int attempt) {
        return (hash(seatNo) + attempt * attempt) % TABLE_SIZE;
    }

public:
    SeatHashTable() {}

    bool book(int seatNo, const char* passenger) {
        for (int i = 0; i < TABLE_SIZE; i++) {
            int idx = probe(seatNo, i);

            if (!table[idx].occupied) {
                table[idx].seatNo = seatNo;
                table[idx].booked = true;
                table[idx].occupied = true;
                strncpy_s(table[idx].passengerName, passenger, 63);
                return true;
            }

            if (table[idx].occupied && table[idx].seatNo == seatNo) {
                if (table[idx].booked)
                    return false; // already booked

                // Seat existed but was cancelled; re-book in place.
                table[idx].booked = true;
                strncpy_s(table[idx].passengerName, passenger, 63);
                return true;
            }
        }

        return false; // table full
    }

    bool cancel(int seatNo) {
        for (int i = 0; i < TABLE_SIZE; i++) {
            int idx = probe(seatNo, i);

            if (!table[idx].occupied)
                return false;

            if (table[idx].seatNo == seatNo && table[idx].booked) {
                table[idx].booked = false;
                table[idx].passengerName[0] = '\0';
                return true;
            }
        }

        return false;
    }

    HashEntry* lookup(int seatNo) {
        for (int i = 0; i < TABLE_SIZE; i++) {
            int idx = probe(seatNo, i);

            if (!table[idx].occupied)
                return nullptr;

            if (table[idx].seatNo == seatNo)
                return &table[idx];
        }

        return nullptr;
    }

    void displayAll() {
        bool any = false;

        for (int i = 0; i < TABLE_SIZE; i++) {
            if (table[i].occupied) {
                any = true;

                cout << "  Seat " << FG_YELLOW << table[i].seatNo << RESET;

                if (table[i].booked)
                    cout << " [" << FG_RED << "BOOKED" << RESET << "] -> "
                    << table[i].passengerName << "\n";
                else
                    cout << " [" << FG_GREEN << "AVAILABLE" << RESET << "]\n";
            }
        }

        if (!any)
            printWarning("No seats registered.");
    }

    void saveToFile(ofstream& f) {
        for (int i = 0; i < TABLE_SIZE; i++) {
            if (table[i].occupied) {
                f << "HASH|" << table[i].seatNo << "|"
                    << table[i].booked << "|"
                    << table[i].passengerName << "\n";
            }
        }
    }

    void loadFromFile(ifstream& f, int n) {
        for (int i = 0; i < n; i++) {
            string line;
            if (!getline(f, line))
                break;

            char toks[4][64] = {};
            splitLine(line.c_str(), '|', toks, 4); // toks[0] = "HASH"

            int seatNo  = atoi(toks[1]);
            bool booked = atoi(toks[2]) != 0;
            char nm[64] = {};
            strncpy_s(nm, toks[3], 63);

            if (booked) {
                book(seatNo, nm);
            }
            else {
                book(seatNo, "");
                cancel(seatNo);
            }
        }
    }
};

struct SeatBSTNode {
    int  seatNo;
    bool booked;
    char passengerName[64];
    SeatBSTNode* left;
    SeatBSTNode* right;

    SeatBSTNode(int s, bool b, const char* n)
        : seatNo(s), booked(b), left(nullptr), right(nullptr)
    {
        strncpy_s(passengerName, n, 63);
        passengerName[63] = '\0';
    }
};

class SeatBST {
private:
    SeatBSTNode* root;

    SeatBSTNode* insert(SeatBSTNode* n, int seat, bool booked, const char* name) {
        if (!n)
            return new SeatBSTNode(seat, booked, name);

        if (seat < n->seatNo)
            n->left = insert(n->left, seat, booked, name);
        else if (seat > n->seatNo)
            n->right = insert(n->right, seat, booked, name);
        else {
            n->booked = booked;
            strncpy_s(n->passengerName, name, 63);
        }

        return n;
    }

    SeatBSTNode* minNode(SeatBSTNode* n) {
        while (n->left)
            n = n->left;
        return n;
    }

    SeatBSTNode* remove(SeatBSTNode* n, int seat) {
        if (!n)
            return nullptr;

        if (seat < n->seatNo)
            n->left = remove(n->left, seat);
        else if (seat > n->seatNo)
            n->right = remove(n->right, seat);
        else {
            if (!n->left || !n->right) {
                SeatBSTNode* tmp = n->left ? n->left : n->right;
                delete n;
                return tmp;
            }

            SeatBSTNode* succ = minNode(n->right);

            n->seatNo = succ->seatNo;
            n->booked = succ->booked;
            strncpy_s(n->passengerName, succ->passengerName, 63);

            n->right = remove(n->right, succ->seatNo);
        }

        return n;
    }

    void inorder(SeatBSTNode* n) {
        if (!n)
            return;

        inorder(n->left);

        cout << "  Seat " << FG_YELLOW << n->seatNo << RESET;

        if (n->booked)
            cout << " [" << FG_RED << "BOOKED" << RESET << "] -> "
            << n->passengerName << "\n";
        else
            cout << " [" << FG_GREEN << "AVAILABLE" << RESET << "]\n";

        inorder(n->right);
    }

    void destroy(SeatBSTNode* n) {
        if (!n)
            return;

        destroy(n->left);
        destroy(n->right);
        delete n;
    }

    void saveNode(SeatBSTNode* n, ofstream& f, int level) {
        if (!n) {
            f << string(level * 2, ' ') << "NULL\n";
            return;
        }

        f << string(level * 2, ' ')
            << n->seatNo << "|"
            << n->booked << "|"
            << n->passengerName << "\n";

        saveNode(n->left, f, level + 1);
        saveNode(n->right, f, level + 1);
    }

public:
    SeatBST() : root(nullptr) {}
    ~SeatBST() { destroy(root); }

    void insertSeat(int seat, bool booked = false, const char* name = "") {
        root = insert(root, seat, booked, name);
    }

    void deleteSeat(int seat) {
        root = remove(root, seat);
    }

    void traversal() {
        printInfo("BST In-Order (sorted seats):");
        inorder(root);
    }

    void saveToFile(ofstream& f) {
        f << "# SeatBST Hierarchical\n";
        saveNode(root, f, 0);
    }
};

// Seat index kept in two structures: hash table for O(1) lookup/booking,
// BST to show seats in sorted order.
class SeatManager {
private:
    SeatHashTable hashTable;
    SeatBST bst;

public:
    SeatManager() {}

    // Seat starts in the BST and in the hash table, both as available.
    void registerSeat(int seatNo) {
        bst.insertSeat(seatNo, false, "");
        hashTable.book(seatNo, "");
        hashTable.cancel(seatNo);
    }

    void bookSeat(int seatNo, const char* passengerName) {
        HashEntry* e = hashTable.lookup(seatNo);

        if (!e) {
            printError("Seat does not exist.");
            return;
        }

        if (e->booked) {
            printError("Seat already booked.");
            return;
        }

        if (hashTable.book(seatNo, passengerName)) {
            bst.deleteSeat(seatNo);
            bst.insertSeat(seatNo, true, passengerName);
            printSuccess("Seat booked successfully.");
        }
        else {
            printError("Booking failed.");
        }
    }

    void cancelBooking(int seatNo) {
        HashEntry* e = hashTable.lookup(seatNo);

        if (!e || !e->booked) {
            printError("Seat is not booked or doesn't exist.");
            return;
        }

        hashTable.cancel(seatNo);

        bst.deleteSeat(seatNo);
        bst.insertSeat(seatNo, false, "");

        printSuccess("Booking cancelled.");
    }

    void searchSeat(int seatNo) {
        HashEntry* e = hashTable.lookup(seatNo);

        if (!e) {
            printError("Seat does not exist in this train.");
            return;
        }

        printSeparator();

        cout << "  Seat No  : " << FG_YELLOW << seatNo << RESET << "\n";
        cout << "  Status   : ";

        if (e->booked)
            cout << FG_RED << "BOOKED" << RESET << "\n";
        else
            cout << FG_GREEN << "AVAILABLE" << RESET << "\n";

        if (e->booked)
            cout << "  Passenger: " << BOLD << e->passengerName << RESET << "\n";

        printSeparator();
    }

    void displayHash() {
        printInfo("Hash Table View:");
        hashTable.displayAll();
    }

    void displayBST() {
        bst.traversal();
    }

    void saveToStream(ofstream& f) {
        hashTable.saveToFile(f);
        bst.saveToFile(f);
    }

    // Reads until the SEATS_END marker so we can share a file with other data.
    void loadFromStream(ifstream& f) {
        string line;

        while (getline(f, line)) {
            if (line == "SEATS_END")
                break;

            if (line.empty() || line[0] == '#')
                continue;

            if (line.rfind("HASH|", 0) != 0)
                continue;

            char toks[4][64] = {};
            splitLine(line.c_str(), '|', toks, 4); // toks[0] = "HASH"

            int seatNo = atoi(toks[1]);
            int booked = atoi(toks[2]);
            char nm[64] = {};
            strncpy_s(nm, toks[3], 63);

            // Register the seat without the usual console output.
            bst.insertSeat(seatNo, false, "");
            hashTable.book(seatNo, "");
            hashTable.cancel(seatNo);

            if (booked) {
                hashTable.book(seatNo, nm);
                bst.deleteSeat(seatNo);
                bst.insertSeat(seatNo, true, nm);
            }
        }
    }

    void saveToFile(const char* filename) {
        ofstream f(filename);

        if (!f) {
            printError("Cannot open seat file.");
            return;
        }

        f << "# SeatManager Data\n";
        saveToStream(f);

        f.close();

        printSuccess("Seat data saved.");
    }

    void loadFromFile(const char* filename) {
        ifstream f(filename);

        if (!f) {
            printError("Seat file not found.");
            return;
        }

        loadFromStream(f);

        printSuccess("Seat data loaded.");
    }
};