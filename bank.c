/*
 * ============================================================
 *  BANK MANAGEMENT SYSTEM IN C
 *  C Projects Series — Project #4 (Intermediate-Advanced)
 *
 *  Concepts: authentication, PIN lockout, nested menus,
 *            fseek/ftell for targeted record updates,
 *            append-mode transaction logging with timestamps,
 *            account transfers, mini-statement, admin panel
 * ============================================================
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

/* ──────────────────────────────────────────
   CONSTANTS
────────────────────────────────────────── */
#define MAX_ACCOUNTS     100
#define PIN_LEN          5       /* 4 digits + null terminator */
#define MAX_ATTEMPTS     3       /* lockout after 3 wrong PINs */
#define ACCOUNTS_FILE    "accounts.bin"
#define TRANS_FILE       "transactions.txt"

#define LINE   "------------------------------------------------------------\n"
#define SLINE  "--------------------------------------------\n"

/* ──────────────────────────────────────────
   STRUCT — one bank account record
────────────────────────────────────────── */
typedef struct {
    int   accNo;
    char  name[50];
    char  pin[PIN_LEN];
    float balance;
    int   is_locked;    /* 1 = locked after too many failed PINs */
} Account;

/* ──────────────────────────────────────────
   GLOBALS
────────────────────────────────────────── */
Account accounts[MAX_ACCOUNTS];
int     accountCount = 0;

/* ──────────────────────────────────────────
   UTILITY — clear screen
────────────────────────────────────────── */
void clear_screen() {
#ifdef _WIN32
    system("cls");
#else
    system("clear");
#endif
}

/* ──────────────────────────────────────────
   UTILITY — flush input buffer
────────────────────────────────────────── */
void flush_input() {
    int c;
    while ((c = getchar()) != '\n' && c != EOF);
}

/* ──────────────────────────────────────────
   UTILITY — section header
────────────────────────────────────────── */
void print_header(const char *title) {
    printf("\n");
    printf(LINE);
    printf("  %s\n", title);
    printf(LINE);
}

/* ──────────────────────────────────────────
   UTILITY — current timestamp string
────────────────────────────────────────── */
void get_timestamp(char *buf, int size) {
    time_t now = time(NULL);
    struct tm *t = localtime(&now);
    strftime(buf, size, "%Y-%m-%d %H:%M:%S", t);
}

/* ──────────────────────────────────────────
   UTILITY — generate next account number
   Simple: starts at 1001, increments
────────────────────────────────────────── */
int next_account_number() {
    int max = 1000;
    for (int i = 0; i < accountCount; i++) {
        if (accounts[i].accNo > max)
            max = accounts[i].accNo;
    }
    return max + 1;
}

/* ──────────────────────────────────────────
   VALIDATION — PIN must be exactly 4 digits
────────────────────────────────────────── */
int valid_pin(const char *pin) {
    if (strlen(pin) != 4) return 0;
    for (int i = 0; i < 4; i++) {
        if (pin[i] < '0' || pin[i] > '9') return 0;
    }
    return 1;
}

/* ──────────────────────────────────────────
   SEARCH — find account index by accNo
   Returns index or -1
────────────────────────────────────────── */
int find_account(int accNo) {
    for (int i = 0; i < accountCount; i++) {
        if (accounts[i].accNo == accNo) return i;
    }
    return -1;
}

/* ──────────────────────────────────────────
   FILE I/O — SAVE all accounts (binary)
────────────────────────────────────────── */
void save_accounts() {
    FILE *fp = fopen(ACCOUNTS_FILE, "wb");
    if (!fp) {
        printf("  [!] Could not save accounts.\n");
        return;
    }
    fwrite(accounts, sizeof(Account), accountCount, fp);
    fclose(fp);
}

