#pragma once
#include "colors.h"
#include <string.h>

using namespace std;

static const int MAX_STATIONS = 15;
static const int INF_DIST = INT_MAX; // "unreachable" sentinel for Dijkstra

struct RouteEdge {
    int dest;
    int distance;    // km
    int travelTime;  // minutes
    RouteEdge* next;

    RouteEdge(int d, int dist, int time)
        : dest(d), distance(dist), travelTime(time), next(nullptr) {
    }
};

class RailwayNetwork {
private:
    char stationName[MAX_STATIONS][64];
    bool stationActive[MAX_STATIONS];
    RouteEdge* adj[MAX_STATIONS];
    int stationCount;

    int nameToIndex(const char* name) {
        for (int i = 0; i < MAX_STATIONS; i++) {
            if (stationActive[i] && strcmp(stationName[i], name) == 0)
                return i;
        }
        return -1;
    }

    // Classic O(V^2) Dijkstra - fine for MAX_STATIONS = 15.
    // useTime selects which edge weight to minimize (time vs distance).
    void dijkstra(int src, int* dist, int* prev, bool useTime) {
        bool visited[MAX_STATIONS] = {};

        for (int i = 0; i < MAX_STATIONS; i++) {
            dist[i] = INF_DIST;
            prev[i] = -1;
        }

        dist[src] = 0;

        for (int iter = 0; iter < MAX_STATIONS; iter++) {
            // Pick the unvisited station with the smallest tentative distance.
            int u = -1;

            for (int i = 0; i < MAX_STATIONS; i++) {
                if (stationActive[i] && !visited[i] && dist[i] != INF_DIST) {
                    if (u == -1 || dist[i] < dist[u])
                        u = i;
                }
            }

            if (u == -1)
                break;

            visited[u] = true;

            // Relax outgoing edges.
            for (RouteEdge* e = adj[u]; e; e = e->next) {
                if (!stationActive[e->dest])
                    continue;

                int w = useTime ? e->travelTime : e->distance;
                int newD = dist[u] + w;

                if (newD < dist[e->dest]) {
                    dist[e->dest] = newD;
                    prev[e->dest] = u;
                }
            }
        }
    }

    void printPath(int* prev, int dest) {
        if (prev[dest] == -1) {
            cout << stationName[dest];
            return;
        }

        printPath(prev, prev[dest]);
        cout << FG_CYAN << " ──► " << RESET << stationName[dest];
    }

public:
    RailwayNetwork() : stationCount(0) {
        for (int i = 0; i < MAX_STATIONS; i++) {
            stationActive[i] = false;
            adj[i] = nullptr;
            stationName[i][0] = '\0';
        }
    }

    ~RailwayNetwork() {
        for (int i = 0; i < MAX_STATIONS; i++) {
            RouteEdge* e = adj[i];
            while (e) {
                RouteEdge* nxt = e->next;
                delete e;
                e = nxt;
            }
        }
    }

    bool addStation(const char* name) {
        if (stationCount >= MAX_STATIONS) {
            printError("Maximum 15 stations reached.");
            return false;
        }

        if (nameToIndex(name) != -1) {
            printError("Station already exists.");
            return false;
        }

        for (int i = 0; i < MAX_STATIONS; i++) {
            if (!stationActive[i]) {
                stationActive[i] = true;
                strncpy_s(stationName[i], name, 63);
                stationCount++;

                printSuccess("Station added.");
                return true;
            }
        }

        return false;
    }

    bool removeStation(const char* name) {
        int idx = nameToIndex(name);

        if (idx == -1) {
            printError("Station not found.");
            return false;
        }

        stationActive[idx] = false;
        stationCount--;

        // Drop outgoing edges from this station.
        RouteEdge* e = adj[idx];
        while (e) {
            RouteEdge* nxt = e->next;
            delete e;
            e = nxt;
        }
        adj[idx] = nullptr;

        // Drop incoming edges pointing at this station.
        for (int i = 0; i < MAX_STATIONS; i++) {
            if (!stationActive[i])
                continue;

            RouteEdge* cur = adj[i];
            RouteEdge* prev = nullptr;

            while (cur) {
                if (cur->dest == idx) {
                    RouteEdge* del = cur;

                    if (prev)
                        prev->next = cur->next;
                    else
                        adj[i] = cur->next;

                    cur = del->next;
                    delete del;
                }
                else {
                    prev = cur;
                    cur = cur->next;
                }
            }
        }

        printSuccess("Station and its routes removed.");
        return true;
    }

    // Routes are undirected, so each call inserts two edges.
    bool addRoute(const char* from, const char* to, int dist, int time) {
        int f = nameToIndex(from);
        int t = nameToIndex(to);

        if (f == -1 || t == -1) {
            printError("Station not found.");
            return false;
        }

        for (RouteEdge* e = adj[f]; e; e = e->next) {
            if (e->dest == t) {
                printError("Route already exists.");
                return false;
            }
        }

        RouteEdge* ef = new RouteEdge(t, dist, time);
        ef->next = adj[f];
        adj[f] = ef;

        RouteEdge* et = new RouteEdge(f, dist, time);
        et->next = adj[t];
        adj[t] = et;

        printSuccess("Route added (bidirectional).");
        return true;
    }

