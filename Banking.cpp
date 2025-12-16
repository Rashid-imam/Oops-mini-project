#include <iostream>
#include <fstream>
#include <string>
#include <cstdlib>
#include <iomanip>
#include <limits>
#include <cctype>
#include <sstream>
#include <ctime>
#include <thread>
#include <chrono>
#include <algorithm>
#include <vector>
#include <cstdio> // remove, rename

#ifdef _WIN32
    #include <conio.h>
    #include <windows.h>
#else
    #error This program is intended for Windows only (uses conio.h).
#endif

using namespace std;

// -------------------- Colors --------------------
#define RESET   "\033[0m"
#define RED     "\033[31m"
#define GREEN   "\033[32m"
#define YELLOW  "\033[33m"
#define BLUE    "\033[34m"
#define MAGENTA "\033[35m"
#define CYAN    "\033[36m"
#define WHITE   "\033[37m"

// -------------------- Constants --------------------
const string BANK_LABEL = "9999999999";

// Column widths for proper alignment
const int COL_ACC = 12;
const int COL_PASS = 12;
const int COL_NAME = 20;
const int COL_FNAME = 20;
const int COL_AADHAAR = 14;
const int COL_PHONE = 12;
const int COL_EMAIL = 25;
const int COL_BAL = 12;
const int COL_TXN = 10;
const int COL_TIME = 20;
const int COL_TYPE = 16;
const int COL_AMT = 12;
const int COL_NARR = 30;

// -------------------- Enable Colors --------------------
void enableColors() {
    #ifdef _WIN32
    HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);
    DWORD dwMode = 0;
    GetConsoleMode(hOut, &dwMode);
    dwMode |= ENABLE_VIRTUAL_TERMINAL_PROCESSING;
    SetConsoleMode(hOut, dwMode);
    #endif
}

// -------------------- Utility Functions --------------------
void slowPrint(const string &s, int delayMs = 3) {
    for (char c : s) {
        cout << c << flush;
        this_thread::sleep_for(chrono::milliseconds(delayMs));
    }
}

void clearScreen() {
    #ifdef _WIN32
        system("cls");
    #else
        system("clear");
    #endif
}

void pauseScreen() {
    cout << YELLOW << "\n\tPress ENTER to continue..." << RESET;
    cin.get();
}

void clearInputBuffer() {
    if (cin.fail()) cin.clear();
    cin.ignore(numeric_limits<streamsize>::max(), '\n');
}

long long generateTransactionID() {
    return 10000000LL + (rand() % 90000000LL);
}

string currentTimestamp() {
    time_t now = time(nullptr);
    struct tm t = *localtime(&now);
    char buf[64];
    strftime(buf, sizeof(buf), "%Y-%m-%d %H:%M:%S", &t);
    return string(buf);
}

string getPasswordMasked(const string &prompt) {
    cout << prompt;
    string password;
    char ch;
    while (true) {
        ch = _getch();
        if (ch == '\r' || ch == '\n') {
            cout << endl;
            break;
        } else if (ch == '\b') {
            if (!password.empty()) {
                password.pop_back();
                cout << "\b \b";
            }
        } else if (ch == 3) {
            exit(0);
        } else {
            password.push_back(ch);
            cout << '*';
        }
    }
    return password;
}

// Trim helpers
static inline string ltrim(const string& s) {
    size_t i = 0;
    while (i < s.size() && isspace(static_cast<unsigned char>(s[i]))) ++i;
    return s.substr(i);
}
static inline string rtrim(const string& s) {
    if (s.empty()) return s;
    size_t i = s.size();
    while (i > 0 && isspace(static_cast<unsigned char>(s[i-1]))) --i;
    return s.substr(0, i);
}
static inline string trim(const string& s) {
    return rtrim(ltrim(s));
}

// -------------------- File Header Functions --------------------
string getDataHeader() {
    ostringstream oss;
    oss << left 
        << setw(COL_ACC) << "ACC_NO" 
        << setw(COL_PASS) << "PASSWORD" 
        << setw(COL_NAME) << "NAME" 
        << setw(COL_FNAME) << "FATHER_NAME" 
        << setw(COL_AADHAAR) << "AADHAAR" 
        << setw(COL_PHONE) << "PHONE" 
        << setw(COL_EMAIL) << "EMAIL" 
        << setw(COL_BAL) << "BALANCE";
    return oss.str();
}

string getLedgerHeader() {
    ostringstream oss;
    oss << left 
        << setw(COL_TXN) << "TXN_ID" 
        << setw(COL_TIME) << "TIMESTAMP" 
        << setw(COL_ACC) << "ACC_NO" 
        << setw(COL_NAME) << "ACC_NAME" 
        << setw(COL_AMT) << "DEBIT" 
        << setw(COL_AMT) << "CREDIT" 
        << setw(COL_NARR) << "NARRATION";
    return oss.str();
}

string getTxnHeader() {
    ostringstream oss;
    oss << left 
        << setw(COL_TXN) << "TXN_ID" 
        << setw(COL_NAME) << "ACCOUNTS" 
        << setw(COL_TYPE) << "TYPE" 
        << setw(COL_AMT) << "AMOUNT" 
        << setw(COL_AMT) << "NEW_BAL" 
        << setw(COL_TIME) << "TIMESTAMP";
    return oss.str();
}

string getSeparator(int length = 120) {
    return string(length, '-');
}

bool fileExists(const string& filename) {
    ifstream f(filename);
    return f.good();
}

bool hasHeader(const string& filename, const string& keyword) {
    ifstream fin(filename);
    if (!fin.is_open()) return false;
    string firstLine;
    if (getline(fin, firstLine)) {
        fin.close();
        return (firstLine.find(keyword) != string::npos);
    }
    fin.close();
    return false;
}

vector<string> readDataLines(const string& filename) {
    vector<string> lines;
    ifstream fin(filename);
    if (!fin.is_open()) return lines;
    string line;
    while (getline(fin, line)) {
        if (line.empty()) continue;
        if (line.find("ACC_NO") != string::npos) continue;
        if (line.find("TXN_ID") != string::npos) continue;
        if (line.find("---") != string::npos) continue;
        lines.push_back(line);
    }
    fin.close();
    return lines;
}

void writeFileWithHeader(const string& filename, const string& header, const vector<string>& dataLines) {
    ofstream fout(filename, ios::out | ios::trunc);
    if (fout.is_open()) {
        fout << header << "\n";
        fout << getSeparator() << "\n";
        for (const string& line : dataLines) {
            fout << line << "\n";
        }
        fout.close();
    }
}

void initializeFile(const string& filename, const string& header, const string& keyword) {
    if (!fileExists(filename)) {
        ofstream fout(filename, ios::out);
        if (fout.is_open()) {
            fout << header << "\n";
            fout << getSeparator() << "\n";
            fout.close();
            cout << GREEN << "  [+] " << filename << " created.\n" << RESET;
        }
    } else if (!hasHeader(filename, keyword)) {
        vector<string> dataLines = readDataLines(filename);
        writeFileWithHeader(filename, header, dataLines);
        cout << GREEN << "  [+] " << filename << " headers repaired.\n" << RESET;
    } else {
        cout << CYAN << "  [=] " << filename << " OK.\n" << RESET;
    }
}

