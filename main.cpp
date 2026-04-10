#include <emscripten.h>
#include <iostream>
#include <vector>
#include <string>
#include <sstream>
#include <iomanip>

using namespace std;

struct Transaction {
    string type;
    double amount;
};

struct Account {
    int accNo;
    string name;
    double balance;
    vector<Transaction> history;

    Account(int no, string n, double b) : accNo(no), name(n), balance(b) {}

    void deposit(double amt) {
        balance += amt;
        history.push_back({"Deposit", amt});
    }

    bool withdraw(double amt) {
        if (amt > balance) return false;
        balance -= amt;
        history.push_back({"Withdraw", amt});
        return true;
    }
};

enum State {
    IDLE,
    CREATE_ACCNO, CREATE_NAME, CREATE_BAL,
    DEPOSIT_ACCNO, DEPOSIT_AMT,
    WITHDRAW_ACCNO, WITHDRAW_AMT
};

vector<Account> accounts;
State state = IDLE;
int pendingNo = 0;
string pendingName = "";

void out(const string& msg) {
    cout << msg << endl;
}

void showMenu() {
    out("================================");
    out("   COOPERATIVE BANKING SYSTEM   ");
    out("================================");
    out("1. Create Account");
    out("2. Deposit Money");
    out("3. Withdraw Cash");
    out("4. View All Accounts");
    out("5. Exit");
    out("================================");
    out("Use the buttons OR type 1-5 below");
}