/* ──────────────────────────────────────────
   FILE I/O — UPDATE one account in-place
   Uses fseek to jump to exact record position.
   Avoids rewriting the whole file.
────────────────────────────────────────── */
void update_account_record(int index) {
    FILE *fp = fopen(ACCOUNTS_FILE, "r+b");
    if (!fp) {
        save_accounts();   /* fallback: full rewrite */
        return;
    }
    /*
     * fseek(file, offset, SEEK_SET)
     * offset = index * sizeof(Account)
     * Moves the file cursor to the exact byte position
     * of the record we want to overwrite.
     */
    fseek(fp, (long)index * sizeof(Account), SEEK_SET);
    fwrite(&accounts[index], sizeof(Account), 1, fp);
    fclose(fp);
}

/* ──────────────────────────────────────────
   FILE I/O — LOAD all accounts (binary)
────────────────────────────────────────── */
void load_accounts() {
    FILE *fp = fopen(ACCOUNTS_FILE, "rb");
    if (!fp) return;
    accountCount = (int)fread(accounts, sizeof(Account), MAX_ACCOUNTS, fp);
    fclose(fp);
}

/* ──────────────────────────────────────────
   TRANSACTION LOG — append one entry
   File stays open only long enough to write,
   then closes — safe append pattern.
────────────────────────────────────────── */
void log_transaction(int accNo, const char *type,
                     float amount, float balance_after) {
    FILE *fp = fopen(TRANS_FILE, "a");
    if (!fp) return;

    char ts[25];
    get_timestamp(ts, sizeof(ts));

    fprintf(fp,
            "[%s]  AccNo: %04d  |  %-10s  |  Amount: %10.2f  |  Balance: %10.2f\n",
            ts, accNo, type, amount, balance_after);

    fclose(fp);
}

/* ──────────────────────────────────────────
   MINI STATEMENT — print last N lines
   from transactions.txt for this account
────────────────────────────────────────── */
#define STMT_LINES 10

void mini_statement(int accNo) {
    print_header("MINI STATEMENT (Last 10 Transactions)");

    FILE *fp = fopen(TRANS_FILE, "r");
    if (!fp) {
        printf("  No transaction history found.\n");
        return;
    }

    /* Collect matching lines into a circular buffer */
    char buf[256];
    char matches[STMT_LINES][256];
    int  count = 0;

    char needle[12];
    sprintf(needle, "AccNo: %04d", accNo);

    while (fgets(buf, sizeof(buf), fp)) {
        if (strstr(buf, needle)) {
            strncpy(matches[count % STMT_LINES], buf, 255);
            count++;
        }
    }
    fclose(fp);

    if (count == 0) {
        printf("  No transactions recorded for this account.\n");
        return;
    }

    int display = (count < STMT_LINES) ? count : STMT_LINES;
    int start   = count % STMT_LINES;

    printf("  %-25s  %-12s  %-12s  %s\n",
           "Timestamp", "Type", "Amount", "Balance After");
    printf(LINE);

    for (int i = 0; i < display; i++) {
        int idx = (start + i) % STMT_LINES;
        /* strip the newline before printing */
        matches[idx][strcspn(matches[idx], "\n")] = '\0';
        printf("  %s\n", matches[idx]);
    }
    printf(LINE);
}

/* ──────────────────────────────────────────
   CRUD — CREATE account
────────────────────────────────────────── */
void create_account() {
    print_header("CREATE NEW ACCOUNT");

    if (accountCount >= MAX_ACCOUNTS) {
        printf("  [!] Maximum accounts reached.\n");
        return;
    }

    Account a;
    a.is_locked = 0;
    a.accNo     = next_account_number();
    a.balance   = 0.0f;

    printf("  Full name    : ");
    scanf(" %49[^\n]", a.name);

    /* PIN setup with confirmation */
    char confirm[PIN_LEN + 2];
    do {
        do {
            printf("  Set 4-digit PIN : ");
            scanf("%6s", a.pin);
            flush_input();
            if (!valid_pin(a.pin))
                printf("  [!] PIN must be exactly 4 digits (0-9).\n");
        } while (!valid_pin(a.pin));

        printf("  Confirm PIN  : ");
        scanf("%6s", confirm);
        flush_input();

        if (strcmp(a.pin, confirm) != 0)
            printf("  [!] PINs do not match. Try again.\n");

    } while (strcmp(a.pin, confirm) != 0);

    /* Optional opening deposit */
    float opening = 0;
    printf("  Opening deposit (0 to skip): ");
    scanf("%f", &opening);
    flush_input();
    if (opening > 0) {
        a.balance = opening;
        log_transaction(a.accNo, "Opening", opening, a.balance);
    }

    accounts[accountCount++] = a;
    save_accounts();

    printf("\n  [OK] Account created successfully!\n");
    printf(SLINE);
    printf("  Account No : %04d\n", a.accNo);
    printf("  Name       : %s\n",   a.name);
    printf("  Balance    : NGN %.2f\n", a.balance);
    printf(SLINE);
    printf("  Keep your account number and PIN safe.\n");
}

