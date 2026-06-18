#ifdef _WIN32
#include <windows.h>
#endif

#include "colors.h"
#include "train_registry.h"
#include "coach_manager.h"
#include "railway_network.h"
#include "seat_manager.h"
#include "train_service.h"
#include "operation_log.h"
#include <cstdlib>

using namespace std;

TrainRegistry        registry;
CoachManager         coachMgr;
RailwayNetwork       network;
TrainServiceManager  svcMgr;     // per-train route + per-train SeatManager
OperationLog         opLog;

// Re-wires sibling modules after a registry load. Without this, the log's
// active-train check rejects every subsequent coach/seat operation.
static void syncTrainCb(int id, void* /*ctx*/) {
    coachMgr.registerTrain(id);
    svcMgr.registerTrain(id);
    opLog.registerActiveTrain(id);
}

// Input helpers
int getInt(const char* prompt) {
    int v;
    while (true) {
        cout << FG_CYAN << "  " << prompt << ": " << RESET;
        if (cin >> v) {
            cin.ignore(10000, '\n');
            return v;
        }
        cin.clear();
        cin.ignore(10000, '\n');
        if (cin.eof()) return 0;
        printError("Invalid input: please enter a number.");
    }
}

void getStr(const char* prompt, char* buf, int sz) {
    while (true) {
        cout << FG_CYAN << "  " << prompt << ": " << RESET;
        if (cin.fail()) {
            cin.clear();
            cin.ignore(10000, '\n');
        }
        cin.getline(buf, sz);
        if (cin.fail() && !cin.eof()) {
            cin.clear();
            cin.ignore(10000, '\n');
            printError("Input too long. Please try again.");
            continue;
        }
        if (buf[0] != '\0') return;
        printError("Input cannot be empty.");
    }
}

void clearScreen() {
    cout << "\033[2J\033[H";
}

void pressEnter() {
    cout << "\n" << DIM << "  [Press ENTER to continue]" << RESET;
    if (cin.peek() == '\n') cin.get();
    else if (cin.peek() == EOF) cin.clear();
}

void menuTrainRegistry() {
    int choice;
    do {
        clearScreen();
        printMenuTitle("Module 1: Train Registry (AVL Tree)");
        printMenuItem(1,  "Register New Train");
        printMenuItem(2,  "Decommission Train");
        printMenuItem(3,  "Search Train by ID");
        printMenuItem(4,  "Display All (In-Order)");
        printMenuItem(5,  "Display All (Pre-Order)");
        printMenuItem(6,  "Display All (Post-Order)");
        printMenuItem(7,  "Undo Last Operation");
        printMenuItem(8,  "Redo Last Operation");
        printMenuItem(9,  "Save to File");
        printMenuItem(10, "Load from File");
        printMenuItem(0,  "Back");
        choice = getInt("Choice");

        char name[64], type[32];
        int id, coaches;
        switch(choice) {
        case 1:
            id = getInt("Train ID");
            getStr("Train Name", name, 64);
            getStr("Type (Express/Local/Freight)", type, 32);
            coaches = getInt("Number of Coaches");
            registry.insertTrain(id, name, type, coaches);
            coachMgr.registerTrain(id);
            svcMgr.registerTrain(id);
            opLog.logTrainCreated(id, name);
            break;
        case 2:
            id = getInt("Train ID to decommission");
            registry.deleteTrain(id);
            coachMgr.removeTrain(id);
            svcMgr.removeTrain(id);
            opLog.logTrainDeleted(id);
            break;
        case 3:
            id = getInt("Train ID to search");
            registry.searchTrain(id);
            break;
        case 4: registry.displayInorder();   break;
        case 5: registry.displayPreorder();  break;
        case 6: registry.displayPostorder(); break;
        case 7: registry.undo(); opLog.log("UNDO: Train Registry"); break;
        case 8: registry.redo(); opLog.log("REDO: Train Registry"); break;
        case 9:
            registry.saveToFile("data_train_registry.txt");
            registry.saveHierarchical("data_train_avl_tree.txt");
            break;
        case 10:
            registry.loadFromFile("data_train_registry.txt");
            registry.forEachID(syncTrainCb, nullptr);
            break;
        }
        if (choice != 0) pressEnter();
    } while (choice != 0);
}

