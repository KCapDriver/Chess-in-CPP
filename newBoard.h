
#ifndef BOARD_H
#define BOARD_H

#include <vector>
#include <chrono>
#include <mutex>
#include "newTile.h"
#include <windows.h>
#include <iostream>
#include <iomanip>

const int BLACK_BACKGROUND = 0x0007 | 0x0008;
const int GREY_BACKGROUND = 0x0080;
const int WHITE_BACKGROUND = 0x0070 | 0x0080;

class board
{
private:
	vector<Tile> tileVec;
	Tile emptyTile;
	vector<int> blackPosList;		
	vector<int> whitePosList;		
	vector<Team> piecePositions;
	vector<int> blackThreat;
	vector<int> whiteThreat;
	wstring blackCap;
	wstring whiteCap;
	int whiteKingPos;
	int blackKingPos;
	Cursor cursor;
	int boardWidth;
	int boardHeight;
	bool whiteTurn;
	bool pieceSelected;
	int selectedPos;
	int lastMoveStart, lastMoveEnd;
	Type lastPiece;
	HANDLE console_color;

	void ShowConsoleCursor(bool showFlag) {
		//-------do not change-------
		//hides the cursor, use only once at program start
		HANDLE out = GetStdHandle(STD_OUTPUT_HANDLE);
		CONSOLE_CURSOR_INFO     cursorInfo;
		GetConsoleCursorInfo(out, &cursorInfo);
		cursorInfo.bVisible = showFlag; // set the cursor visibility
		SetConsoleCursorInfo(out, &cursorInfo);
	}
	BOOL gotoxy(const WORD x, const WORD y) {
		//-------do not change-------
		COORD xy;
		xy.X = x;
		xy.Y = y;
		return SetConsoleCursorPosition(GetStdHandle(STD_OUTPUT_HANDLE), xy);
	}
	wstring convertPosToString(int position) {
		string row = "ABCDEFGH";
		string column = "12345678";
		wstring convertedPos = L"00";
		int x = position % 8;
		int y = position / 8;
		convertedPos.at(0) = row.at(x);
		convertedPos.at(1) = column.at(y);
		return convertedPos;
	}
	wstring convertTypeToString(Type type, Team team) {
		wstring string;
		string = (team == white) ? L"White " : L"Black ";
		switch (type) {
		case knight:
			string += L"Knight";
			break;
		case bishop:
			string += L"Bishop";
			break;
		case pawn:
			string += L"Pawn";
			break;
		case rook:
			string += L"Rook";
			break;
		case king:
			string += L"King";
			break;
		case queen:
			string += L"Queen";
			break;
		}
		return string;
	}
	bool checkBounds(int offset, int currentPos) {
		bool boundsValid = false;
		boundsValid = (currentPos + offset < tileVec.size()) && (currentPos + offset > -1);

		if (offset == 1 || offset == -1) {									// if going left-right check to avoid wrapping
			boundsValid = (currentPos % boardWidth + offset < boardWidth
				&& currentPos% boardWidth + offset > -1)
				? boundsValid : false;
		}
		else if (offset == boardWidth + 1 || offset == -boardWidth + 1) {	// Right side diagonals
			boundsValid = (currentPos % boardWidth != boardWidth - 1) ? boundsValid : false;
		}
		else if (offset == -boardWidth - 1 || offset == boardWidth - 1) {	// Left side diagonals
			boundsValid = (currentPos % boardWidth != 0) ? boundsValid : false;
		}
		return boundsValid;
	}
	bool isBlocked(int selectedPos, int movePos, vector<Team> pieceLocations) {
		bool valid = true;
		int startX = selectedPos % 8;
		int startY = selectedPos / 8;

		int endX = movePos % 8;
		int endY = movePos / 8;

		int checkPos = selectedPos;
		int LR = 0, UD = 0;
		LR = (endX - startX > 0) ? 1 : -1;
		LR = (endX - startX == 0) ? 0 : LR;
		UD = (endY - startY > 0) ? 1 : -1;
		UD = (endY - startY == 0) ? 0 : UD;
		int i = (abs(endX - startX) > abs(endY - startY)) ? abs(endX - startX) : abs(endY - startY);
		for (; i > 1; --i) {
			checkPos += ((1 * LR) + (8 * UD));
			valid = (pieceLocations.at(checkPos) != teamless) ? false : valid;
		}

		return valid;
	}
	bool isKingThreatened(int whiteKingPos, int blackKingPos, Team team, vector<int> threatList) {
		bool kingThreatened = false;
		int kingPos = (team == white) ? whiteKingPos : blackKingPos;
		for (int x : threatList) {
			kingThreatened = (x == kingPos) ? true : kingThreatened;
		}
		return kingThreatened;
	}
	vector<int> checkThreat(vector<int> pieceList, vector<Team> positionList, int whiteKingPos, int blackKingPos) {
		vector<int> updatedThreat;
		for (int piecePos : pieceList) {
			for (int movePos : tileVec.at(piecePos).getMovement()) {
				if (checkBounds(movePos, piecePos) && tileVec.at(piecePos).getType() == pawn) {
					if (tileVec.at(movePos + piecePos).getType() == king ||
						tileVec.at(movePos + piecePos).getType() == blank &&
						tileVec.at(movePos + piecePos).getTeam() != tileVec.at(piecePos).getTeam()) {
						updatedThreat.push_back(movePos + piecePos);
					}
				}
				else if (isValidMove(tileVec.at(piecePos).getType(), tileVec.at(piecePos).getTeam(), piecePos, movePos + piecePos, positionList, whiteKingPos, blackKingPos, true)) {
					updatedThreat.push_back(piecePos + movePos);
					if (tileVec.at(piecePos).contMove()) {
						int dist = 2;
						int checkPos = piecePos + (movePos * dist);
						while (isValidMove(tileVec.at(piecePos).getType(), tileVec.at(piecePos).getTeam(), piecePos, checkPos, positionList, whiteKingPos, blackKingPos, true)) {
							updatedThreat.push_back(checkPos);
							++dist;
							checkPos = piecePos + (movePos * dist);
						}
					}
				}
			}
		}
		return updatedThreat;
	}
	vector<int> checkThreat(vector<int> pieceList, vector<Team> positionList, int whiteKingPos, int blackKingPos, vector<int> whiteThreat, vector<int> blackThreat) {
		vector<int> updatedThreat;
		for (int piecePos : pieceList) {
			for (int movePos : tileVec.at(piecePos).getMovement()) {
				if (checkBounds(movePos, piecePos) && tileVec.at(piecePos).getType() == pawn) {
					if (tileVec.at(movePos + piecePos).getType() == king ||
						tileVec.at(movePos + piecePos).getType() == blank &&
						tileVec.at(movePos + piecePos).getTeam() != tileVec.at(piecePos).getTeam()) {
						updatedThreat.push_back(movePos + piecePos);
					}
				}
				else if (isValidMove(tileVec.at(piecePos).getType(), tileVec.at(piecePos).getTeam(), piecePos, movePos + piecePos, positionList, whiteKingPos, blackKingPos, whiteThreat, blackThreat, true)) {
					updatedThreat.push_back(piecePos + movePos);
					if (tileVec.at(piecePos).contMove()) {
						int dist = 2;
						int checkPos = piecePos + (movePos * dist);
						while (isValidMove(tileVec.at(piecePos).getType(), tileVec.at(piecePos).getTeam(), piecePos, checkPos, positionList, whiteKingPos, blackKingPos, whiteThreat, blackThreat, true)) {
							updatedThreat.push_back(checkPos);
							++dist;
							checkPos = piecePos + (movePos * dist);
						}
					}
				}
			}
		}
		return updatedThreat;
	}
	void updateThreat() {
		whiteThreat = checkThreat(whitePosList, piecePositions, whiteKingPos, blackKingPos);
		blackThreat = checkThreat(blackPosList, piecePositions, whiteKingPos, blackKingPos);
	}
	void updateList(vector<Team>& piecePositions, vector<int>& teamList, Team team) {
		for (int i = 0; i < teamList.size(); ++i) {
			if (piecePositions.at(teamList.at(i)) != team) {
				teamList.erase(teamList.begin() + i);
			}
		}
	}
	void updatePositions(vector<Team>& piecePositions, vector<int>& currentTeamList, vector<int>& otherTeamList, int currentPos, int movePos) {
		Team currentTeam = piecePositions.at(currentPos);
		Team otherTeam = (currentTeam == white) ? black : white;
		piecePositions.at(movePos) = piecePositions.at(currentPos);
		piecePositions.at(currentPos) = teamless;
		currentTeamList.push_back(movePos);

		updateList(piecePositions, currentTeamList, currentTeam);
		updateList(piecePositions, otherTeamList, otherTeam);
	}
	bool simulateMove(const Type& piece, const Team& color, int selectedPos, int movePos, int whiteKingPos, int blackKingPos, vector<int> whiteThreat, vector<int> blackThreat, vector<Team> positionList) {
		vector<int> simulatedWhiteList = whitePosList;
		vector<int> simulatedBlackList = blackPosList;
		vector<Team> simulatedPositions = positionList;
		vector<int> simulatedThreat;
		int simWhiteKingPos = (piece == king && color == white) ? movePos : whiteKingPos;
		int simBlackKingPos = (piece == king && color == black) ? movePos : blackKingPos;
		(color == white) ? updatePositions(simulatedPositions, simulatedWhiteList, simulatedBlackList, selectedPos, movePos)
			: updatePositions(simulatedPositions, simulatedBlackList, simulatedWhiteList, selectedPos, movePos);
		(color == white) ? simulatedThreat = checkThreat(simulatedBlackList, simulatedPositions, simWhiteKingPos, simBlackKingPos, whiteThreat, blackThreat)
			: simulatedThreat = checkThreat(simulatedWhiteList, simulatedPositions, simWhiteKingPos, simBlackKingPos, whiteThreat, blackThreat);
		return !isKingThreatened(simWhiteKingPos, simBlackKingPos, color, simulatedThreat);
	}
	bool isValidMove(const Type& piece, const Team& color, int selectedPos, int movePos, vector<Team> positionList, int whiteKingPos, int blackKingPos, bool skipThreatCheck) {
		int startX = selectedPos % 8;
		int startY = selectedPos / 8;
		int endX = movePos % 8;
		int endY = movePos / 8;
		int currentKingPos = (color == white) ? whiteKingPos : blackKingPos;
		bool valid = false;
		if (movePos >= 0 && movePos <= positionList.size() - 1) {
			switch (piece) {
			case king:
				valid = abs(endX - startX) <= 1 && abs(endY - startY) <= 1;
				break;
			case queen:
				valid = ((abs(endX - startX) == abs(endY - startY) || endX == startX || (endY == startY)) && isBlocked(selectedPos, movePos, positionList));
				break;
			case bishop:
				valid = ((abs(endX - startX) == abs(endY - startY)) && isBlocked(selectedPos, movePos, positionList));
				break;
			case knight:
				valid = (abs(endX - startX) == 1 && abs(endY - startY) == 2)
					|| (abs(endX - startX) == 2 && abs(endY - startY) == 1);
				break;
			case rook:
				valid = ((endX == startX) || (endY == startY)) && isBlocked(selectedPos, movePos, positionList);
				break;
			case pawn:
				if (color == white) {
					if (startX == endX) {
						valid = (((endY == startY + 1) || (startY == 1 && endY == 3))
							&& positionList.at(movePos) == teamless
							&& isBlocked(selectedPos, movePos, positionList));
					}
					else {
						valid = ((abs(endX - startX) == 1) && (endY == startY + 1)
							&& positionList.at(movePos) == black); // Capturing move
					}
				}
				else {
					if (startX == endX) {
						valid = (((endY == startY - 1) || (startY == 6 && endY == 4))
							&& tileVec.at(movePos).getTeam() == teamless
							&& isBlocked(selectedPos, movePos, positionList));
					}
					else {
						valid = ((abs(endX - startX) == 1) && (endY == startY - 1)
							&& positionList.at(movePos) == white); // Capturing move
					}
				}
				break;
			}
			valid = (selectedPos == movePos) ? false : valid;
			valid = (color == positionList.at(movePos)) ? false : valid;
		}
		return valid;
	}
	bool isValidMove(const Type& piece, const Team& color, int selectedPos, int movePos, vector<Team> positionList, int whiteKingPos, int blackKingPos, vector<int> whiteThreat, vector<int> blackThreat, bool skipThreatCheck) {
		int startX = selectedPos % 8;
		int startY = selectedPos / 8;
		int endX = movePos % 8;
		int endY = movePos / 8;
		vector<int> threatList = (color == white) ? blackThreat : whiteThreat;
		int currentKingPos = (color == white) ? whiteKingPos : blackKingPos;
		bool valid = false;
		if (movePos >= 0 && movePos <= positionList.size() - 1) {
			switch (piece) {
			case king:
				valid = abs(endX - startX) <= 1 && abs(endY - startY) <= 1;
				break;
			case queen:
				valid = ((abs(endX - startX) == abs(endY - startY) || endX == startX || (endY == startY)) && isBlocked(selectedPos, movePos, positionList));
				break;
			case bishop:
				valid = ((abs(endX - startX) == abs(endY - startY)) && isBlocked(selectedPos, movePos, positionList));
				break;
			case knight:
				valid = (abs(endX - startX) == 1 && abs(endY - startY) == 2)
					|| (abs(endX - startX) == 2 && abs(endY - startY) == 1);
				break;
			case rook:
				valid = ((endX == startX) || (endY == startY)) && isBlocked(selectedPos, movePos, positionList);
				break;
			case pawn:
				if (color == white) {
					if (startX == endX) {
						valid = (((endY == startY + 1) || (startY == 1 && endY == 3))
							&& positionList.at(movePos) == teamless
							&& isBlocked(selectedPos, movePos, positionList));
					}
					else {
						valid = ((abs(endX - startX) == 1) && (endY == startY + 1)
							&& positionList.at(movePos) == black); // Capturing move
					}
				}
				else {
					if (startX == endX) {
						valid = (((endY == startY - 1) || (startY == 6 && endY == 4))
							&& tileVec.at(movePos).getTeam() == teamless
							&& isBlocked(selectedPos, movePos, positionList));
					}
					else {
						valid = ((abs(endX - startX) == 1) && (endY == startY - 1)
							&& positionList.at(movePos) == white); // Capturing move
					}
				}
				break;
			}
			valid = (selectedPos == movePos) ? false : valid;
			valid = (color == positionList.at(movePos)) ? false : valid;

			if (skipThreatCheck) {
				if ((whiteTurn && color == white) || !whiteTurn && color == black) {
					valid = false;
				}
				else {
					valid == true;
				}
				
			}
			else {
				valid = (simulateMove(piece, color, selectedPos, movePos, whiteKingPos, blackKingPos, whiteThreat, blackThreat, positionList)) ? valid : false;
			}
		}
		return valid;
	}
	int countTeamMoves() {
		Team currentTeam = (whiteTurn) ? white : black;
		vector<int> teamPieces = (whiteTurn) ? whitePosList : blackPosList;
		int moveCount = 0;
		for (int piecePos : teamPieces) {
			Type type = tileVec.at(piecePos).getType();
			for (int movePos : tileVec.at(piecePos).getMovement()) {
				movePos += piecePos;
				moveCount += (isValidMove(type, currentTeam, piecePos, movePos, piecePositions, whiteKingPos, blackKingPos, whiteThreat, blackThreat, false));
				if (tileVec.at(piecePos).contMove()) {
					int dist = 2;
					int checkPos = piecePos + (movePos * dist);
					while (isValidMove(type, currentTeam, piecePos, checkPos, piecePositions, whiteKingPos, blackKingPos, whiteThreat, blackThreat, false)) {
						++moveCount; 
						++dist;
						checkPos = piecePos + (movePos * dist);
					}
				}
			}
		}
		return moveCount;
	}
public:

