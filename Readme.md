# Bank Management System in C

> **C Projects Series — Project #4 (Intermediate-Advanced)**  
> A fully functional console-based banking system built in C, covering authentication with lockout, nested menus, targeted binary file updates using `fseek`, timestamped transaction logging, fund transfers, mini-statements, and an admin panel.

---

## What This Project Covers

| Concept | Where It's Used |
|---|---|
| Struct modeling | `Account` record — accNo, name, PIN, balance, lock status |
| Authentication | PIN login with 3-attempt lockout |
| Nested menus | Main menu → Login → Account menu |
| `fseek` / `ftell` | Update one record in binary file without rewriting everything |
| Append-mode file I/O | `transactions.txt` — every transaction logged permanently |
| `time.h` timestamps | `strftime()` records exact date/time of each transaction |
| Fund transfers | Balance deducted from sender, credited to recipient atomically |
| Mini statement | Circular buffer reads last 10 matching lines from log file |
| Admin panel | View all accounts, total funds, unlock locked accounts |
| PIN change | Verifies old PIN, validates format, confirms new PIN twice |
| Input validation | PIN format (4 digits), amounts > 0, overdraft protection |
| Linear search | `find_account()` returns index or -1 |

---

## Features

### Account Operations
- **Create account** — auto-generated account number (starts at 1001), 4-digit PIN with confirmation, optional opening deposit
- **Login** — account number + PIN, locks after 3 failed attempts
- **Deposit** — adds funds, updates record in-place, logs transaction
- **Withdraw** — validates against available balance before deducting
- **Transfer** — moves funds between two accounts with confirmation prompt
- **Check balance** — shows account details with live timestamp
- **Mini statement** — last 10 transactions for the logged-in account
- **Change PIN** — requires current PIN, validates new PIN format, confirms twice
- **Logout** — returns to main menu cleanly

### Admin Panel
- View all accounts in formatted table
- Total accounts count and total funds across all accounts
- Unlock any account locked by failed PIN attempts

### Data Persistence
- `accounts.bin` — binary file storing all account records
- `transactions.txt` — plain-text append log of every transaction with timestamps

---

## Project Structure

```
bank-management-c/
├── bank.c               # Full source code (single file)
├── accounts.bin         # Auto-generated binary account database
├── transactions.txt     # Auto-generated transaction log (plain text)
└── README.md            # This file
```

> **Note:** Both data files are created automatically on first use. Add them to `.gitignore` — they are runtime data, not source code.

---

## How to Compile and Run

### Requirements
- GCC compiler

### Linux / macOS
```bash
gcc bank.c -o bank -Wall
./bank
```

### Windows (MinGW)
```bash
gcc bank.c -o bank.exe -Wall
bank.exe
```

---

## Example Session

```
------------------------------------------------------------
   BANK MANAGEMENT SYSTEM  (C Project #4)
------------------------------------------------------------
  [1]  Create account
  [2]  Login
  [3]  Admin panel
  [4]  Exit

  Choice: 2

------------------------------------------------------------
  ACCOUNT LOGIN
------------------------------------------------------------
  Account number : 1001
  PIN (3 attempt(s) left): ****

  [OK] Login successful. Welcome, John Doe!

--------------------------------------------
  Welcome, John Doe  |  Acc: 1001  |  NGN 6500.00
--------------------------------------------
  [1]  Deposit
  [2]  Withdraw
  [3]  Transfer
  [4]  Check balance
  [5]  Mini statement
  [6]  Change PIN
  [7]  Logout
```

### Transaction Log (`transactions.txt`)
```
[2026-03-10 06:32:09]  AccNo: 1001  |  Opening     |  Amount:    5000.00  |  Balance:    5000.00
[2026-03-10 06:32:09]  AccNo: 1001  |  Deposit      |  Amount:    3000.00  |  Balance:    8000.00
[2026-03-10 06:32:09]  AccNo: 1001  |  Withdraw     |  Amount:     500.00  |  Balance:    7500.00
[2026-03-10 06:32:09]  AccNo: 1001  |  Sent         |  Amount:    1000.00  |  Balance:    6500.00
[2026-03-10 06:32:09]  AccNo: 1002  |  Received     |  Amount:    1000.00  |  Balance:    3000.00
```

