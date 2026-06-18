#pragma once
#include "colors.h"
#include <string.h>

using namespace std;

struct Train {
    int    trainID;
    char   name[64];
    char   type[32];   // Express / Local / Freight
    int    totalCoaches;
    Train* left;
    Train* right;
    int    height;

    Train(int id, const char* n, const char* t, int coaches)
        : trainID(id), totalCoaches(coaches), left(nullptr), right(nullptr), height(1)
    {
        strncpy_s(name, n, 63); name[63] = '\0';
        strncpy_s(type, t, 31); type[31] = '\0';
    }
};

// AVL tree of trains keyed by trainID (O(log n) insert/search/delete).
class TrainRegistry {
private:
    Train* root;

    int height(Train* n) {
        return n ? n->height : 0;
    }

    int balanceFactor(Train* n) {
        return n ? height(n->left) - height(n->right) : 0;
    }

    void updateHeight(Train* n) {
        if (n) {
            int lh = height(n->left);
            int rh = height(n->right);
            n->height = 1 + (lh > rh ? lh : rh);
        }
    }

    Train* rotateRight(Train* y) {
        Train* x = y->left;
        Train* T2 = x->right;

        x->right = y;
        y->left = T2;

        updateHeight(y);
        updateHeight(x);

        return x;
    }

    Train* rotateLeft(Train* x) {
        Train* y = x->right;
        Train* T2 = y->left;

        y->left = x;
        x->right = T2;

        updateHeight(x);
        updateHeight(y);

        return y;
    }

    // Rebalance: at most one double-rotation handles LL/LR/RR/RL cases.
    Train* balance(Train* n) {
        updateHeight(n);
        int bf = balanceFactor(n);

        if (bf > 1) { // left-heavy
            if (balanceFactor(n->left) < 0)
                n->left = rotateLeft(n->left);
            return rotateRight(n);
        }

        if (bf < -1) { 
            if (balanceFactor(n->right) > 0)
                n->right = rotateRight(n->right);
            return rotateLeft(n);
        }

        return n;
    }

    Train* insert(Train* node, int id, const char* name, const char* type, int coaches) {
        if (!node)
            return new Train(id, name, type, coaches);

        if (id < node->trainID)
            node->left = insert(node->left, id, name, type, coaches);
        else if (id > node->trainID)
            node->right = insert(node->right, id, name, type, coaches);
        else
            return node; // duplicate ID, ignore

        return balance(node);
    }

    Train* minNode(Train* n) {
        while (n->left)
            n = n->left;
        return n;
    }

    Train* remove(Train* node, int id, bool& found) {
        if (!node)
            return nullptr;

        if (id < node->trainID)
            node->left = remove(node->left, id, found);
        else if (id > node->trainID)
            node->right = remove(node->right, id, found);
        else {
            found = true;

            // 0 or 1 child: splice the node out.
            if (!node->left || !node->right) {
                Train* temp = node->left ? node->left : node->right;
                delete node;
                return temp;
            }

            // 2 children: copy inorder successor's data, then delete it.
            Train* succ = minNode(node->right);

            node->trainID = succ->trainID;
            strncpy_s(node->name, succ->name, 63);
            strncpy_s(node->type, succ->type, 31);
            node->totalCoaches = succ->totalCoaches;

            node->right = remove(node->right, succ->trainID, found);
        }

        return balance(node);
    }

    Train* search(Train* node, int id) {
        if (!node || node->trainID == id)
            return node;

        if (id < node->trainID)
            return search(node->left, id);

        return search(node->right, id);
    }

    void inorder(Train* n) {
        if (!n) return;

        inorder(n->left);

        cout << "  " << FG_YELLOW << "[" << n->trainID << "]" << RESET
            << " " << BOLD << n->name << RESET
            << " | Type: " << FG_CYAN << n->type << RESET
            << " | Coaches: " << n->totalCoaches << "\n";

        inorder(n->right);
    }

    void preorder(Train* n) {
        if (!n) return;

        cout << "  " << FG_YELLOW << "[" << n->trainID << "]" << RESET
            << " " << BOLD << n->name << RESET << "\n";

        preorder(n->left);
        preorder(n->right);
    }

    void postorder(Train* n) {
        if (!n) return;

        postorder(n->left);
        postorder(n->right);

        cout << "  " << FG_YELLOW << "[" << n->trainID << "]" << RESET
            << " " << BOLD << n->name << RESET << "\n";
    }

    // Pre-order dump with indentation so the tree shape stays readable.
    void saveNode(Train* n, ofstream& f, int level) {
        if (!n) {
            f << string(level * 2, ' ') << "NULL\n";
            return;
        }

        f << string(level * 2, ' ')
            << n->trainID << "|" << n->name << "|" << n->type
            << "|" << n->totalCoaches << "\n";

        saveNode(n->left, f, level + 1);
        saveNode(n->right, f, level + 1);
    }

    void destroyTree(Train* n) {
        if (!n) return;

        destroyTree(n->left);
        destroyTree(n->right);

        delete n;
    }

    struct UndoRecord {
        char op;       // 'I' = reinsert on undo, 'D' = delete on undo
        int  id;
        char name[64];
        char type[32];
        int  coaches;
    };

    static const int UNDO_STACK_SIZE = 50;

    UndoRecord undoStack[UNDO_STACK_SIZE];
    UndoRecord redoStack[UNDO_STACK_SIZE];