void initializeAllFiles() {
    cout << YELLOW << "\n  --- Initializing System Files ---\n" << RESET;
    initializeFile("data.txt", getDataHeader(), "ACC_NO");
    initializeFile("ledger.txt", getLedgerHeader(), "TXN_ID");
    initializeFile("transactions.txt", getTxnHeader(), "TXN_ID");
    
    if (!fileExists("manager.txt")) {
        ofstream mgrOut("manager.txt");
        if (mgrOut.is_open()) {
            mgrOut << "admin admin123\n";
            mgrOut.close();
            cout << GREEN << "  [+] manager.txt created (admin/admin123).\n" << RESET;
        }
    } else {
        cout << CYAN << "  [=] manager.txt OK.\n" << RESET;
    }
    cout << YELLOW << "  --- Initialization Complete ---\n\n" << RESET;
}

// -------------------- BankAccount Class --------------------
class BankAccount {
private:
    long long accNo;
    string password;
    string name;
    string Fname;
    string aadhar_no;
    string P_no;
    string email;
    float amount;

    bool parseLine(const string &line, long long &outAcc, string &outPass, 
                   string &outName, string &outFname, string &outAadhaar, 
                   string &outPhone, string &outEmail, float &outAmount) {
        istringstream iss(line);
        string accStr, amtStr;
        
        if (!(iss >> accStr)) return false;
        if (!(iss >> outPass)) return false;

        string temp;
        outName = "";
        while (iss >> temp) {
            streampos pos = iss.tellg();
            string peek1, peek2, peek3, peek4, peek5;
            if (iss >> peek1 >> peek2 >> peek3 >> peek4 >> peek5) {
                iss.seekg(pos);
                outFname = temp;
                break;
            }
            iss.seekg(pos);
            iss.clear();

            if (outName.empty()) outName = temp;
            else outName += " " + temp;

            streampos pos2 = iss.tellg();
            string t1, t2, t3, t4, t5;
            int count = 0;
            if (iss >> t1) count++;
            if (iss >> t2) count++;
            if (iss >> t3) count++;
            if (iss >> t4) count++;
            if (iss >> t5) count++;
            iss.seekg(pos2);
            iss.clear();
            if (count <= 5) break;
        }
        
        if (!(iss >> outFname)) return false;
        if (!(iss >> outAadhaar)) return false;
        if (!(iss >> outPhone)) return false;
        if (!(iss >> outEmail)) return false;
        if (!(iss >> amtStr)) return false;
        
        try {
            outAcc = stoll(accStr);
            outAmount = stof(amtStr);
        } catch (...) {
            return false;
        }
        return true;
    }

    // FIXED: Robust fixed-width parser with fallback
    bool parseLineTab(const string &line, long long &outAcc, string &outPass, 
                      string &outName, string &outFname, string &outAadhaar, 
                      string &outPhone, string &outEmail, float &outAmount) {
        // 1) Try fixed-width split matching composeDataLine
        vector<int> widths = {COL_ACC, COL_PASS, COL_NAME, COL_FNAME, COL_AADHAAR, COL_PHONE, COL_EMAIL, COL_BAL};
        vector<string> cols;
        cols.reserve(widths.size());
        size_t pos = 0;
        for (size_t i = 0; i < widths.size(); ++i) {
            string part;
            if (pos < line.size()) {
                if (i < widths.size() - 1) {
                    part = line.substr(pos, widths[i]);
                } else {
                    // last column takes rest
                    part = line.substr(pos);
                }
            } else {
                part = "";
            }
            cols.push_back(trim(part));
            pos += widths[i];
        }

        auto numericLike = [](const string& s) {
            bool any = false;
            for (char c : s) {
                if (!(isdigit(static_cast<unsigned char>(c)) || c=='.' || c=='+' || c=='-')) return false;
                any = true;
            }
            return any;
        };

        bool ok = false;
        if (cols.size() == 8 && !cols[0].empty() && !cols[1].empty()) {
            try {
                outAcc     = stoll(cols[0]);
                outPass    = cols[1];
                outName    = cols[2];
                outFname   = cols[3];
                outAadhaar = cols[4];
                outPhone   = cols[5];
                outEmail   = cols[6];
                string amt = trim(cols[7]);
                if (!numericLike(amt)) {
                    string only;
                    for (char c : amt) if (isdigit((unsigned char)c) || c=='.' || c=='+' || c=='-') only.push_back(c);
                    amt = only;
                }
                outAmount = stof(amt);
                ok = true;
            } catch (...) {
                ok = false;
            }
        }
        if (ok) return true;

        // 2) Fallback: whitespace token parse (assume last 2 tokens = father name)
        vector<string> tokens;
        {
            istringstream iss2(line);
            string t;
            while (iss2 >> t) tokens.push_back(t);
        }
        if (tokens.size() < 8) return false;

        string accStr = tokens[0];
        string amtStr = tokens.back(); tokens.pop_back();
        outEmail       = tokens.back(); tokens.pop_back();
        outPhone       = tokens.back(); tokens.pop_back();
        outAadhaar     = tokens.back(); tokens.pop_back();

        // remove acc from front
        tokens.erase(tokens.begin());
        if (tokens.empty()) return false;

        outPass = tokens[0];
        tokens.erase(tokens.begin());

        int rem = static_cast<int>(tokens.size());
        if (rem <= 0) {
            outName = "Unknown"; outFname = "";
        } else if (rem == 1) {
            outName = tokens[0]; outFname = "";
        } else {
            int fatherWords = min(2, rem); // better default: last 2 tokens as father name
            outFname.clear();
            for (int i = rem - fatherWords; i < rem; ++i) {
                if (i > rem - fatherWords) outFname += " ";
                outFname += tokens[i];
            }
            outName.clear();
            for (int i = 0; i < rem - fatherWords; ++i) {
                if (i) outName += " ";
                outName += tokens[i];
            }
            if (outName.empty()) { outName = "Unknown"; } // safety
        }

        try {
            outAcc = stoll(accStr);
            outAmount = stof(amtStr);
        } catch (...) {
            return false;
        }
        return true;
    }

    string composeDataLine(long long a, const string& p, const string& n, 
                           const string& fn, const string& aad, 
                           const string& phone, const string& mail, float amt) {
        ostringstream oss;
        oss << left 
            << setw(COL_ACC) << a 
            << setw(COL_PASS) << p 
            << setw(COL_NAME) << n 
            << setw(COL_FNAME) << fn 
            << setw(COL_AADHAAR) << aad 
            << setw(COL_PHONE) << phone 
            << setw(COL_EMAIL) << mail 
            << setw(COL_BAL) << fixed << setprecision(2) << amt;
        return oss.str();
    }

    string composeLedgerLine(long long txn, const string& ts, const string& acc, 
                             const string& accName, const string& debit, 
                             const string& credit, const string& narr) {
        ostringstream oss;
        oss << left 
            << setw(COL_TXN) << txn 
            << setw(COL_TIME) << ts 
            << setw(COL_ACC) << acc 
            << setw(COL_NAME) << accName 
            << setw(COL_AMT) << debit 
            << setw(COL_AMT) << credit 
            << setw(COL_NARR) << narr;
        return oss.str();
    }