/* ──────────────────────────────────────────
   AUTH — login with lockout after 3 attempts
   Returns account index on success, -1 on fail
────────────────────────────────────────── */
int login() {
    print_header("ACCOUNT LOGIN");

    int accNo;
    printf("  Account number : ");
    if (scanf("%d", &accNo) != 1) {
        flush_input();
        printf("  [!] Invalid account number.\n");
        return -1;
    }
    flush_input();

    int idx = find_account(accNo);
    if (idx == -1) {
        printf("  [!] Account not found.\n");
        return -1;
    }

    if (accounts[idx].is_locked) {
        printf("  [!] This account is LOCKED after too many failed attempts.\n");
        printf("      Contact an administrator to unlock it.\n");
        return -1;
    }

    /* PIN attempt loop — max MAX_ATTEMPTS tries */
    int attempts = 0;
    char pin[PIN_LEN + 2];

    while (attempts < MAX_ATTEMPTS) {
        printf("  PIN (%d attempt(s) left): ", MAX_ATTEMPTS - attempts);
        scanf("%6s", pin);
        flush_input();

        if (strcmp(accounts[idx].pin, pin) == 0) {
            printf("\n  [OK] Login successful. Welcome, %s!\n",
                   accounts[idx].name);
            return idx;
        }

        attempts++;
        if (attempts < MAX_ATTEMPTS)
            printf("  [!] Incorrect PIN.\n");
    }

    /* Lock the account after exhausting attempts */
    accounts[idx].is_locked = 1;
    update_account_record(idx);
    printf("\n  [!] Too many failed attempts. Account LOCKED.\n");
    return -1;
}

/* ──────────────────────────────────────────
   TRANSACTION — deposit
────────────────────────────────────────── */
void deposit(int idx) {
    print_header("DEPOSIT");

    float amount;
    printf("  Enter deposit amount: NGN ");
    if (scanf("%f", &amount) != 1 || amount <= 0) {
        flush_input();
        printf("  [!] Invalid amount.\n");
        return;
    }
    flush_input();

    accounts[idx].balance += amount;
    update_account_record(idx);
    log_transaction(accounts[idx].accNo, "Deposit",
                    amount, accounts[idx].balance);

    printf("  [OK] NGN %.2f deposited.\n", amount);
    printf("  New balance: NGN %.2f\n", accounts[idx].balance);
}

/* ──────────────────────────────────────────
   TRANSACTION — withdraw
────────────────────────────────────────── */
void withdraw(int idx) {
    print_header("WITHDRAWAL");

    float amount;
    printf("  Enter withdrawal amount: NGN ");
    if (scanf("%f", &amount) != 1 || amount <= 0) {
        flush_input();
        printf("  [!] Invalid amount.\n");
        return;
    }
    flush_input();

    if (amount > accounts[idx].balance) {
        printf("  [!] Insufficient funds.\n");
        printf("      Available: NGN %.2f\n", accounts[idx].balance);
        return;
    }

    accounts[idx].balance -= amount;
    update_account_record(idx);
    log_transaction(accounts[idx].accNo, "Withdraw",
                    amount, accounts[idx].balance);

    printf("  [OK] NGN %.2f withdrawn.\n", amount);
    printf("  Remaining balance: NGN %.2f\n", accounts[idx].balance);
}