extern "C" {

EMSCRIPTEN_KEEPALIVE
void init_bank() {
    out("Welcome to Cooperative Bank!");
    out("Project 25BCE5046");
    out(" ");
    showMenu();
}

EMSCRIPTEN_KEEPALIVE
void handle_input(const char* raw) {
    string input(raw);
    while (!input.empty() &&
           (input.back() == ' ' ||
            input.back() == '\r' ||
            input.back() == '\n'))
        input.pop_back();

    if (input.empty()) return;

    switch (state) {

        case IDLE: {
            int ch = 0;
            try { ch = stoi(input); }
            catch (...) { out("Invalid. Type a number 1-5."); return; }

            if (ch == 1) {
                out("--- CREATE ACCOUNT ---");
                out("Enter Account Number:");
                state = CREATE_ACCNO;
            }
            else if (ch == 2) {
                if (accounts.empty()) {
                    out("No accounts exist yet. Create one first.");
                    showMenu(); return;
                }
                out("--- DEPOSIT ---");
                out("Enter Account Number:");
                state = DEPOSIT_ACCNO;
            }
            else if (ch == 3) {
                if (accounts.empty()) {
                    out("No accounts exist yet. Create one first.");
                    showMenu(); return;
                }
                out("--- WITHDRAW ---");
                out("Enter Account Number:");
                state = WITHDRAW_ACCNO;
            }
            else if (ch == 4) {
                if (accounts.empty()) {
                    out("No accounts found.");
                    showMenu(); return;
                }
                out("--- ALL ACCOUNTS ---");
                double total = 0;
                for (auto& a : accounts) {
                    ostringstream oss;
                    oss << "Acc No: " << a.accNo
                        << "  |  Name: " << a.name
                        << "  |  Balance: Rs."
                        << fixed << setprecision(2) << a.balance;
                    out(oss.str());
                    total += a.balance;
                }
                ostringstream oss;
                oss << "Total Bank Assets: Rs."
                    << fixed << setprecision(2) << total;
                out(oss.str());
                showMenu();
            }
            else if (ch == 5) {
                out("Thank you for banking with us!");
                out("Goodbye!");
            }
            else {
                out("Invalid choice. Enter 1 to 5.");
            }
            break;
        }

        case CREATE_ACCNO: {
            int no = 0;
            try { no = stoi(input); }
            catch (...) { out("Invalid. Enter a number:"); return; }
            for (auto& a : accounts) {
                if (a.accNo == no) {
                    out("Account number already exists!");
                    out("Enter a different number:");
                    return;
                }
            }
            pendingNo = no;
            out("Enter Account Holder Name:");
            state = CREATE_NAME;
            break;
        }

        case CREATE_NAME: {
            if (input.empty()) {
                out("Name cannot be empty. Enter Name:");
                return;
            }
            pendingName = input;
            out("Enter Initial Deposit Amount (Rs.):");
            state = CREATE_BAL;
            break;
        }

        case CREATE_BAL: {
            double bal = 0;
            try { bal = stod(input); }
            catch (...) { out("Invalid amount. Try again:"); return; }
            if (bal < 0) {
                out("Amount cannot be negative. Try again:");
                return;
            }
            accounts.push_back(Account(pendingNo, pendingName, bal));
            out(" ");
            out("Account Created Successfully!");
            ostringstream o1, o2, o3;
            o1 << "  Account No : " << pendingNo;
            o2 << "  Name       : " << pendingName;
            o3 << "  Balance    : Rs." << fixed << setprecision(2) << bal;
            out(o1.str());
            out(o2.str());
            out(o3.str());
            out(" ");
            state = IDLE;
            showMenu();
            break;
        }

        case DEPOSIT_ACCNO: {
            int no = 0;
            try { no = stoi(input); }
            catch (...) { out("Invalid. Enter account number:"); return; }
            bool found = false;
            for (auto& a : accounts)
                if (a.accNo == no) { found = true; break; }
            if (!found) {
                out("Account not found. Try again:");
                return;
            }
            pendingNo = no;
            out("Enter Amount to Deposit (Rs.):");
            state = DEPOSIT_AMT;
            break;
        }

        case DEPOSIT_AMT: {
            double amt = 0;
            try { amt = stod(input); }
            catch (...) { out("Invalid amount. Try again:"); return; }
            if (amt <= 0) {
                out("Amount must be positive. Try again:");
                return;
            }
            for (auto& a : accounts) {
                if (a.accNo == pendingNo) {
                    a.deposit(amt);
                    ostringstream o1, o2;
                    o1 << "Deposited Rs."
                       << fixed << setprecision(2) << amt
                       << " successfully!";
                    o2 << "New Balance: Rs."
                       << fixed << setprecision(2) << a.balance;
                    out(o1.str());
                    out(o2.str());
                    break;
                }
            }
            state = IDLE;
            showMenu();
            break;
        }

        case WITHDRAW_ACCNO: {
            int no = 0;
            try { no = stoi(input); }
            catch (...) { out("Invalid. Enter account number:"); return; }
            bool found = false;
            for (auto& a : accounts)
                if (a.accNo == no) { found = true; break; }
            if (!found) {
                out("Account not found. Try again:");
                return;
            }
            pendingNo = no;
            out("Enter Amount to Withdraw (Rs.):");
            state = WITHDRAW_AMT;
            break;
        }

        case WITHDRAW_AMT: {
            double amt = 0;
            try { amt = stod(input); }
            catch (...) { out("Invalid amount. Try again:"); return; }
            if (amt <= 0) {
                out("Amount must be positive. Try again:");
                return;
            }
            for (auto& a : accounts) {
                if (a.accNo == pendingNo) {
                    if (a.withdraw(amt)) {
                        ostringstream o1, o2;
                        o1 << "Withdrawn Rs."
                           << fixed << setprecision(2) << amt
                           << " successfully!";
                        o2 << "New Balance: Rs."
                           << fixed << setprecision(2) << a.balance;
                        out(o1.str());
                        out(o2.str());
                    } else {
                        out("Insufficient balance!");
                        ostringstream o1;
                        o1 << "Available Balance: Rs."
                           << fixed << setprecision(2) << a.balance;
                        out(o1.str());
                    }
                    break;
                }
            }
            state = IDLE;
            showMenu();
            break;
        }

        default:
            state = IDLE;
            break;
    }
}

EMSCRIPTEN_KEEPALIVE
void trigger_menu(int choice) {
    state = IDLE;
    string s = to_string(choice);
    handle_input(s.c_str());
}

} // extern "C"

int main() {
    init_bank();
    return 0;
}