    string composeTxnLine(long long txn, const string& accounts, const string& type,
                          float amt, float newBal, const string& ts) {
        ostringstream oss;
        oss << left 
            << setw(COL_TXN) << txn 
            << setw(COL_NAME) << accounts 
            << setw(COL_TYPE) << type 
            << setw(COL_AMT) << fixed << setprecision(2) << amt 
            << setw(COL_AMT) << fixed << setprecision(2) << newBal 
            << setw(COL_TIME) << ts;
        return oss.str();
    }

public:
    long long searchAccNo;

    static long long generateSequentialAccNo() {
        long long lastAcc = 0;
        const long long START_ACC_NO = 1000000000LL;
        ifstream cfgIn("config.txt");
        if (cfgIn.is_open()) {
            cfgIn >> lastAcc;
            cfgIn.close();
        }
        if (lastAcc < START_ACC_NO) lastAcc = START_ACC_NO;
        else lastAcc++;
        ofstream cfgOut("config.txt", ios::out | ios::trunc);
        if (cfgOut.is_open()) {
            cfgOut << lastAcc;
            cfgOut.close();
        }
        return lastAcc;
    }

    // ==================== CREATE ACCOUNT ====================
    int createAccount() {
        clearScreen();
        cout << GREEN << "\n\t+======================================+\n";
        cout << "\t|      ::: CREATE NEW ACCOUNT :::      |\n";
        cout << "\t+======================================+\n" << RESET;
        cout << YELLOW << "\t  [B] Go Back  |  [0] Cancel\n" << RESET;
        cout << "\t" << getSeparator(40) << "\n\n";

        accNo = generateSequentialAccNo();

        cout << "  Choose a password: ";
        password = getPasswordMasked("");
        if (password == "B" || password == "b") return -1;
        if (password == "0") return 0;
        
        clearInputBuffer();

        cout << "  Enter your full name: ";
        getline(cin, name);
        if (name == "B" || name == "b") return -1;
        if (name == "0") return 0;

        cout << "  Enter your father's name: ";
        getline(cin, Fname);
        if (Fname == "B" || Fname == "b") return -1;
        if (Fname == "0") return 0;

        cout << "  Enter AADHAAR number: ";
        getline(cin, aadhar_no);
        if (aadhar_no == "B" || aadhar_no == "b") return -1;
        if (aadhar_no == "0") return 0;

        cout << "  Enter phone number: ";
        getline(cin, P_no);
        if (P_no == "B" || P_no == "b") return -1;
        if (P_no == "0") return 0;

        cout << "  Enter email: ";
        getline(cin, email);
        if (email == "B" || email == "b") return -1;
        if (email == "0") return 0;

        cout << "  Enter initial deposit (min Rs.100): ";
        while (!(cin >> amount) || amount < 0.0f) {
            cout << RED << "  Invalid! Enter amount: " << RESET;
            clearInputBuffer();
        }
        if (amount < 100.0f) {
            amount = 100.0f;
            cout << YELLOW << "  [!] Minimum deposit set to Rs.100.00\n" << RESET;
        }
        clearInputBuffer();

        // Display account info
        cout << "\n\t" << getSeparator(50) << "\n";
        cout << GREEN << "\t  ACCOUNT CREATED SUCCESSFULLY!\n" << RESET;
        cout << "\t" << getSeparator(50) << "\n";
        cout << CYAN << "\t  Account Number: " << YELLOW << accNo << RESET << "\n";
        cout << CYAN << "\t  Initial Balance: " << YELLOW << "Rs. " << fixed << setprecision(2) << amount << RESET << "\n";
        cout << "\t" << getSeparator(50) << "\n";
        cout << RED << "\t  SAVE YOUR ACCOUNT NUMBER & PASSWORD!\n" << RESET;
        cout << "\t" << getSeparator(50) << "\n";

        // Ensure file has header
        if (!hasHeader("data.txt", "ACC_NO")) {
            initializeFile("data.txt", getDataHeader(), "ACC_NO");
        }

        // Write to data.txt
        ofstream dataFile("data.txt", ios::app);
        if (dataFile.is_open()) {
            dataFile << composeDataLine(accNo, password, name, Fname, aadhar_no, P_no, email, amount) << "\n";
            dataFile.close();
        }

        // Record transaction
        long long txnId = generateTransactionID();
        string ts = currentTimestamp();

        if (!hasHeader("transactions.txt", "TXN_ID")) {
            initializeFile("transactions.txt", getTxnHeader(), "TXN_ID");
        }
        ofstream txFile("transactions.txt", ios::app);
        if (txFile.is_open()) {
            txFile << composeTxnLine(txnId, to_string(accNo), "Initial_Deposit", amount, amount, ts) << "\n";
            txFile.close();
        }

        // Record ledger
        if (!hasHeader("ledger.txt", "TXN_ID")) {
            initializeFile("ledger.txt", getLedgerHeader(), "TXN_ID");
        }
        ofstream ledger("ledger.txt", ios::app);
        if (ledger.is_open()) {
            ostringstream debit, credit;
            debit << fixed << setprecision(2) << amount;
            credit << "0.00";
            ledger << composeLedgerLine(txnId, ts, to_string(accNo), name, debit.str(), "0.00", "Initial_Deposit") << "\n";
            ledger << composeLedgerLine(txnId, ts, BANK_LABEL, "Bank_Reserve", "0.00", debit.str(), "Initial_Deposit_Bank") << "\n";
            ledger.close();
        }

        return 1;
    }

    // ==================== LOGIN ====================
    bool login() {
        clearScreen();
        cout << CYAN << "\n\t+======================================+\n";
        cout << "\t|         ::: USER LOGIN :::           |\n";
        cout << "\t+======================================+\n" << RESET;
        cout << YELLOW << "\t  [B] Go Back\n" << RESET;
        cout << "\t" << getSeparator(40) << "\n\n";

        cout << "  Enter Account Number: ";
        string accInput;
        cin >> accInput;
        clearInputBuffer();
        
        if (accInput == "B" || accInput == "b") return false;
        
        long long inputAcc;
        try {
            inputAcc = stoll(accInput);
        } catch (...) {
            cout << RED << "\n  [ERROR] Invalid account number!\n" << RESET;
            pauseScreen();
            return false;
        }

        cout << "  Enter Password: ";
        string inputPass = getPasswordMasked("");
        if (inputPass == "B" || inputPass == "b") return false;

        ifstream dataFile("data.txt");
        if (!dataFile.is_open()) {
            cout << RED << "\n  [ERROR] No accounts exist. Create one first!\n" << RESET;
            pauseScreen();
            return false;
        }

        string line;
        while (getline(dataFile, line)) {
            if (line.empty() || line.find("ACC_NO") != string::npos || line.find("---") != string::npos) continue;
            
            long long a; string p, n, fn, aad, phone, mail; float amt;
            if (!parseLineTab(line, a, p, n, fn, aad, phone, mail, amt)) continue;
            
            if (a == inputAcc && p == inputPass) {
                accNo = a; password = p; name = n; Fname = fn; 
                aadhar_no = aad; P_no = phone; email = mail; amount = amt;
                dataFile.close();
                searchAccNo = accNo;
                
                cout << GREEN << "\n  [SUCCESS] Login successful! Welcome, " << name << "!\n" << RESET;
                this_thread::sleep_for(chrono::milliseconds(1000));
                return true;
            }
        }
        dataFile.close();
        
        cout << RED << "\n  [ERROR] Invalid Account Number or Password!\n" << RESET;
        pauseScreen();
        return false;
    }