void menuCoachManager() {
    int choice;
    do {
        clearScreen();
        printMenuTitle("Module 2: Coach Management (Doubly Linked List)");
        printMenuItem(1, "Attach Coach at Front");
        printMenuItem(2, "Attach Coach at End");
        printMenuItem(3, "Insert Coach at Position");
        printMenuItem(4, "Remove Coach");
        printMenuItem(5, "Traverse Forward (Engine→Caboose)");
        printMenuItem(6, "Traverse Backward (Caboose→Engine)");
        printMenuItem(7, "Reverse Train (Return Journey)");
        printMenuItem(8, "Save Coach Data");
        printMenuItem(9, "Load Coach Data");
        printMenuItem(0, "Back");
        choice = getInt("Choice");

        int trainID, coachID, pos, cap; char type[32];
        CoachList* cl;
        switch(choice) {
        case 1:
            trainID = getInt("Train ID");
            cl = coachMgr.getCoaches(trainID);
            if (!cl) {
                printError("Train not found. Register it first.");
                break;
            }
            coachID = getInt("Coach ID");
            getStr("Coach Type (Economy/Business/VIP/Sleeper)", type, 32);
            cap = getInt("Capacity");
            cl->attachFront(coachID, type, cap);
            opLog.logCoachOp(trainID, "ATTACHED at FRONT");
            break;
        case 2:
            trainID = getInt("Train ID");
            cl = coachMgr.getCoaches(trainID);
            if (!cl) {
                printError("Train not found.");
                break;
            }
            coachID = getInt("Coach ID");
            getStr("Coach Type", type, 32);
            cap = getInt("Capacity");
            cl->attachEnd(coachID, type, cap);
            opLog.logCoachOp(trainID, "ATTACHED at END");
            break;
        case 3:
            trainID = getInt("Train ID");
            cl = coachMgr.getCoaches(trainID);
            if (!cl) {
                printError("Train not found.");
                break;
            }
            pos = getInt("Position (1-indexed)");
            coachID = getInt("Coach ID");
            getStr("Coach Type", type, 32);
            cap = getInt("Capacity");
            cl->insertAt(pos, coachID, type, cap);
            opLog.logCoachOp(trainID, "INSERTED at position");
            break;
        case 4:
            trainID = getInt("Train ID");
            cl = coachMgr.getCoaches(trainID);
            if (!cl) {
                printError("Train not found.");
                break;
            }
            coachID = getInt("Coach ID to remove");
            cl->deleteCoach(coachID);
            opLog.logCoachOp(trainID, "COACH REMOVED");
            break;
        case 5:
            trainID = getInt("Train ID");
            cl = coachMgr.getCoaches(trainID);
            if (!cl) {
                printError("Train not found.");
                break;
            }
            cl->traverseForward();
            break;
        case 6:
            trainID = getInt("Train ID");
            cl = coachMgr.getCoaches(trainID);
            if (!cl) {
                printError("Train not found.");
                break;
            }
            cl->traverseBackward();
            break;
        case 7:
            trainID = getInt("Train ID");
            cl = coachMgr.getCoaches(trainID);
            if (!cl) {
                printError("Train not found.");
                break;
            }
            cl->reverse();
            opLog.logCoachOp(trainID, "REVERSED");
            break;
        case 8: coachMgr.saveToFile("data_coaches.txt"); break;
        case 9: coachMgr.loadFromFile("data_coaches.txt"); break;
        }
        if (choice != 0) pressEnter();
    } while (choice != 0);
}

