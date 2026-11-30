SPENDWISE - C++ ONLY (NO PYTHON, NO BAT FILE)

FIRST-TIME SETUP
1. Make sure g++ is installed and available in PowerShell.
2. Open PowerShell in this SmartExpenseTracker folder.
3. Compile the server once with:
   g++ -std=c++14 backend/server.cpp -o SpendWise.exe -lws2_32

EVERY TIME AFTER THAT
1. Double-click SpendWise.exe.
2. Your default browser opens http://127.0.0.1:8000 automatically.
3. Keep the SpendWise.exe console window open while using the app.
4. Close that window to stop the server.

NOTES
- There is no .bat file in this project.
- Python is not required.
- The C++ server serves the frontend and handles API requests.
- Application data is stored in the data folder.
- If Windows asks for firewall permission, allow access on Private networks only.
