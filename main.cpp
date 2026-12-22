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

#include <io.h>
#include <fcntl.h>
#include "windows.h"
#include "newBoard.h"
#include <cwchar>

using namespace std;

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

int main()
{
    setConsoleSettings(); // SETS CONSOLE FONT AND SIZE WITHOUT HAVING TO CHANGE DEFAULT PROPERTIES
    board myBoard;
    while (myBoard.mainMenu()) {
        myBoard.setBoard();
        bool game_running = true;
        system("cls");

        do {
            myBoard.updateDisplay();
            system("pause>nul"); //wait for key
            if (GetAsyncKeyState(VK_DOWN) & 0x8000) {	// 0x8000 gives the real-time state of the key. will be false if key is not currently pressed.
                myBoard.move_down();					// prevents menu input from being queued up.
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
            
        } while (game_running);
        myBoard.updateDisplay();
        myBoard.displayWinner();
        system("cls");
    }

}