void menuNetwork() {
    int choice;
    do {
        clearScreen();
        printMenuTitle("Module 3: Railway Network (Weighted Graph + Dijkstra)");
        printMenuItem(1, "Add Station");
        printMenuItem(2, "Remove Station");
        printMenuItem(3, "Add Route between Stations");
        printMenuItem(4, "Remove Route");
        printMenuItem(5, "Find Shortest Path (by Distance)");
        printMenuItem(6, "Find Fastest Path (by Time)");
        printMenuItem(7, "Display Network Map");
        printMenuItem(8, "List All Stations");
        printMenuItem(9, "Save Network");
        printMenuItem(10,"Load Network");
        printMenuItem(0, "Back");
        choice = getInt("Choice");

        char s1[64], s2[64]; int dist, time;
        switch(choice) {
        case 1:
            getStr("Station Name", s1, 64);
            network.addStation(s1);
            opLog.logGeneric("Network", "Station Added");
            break;
        case 2:
            getStr("Station Name", s1, 64);
            network.removeStation(s1);
            opLog.logGeneric("Network", "Station Removed");
            break;
        case 3:
            getStr("From Station", s1, 64);
            getStr("To Station",   s2, 64);
            dist = getInt("Distance (km)");
            time = getInt("Travel Time (min)");
            network.addRoute(s1, s2, dist, time);
            opLog.logGeneric("Network", "Route Added");
            break;
        case 4:
            getStr("From Station", s1, 64);
            getStr("To Station",   s2, 64);
            network.removeRoute(s1, s2);
            opLog.logGeneric("Network", "Route Removed");
            break;
        case 5:
            getStr("From Station", s1, 64);
            getStr("To Station",   s2, 64);
            network.shortestPath(s1, s2, false);
            break;
        case 6:
            getStr("From Station", s1, 64);
            getStr("To Station",   s2, 64);
            network.shortestPath(s1, s2, true);
            break;
        case 7: network.displayNetwork(); break;
        case 8: network.listStations();   break;
        case 9:
            network.saveToFile("data_network.txt");
            break;
        case 10:
            network.loadFromFile("data_network.txt");
            break;
        }
        if (choice != 0) pressEnter();
    } while (choice != 0);
}

static void assignRoute(int trainID) {
    TrainSvcEntry* e = svcMgr.find(trainID);
    if (!e) {
        printError("Train not found.");
        return;
    }

    int n = getInt("Number of stations on the route");
    if (n < 2) {
        printError("A route must have at least 2 stations.");
        return;
    }
    e->route.clear();
    char st[64];
    for (int i = 0; i < n; i++) {
        char prompt[48];
        sprintf_s(prompt, sizeof(prompt), "Station %d", i + 1);
        getStr(prompt, st, 64);
        e->route.addStop(st);
    }
    printSuccess("Route assigned to train.");
    opLog.logGeneric("Seats", "Route assigned");
}

static int pickTrainByRoute(const char* from, const char* to) {
    int ids[64];
    int cnt = svcMgr.findTrainsServing(from, to, ids, 64);
    if (cnt == 0) {
        printError("No train serves this route.");
        return -1;
    }
    printSeparator();
    cout << "  " << BOLD << FG_CYAN << "Trains serving "
              << FG_YELLOW << from << RESET << FG_CYAN << " → "
              << FG_YELLOW << to << RESET << BOLD << FG_CYAN << ":" << RESET << "\n\n";
    for (int i = 0; i < cnt && i < 64; i++) {
        TrainSvcEntry* e = svcMgr.find(ids[i]);
        cout << "    [" << FG_YELLOW << ids[i] << RESET << "]  ";
        if (e) e->route.display(); else cout << "\n";
    }
    printSeparator();
    int chosen = getInt("Select Train ID from the list above");

    bool ok = false;
    for (int i = 0; i < cnt; i++) {
        if (ids[i] == chosen) {
            ok = true;
            break;
        }
    }

    if (!ok) {
        printError("Invalid train choice.");
        return -1;
    }

    return chosen;
}