	board() {
		boardWidth = 8;
		boardHeight = 8;
		pieceSelected = false;
		selectedPos = 0;
		lastMoveStart = -1;
		lastMoveEnd = -1;
		blackCap = L"";
		whiteCap = L"";
		tileVec.resize(boardWidth * boardHeight);
		piecePositions.resize(boardWidth * boardHeight, teamless);
		console_color = GetStdHandle(STD_OUTPUT_HANDLE);
		_setmode(_fileno(stdout), _O_U16TEXT);
		ShowConsoleCursor(false);
	}

	void setBoard() {
		blackCap = L"";
		whiteCap = L"";
		whiteTurn = true;
		blackThreat.clear();
		whiteThreat.clear();
		piecePositions.clear();
		piecePositions.resize(boardWidth * boardHeight, teamless);
		tileVec.clear();
		tileVec.resize(boardWidth * boardHeight);
		lastMoveEnd = -1;
		lastMoveStart = -1;
		for (int i = 0, j = 7; i < 4; ++i, --j) {
			whitePosList.push_back(i);
			whitePosList.push_back(j);
			piecePositions.at(i) = white;
			piecePositions.at(j) = white;
			switch (i) {
			case 0:
				tileVec.at(i).setTile(white, rook);
				tileVec.at(i).setMovement({ 8, 1, -1, -8 }, true);
				tileVec.at(j) = tileVec.at(i);
				break;
			case 1:
				tileVec.at(i).setTile(white, knight);
				tileVec.at(i).setMovement({ -6, 6, -10, 10, 15, -15, 17, -17 }, false);
				tileVec.at(j) = tileVec.at(i);
				break;
			case 2:
				tileVec.at(i).setTile(white, bishop);
				tileVec.at(i).setMovement({ 7, -7, 9, -9 }, true);
				tileVec.at(j) = tileVec.at(i);
				break;
			case 3:
				tileVec.at(j).setTile(white, king);
				tileVec.at(j).setMovement({ 1, -1,  7, -7, 8, -8, 9, -9 }, false);
				whiteKingPos = j;
				tileVec.at(i).setTile(white, queen);
				tileVec.at(i).setMovement({ 1, -1,  7, -7, 8, -8, 9, -9 }, true);
				break;
			}
		}
		for (int i = 8; i < 16; ++i) {
			whitePosList.push_back(i);
			piecePositions.at(i) = white;
			tileVec.at(i).setTile(white, pawn);
			tileVec.at(i).setMovement({ 7, 9 }, false);
		}
		for (int i = 0, j = 63; i < 16; ++i, --j) {
			blackPosList.push_back(j);
			piecePositions.at(j) = black;
			tileVec.at(j) = tileVec.at(i);
			tileVec.at(j).setTeam(black);
		}
		for (int i = 48; i < 56; ++i) {
			tileVec.at(i).setMovement({ -7, -9 }, false);
		}

		swap(tileVec.at(59), tileVec.at(60));
		blackKingPos = 60;
		updateThreat();
	}
	void printBoard() {
		HANDLE console_color = GetStdHandle(STD_OUTPUT_HANDLE);
		_setmode(_fileno(stdout), _O_U16TEXT);
		int tileColor = WHITE_BACKGROUND;
		int tileIterator = 0;
		wstring currentTurn =(whiteTurn) ? L"White" : L"Black";
		SetConsoleTextAttribute(console_color, WHITE_BACKGROUND);
		wcout << "   A     B     C     D     E     F     G     H      " << endl;
		SetConsoleTextAttribute(console_color, BLACK_BACKGROUND);
		wcout << "                                                  ";
		SetConsoleTextAttribute(console_color, WHITE_BACKGROUND);
		wcout << "  " << endl;
		for (int row = 0; row <= 7; row++) {
			for (int tileHeight = 0; tileHeight < 3; ++tileHeight) {
				for (int col = 0; col <= 7; col++) {
					for (int tileWidth = 0; tileWidth < 6; ++tileWidth) {
						int cursorColor = (pieceSelected) ? BACKGROUND_RED : BACKGROUND_BLUE;
						if (tileIterator == cursor.getCursorPos() && tileWidth == 2 && tileHeight == 1) {
							SetConsoleTextAttribute(console_color, cursorColor);
						}
						else if (pieceSelected && tileWidth == 2 && tileHeight == 1){
							Type type = tileVec.at(selectedPos).getType();
							Team team = tileVec.at(selectedPos).getTeam();
							bool contMove = tileVec.at(selectedPos).contMove();
							bool validMove = false;
							if (isValidMove(type, team, selectedPos, tileIterator, piecePositions, whiteKingPos, blackKingPos, whiteThreat, blackThreat, false)) {
								SetConsoleTextAttribute(console_color, BACKGROUND_GREEN | BACKGROUND_RED);
							}
						}
						if (tileWidth == 2 && tileHeight == 1) {
							wcout << tileVec.at(tileIterator).showTile();
							
						}
						else {
							if (tileWidth == 3 && tileHeight == 1 && tileIterator != 64 && tileVec.at(tileIterator).showTile() == BLACK_PAWN_CHAR) {
								// black pawn is an extra character in width. Doing nothing here to correct for that.
							}
							else {
								wcout << ' ';
							}
						}
						if (tileWidth == 3 && tileHeight == 1) {
							SetConsoleTextAttribute(console_color, tileColor);
						}
						if (tileWidth == 5 && tileHeight == 1) {
							++tileIterator;
						}
					}
					tileColor = (tileColor == WHITE_BACKGROUND) ? GREY_BACKGROUND : WHITE_BACKGROUND;
					SetConsoleTextAttribute(console_color, tileColor);
				}
				SetConsoleTextAttribute(console_color, BLACK_BACKGROUND);
				wcout << "  ";
				if (tileHeight == 1) {
					SetConsoleTextAttribute(console_color, WHITE_BACKGROUND);
					wcout << " " << row + 1;
				}
				else {
					SetConsoleTextAttribute(console_color, WHITE_BACKGROUND);
					wcout << "  ";
				}
				wcout << endl;
				SetConsoleTextAttribute(console_color, tileColor);

			}
			tileColor = (tileColor == WHITE_BACKGROUND) ? GREY_BACKGROUND : WHITE_BACKGROUND;
			SetConsoleTextAttribute(console_color, tileColor);
		}
		SetConsoleTextAttribute(console_color, BLACK_BACKGROUND);
		wcout << "Current turn: " << currentTurn << endl;
		wcout << "WHITE captured: " << whiteCap;
		wcout << endl;
		wcout << "BLACK captured: " << blackCap << endl << endl;
		if (whiteTurn && isKingThreatened(whiteKingPos, blackKingPos, white, blackThreat)) {
			wcout << "White Team is in CHECK" << endl;
		}else
		if (!whiteTurn && isKingThreatened(whiteKingPos, blackKingPos, black, whiteThreat)) {
			wcout << "Black Team is in CHECK" << endl;
		}
		else {
			wcout << "                      " << endl;
		}
		if (lastMoveStart != lastMoveEnd) {
			wcout << "Previous move: " << convertTypeToString(lastPiece, tileVec.at(lastMoveEnd).getTeam())
				<< " at " << convertPosToString(lastMoveStart) << " to " << convertPosToString(lastMoveEnd) << "         " << endl;
		}
		else {
			wcout << "Previous move: " << endl;
		}
	}