    int undoTop = -1;
    int redoTop = -1;

    void pushUndo(char op, int id, const char* nm, const char* tp, int c) {
        if (undoTop < UNDO_STACK_SIZE - 1) {
            undoTop++;

            undoStack[undoTop] = { op, id, {}, {}, c };

            strncpy_s(undoStack[undoTop].name, nm, 63);
            strncpy_s(undoStack[undoTop].type, tp, 31);
        }

        // A fresh action invalidates the redo history.
        redoTop = -1;
    }

public:
    TrainRegistry() : root(nullptr) {}
    ~TrainRegistry() { destroyTree(root); }

    void insertTrain(int id, const char* name, const char* type, int coaches) {
        if (search(root, id)) {
            printError("Train ID already exists!");
            return;
        }

        // Inverse of insert is delete.
        pushUndo('D', id, name, type, coaches);

        root = insert(root, id, name, type, coaches);

        printSuccess("Train registered successfully.");
    }

    void deleteTrain(int id) {
        Train* t = search(root, id);

        if (!t) {
            printError("Train not found.");
            return;
        }

        // Inverse of delete is re-insert.
        pushUndo('I', id, t->name, t->type, t->totalCoaches);

        bool found = false;
        root = remove(root, id, found);

        printSuccess("Train removed from registry.");
    }

    void searchTrain(int id) {
        Train* t = search(root, id);

        if (!t) {
            printError("Train not found.");
            return;
        }

        printSeparator();

        cout << "  " << BOLD << FG_CYAN << "Train Details" << RESET << "\n";
        cout << "  ID      : " << FG_YELLOW << t->trainID << RESET << "\n";
        cout << "  Name    : " << BOLD << t->name << RESET << "\n";
        cout << "  Type    : " << FG_MAGENTA << t->type << RESET << "\n";
        cout << "  Coaches : " << t->totalCoaches << "\n";

        printSeparator();
    }

    void displayInorder() {
        printInfo("In-Order Traversal (Sorted by ID):");
        inorder(root);
    }

    void displayPreorder() {
        printInfo("Pre-Order Traversal:");
        preorder(root);
    }

    void displayPostorder() {
        printInfo("Post-Order Traversal:");
        postorder(root);
    }

    void saveToFile(const char* filename) {
        ofstream f(filename);

        if (!f) {
            printError("Cannot open file for writing.");
            return;
        }

        f << "# TrainRegistry AVL Tree\n";
        saveNode(root, f, 0);

        f.close();

        printSuccess("Train registry saved.");
    }

    void saveHierarchical(const char* filename) {
        ofstream f(filename);

        if (!f) {
            printError("Cannot open file.");
            return;
        }

        f << "# AVL Tree - Hierarchical Format (Pre-order with indentation)\n";
        saveNode(root, f, 0);

        f.close();

        printSuccess("Hierarchical tree file saved.");
    }

    void loadFromFile(const char* filename) {
        ifstream f(filename);

        if (!f) {
            printError("File not found.");
            return;
        }

        destroyTree(root);
        root = nullptr;

        string line;

        while (getline(f, line)) {
            if (line.empty() || line[0] == '#' || line.find("NULL") != string::npos)
                continue;

            size_t start = line.find_first_not_of(' ');
            if (start == string::npos)
                continue;

            line = line.substr(start);

            char toks[4][64] = {};
            splitLine(line.c_str(), '|', toks, 4);

            int id      = atoi(toks[0]);
            char nm[64] = {};
            char tp[32] = {};
            int coaches = 0;

            strncpy_s(nm, toks[1], 63);
            strncpy_s(tp, toks[2], 31);
            coaches = atoi(toks[3]);

            root = insert(root, id, nm, tp, coaches);
        }

        printSuccess("Train registry loaded.");
    }

    void undo() {
        if (undoTop < 0) {
            printWarning("Nothing to undo.");
            return;
        }

        UndoRecord& r = undoStack[undoTop--];

        if (redoTop < UNDO_STACK_SIZE - 1) {
            redoTop++;
            redoStack[redoTop] = r;
            redoStack[redoTop].op = (r.op == 'I') ? 'D' : 'I';
        }

        if (r.op == 'I') {
            root = insert(root, r.id, r.name, r.type, r.coaches);
            printSuccess("Undo: Train re-inserted.");
        }
        else {
            bool f = false;
            root = remove(root, r.id, f);
            printSuccess("Undo: Train removed.");
        }
    }

    void redo() {
        if (redoTop < 0) {
            printWarning("Nothing to redo.");
            return;
        }

        UndoRecord& r = redoStack[redoTop--];

        if (r.op == 'I') {
            root = insert(root, r.id, r.name, r.type, r.coaches);
            printSuccess("Redo: Train re-inserted.");
        }
        else {
            bool f = false;
            root = remove(root, r.id, f);
            printSuccess("Redo: Train removed.");
        }
    }

    bool exists(int id) {
        return search(root, id) != nullptr;
    }

    // Visit every train ID in sorted order (used to re-sync sibling modules).
    void forEachID(void (*cb)(int, void*), void* ctx) {
        forEachIDImpl(root, cb, ctx);
    }

private:
    void forEachIDImpl(Train* n, void (*cb)(int, void*), void* ctx) {
        if (!n) return;

        forEachIDImpl(n->left, cb, ctx);
        cb(n->trainID, ctx);
        forEachIDImpl(n->right, cb, ctx);
    }
};