void menuSeats() {
    int choice;
    do {
        clearScreen();
        printMenuTitle("Module 4: Seat Management (Hash Table + BST)");
        printMenuItem(1,  "Assign / Replace Route for a Train");
        printMenuItem(2,  "Register Seats on a Train");
        printMenuItem(3,  "Book Seat by Route (From -> To)");
        printMenuItem(4,  "Book Seat by Train ID (quick)");
        printMenuItem(5,  "Cancel Booking");
        printMenuItem(6,  "Search Seat Status");
        printMenuItem(7,  "Display Seats (Hash Table view)");
        printMenuItem(8,  "Display Seats (BST sorted view)");
        printMenuItem(9,  "List All Train Services & Routes");
        printMenuItem(10, "Save Seat & Route Data");
        printMenuItem(11, "Load Seat & Route Data");
        printMenuItem(0,  "Back");
        choice = getInt("Choice");

        int trainID, seatNo, numSeats, startSeat;
        char passenger[64], fromS[64], toS[64];
        TrainSvcEntry* e;

        switch (choice) {
        case 1:
            trainID = getInt("Train ID");
            assignRoute(trainID);
            break;

        case 2:
            trainID = getInt("Train ID");
            e = svcMgr.find(trainID);
            if (!e) {
                printError("Train not found.");
                break;
            }
            startSeat = getInt("Starting Seat Number");
            numSeats  = getInt("Number of Seats to Register");
            if (numSeats <= 0) {
                printError("Count must be > 0.");
                break;
            }
            for (int i = 0; i < numSeats; i++)
                e->seats.registerSeat(startSeat + i);
            printSuccess("Seats registered for this train.");
            opLog.logGeneric("Seats", "Seats registered");
            break;

        case 3:
            getStr("From Station", fromS, 64);
            getStr("To Station",   toS,   64);
            trainID = pickTrainByRoute(fromS, toS);
            if (trainID < 0) break;
            e = svcMgr.find(trainID);
            if (!e) {
                printError("Train vanished.");
                break;
            }
            seatNo = getInt("Seat Number");
            getStr("Passenger Name", passenger, 64);
            e->seats.bookSeat(seatNo, passenger);
            opLog.logGeneric("Seats", "Seat booked (by route)");
            break;

        case 4:
            trainID = getInt("Train ID");
            e = svcMgr.find(trainID);
            if (!e) {
                printError("Train not found.");
                break;
            }
            seatNo = getInt("Seat Number");
            getStr("Passenger Name", passenger, 64);
            e->seats.bookSeat(seatNo, passenger);
            opLog.logGeneric("Seats", "Seat booked");
            break;

        case 5:
            trainID = getInt("Train ID");
            e = svcMgr.find(trainID);
            if (!e) {
                printError("Train not found.");
                break;
            }
            seatNo = getInt("Seat Number to Cancel");
            e->seats.cancelBooking(seatNo);
            opLog.logGeneric("Seats", "Booking cancelled");
            break;

        case 6:
            trainID = getInt("Train ID");
            e = svcMgr.find(trainID);
            if (!e) {
                printError("Train not found.");
                break;
            }
            seatNo = getInt("Seat Number");
            e->seats.searchSeat(seatNo);
            break;

        case 7:
            trainID = getInt("Train ID");
            e = svcMgr.find(trainID);
            if (!e) {
                printError("Train not found.");
                break;
            }
            e->seats.displayHash();
            break;

        case 8:
            trainID = getInt("Train ID");
            e = svcMgr.find(trainID);
            if (!e) {
                printError("Train not found.");
                break;
            }
            e->seats.displayBST();
            break;

        case 9:  svcMgr.listAll(); break;
        case 10: svcMgr.saveToFile("data_seats.txt"); break;
        case 11: svcMgr.loadFromFile("data_seats.txt"); break;
        }
        if (choice != 0) pressEnter();
    } while (choice != 0);
}

void menuLog() {
    int choice;
    do {
        clearScreen();
        printMenuTitle("Module 5: Operation Log (Stack - Recent First)");
        printMenuItem(1, "View Recent Logs");
        printMenuItem(2, "View All Logs");
        printMenuItem(3, "Pop Most Recent Log");
        printMenuItem(4, "Save Log to File");
        printMenuItem(5, "Load Log from File");
        printMenuItem(0, "Back");
        choice = getInt("Choice");

        switch(choice) {
        case 1: opLog.displayRecent(20); break;
        case 2: opLog.displayRecent(9999); break;
        case 3: opLog.popLog(); break;
        case 4: opLog.saveToFile("data_operation_log.txt"); break;
        case 5: opLog.loadFromFile("data_operation_log.txt"); break;
        }
        if (choice != 0) pressEnter();
    } while (choice != 0);
}