	void move_down() {
		if (checkBounds(boardWidth, cursor.getCursorPos())) {
			cursor.setCursorPos(cursor.getCursorPos() + boardWidth);
		}
	}
	void move_up() {
		if (checkBounds(-boardWidth, cursor.getCursorPos())) {
			cursor.setCursorPos(cursor.getCursorPos() - boardWidth);
		}
	}
	void move_right() {
		if (checkBounds(1, cursor.getCursorPos())) {
			cursor.setCursorPos(cursor.getCursorPos() + 1);
		}
	}
	void move_left() {
		if (checkBounds(-1, cursor.getCursorPos())) {
			cursor.setCursorPos(cursor.getCursorPos() - 1);
		}
	}
	void selectPiece() {
		Team activeTeam =(whiteTurn) ? white : black;
		int currentPos = cursor.getCursorPos();
		if (!pieceSelected) {
			if (tileVec.at(currentPos).getTeam() == activeTeam) {
				selectedPos = cursor.getCursorPos();
				pieceSelected = true;
			}
		}
		else {
			if (isValidMove(tileVec.at(selectedPos).getType(), tileVec.at(selectedPos).getTeam(), selectedPos, currentPos, piecePositions, whiteKingPos, blackKingPos, whiteThreat, blackThreat, false)) {
				if (tileVec.at(currentPos).getTeam() != tileVec.at(selectedPos).getTeam()) {
					if (tileVec.at(currentPos).getTeam() == white) {
						blackCap += tileVec.at(currentPos).showTile();
						blackCap += L" ";
					}
					else if (tileVec.at(currentPos).getTeam() == black) {
						whiteCap += tileVec.at(currentPos).showTile();
						whiteCap += L" ";
					}
					tileVec.at(currentPos) = emptyTile;
				}
				if (tileVec.at(selectedPos).getType() == king) {
					whiteTurn ? whiteKingPos = currentPos : blackKingPos = currentPos;
				}
				lastPiece = tileVec.at(selectedPos).getType();
				lastMoveStart = selectedPos;
				lastMoveEnd = currentPos;
				swap(tileVec.at(currentPos), tileVec.at(selectedPos));
				if (whiteTurn) {
					if (tileVec.at(currentPos).getType() == pawn && currentPos >= 56 && currentPos <= 63) {
						tileVec.at(currentPos).setType(queen);
						tileVec.at(currentPos).setMovement({ 1, -1,  7, -7, 8, -8, 9, -9 }, true);
					}
				}
				else {
					if (tileVec.at(currentPos).getType() == pawn && currentPos >= 0 && currentPos <= 7) {
						tileVec.at(currentPos).setType(queen);
						tileVec.at(currentPos).setMovement({ 1, -1,  7, -7, 8, -8, 9, -9 }, true);
					}
				}
				pieceSelected = false;
				
				(whiteTurn) ? updatePositions(piecePositions, whitePosList, blackPosList, selectedPos, currentPos)
							: updatePositions(piecePositions, blackPosList, whitePosList, selectedPos, currentPos);
				updateThreat();
				whiteTurn = (!whiteTurn);
			}
			else {
				pieceSelected = false;
			}
		}
	}