    // ==================== USER MENU ====================
    void userMenu() {
        char choice;
        while (true) {
            clearScreen();
            cout << MAGENTA << "\n\t+======================================+\n";
            cout << "\t|      ::: USER ACCOUNT MENU :::       |\n";
            cout << "\t+======================================+\n" << RESET;
            cout << CYAN << "\t  Welcome, " << name << "\n" << RESET;
            cout << YELLOW << "\t  A/C: " << accNo << " | Bal: Rs." << fixed << setprecision(2) << amount << "\n" << RESET;
            cout << "\t" << getSeparator(40) << "\n";
            cout << CYAN << "\n\t  1. Deposit Money\n";
            cout << "\t  2. Withdraw Money\n";
            cout << "\t  3. Transfer Money\n";
            cout << "\t  4. Check Account Info\n";
            cout << "\t  5. Transaction History\n" << RESET;
            cout << YELLOW << "\n\t  B. Go Back to Main Menu\n" << RESET;
            cout << RED << "\t  0. Logout\n" << RESET;
            cout << MAGENTA << "\n\t+======================================+\n" << RESET;
            cout << "\t  Enter Choice: ";

            cin >> choice;
            clearInputBuffer();

            switch (choice) {
                case '1': depositMoney(); break;
                case '2': withdrawMoney(); break;
                case '3': transferMoney(); break;
                case '4': checkInfo(); break;
                case '5': viewHistory(); break;
                case 'B': case 'b': return;
                case '0': 
                    cout << GREEN << "\n\t  [OK] Logged out successfully!\n" << RESET;
                    pauseScreen();
                    return;
                default:
                    cout << YELLOW << "\n\t  [!] Invalid choice!\n" << RESET;
                    pauseScreen();
            }
        }
    }

    // ==================== DEPOSIT ====================
    void depositMoney() {
        clearScreen();
        cout << CYAN << "\n\t+======================================+\n";
        cout << "\t|        ::: DEPOSIT MONEY :::         |\n";
        cout << "\t+======================================+\n" << RESET;
        cout << YELLOW << "\t  [B] Go Back  |  [0] Cancel\n" << RESET;
        cout << "\t" << getSeparator(40) << "\n";
        cout << "\n\t  Current Balance: Rs. " << fixed << setprecision(2) << amount << "\n\n";

        cout << "  Enter amount to deposit: Rs. ";
        string input;
        cin >> input;
        clearInputBuffer();
        
        if (input == "B" || input == "b" || input == "0") return;
        
        float depositAmt;
        try {
            depositAmt = stof(input);
        } catch (...) {
            cout << RED << "\n  [ERROR] Invalid amount!\n" << RESET;
            pauseScreen();
            return;
        }
        
        if (depositAmt <= 0) {
            cout << RED << "\n  [ERROR] Amount must be greater than 0!\n" << RESET;
            pauseScreen();
            return;
        }

        // Update balance in file
        updateBalance(searchAccNo, depositAmt, true);
        amount += depositAmt;

        // Record transaction
        long long txnId = generateTransactionID();
        string ts = currentTimestamp();

        ofstream txFile("transactions.txt", ios::app);
        if (txFile.is_open()) {
            txFile << composeTxnLine(txnId, to_string(searchAccNo), "Deposit", depositAmt, amount, ts) << "\n";
            txFile.close();
        }

        ofstream ledger("ledger.txt", ios::app);
        if (ledger.is_open()) {
            ostringstream amt_str;
            amt_str << fixed << setprecision(2) << depositAmt;
            ledger << composeLedgerLine(txnId, ts, to_string(searchAccNo), name, amt_str.str(), "0.00", "Deposit") << "\n";
            ledger << composeLedgerLine(txnId, ts, BANK_LABEL, "Bank_Reserve", "0.00", amt_str.str(), "Deposit_From_" + to_string(searchAccNo)) << "\n";
            ledger.close();
        }

        cout << GREEN << "\n\t" << getSeparator(40) << "\n";
        cout << "\t  DEPOSIT SUCCESSFUL!\n";
        cout << "\t" << getSeparator(40) << "\n";
        cout << "\t  Amount: Rs. " << fixed << setprecision(2) << depositAmt << "\n";
        cout << "\t  New Balance: Rs. " << fixed << setprecision(2) << amount << "\n";
        cout << "\t  Transaction ID: " << txnId << "\n";
        cout << "\t" << getSeparator(40) << RESET << "\n";
        pauseScreen();
    }

    // ==================== WITHDRAW ====================
    void withdrawMoney() {
        clearScreen();
        cout << CYAN << "\n\t+======================================+\n";
        cout << "\t|       ::: WITHDRAW MONEY :::         |\n";
        cout << "\t+======================================+\n" << RESET;
        cout << YELLOW << "\t  [B] Go Back  |  [0] Cancel\n" << RESET;
        cout << "\t" << getSeparator(40) << "\n";
        cout << "\n\t  Current Balance: Rs. " << fixed << setprecision(2) << amount << "\n\n";

        cout << "  Enter amount to withdraw: Rs. ";
        string input;
        cin >> input;
        clearInputBuffer();
        
        if (input == "B" || input == "b" || input == "0") return;
        
        float withdrawAmt;
        try {
            withdrawAmt = stof(input);
        } catch (...) {
            cout << RED << "\n  [ERROR] Invalid amount!\n" << RESET;
            pauseScreen();
            return;
        }
        
        if (withdrawAmt <= 0) {
            cout << RED << "\n  [ERROR] Amount must be greater than 0!\n" << RESET;
            pauseScreen();
            return;
        }
        
        if (withdrawAmt > amount) {
            cout << RED << "\n  [ERROR] Insufficient balance!\n" << RESET;
            cout << "  Available: Rs. " << fixed << setprecision(2) << amount << "\n";
            pauseScreen();
            return;
        }

        // Update balance
        updateBalance(searchAccNo, withdrawAmt, false);
        amount -= withdrawAmt;

        // Record transaction
        long long txnId = generateTransactionID();
        string ts = currentTimestamp();

        ofstream txFile("transactions.txt", ios::app);
        if (txFile.is_open()) {
            txFile << composeTxnLine(txnId, to_string(searchAccNo), "Withdrawal", withdrawAmt, amount, ts) << "\n";
            txFile.close();
        }

        ofstream ledger("ledger.txt", ios::app);
        if (ledger.is_open()) {
            ostringstream amt_str;
            amt_str << fixed << setprecision(2) << withdrawAmt;
            ledger << composeLedgerLine(txnId, ts, BANK_LABEL, "Bank_Reserve", amt_str.str(), "0.00", "Withdrawal_By_" + to_string(searchAccNo)) << "\n";
            ledger << composeLedgerLine(txnId, ts, to_string(searchAccNo), name, "0.00", amt_str.str(), "Withdrawal") << "\n";
            ledger.close();
        }

        cout << GREEN << "\n\t" << getSeparator(40) << "\n";
        cout << "\t  WITHDRAWAL SUCCESSFUL!\n";
        cout << "\t" << getSeparator(40) << "\n";
        cout << "\t  Amount: Rs. " << fixed << setprecision(2) << withdrawAmt << "\n";
        cout << "\t  New Balance: Rs. " << fixed << setprecision(2) << amount << "\n";
        cout << "\t  Transaction ID: " << txnId << "\n";
        cout << "\t" << getSeparator(40) << RESET << "\n";
        pauseScreen();
    }

