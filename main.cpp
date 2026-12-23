//chess game project
//Kyle Caponio Driver, Feiling Lai, Izak Marc Monette
#include <iostream>
#include <iomanip>
#include <vector>
#include <string>
#include <sstream>
#include <thread>
#include <chrono>
#include <random>
#include <fstream>
#include <fcntl.h>
#include <cwchar>

#ifdef _WIN32
    #include <io.h>
    #include <windows.h>
#else
    #include <termios.h>
    #include <unistd.h>
#endif

#include "newBoard.h"

using namespace std;

#ifdef _WIN32
void setConsoleSettings() {
    CONSOLE_FONT_INFOEX cfi;
    cfi.cbSize = sizeof(cfi);
    cfi.nFont = 0;
    cfi.dwFontSize.X = 0;                   // Width of each character in the font
    cfi.dwFontSize.Y = 24;                  // Height
    cfi.FontFamily = FF_DONTCARE;
    cfi.FontWeight = FW_NORMAL;
    wcscpy_s(cfi.FaceName, L"MS Gothic"); // Choose your font
    SetCurrentConsoleFontEx(GetStdHandle(STD_OUTPUT_HANDLE), FALSE, &cfi);

    HWND Hwnd = GetForegroundWindow();
    ShowWindow(Hwnd, SW_MAXIMIZE);
}
#else
void setConsoleSettings() {
    setlocale(LC_ALL, "C.UTF-8");
    std::locale::global(std::locale("C.UTF-8"));
    std::wcout.imbue(std::locale("C.UTF-8"));
}

char getLinuxKey() {
    struct termios oldt, newt;
    char ch;
    tcgetattr(STDIN_FILENO, &oldt);
    newt = oldt;
    newt.c_lflag &= ~(ICANON | ECHO); // Disable line buffering and echo
    tcsetattr(STDIN_FILENO, TCSANOW, &newt);
    ch = getchar();
    tcsetattr(STDIN_FILENO, TCSANOW, &oldt);
    return ch;
}
#endif

void clearScreen() {
#ifdef _WIN32
    system("cls");
#else
    system("clear");
#endif
}

int main()
{
    setConsoleSettings(); // SETS CONSOLE FONT AND SIZE WITHOUT HAVING TO CHANGE DEFAULT PROPERTIES
    board myBoard;
    while (myBoard.mainMenu()) {
        myBoard.setBoard();
        bool game_running = true;
        clearScreen();

        do {
            myBoard.updateDisplay();

#ifdef _WIN32
            system("pause>nul"); //wait for key
            if (GetAsyncKeyState(VK_DOWN) & 0x8000) {
                myBoard.move_down();
            }
            if (GetAsyncKeyState(VK_UP) & 0x8000) {
                myBoard.move_up();
            }
            if (GetAsyncKeyState(VK_RIGHT) & 0x8000) {
                myBoard.move_right();
            }
            if (GetAsyncKeyState(VK_LEFT) & 0x8000) {
                myBoard.move_left();
            }
            if (GetAsyncKeyState(VK_SPACE) & 0x8000) {
                myBoard.selectPiece();
            }
            game_running = !myBoard.checkGameOver();
            if (GetAsyncKeyState(VK_ESCAPE) & 0x8000) {
                game_running = false;
            }
#else
            char key = getLinuxKey();
            if (key == '\033') { // Escape sequence (Arrow keys or ESC)
                struct termios oldt, newt;
                tcgetattr(STDIN_FILENO, &oldt);
                newt = oldt;
                newt.c_lflag &= ~(ICANON | ECHO);
                newt.c_cc[VMIN] = 0;
                newt.c_cc[VTIME] = 0;
                tcsetattr(STDIN_FILENO, TCSANOW, &newt);

                char next1 = getchar();
                char next2 = getchar();
                tcsetattr(STDIN_FILENO, TCSANOW, &oldt);

                if (next1 == '[') {
                    switch (next2) {
                        case 'A': myBoard.move_up();    break;
                        case 'B': myBoard.move_down();  break;
                        case 'C': myBoard.move_right(); break;
                        case 'D': myBoard.move_left();  break;
                    }
                } else {
                    game_running = false; // Plain ESC key pressed
                }
            } else if (key == ' ') {
                myBoard.selectPiece();
            }

            if (game_running) {
                game_running = !myBoard.checkGameOver();
            }
#endif

        } while (game_running);
        myBoard.updateDisplay();
        myBoard.displayWinner();
        clearScreen();
    }
}