---

## Key Concepts Explained

### `fseek` — Targeted Record Update
Instead of rewriting the entire `accounts.bin` file every time a balance changes, we jump directly to the byte position of the changed record:
```c
fseek(fp, (long)index * sizeof(Account), SEEK_SET);
fwrite(&accounts[index], sizeof(Account), 1, fp);
```
`index * sizeof(Account)` calculates the exact byte offset of that record in the file. This is how real databases update rows efficiently — seek, overwrite, done.

### PIN Lockout System
```c
while (attempts < MAX_ATTEMPTS) {
    // check PIN
    attempts++;
}
accounts[idx].is_locked = 1;
update_account_record(idx);   // persists the lock to disk immediately
```
After 3 wrong PINs the account is locked and the flag is written to disk. Even if the program restarts, the account stays locked until an admin unlocks it.

### Append-Mode Transaction Logging
```c
FILE *fp = fopen("transactions.txt", "a");   // "a" = append
fprintf(fp, "[%s]  AccNo: %04d  | ...\n", timestamp, accNo, ...);
fclose(fp);
```
Opening with `"a"` positions the write cursor at the end of the file every time. Old entries are never overwritten — the log grows permanently, just like a real audit trail.

### Timestamps with `time.h`
```c
time_t now = time(NULL);
struct tm *t = localtime(&now);
strftime(buf, size, "%Y-%m-%d %H:%M:%S", t);
```
`time()` returns seconds since the Unix epoch. `localtime()` converts it to a readable struct. `strftime()` formats it as a string. Every log entry gets the exact date and time it happened.

### Mini Statement — Circular Buffer
The last 10 lines are kept in a fixed-size `matches[10][256]` circular array using `count % STMT_LINES` as the index. As new matching lines are found they overwrite the oldest slot, keeping memory use constant regardless of log file size.

---

## Concepts Practiced (Roadmap Reference)

1. ✅ Struct modeling — `Account` with 5 fields including lock status
2. ✅ Authentication — PIN comparison with `strcmp`
3. ✅ Lockout — attempt counter, `is_locked` flag persisted to disk
4. ✅ Nested menus — main menu → account menu after login
5. ✅ `fseek` targeted write — update one record without full rewrite
6. ✅ Append-mode logging — `"a"` file mode for permanent transaction history
7. ✅ Timestamps — `time.h`, `localtime()`, `strftime()`
8. ✅ Fund transfer — atomic debit + credit across two accounts
9. ✅ Mini statement — circular buffer reading from log file
10. ✅ Admin panel — aggregate view, total funds, account unlock
11. ✅ PIN change — old PIN verification, format validation, double confirmation
12. ✅ Input validation — amounts, PIN format, overdraft protection

---

## What's New Compared to Project #3

| Feature | Project #3 (Students) | Project #4 (Bank) |
|---|---|---|
| File update strategy | Full rewrite (`fwrite` all) | Targeted seek (`fseek` + single record) |
| Authentication | None | PIN login with lockout |
| Menu depth | Single menu | Nested menus (main → account) |
| Transaction history | None | Timestamped append log |
| `time.h` | Not used | Timestamps on every transaction |
| Inter-record operations | None | Fund transfer between accounts |
| Admin view | None | Admin panel with unlock |

---

## Next Project in the Series

**Project #5 — Unit Converter**  
Covers: conditional logic trees, floating-point precision, modular function design, and input validation across multiple unit categories (temperature, length, weight, speed).

---

## Author

Built as part of a hands-on C programming learning series.  
Focus: system-level thinking, memory awareness, and real-world problem solving.