    // ==================== TRANSFER ====================
    void transferMoney() {
        clearScreen();
        cout << CYAN << "\n\t+======================================+\n";
        cout << "\t|       ::: TRANSFER MONEY :::         |\n";
        cout << "\t+======================================+\n" << RESET;
        cout << YELLOW << "\t  [B] Go Back  |  [0] Cancel\n" << RESET;
        cout << "\t" << getSeparator(40) << "\n";
        cout << "\n\t  Your Balance: Rs. " << fixed << setprecision(2) << amount << "\n\n";

        cout << "  Enter destination Account Number: ";
        string destInput;
        cin >> destInput;
        clearInputBuffer();
        
        if (destInput == "B" || destInput == "b" || destInput == "0") return;
        
        long long destAcc;
        try {
            destAcc = stoll(destInput);
        } catch (...) {
            cout << RED << "\n  [ERROR] Invalid account number!\n" << RESET;
            pauseScreen();
            return;
        }
        
        if (destAcc == searchAccNo) {
            cout << RED << "\n  [ERROR] Cannot transfer to same account!\n" << RESET;
            pauseScreen();
            return;
        }

        // Check if destination exists
        string destName = "";
        ifstream checkFile("data.txt");
        if (checkFile.is_open()) {
            string line;
            while (getline(checkFile, line)) {
                if (line.empty() || line.find("ACC_NO") != string::npos || line.find("---") != string::npos) continue;
                long long a; string p, n, fn, aad, phone, mail; float amt;
                if (parseLineTab(line, a, p, n, fn, aad, phone, mail, amt)) {
                    if (a == destAcc) {
                        destName = n;
                        break;
                    }
                }
            }
            checkFile.close();
        }
        
        if (destName.empty()) {
            cout << RED << "\n  [ERROR] Destination account not found!\n" << RESET;
            pauseScreen();
            return;
        }
        
        cout << GREEN << "  Recipient: " << destName << RESET << "\n\n";

        cout << "  Enter amount to transfer: Rs. ";
        string amtInput;
        cin >> amtInput;
        clearInputBuffer();
        
        if (amtInput == "B" || amtInput == "b" || amtInput == "0") return;
        
        float transferAmt;
        try {
            transferAmt = stof(amtInput);
        } catch (...) {
            cout << RED << "\n  [ERROR] Invalid amount!\n" << RESET;
            pauseScreen();
            return;
        }
        
        if (transferAmt <= 0) {
            cout << RED << "\n  [ERROR] Amount must be greater than 0!\n" << RESET;
            pauseScreen();
            return;
        }
        
        if (transferAmt > amount) {
            cout << RED << "\n  [ERROR] Insufficient balance!\n" << RESET;
            pauseScreen();
            return;
        }

        // Confirm transfer
        cout << YELLOW << "\n  Confirm transfer of Rs." << fixed << setprecision(2) << transferAmt;
        cout << " to " << destName << "? (Y/N): " << RESET;
        char confirm;
        cin >> confirm;
        clearInputBuffer();
        
        if (toupper(confirm) != 'Y') {
            cout << YELLOW << "\n  [CANCELLED] Transfer cancelled.\n" << RESET;
            pauseScreen();
            return;
        }

        // Perform transfer
        updateBalance(searchAccNo, transferAmt, false);
        updateBalance(destAcc, transferAmt, true);
        amount -= transferAmt;

        // Record transaction
        long long txnId = generateTransactionID();
        string ts = currentTimestamp();

        ofstream txFile("transactions.txt", ios::app);
        if (txFile.is_open()) {
            string accInfo = to_string(searchAccNo) + "->" + to_string(destAcc);
            txFile << composeTxnLine(txnId, accInfo, "Transfer", transferAmt, amount, ts) << "\n";
            txFile.close();
        }

        ofstream ledger("ledger.txt", ios::app);
        if (ledger.is_open()) {
            ostringstream amt_str;
            amt_str << fixed << setprecision(2) << transferAmt;
            ledger << composeLedgerLine(txnId, ts, to_string(searchAccNo), name, "0.00", amt_str.str(), "Transfer_to_" + to_string(destAcc)) << "\n";
            ledger << composeLedgerLine(txnId, ts, to_string(destAcc), destName, amt_str.str(), "0.00", "Transfer_from_" + to_string(searchAccNo)) << "\n";
            ledger.close();
        }

        cout << GREEN << "\n\t" << getSeparator(40) << "\n";
        cout << "\t  TRANSFER SUCCESSFUL!\n";
        cout << "\t" << getSeparator(40) << "\n";
        cout << "\t  To: " << destName << " (" << destAcc << ")\n";
        cout << "\t  Amount: Rs. " << fixed << setprecision(2) << transferAmt << "\n";
        cout << "\t  Your New Balance: Rs. " << fixed << setprecision(2) << amount << "\n";
        cout << "\t  Transaction ID: " << txnId << "\n";
        cout << "\t" << getSeparator(40) << RESET << "\n";
        pauseScreen();
    }

    // ==================== UPDATE BALANCE ====================
    void updateBalance(long long targetAcc, float changeAmt, bool isCredit) {
        ifstream dataFile("data.txt");
        ofstream tempFile("temp.txt", ios::trunc);
        
        if (!dataFile.is_open() || !tempFile.is_open()) return;
        
        // Write header
        tempFile << getDataHeader() << "\n";
        tempFile << getSeparator() << "\n";

        string line;
        while (getline(dataFile, line)) {
            if (line.empty() || line.find("ACC_NO") != string::npos || line.find("---") != string::npos) continue;
            
            long long a; string p, n, fn, aad, phone, mail; float amt;
            if (!parseLineTab(line, a, p, n, fn, aad, phone, mail, amt)) continue;
            
            if (a == targetAcc) {
                if (isCredit) amt += changeAmt;
                else amt -= changeAmt;
            }
            tempFile << composeDataLine(a, p, n, fn, aad, phone, mail, amt) << "\n";
        }
        
        dataFile.close();
        tempFile.close();
        
        remove("data.txt");
        rename("temp.txt", "data.txt");
    }

