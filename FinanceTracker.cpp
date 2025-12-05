#include <iostream>
#include <fstream>
#include <string>
#include <list>
#include <unordered_map>
#include <stack>
#include <sstream>
#include <limits>
#include <stdexcept>
#include <functional>

using namespace std;

// ===================== Utility Functions =====================

void clearInput() {
    cin.clear();
    cin.ignore(numeric_limits<streamsize>::max(), '\n');
}

string simpleHash(const string &input) {
    hash<string> hasher;
    size_t value = hasher(input);
    stringstream ss;
    ss << hex << value;
    return ss.str();
}

// ===================== User and Auth =====================

struct User {
    string username;
    string passwordHash;
    string role; // "admin" or "user"
};

const string USERS_FILE = "users.txt";
const string TRANSACTIONS_FILE = "transactions.csv";

void loadUsers(list<User> &users) {
    users.clear();
    ifstream in(USERS_FILE);
    if (!in.is_open()) {
        cout << "[INFO] Users file not found. A default admin user will be created.\n";
        return;
    }

    string line;
    while (getline(in, line)) {
        if (line.empty()) continue;

        stringstream ss(line);
        string username, hash, role;
        getline(ss, username, '|');
        getline(ss, hash, '|');
        getline(ss, role, '|');

        users.push_back({username, hash, role});
    }
}

void saveUsers(const list<User> &users) {
    ofstream out(USERS_FILE, ios::trunc);
    if (!out.is_open()) throw runtime_error("Could not write users file.");

    for (const auto &u : users)
        out << u.username << "|" << u.passwordHash << "|" << u.role << "\n";
}

void ensureDefaultAdmin(list<User> &users) {
    if (!users.empty()) return;

    users.push_back({"admin", simpleHash("admin123"), "admin"});
    saveUsers(users);

    cout << "[INFO] Default admin created. Username: admin, Password: admin123\n";
}

bool authenticate(const list<User> &users, string &loggedInUser, bool &isAdmin) {
    string username, password;

    cout << "=== Login ===\n";
    cout << "Username: ";
    getline(cin, username);
    cout << "Password: ";
    getline(cin, password);

    string hashed = simpleHash(password);

    for (const auto &u : users) {
        if (u.username == username && u.passwordHash == hashed) {
            loggedInUser = username;
            isAdmin = (u.role == "admin");
            cout << "[SUCCESS] Logged in as " << username
                 << " (" << (isAdmin ? "Admin" : "User") << ")\n";
            return true;
        }
    }

    cout << "[ERROR] Invalid username or password.\n";
    return false;
}

// ===================== Transactions & Data Structures =====================

struct Transaction {
    int id;
    string date;
    string description;
    double amount;
    bool isIncome;
};

list<Transaction> transactions;
unordered_map<int, list<Transaction>::iterator> transactionIndex;
stack<int> recentTransactions;

int nextTransactionId = 1;

// ===================== CSV File Handling =====================

void saveTransactions() {
    ofstream out(TRANSACTIONS_FILE, ios::trunc);
    if (!out.is_open()) throw runtime_error("Cannot write to CSV file.");

    out << "id,date,description,amount,isIncome\n";

    for (const auto &t : transactions)
        out << t.id << "," << t.date << "," << t.description << ","
            << t.amount << "," << (t.isIncome ? 1 : 0) << "\n";
}

void loadTransactions() {
    transactions.clear();
    transactionIndex.clear();

    ifstream in(TRANSACTIONS_FILE);
    if (!in.is_open()) {
        cout << "[INFO] No CSV found. Starting empty.\n";
        return;
    }

    string line;
    getline(in, line); // skip header

    int maxId = 0;

    while (getline(in, line)) {
        if (line.empty()) continue;

        stringstream ss(line);
        string idStr, date, desc, amountStr, incomeStr;

        getline(ss, idStr, ',');
        getline(ss, date, ',');
        getline(ss, desc, ',');
        getline(ss, amountStr, ',');
        getline(ss, incomeStr, ',');

        try {
            int id = stoi(idStr);
            double amount = stod(amountStr);
            bool income = (incomeStr == "1");

            Transaction t{id, date, desc, amount, income};
            transactions.push_back(t);

            auto it = prev(transactions.end());
            transactionIndex[id] = it;

            if (id > maxId) maxId = id;
        } catch (...) {
            cout << "[WARN] Skipping invalid CSV row.\n";
        }
    }

    nextTransactionId = maxId + 1;
}

// ===================== Input Helpers =====================