/* ──────────────────────────────────────────
   TRANSACTION — transfer to another account
────────────────────────────────────────── */
void transfer(int idx) {
    print_header("TRANSFER FUNDS");

    int target_no;
    printf("  Recipient account number: ");
    if (scanf("%d", &target_no) != 1) {
        flush_input();
        printf("  [!] Invalid account number.\n");
        return;
    }
    flush_input();

    if (target_no == accounts[idx].accNo) {
        printf("  [!] Cannot transfer to the same account.\n");
        return;
    }

    int target = find_account(target_no);
    if (target == -1) {
        printf("  [!] Recipient account not found.\n");
        return;
    }

    printf("  Recipient: %s (Acc: %04d)\n",
           accounts[target].name, accounts[target].accNo);
    printf("  Transfer amount: NGN ");

    float amount;
    if (scanf("%f", &amount) != 1 || amount <= 0) {
        flush_input();
        printf("  [!] Invalid amount.\n");
        return;
    }
    flush_input();

    if (amount > accounts[idx].balance) {
        printf("  [!] Insufficient funds.\n");
        return;
    }

    /* Confirm */
    printf("\n  Transfer NGN %.2f to %s?\n", amount, accounts[target].name);
    printf("  Confirm (y/n): ");
    char c;
    scanf(" %c", &c);
    flush_input();
    if (c != 'y' && c != 'Y') {
        printf("  Cancelled.\n");
        return;
    }

    accounts[idx].balance    -= amount;
    accounts[target].balance += amount;

    update_account_record(idx);
    update_account_record(target);

    log_transaction(accounts[idx].accNo,    "Sent",     amount, accounts[idx].balance);
    log_transaction(accounts[target].accNo, "Received", amount, accounts[target].balance);

    printf("\n  [OK] NGN %.2f transferred to %s.\n",
           amount, accounts[target].name);
    printf("  Your new balance: NGN %.2f\n", accounts[idx].balance);
}

/* ──────────────────────────────────────────
   CHANGE PIN
────────────────────────────────────────── */
void change_pin(int idx) {
    print_header("CHANGE PIN");

    char old_pin[PIN_LEN + 2];
    printf("  Enter current PIN: ");
    scanf("%6s", old_pin);
    flush_input();

    if (strcmp(accounts[idx].pin, old_pin) != 0) {
        printf("  [!] Incorrect PIN.\n");
        return;
    }

    char new_pin[PIN_LEN + 2], confirm[PIN_LEN + 2];
    do {
        printf("  New 4-digit PIN : ");
        scanf("%6s", new_pin);
        flush_input();
        if (!valid_pin(new_pin))
            printf("  [!] Must be exactly 4 digits.\n");
    } while (!valid_pin(new_pin));

    printf("  Confirm new PIN : ");
    scanf("%6s", confirm);
    flush_input();

    if (strcmp(new_pin, confirm) != 0) {
        printf("  [!] PINs do not match. PIN not changed.\n");
        return;
    }

    strcpy(accounts[idx].pin, new_pin);
    update_account_record(idx);
    printf("  [OK] PIN changed successfully.\n");
}

/* ──────────────────────────────────────────
   DISPLAY — account summary card
────────────────────────────────────────── */
void show_account(int idx) {
    print_header("ACCOUNT DETAILS");

    char ts[25];
    get_timestamp(ts, sizeof(ts));

    printf("  Account No  : %04d\n",   accounts[idx].accNo);
    printf("  Name        : %s\n",     accounts[idx].name);
    printf("  Balance     : NGN %.2f\n", accounts[idx].balance);
    printf("  Status      : %s\n",
           accounts[idx].is_locked ? "LOCKED" : "Active");
    printf("  Checked at  : %s\n", ts);
}