	bool checkGameOver() {
		bool gameOver = false;
		Team currentTeam =(whiteTurn) ? white : black;
		vector<int> threatenedTiles = (whiteTurn) ? blackThreat : whiteThreat;
		gameOver = (countTeamMoves() < 1);
		return gameOver;
	}
	void displayWinner() {
		if (!whiteTurn && isKingThreatened(whiteKingPos, blackKingPos, black, whiteThreat)) {
			wcout << "CHECKMATE" << endl
				<< "White Team Wins" << endl;
		}
		else if (whiteTurn && isKingThreatened(whiteKingPos, blackKingPos, white, blackThreat)) {
			wcout << "CHECKMATE" << endl
				<< "Black Team Wins" << endl;
		}
		else {
			wcout << "STALEMATE" << endl
				<< "Player has no possible moves." << endl;
		}
		wcout << "Press anything to return to the main menu" << endl;
		system("pause>nul");
	}

	void printBanner() {
		HANDLE hConsole = GetStdHandle(STD_OUTPUT_HANDLE);

		CONSOLE_SCREEN_BUFFER_INFO consoleInfo;
		GetConsoleScreenBufferInfo(hConsole, &consoleInfo);
		WORD saved_attributes = consoleInfo.wAttributes;

		int consoleWidth = consoleInfo.dwSize.X;

		SetConsoleTextAttribute(hConsole, BACKGROUND_BLUE | FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_BLUE | FOREGROUND_INTENSITY);                    
		wcout << "---------------------------------------------------" << endl
			  << "                                                   " << endl;
		wcout << BLACK_PAWN_CHAR << BLACK_ROOK_CHAR << " " << BLACK_KNIGHT_CHAR << " " 
			  << BLACK_BISHOP_CHAR << " " << BLACK_QUEEN_CHAR << " " << BLACK_KING_CHAR << " "
			  << " WELCOME TO THE CHESS GAME "
			  << WHITE_KING_CHAR << " " << WHITE_QUEEN_CHAR << " " << WHITE_BISHOP_CHAR << " " 
			  << WHITE_KNIGHT_CHAR << " " << WHITE_ROOK_CHAR << " " << WHITE_PAWN_CHAR << " " << endl;
		wcout << "                                                   " << endl
		      << "---------------------------------------------------" << endl;
		SetConsoleTextAttribute(hConsole, saved_attributes);
		wcout << endl;
	}
	void displayMenu(const vector<wstring>& menu, const int& selection) { // displays menu options, highlights current selection
		HANDLE console_color = GetStdHandle(STD_OUTPUT_HANDLE);
		for (int i = 0; i < menu.size(); ++i) {

			if (selection == i) {
				SetConsoleTextAttribute(console_color, 23);
				wcout << setw(10 + menu.at(i).size()) << setfill(L' ') << right << menu.at(i) << endl;
				SetConsoleTextAttribute(console_color, 15);
			}
			else {
				wcout << setw(10 + menu.at(i).size()) << setfill(L' ') << right << menu.at(i) << endl;
			}

		}
		wcout << endl << " Press enter to select" << endl << endl;
	}
	int selectMenu(const vector<wstring>& menuList) { // keeps track of user input for menu
		int menuSelection = 1;
		bool running = true;
		system("cls");
		while (running) {
			gotoxy(0, 0); // prevent flickering while navigating menu
			printBanner();
			displayMenu(menuList, menuSelection);
			system("pause>nul"); //wait for key
			if (GetAsyncKeyState(VK_DOWN) & 0x8000) {
				menuSelection == menuList.size() - 1 ? menuSelection : menuSelection++;
			}
			if (GetAsyncKeyState(VK_UP) & 0x8000) {
				menuSelection == 1 ? menuSelection : menuSelection--;
			}
			if (GetAsyncKeyState(VK_RETURN) & 0x8000) {
				running = false;
			}
		}
		return menuSelection;
	}
	bool mainMenu() {
		bool continueMenu = true;
		bool startGame = true;
		vector <wstring> menuVec{ L"MAIN MENU", L"Start Game", L"Exit" };
		while (continueMenu) {
			switch (selectMenu(menuVec)) {
			case 1:
				wcout << "Starting a new game..." << endl;
				continueMenu = false;
				break;
			case 2:
				wcout << "Exiting game." << endl;
				continueMenu = false;
				startGame = false;
				break;
			default:
				wcout << "Invalid selection, please try again." << endl;
				break;
			}
		}
		return startGame;
	}

	void updateDisplay()
	{
		ShowConsoleCursor(false); // rehides cursor if window is resized
		gotoxy(0, 0);
		printBoard();
	}
};
#endif