    bool removeRoute(const char* from, const char* to) {
        int f = nameToIndex(from);
        int t = nameToIndex(to);

        if (f == -1 || t == -1) {
            printError("Station not found.");
            return false;
        }

        auto removeEdge = [](RouteEdge*& head, int dest) {
            RouteEdge* cur = head;
            RouteEdge* prev = nullptr;

            while (cur) {
                if (cur->dest == dest) {
                    if (prev)
                        prev->next = cur->next;
                    else
                        head = cur->next;

                    delete cur;
                    return true;
                }

                prev = cur;
                cur = cur->next;
            }

            return false;
            };

        bool r1 = removeEdge(adj[f], t);
        bool r2 = removeEdge(adj[t], f);

        if (r1 && r2) {
            printSuccess("Route removed.");
            return true;
        }

        printError("Route not found.");
        return false;
    }

    // useTime = true -> minimize travel time; false -> minimize distance.
    void shortestPath(const char* from, const char* to, bool useTime) {
        int f = nameToIndex(from);
        int t = nameToIndex(to);

        if (f == -1 || t == -1) {
            printError("Station not found.");
            return;
        }

        int dist[MAX_STATIONS];
        int prev[MAX_STATIONS];

        dijkstra(f, dist, prev, useTime);

        if (dist[t] == INF_DIST) {
            printError("No path exists between these stations.");
            return;
        }

        printSeparator();

        cout << "  " << BOLD << FG_CYAN << "Optimal Route" << RESET << "\n";
        cout << "  Path: ";
        printPath(prev, t);
        cout << "\n";

        if (useTime) {
            cout << "  Total Travel Time : "
                << FG_GREEN << dist[t] << " min" << RESET << "\n";
        }
        else {
            cout << "  Total Distance    : "
                << FG_GREEN << dist[t] << " km" << RESET << "\n";
        }

        printSeparator();
    }

    void displayNetwork() {
        printSeparator();

        cout << "  " << BOLD << FG_CYAN << "Railway Network Map" << RESET << "\n\n";

        for (int i = 0; i < MAX_STATIONS; i++) {
            if (!stationActive[i])
                continue;

            cout << "  " << BOLD << FG_YELLOW << stationName[i] << RESET << ":\n";

            RouteEdge* e = adj[i];

            if (!e) {
                cout << "    (no routes)\n";
                continue;
            }

            while (e) {
                if (stationActive[e->dest]) {
                    cout << "    " << FG_CYAN << "──► " << RESET
                        << stationName[e->dest]
                        << " | " << e->distance << " km"
                        << " | " << e->travelTime << " min\n";
                }
                e = e->next;
            }
        }

        printSeparator();
    }

    void listStations() {
        printInfo("Active Stations:");

        int cnt = 0;

        for (int i = 0; i < MAX_STATIONS; i++) {
            if (stationActive[i]) {
                cout << "  " << FG_YELLOW << "[" << i << "]" << RESET
                    << " " << stationName[i] << "\n";
                cnt++;
            }
        }

        if (!cnt)
            printWarning("No stations in network.");
    }

    void saveToFile(const char* filename) {
        ofstream f(filename);

        if (!f) {
            printError("Cannot open file.");
            return;
        }

        f << "# RailwayNetwork\n";

        for (int i = 0; i < MAX_STATIONS; i++) {
            if (!stationActive[i])
                continue;

            f << "STATION|" << i << "|" << stationName[i] << "\n";
        }

        for (int i = 0; i < MAX_STATIONS; i++) {
            if (!stationActive[i])
                continue;

            for (RouteEdge* e = adj[i]; e; e = e->next) {
                // Each undirected edge is stored twice; write it only once.
                if (e->dest > i) {
                    f << "ROUTE|"
                        << i << "|"
                        << e->dest << "|"
                        << e->distance << "|"
                        << e->travelTime << "\n";
                }
            }
        }

        f.close();
        printSuccess("Network saved.");
    }

    void loadFromFile(const char* filename) {
        // Reset everything before reading.
        for (int i = 0; i < MAX_STATIONS; i++) {
            stationActive[i] = false;

            RouteEdge* e = adj[i];
            while (e) {
                RouteEdge* nxt = e->next;
                delete e;
                e = nxt;
            }

            adj[i] = nullptr;
        }

        stationCount = 0;

        ifstream f(filename);

        if (!f) {
            printError("File not found.");
            return;
        }

        string line;

        while (getline(f, line)) {
            if (line.empty() || line[0] == '#')
                continue;

            char toks[5][64] = {};
            splitLine(line.c_str(), '|', toks, 5);

            const char* type = toks[0];

            if (strcmp(type, "STATION") == 0) {
                int idx = atoi(toks[1]);

                if (idx < MAX_STATIONS) {
                    stationActive[idx] = true;
                    strncpy_s(stationName[idx], toks[2], 63);
                    stationCount++;
                }
            }
            else if (strcmp(type, "ROUTE") == 0) {
                int from = atoi(toks[1]);
                int to   = atoi(toks[2]);
                int dist = atoi(toks[3]);
                int time = atoi(toks[4]);

                if (from < MAX_STATIONS && to < MAX_STATIONS) {
                    RouteEdge* ef = new RouteEdge(to, dist, time);
                    ef->next = adj[from];
                    adj[from] = ef;

                    RouteEdge* et = new RouteEdge(from, dist, time);
                    et->next = adj[to];
                    adj[to] = et;
                }
            }
        }

        printSuccess("Network loaded.");
    }
};