void saveAll() {
    registry.saveToFile("data_train_registry.txt");
    registry.saveHierarchical("data_train_avl_tree.txt");
    coachMgr.saveToFile("data_coaches.txt");
    network.saveToFile("data_network.txt");
    svcMgr.saveToFile("data_seats.txt");
    opLog.saveToFile("data_operation_log.txt");
    printSuccess("All system data saved.");
}

void loadAll() {
    registry.loadFromFile("data_train_registry.txt");
    registry.forEachID(syncTrainCb, nullptr);
    coachMgr.loadFromFile("data_coaches.txt");
    network.loadFromFile("data_network.txt");
    svcMgr.loadFromFile("data_seats.txt");
    opLog.loadFromFile("data_operation_log.txt");
    printSuccess("All system data loaded.");
}

void splashScreen() {
    clearScreen();
    cout << "\n";
    cout << BOLD << FG_CYAN;
    cout << "  ╔══════════════════════════════════════════════════════╗  \n";
    cout << "  ║                                                      ║  \n";
    cout << "  ║" << FG_WHITE << "         T H E   I R O N   N E X U S                  " << FG_CYAN "║  \n";
    cout << "  ║" << FG_WHITE << "         Real-Time Railway Management System          " << FG_CYAN "║  \n";
    cout << "  ║                                                      ║  \n";
    cout << "  ╚══════════════════════════════════════════════════════╝  \n";
    cout << RESET << "\n";
    cout << "  " << BOLD << FG_WHITE << "Modules: " << RESET
        << FG_YELLOW << "AVL Tree" << RESET
        << FG_WHITE << " | " << RESET
        << FG_MAGENTA << "Doubly Linked List" << RESET
        << FG_WHITE << " | " << RESET
        << FG_GREEN << "Graph" << RESET
        << FG_WHITE << " | " << RESET
        << FG_CYAN << "Hash+BST" << RESET
        << FG_WHITE << " | " << RESET
        << FG_RED << "Stack" << RESET
        << "\n\n";
    pressEnter();
}

int main() {
    // Switch the console to UTF-8 and enable ANSI escape processing so the
    // box-drawing characters and colors render correctly. Using Win32 here
    // instead of `system("chcp ...")` avoids spawning a cmd.exe child that
    // would interfere with redirected stdin in scripted runs.
#ifdef _WIN32
    SetConsoleOutputCP(65001);
    HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);
    if (hOut != INVALID_HANDLE_VALUE) {
        DWORD mode = 0;
        if (GetConsoleMode(hOut, &mode)) {
            SetConsoleMode(hOut, mode | ENABLE_VIRTUAL_TERMINAL_PROCESSING);
        }
    }
#endif
    splashScreen();

    int choice;
    do {
        clearScreen();
        printMenuTitle("THE IRON NEXUS  |  Main Control Panel");
        printMenuItem(1, "Train Registry       (AVL Tree)");
        printMenuItem(2, "Coach Management     (Doubly Linked List)");
        printMenuItem(3, "Railway Network      (Graph + Dijkstra)");
        printMenuItem(4, "Seat Management      (Hash Table + BST)");
        printMenuItem(5, "Operation Log        (Stack)");
        printSeparator();
        printMenuItem(6, "Save ALL Data");
        printMenuItem(7, "Load ALL Data");
        printSeparator();
        printMenuItem(0, "Exit System");

        choice = getInt("Select Module");

        switch(choice) {
        case 1: menuTrainRegistry(); break;
        case 2: menuCoachManager();  break;
        case 3: menuNetwork();       break;
        case 4: menuSeats();         break;
        case 5: menuLog();           break;
        case 6: saveAll(); pressEnter(); break;
        case 7: loadAll(); pressEnter(); break;
        case 0:
            clearScreen();
            cout << "\n" << BOLD << FG_CYAN
                      << "  🚂  The Iron Nexus shutting down. Safe travels!\n"
                      << RESET << "\n";
            break;
        default:
            printError("Invalid choice. Please try again.");
            pressEnter();
        }
    } while (choice != 0);

    return 0;
}