    // ==================== CHECK INFO ====================
    void checkInfo() {
        clearScreen();
        cout << MAGENTA << "\n\t+======================================+\n";
        cout << "\t|      ::: ACCOUNT DETAILS :::         |\n";
        cout << "\t+======================================+\n" << RESET;
        
        // Refresh data from file
        ifstream dataFile("data.txt");
        if (dataFile.is_open()) {
            string line;
            while (getline(dataFile, line)) {
                if (line.empty() || line.find("ACC_NO") != string::npos || line.find("---") != string::npos) continue;
                long long a; string p, n, fn, aad, phone, mail; float amt;
                if (parseLineTab(line, a, p, n, fn, aad, phone, mail, amt)) {
                    if (a == searchAccNo) {
                        amount = amt;
                        break;
                    }
                }
            }
            dataFile.close();
        }
        
        cout << CYAN << "\n\t  Account Number : " << YELLOW << accNo << RESET << "\n";
        cout << CYAN << "\t  Name           : " << WHITE << name << RESET << "\n";
        cout << CYAN << "\t  Father's Name  : " << WHITE << Fname << RESET << "\n";
        cout << CYAN << "\t  AADHAAR        : " << WHITE << aadhar_no << RESET << "\n";
        cout << CYAN << "\t  Phone          : " << WHITE << P_no << RESET << "\n";
        cout << CYAN << "\t  Email          : " << WHITE << email << RESET << "\n";
        cout << CYAN << "\t  Balance        : " << GREEN << "Rs. " << fixed << setprecision(2) << amount << RESET << "\n";
        cout << "\n\t" << getSeparator(40) << "\n";
        
        cout << YELLOW << "\n\t  [B] Go Back\n" << RESET;
        pauseScreen();
    }

    // ==================== VIEW HISTORY ====================
    void viewHistory() {
        clearScreen();
        cout << MAGENTA << "\n\t+======================================+\n";
        cout << "\t|    ::: TRANSACTION HISTORY :::       |\n";
        cout << "\t+======================================+\n" << RESET;
        cout << YELLOW << "\t  Account: " << searchAccNo << "\n" << RESET;
        cout << "\t" << getSeparator(40) << "\n\n";

        // Show transactions
        cout << CYAN << "  === Recent Transactions ===\n" << RESET;
        cout << "  " << getSeparator(100) << "\n";
        cout << CYAN << "  " << left << setw(COL_TXN) << "TXN_ID" 
             << setw(COL_NAME) << "ACCOUNTS" 
             << setw(COL_TYPE) << "TYPE" 
             << setw(COL_AMT) << "AMOUNT" 
             << setw(COL_AMT) << "BALANCE" 
             << "TIMESTAMP\n" << RESET;
        cout << "  " << getSeparator(100) << "\n";

        ifstream txFile("transactions.txt");
        bool found = false;
        if (txFile.is_open()) {
            string line;
            while (getline(txFile, line)) {
                if (line.empty() || line.find("TXN_ID") != string::npos || line.find("---") != string::npos) continue;
                if (line.find(to_string(searchAccNo)) != string::npos) {
                    found = true;
                    cout << "  " << line << "\n";
                }
            }
            txFile.close();
        }
        if (!found) cout << YELLOW << "  No transactions found.\n" << RESET;

        // Show ledger entries
        cout << CYAN << "\n  === Ledger Entries ===\n" << RESET;
        cout << "  " << getSeparator(100) << "\n";
        cout << CYAN << "  " << left << setw(COL_TXN) << "TXN_ID" 
             << setw(COL_TIME) << "TIMESTAMP" 
             << setw(COL_ACC) << "ACC_NO" 
             << setw(COL_NAME) << "NAME" 
             << setw(COL_AMT) << "DEBIT" 
             << setw(COL_AMT) << "CREDIT" 
             << "NARRATION\n" << RESET;
        cout << "  " << getSeparator(100) << "\n";

        ifstream ledger("ledger.txt");
        bool foundLedger = false;
        if (ledger.is_open()) {
            string line;
            while (getline(ledger, line)) {
                if (line.empty() || line.find("TXN_ID") != string::npos || line.find("---") != string::npos) continue;
                if (line.find(to_string(searchAccNo)) != string::npos) {
                    foundLedger = true;
                    cout << "  " << line << "\n";
                }
            }
            ledger.close();
        }
        if (!foundLedger) cout << YELLOW << "  No ledger entries found.\n" << RESET;

        cout << "\n" << YELLOW << "  [B] Go Back\n" << RESET;
        pauseScreen();
    }

    // ==================== MANAGER LOGIN ====================
    bool managerLogin() {
        clearScreen();
        cout << MAGENTA << "\n\t+======================================+\n";
        cout << "\t|      ::: MANAGER LOGIN :::           |\n";
        cout << "\t+======================================+\n" << RESET;
        cout << YELLOW << "\t  [B] Go Back\n" << RESET;
        cout << "\t" << getSeparator(40) << "\n\n";

        cout << "  Enter Username: ";
        string username;
        cin >> username;
        clearInputBuffer();
        
        if (username == "B" || username == "b") return false;

        cout << "  Enter Password: ";
        string pass = getPasswordMasked("");
        if (pass == "B" || pass == "b") return false;

        string storedUser = "admin", storedPass = "admin123";
        ifstream mgr("manager.txt");
        if (mgr.is_open()) {
            mgr >> storedUser >> storedPass;
            mgr.close();
        }

        if (username == storedUser && pass == storedPass) {
            cout << GREEN << "\n  [SUCCESS] Manager login successful!\n" << RESET;
            this_thread::sleep_for(chrono::milliseconds(1000));
            return true;
        }

        cout << RED << "\n  [ERROR] Invalid credentials!\n" << RESET;
        pauseScreen();
        return false;
    }

    // ==================== MANAGER MENU ====================
    void managerMenu() {
        char choice;
        while (true) {
            clearScreen();
            cout << MAGENTA << "\n\t+======================================+\n";
            cout << "\t|      ::: MANAGER DASHBOARD :::       |\n";
            cout << "\t+======================================+\n" << RESET;
            cout << CYAN << "\n\t  1. View All Accounts\n";
            cout << "\t  2. Search Account\n";
            cout << "\t  3. Delete Account\n";
            cout << "\t  4. Update Contact Details\n";
            cout << "\t  5. View User History\n";
            cout << "\t  6. View All Files\n";
            cout << "\t  7. Repair File Headers\n" << RESET;
            cout << YELLOW << "\n\t  B. Go Back to Main Menu\n" << RESET;
            cout << RED << "\t  0. Logout\n" << RESET;
            cout << MAGENTA << "\n\t+======================================+\n" << RESET;
            cout << "\t  Enter Choice: ";

            cin >> choice;
            clearInputBuffer();

            switch (choice) {
                case '1': viewAllAccounts(); break;
                case '2': searchAccount(); break;
                case '3': deleteAccount(); break;
                case '4': updateContact(); break;
                case '5': viewUserHistory(); break;
                case '6': viewAllFiles(); break;
                case '7': repairHeaders(); break;
                case 'B': case 'b': return;
                case '0':
                    cout << GREEN << "\n\t  [OK] Manager logged out!\n" << RESET;
                    pauseScreen();
                    return;
                default:
                    cout << YELLOW << "\n\t  [!] Invalid choice!\n" << RESET;
                    pauseScreen();
            }
        }
    }