int getIntInput(string prompt) {
    int value;
    while (true) {
        cout << prompt;
        cin >> value;

        if (cin.fail()) {
            cout << "[ERROR] Enter a number.\n";
            clearInput();
        } else {
            clearInput();
            return value;
        }
    }
}

double getDoubleInput(string prompt) {
    double v;
    while (true) {
        cout << prompt;
        cin >> v;

        if (cin.fail()) {
            cout << "[ERROR] Enter a number.\n";
            clearInput();
        } else if (v <= 0) {
            cout << "[ERROR] Amount must be positive.\n";
        } else {
            clearInput();
            return v;
        }
    }
}

string getStringInput(string prompt) {
    string s;
    cout << prompt;
    getline(cin, s);
    return s;
}

// ===================== Transaction Operations =====================

void addTransaction() {
    string date = getStringInput("Enter date (YYYY-MM-DD): ");
    string desc = getStringInput("Enter description: ");
    double amount = getDoubleInput("Enter amount: ");

    int type = getIntInput("Type (1=Income, 2=Expense): ");
    bool isIncome = (type == 1);

    Transaction t { nextTransactionId++, date, desc, amount, isIncome };
    transactions.push_back(t);

    auto it = prev(transactions.end());
    transactionIndex[t.id] = it;

    recentTransactions.push(t.id);

    cout << "[SUCCESS] Added transaction ID: " << t.id << "\n";

    saveTransactions();
}

void viewTransactions() {
    cout << "=== Transactions ===\n";
    for (auto &t : transactions)
        cout << t.id << " | " << t.date << " | " << t.description
             << " | " << t.amount << " | "
             << (t.isIncome ? "Income" : "Expense") << "\n";
}

void deleteTransaction(bool isAdmin) {
    if (!isAdmin) {
        cout << "[ERROR] Only admin can delete.\n";
        return;
    }

    int id = getIntInput("Enter ID to delete: ");

    if (transactionIndex.find(id) == transactionIndex.end()) {
        cout << "[ERROR] No such ID.\n";
        return;
    }

    transactions.erase(transactionIndex[id]);
    transactionIndex.erase(id);

    cout << "[SUCCESS] Deleted.\n";
    saveTransactions();
}

void viewRecentTransactions() {
    stack<int> copy = recentTransactions;

    cout << "=== Recent Transactions ===\n";
    while (!copy.empty()) {
        int id = copy.top();
        copy.pop();

        if (transactionIndex.count(id))
            cout << "ID " << id << ": "
                 << transactionIndex[id]->description << "\n";
    }
}

// ===================== User Management =====================

void createUser(list<User> &users) {
    cout << "=== Create User ===\n";

    string username = getStringInput("Username: ");

    for (auto &u : users)
        if (u.username == username) {
            cout << "[ERROR] That username exists.\n";
            return;
        }

    string password = getStringInput("Password: ");
    int r = getIntInput("Role (1=Admin, 2=User): ");

    string role = (r == 1 ? "admin" : "user");

    users.push_back({username, simpleHash(password), role});
    saveUsers(users);

    cout << "[SUCCESS] User created.\n";
}

// ===================== Menu =====================

void menu(bool isAdmin, list<User> &users) {
    while (true) {
        cout << "\n=== Menu ===\n";
        cout << "1. Add transaction\n";
        cout << "2. View transactions\n";
        cout << "3. View recent transactions\n";
        if (isAdmin) {
            cout << "4. Delete transaction\n";
            cout << "5. Create user\n";
            cout << "6. Exit\n";
        } else {
            cout << "4. Exit\n";
        }

        int choice = getIntInput("Choice: ");

        if (isAdmin) {
            switch (choice) {
                case 1: addTransaction(); break;
                case 2: viewTransactions(); break;
                case 3: viewRecentTransactions(); break;
                case 4: deleteTransaction(true); break;
                case 5: createUser(users); break;
                case 6: return;
                default: cout << "[ERROR] Invalid.\n";
            }
        } else {
            switch (choice) {
                case 1: addTransaction(); break;
                case 2: viewTransactions(); break;
                case 3: viewRecentTransactions(); break;
                case 4: return;
                default: cout << "[ERROR] Invalid.\n";
            }
        }
    }
}

// ===================== Main =====================

int main() {
    list<User> users;

    loadUsers(users);
    ensureDefaultAdmin(users);

    string loggedIn;
    bool isAdmin = false;

    if (!authenticate(users, loggedIn, isAdmin)) return 0;

    loadTransactions();

    menu(isAdmin, users);

    saveTransactions();
}