/* ──────────────────────────────────────────
   ADMIN PANEL — view all accounts
   (No PIN required in this demo — in production
    this would require an admin password)
────────────────────────────────────────── */
void admin_panel() {
    print_header("ADMIN PANEL — ALL ACCOUNTS");

    if (accountCount == 0) {
        printf("  No accounts exist yet.\n");
        return;
    }

    float total_deposits = 0;

    printf("  %-6s  %-22s  %-12s  %s\n",
           "AccNo", "Name", "Balance", "Status");
    printf(LINE);

    for (int i = 0; i < accountCount; i++) {
        printf("  %04d    %-22s  NGN %8.2f  %s\n",
               accounts[i].accNo,
               accounts[i].name,
               accounts[i].balance,
               accounts[i].is_locked ? "LOCKED" : "Active");
        total_deposits += accounts[i].balance;
    }

    printf(LINE);
    printf("  Total accounts : %d\n", accountCount);
    printf("  Total funds    : NGN %.2f\n", total_deposits);

    /* Unlock prompt */
    printf("\n  Unlock a locked account? (y/n): ");
    char c;
    scanf(" %c", &c);
    flush_input();

    if (c == 'y' || c == 'Y') {
        int accNo;
        printf("  Enter account number to unlock: ");
        scanf("%d", &accNo);
        flush_input();

        int idx = find_account(accNo);
        if (idx == -1) {
            printf("  [!] Account not found.\n");
        } else if (!accounts[idx].is_locked) {
            printf("  [!] Account is not locked.\n");
        } else {
            accounts[idx].is_locked = 0;
            update_account_record(idx);
            printf("  [OK] Account %04d unlocked.\n", accNo);
        }
    }
}

/* ──────────────────────────────────────────
   ACCOUNT MENU — shown after successful login
────────────────────────────────────────── */
void account_menu(int idx) {
    int choice;

    do {
        printf("\n");
        printf(SLINE);
        printf("  Welcome, %s  |  Acc: %04d  |  NGN %.2f\n",
               accounts[idx].name,
               accounts[idx].accNo,
               accounts[idx].balance);
        printf(SLINE);
        printf("  [1]  Deposit\n");
        printf("  [2]  Withdraw\n");
        printf("  [3]  Transfer\n");
        printf("  [4]  Check balance\n");
        printf("  [5]  Mini statement\n");
        printf("  [6]  Change PIN\n");
        printf("  [7]  Logout\n");
        printf("\n  Choice: ");

        if (scanf("%d", &choice) != 1) {
            flush_input();
            printf("  [!] Enter 1-7.\n");
            choice = 0;
            continue;
        }
        flush_input();

        switch (choice) {
            case 1: deposit(idx);          break;
            case 2: withdraw(idx);         break;
            case 3: transfer(idx);         break;
            case 4: show_account(idx);     break;
            case 5: mini_statement(accounts[idx].accNo); break;
            case 6: change_pin(idx);       break;
            case 7:
                printf("\n  Logged out. Goodbye, %s!\n",
                       accounts[idx].name);
                break;
            default:
                printf("  [!] Invalid choice. Enter 1-7.\n");
        }

    } while (choice != 7);
}

/* ──────────────────────────────────────────
   MAIN MENU
────────────────────────────────────────── */
void print_main_menu() {
    printf("\n");
    printf(LINE);
    printf("   BANK MANAGEMENT SYSTEM  (C Project #4)\n");
    printf(LINE);
    printf("  [1]  Create account\n");
    printf("  [2]  Login\n");
    printf("  [3]  Admin panel\n");
    printf("  [4]  Exit\n");
    printf("\n  Choice: ");
}

/* ──────────────────────────────────────────
   MAIN
────────────────────────────────────────── */
int main() {
    clear_screen();
    load_accounts();

    if (accountCount > 0)
        printf("  [OK] Loaded %d account(s).\n", accountCount);

    int choice;

    do {
        print_main_menu();

        if (scanf("%d", &choice) != 1) {
            flush_input();
            printf("  [!] Enter 1-4.\n");
            choice = 0;
            continue;
        }
        flush_input();

        switch (choice) {
            case 1:
                create_account();
                break;

            case 2: {
                int idx = login();
                if (idx != -1)
                    account_menu(idx);
                break;
            }

            case 3:
                admin_panel();
                break;

            case 4:
                printf("\n  Goodbye! All data saved.\n\n");
                break;

            default:
                printf("  [!] Invalid choice. Enter 1-4.\n");
        }

    } while (choice != 4);

    return 0;
}