    // ==================== VIEW ALL ACCOUNTS ====================
    void viewAllAccounts() {
        clearScreen();
        cout << MAGENTA << "\n\t+======================================+\n";
        cout << "\t|      ::: ALL USER ACCOUNTS :::       |\n";
        cout << "\t+======================================+\n" << RESET;
        cout << YELLOW << "\t  [B] Go Back\n" << RESET;
        cout << "\n" << getSeparator() << "\n";
        cout << CYAN << left << setw(COL_ACC) << "ACC_NO" 
             << setw(COL_NAME) << "NAME" 
             << setw(COL_PHONE) << "PHONE" 
             << setw(COL_EMAIL) << "EMAIL" 
             << "BALANCE\n" << RESET;
        cout << getSeparator() << "\n";

        ifstream dataFile("data.txt");
        int count = 0;
        if (dataFile.is_open()) {
            string line;
            while (getline(dataFile, line)) {
                if (line.empty() || line.find("ACC_NO") != string::npos || line.find("---") != string::npos) continue;
                long long a; string p, n, fn, aad, phone, mail; float amt;
                if (parseLineTab(line, a, p, n, fn, aad, phone, mail, amt)) {
                    count++;
                    cout << left << setw(COL_ACC) << a 
                         << setw(COL_NAME) << n 
                         << setw(COL_PHONE) << phone 
                         << setw(COL_EMAIL) << mail 
                         << GREEN << "Rs." << fixed << setprecision(2) << amt << RESET << "\n";
                }
            }
            dataFile.close();
        }
        cout << getSeparator() << "\n";
        cout << YELLOW << "Total Accounts: " << count << RESET << "\n";
        pauseScreen();
    }

    // ==================== SEARCH ACCOUNT ====================
    void searchAccount() {
        clearScreen();
        cout << CYAN << "\n\t+======================================+\n";
        cout << "\t|       ::: SEARCH ACCOUNT :::         |\n";
        cout << "\t+======================================+\n" << RESET;
        cout << YELLOW << "\t  [B] Go Back\n" << RESET;
        cout << "\t" << getSeparator(40) << "\n\n";

        cout << "  Enter Account Number: ";
        string input;
        cin >> input;
        clearInputBuffer();
        
        if (input == "B" || input == "b") return;
        
        long long searchAcc;
        try {
            searchAcc = stoll(input);
        } catch (...) {
            cout << RED << "\n  [ERROR] Invalid account number!\n" << RESET;
            pauseScreen();
            return;
        }

        ifstream dataFile("data.txt");
        bool found = false;
        if (dataFile.is_open()) {
            string line;
            while (getline(dataFile, line)) {
                if (line.empty() || line.find("ACC_NO") != string::npos || line.find("---") != string::npos) continue;
                long long a; string p, n, fn, aad, phone, mail; float amt;
                if (parseLineTab(line, a, p, n, fn, aad, phone, mail, amt)) {
                    if (a == searchAcc) {
                        found = true;
                        cout << GREEN << "\n\t  Account Found!\n" << RESET;
                        cout << "\t" << getSeparator(40) << "\n";
                        cout << CYAN << "\t  Account No  : " << WHITE << a << RESET << "\n";
                        cout << CYAN << "\t  Name        : " << WHITE << n << RESET << "\n";
                        cout << CYAN << "\t  Father Name : " << WHITE << fn << RESET << "\n";
                        cout << CYAN << "\t  AADHAAR     : " << WHITE << aad << RESET << "\n";
                        cout << CYAN << "\t  Phone       : " << WHITE << phone << RESET << "\n";
                        cout << CYAN << "\t  Email       : " << WHITE << mail << RESET << "\n";
                        cout << CYAN << "\t  Balance     : " << GREEN << "Rs." << fixed << setprecision(2) << amt << RESET << "\n";
                        cout << "\t" << getSeparator(40) << "\n";
                        break;
                    }
                }
            }
            dataFile.close();
        }
        
        if (!found) cout << RED << "\n  [ERROR] Account not found!\n" << RESET;
        pauseScreen();
    }

    // ==================== DELETE ACCOUNT ====================
    void deleteAccount() {
        clearScreen();
        cout << RED << "\n\t+======================================+\n";
        cout << "\t|       ::: DELETE ACCOUNT :::         |\n";
        cout << "\t+======================================+\n" << RESET;
        cout << YELLOW << "\t  [B] Go Back\n" << RESET;
        cout << "\t" << getSeparator(40) << "\n\n";

        cout << "  Enter Account Number to delete: ";
        string input;
        cin >> input;
        clearInputBuffer();
        
        if (input == "B" || input == "b") return;
        
        long long delAcc;
        try {
            delAcc = stoll(input);
        } catch (...) {
            cout << RED << "\n  [ERROR] Invalid account number!\n" << RESET;
            pauseScreen();
            return;
        }

        cout << YELLOW << "\n  Are you sure you want to delete " << delAcc << "? (Y/N): " << RESET;
        char confirm;
        cin >> confirm;
        clearInputBuffer();
        
        if (toupper(confirm) != 'Y') {
            cout << YELLOW << "\n  [CANCELLED] Deletion cancelled.\n" << RESET;
            pauseScreen();
            return;
        }

        ifstream dataFile("data.txt");
        ofstream tempFile("temp.txt", ios::trunc);
        
        if (!dataFile.is_open() || !tempFile.is_open()) {
            cout << RED << "\n  [ERROR] File error!\n" << RESET;
            pauseScreen();
            return;
        }

        tempFile << getDataHeader() << "\n";
        tempFile << getSeparator() << "\n";

        bool found = false;
        string line;
        while (getline(dataFile, line)) {
            if (line.empty() || line.find("ACC_NO") != string::npos || line.find("---") != string::npos) continue;
            long long a; string p, n, fn, aad, phone, mail; float amt;
            if (!parseLineTab(line, a, p, n, fn, aad, phone, mail, amt)) continue;
            if (a == delAcc) {
                found = true;
                continue;
            }
            tempFile << composeDataLine(a, p, n, fn, aad, phone, mail, amt) << "\n";
        }
        
        dataFile.close();
        tempFile.close();
        
        remove("data.txt");
        rename("temp.txt", "data.txt");

        if (found) {
            cout << GREEN << "\n  [SUCCESS] Account " << delAcc << " deleted!\n" << RESET;
        } else {
            cout << RED << "\n  [ERROR] Account not found!\n" << RESET;
        }
        pauseScreen();
    }

