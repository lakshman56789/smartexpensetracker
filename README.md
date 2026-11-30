# SpendWise — Personal Expense Tracker

SpendWise is a local personal-finance tracker with an HTML/CSS/JavaScript interface and a **C++ HTTP backend**. Python is not required.

## Requirements
- Windows 10/11
- A C++14-compatible compiler (`g++`). GCC 6.3.0 is sufficient for this version.

## Run on Windows
1. Install a C++17 compiler and make sure `g++` is available in PATH.
2. Double-click `Run_SpendWise.bat`.
3. The launcher compiles the C++ server and opens `http://127.0.0.1:8000`.
4. Keep the black terminal window open while using SpendWise. Close it to stop the server.

## First-time setup
1. Select **Get started** on the landing page.
2. On the Dashboard, use **Set monthly income** to enter your regular monthly amount and credit day.
3. Set a monthly budget from **Planning**.
4. Use **Add transaction** to record expenses or extra income.
5. Open **Categories** to add expense and income labels separately.

## Architecture
- Frontend: HTML, CSS and JavaScript
- Backend: C++ HTTP server and C++ transaction/data engine (C++14; no `<filesystem>` dependency)
- Storage: local CSV/TXT files in `data/`

The C++ server serves the frontend and handles the `/api/...` requests directly. No Python runtime or Python server is used.

## Data
All records are stored locally in the `data` folder. Back up this folder to preserve your records. SpendWise does not connect to a bank account.