    // ==================== UPDATE CONTACT ====================
    void updateContact() {
        clearScreen();
        cout << CYAN << "\n\t+======================================+\n";
        cout << "\t|    ::: UPDATE CONTACT DETAILS :::    |\n";
        cout << "\t+======================================+\n" << RESET;
        cout << YELLOW << "\t  [B] Go Back\n" << RESET;
        cout << "\t" << getSeparator(40) << "\n\n";

        cout << "  Enter Account Number: ";
        string input;
        cin >> input;
        clearInputBuffer();
        
        if (input == "B" || input == "b") return;
        
        long long updAcc;
        try {
            updAcc = stoll(input);
        } catch (...) {
            cout << RED << "\n  [ERROR] Invalid account number!\n" << RESET;
            pauseScreen();
            return;
        }

        ifstream dataFile("data.txt");
        ofstream tempFile("temp.txt", ios::trunc);
        
        if (!dataFile.is_open() || !tempFile.is_open()) {
            cout << RED << "\n  [ERROR] File error!\n" << RESET;
            pauseScreen();
            return;
        }

        tempFile << getDataHeader() << "\n";
        tempFile << getSeparator() << "\n";

        bool found = false;
        string line;
        while (getline(dataFile, line)) {
            if (line.empty() || line.find("ACC_NO") != string::npos || line.find("---") != string::npos) continue;
            long long a; string p, n, fn, aad, phone, mail; float amt;
            if (!parseLineTab(line, a, p, n, fn, aad, phone, mail, amt)) continue;
            
            if (a == updAcc) {
                found = true;
                cout << "\n  Current Phone: " << phone << "\n";
                cout << "  Current Email: " << mail << "\n\n";
                
                cout << "  New Phone (Enter to skip): ";
                string newPhone;
                getline(cin, newPhone);
                if (!newPhone.empty() && newPhone != "B" && newPhone != "b") phone = newPhone;
                
                cout << "  New Email (Enter to skip): ";
                string newEmail;
                getline(cin, newEmail);
                if (!newEmail.empty() && newEmail != "B" && newEmail != "b") mail = newEmail;
                
                cout << GREEN << "\n  [SUCCESS] Details updated!\n" << RESET;
            }
            tempFile << composeDataLine(a, p, n, fn, aad, phone, mail, amt) << "\n";
        }
        
        dataFile.close();
        tempFile.close();
        
        remove("data.txt");
        rename("temp.txt", "data.txt");

        if (!found) cout << RED << "\n  [ERROR] Account not found!\n" << RESET;
        pauseScreen();
    }

    // ==================== VIEW USER HISTORY ====================
    void viewUserHistory() {
        clearScreen();
        cout << CYAN << "\n\t+======================================+\n";
        cout << "\t|    ::: VIEW USER HISTORY :::         |\n";
        cout << "\t+======================================+\n" << RESET;
        cout << YELLOW << "\t  [B] Go Back\n" << RESET;
        cout << "\t" << getSeparator(40) << "\n\n";

        cout << "  Enter Account Number: ";
        string input;
        cin >> input;
        clearInputBuffer();
        
        if (input == "B" || input == "b") return;
        
        long long histAcc;
        try {
            histAcc = stoll(input);
        } catch (...) {
            cout << RED << "\n  [ERROR] Invalid account number!\n" << RESET;
            pauseScreen();
            return;
        }

        searchAccNo = histAcc;
        viewHistory();
    }

    // ==================== VIEW ALL FILES ====================
    void viewAllFiles() {
        clearScreen();
        cout << MAGENTA << "\n\t+======================================+\n";
        cout << "\t|       ::: VIEW ALL FILES :::         |\n";
        cout << "\t+======================================+\n" << RESET;
        cout << CYAN << "\n\t  1. data.txt\n";
        cout << "\t  2. ledger.txt\n";
        cout << "\t  3. transactions.txt\n";
        cout << "\t  4. All Files\n" << RESET;
        cout << YELLOW << "\n\t  B. Go Back\n" << RESET;
        cout << "\n\t  Enter Choice: ";

        char choice;
        cin >> choice;
        clearInputBuffer();
        
        if (choice == 'B' || choice == 'b') return;
        
        clearScreen();

        auto displayFile = [](const string& filename) {
            cout << MAGENTA << "\n  === " << filename << " ===\n" << RESET;
            cout << getSeparator() << "\n";
            ifstream file(filename);
            if (file.is_open()) {
                string line;
                while (getline(file, line)) {
                    cout << line << "\n";
                }
                file.close();
            } else {
                cout << RED << "  File not found!\n" << RESET;
            }
            cout << getSeparator() << "\n";
        };

        if (choice == '1' || choice == '4') displayFile("data.txt");
        if (choice == '2' || choice == '4') displayFile("ledger.txt");
        if (choice == '3' || choice == '4') displayFile("transactions.txt");

        pauseScreen();
    }

    // ==================== REPAIR HEADERS ====================
    void repairHeaders() {
        clearScreen();
        cout << CYAN << "\n\t+======================================+\n";
        cout << "\t|     ::: REPAIR FILE HEADERS :::      |\n";
        cout << "\t+======================================+\n" << RESET;
        cout << YELLOW << "\n  This will check and repair all file headers.\n" << RESET;
        cout << "  Continue? (Y/N): ";
        
        char confirm;
        cin >> confirm;
        clearInputBuffer();
        
        if (toupper(confirm) != 'Y') {
            cout << YELLOW << "\n  [CANCELLED]\n" << RESET;
            pauseScreen();
            return;
        }

        cout << "\n";
        initializeAllFiles();
        cout << GREEN << "\n  [SUCCESS] All headers repaired!\n" << RESET;
        pauseScreen();
    }
};

// ==================== MAIN FUNCTION ====================
int main() {
    enableColors();
    srand((unsigned)time(nullptr));

    clearScreen();
    cout << CYAN << "\n\t+========================================+\n";
    cout << "\t|   Initializing Banking System...       |\n";
    cout << "\t+========================================+\n" << RESET;
    
    initializeAllFiles();
    
    cout << GREEN << "\t+========================================+\n";
    cout << "\t|           System Ready!                |\n";
    cout << "\t+========================================+\n" << RESET;
    
    this_thread::sleep_for(chrono::milliseconds(1500));

    BankAccount bank;
    char choice;

    while (true) {
        clearScreen();
        slowPrint(GREEN "\n\t+======================================+\n" RESET, 2);
        slowPrint(GREEN "\t|   BANKING MANAGEMENT SYSTEM          |\n" RESET, 2);
        slowPrint(GREEN "\t+======================================+\n" RESET, 2);
        cout << CYAN << "\n\t  1. User Login\n";
        cout << "\t  2. Create New Account\n";
        cout << "\t  3. Manager Login\n" << RESET;
        cout << RED << "\n\t  0. Exit\n" << RESET;
        cout << GREEN << "\n\t+======================================+\n" << RESET;
        cout << "\t  Enter Choice: ";

        cin >> choice;
        clearInputBuffer();

        switch (choice) {
            case '1':
                if (bank.login()) {
                    bank.userMenu();
                }
                break;

            case '2': {
                int result = bank.createAccount();
                if (result == 1) {
                    pauseScreen();
                }
                break;
            }

            case '3':
                if (bank.managerLogin()) {
                    bank.managerMenu();
                }
                break;

            case '0':
                clearScreen();
                cout << GREEN << "\n\t+=============================================+\n";
                cout << "\t|   Thank you for using Banking System!      |\n";
                cout << "\t|              Have a nice day!              |\n";
                cout << "\t+=============================================+\n" << RESET;
                return 0;

            default:
                cout << YELLOW << "\n\t  [!] Invalid choice!\n" << RESET;
                pauseScreen();
        }
    }

    return 0;
}