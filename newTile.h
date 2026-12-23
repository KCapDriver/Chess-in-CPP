#ifndef TILE_H
#define TILE_H

#include <vector>
#include <fcntl.h>
#include "cursor.h"

#ifdef _WIN32
    #include <io.h>
#endif

using namespace std;

const wchar_t EMPTY_CHAR = L'\u00A0';
const wchar_t WHITE_KING_CHAR = L'\u2654';
const wchar_t WHITE_QUEEN_CHAR = L'\u2655';
const wchar_t WHITE_ROOK_CHAR = L'\u2656';
const wchar_t WHITE_BISHOP_CHAR = L'\u2657';
const wchar_t WHITE_KNIGHT_CHAR = L'\u2658';
const wchar_t WHITE_PAWN_CHAR = L'\u2659';

const wchar_t BLACK_KING_CHAR = L'\u265A';
const wchar_t BLACK_QUEEN_CHAR = L'\u265B';
const wchar_t BLACK_ROOK_CHAR = L'\u265C';
const wchar_t BLACK_BISHOP_CHAR = L'\u265D';
const wchar_t BLACK_KNIGHT_CHAR = L'\u265E';
//const wchar_t BLACK_PAWN_CHAR = L'\u265F';  // BLACK PAWN IS A DIFFERENT SIZE
const wchar_t BLACK_PAWN_CHAR = L'\u2659';  // Using white pawn instead

enum Type { blank, knight, bishop, pawn, rook, king, queen };
enum Team { white, black, teamless };

class Tile : public Cursor
{
protected:
	Type type;
	Team team;
	vector<int> movements;
	bool continuousMove;

public:
	Tile() {
		type = blank;
		team = teamless;
		continuousMove = false;
	}
	void setType(Type newType) { type = newType; }
	void setTile(Team newTeam, Type newType) { type = newType; team = newTeam; }
	void setTeam(Team newTeam) { team = newTeam; }
	void setMovement(vector<int> newMovement, bool contM) { movements = newMovement; continuousMove = contM; }
	wchar_t showTile() {
		wchar_t shownChar = L'X';
		switch (type) {
			case blank:
				shownChar = EMPTY_CHAR;
				movements.clear();
				break;
			case knight:
				shownChar = (team == white) ? WHITE_KNIGHT_CHAR : BLACK_KNIGHT_CHAR;
				break;
			case bishop:
				shownChar = (team == white) ? WHITE_BISHOP_CHAR : BLACK_BISHOP_CHAR;
				break;
			case pawn:
				shownChar = (team == white) ? WHITE_PAWN_CHAR : BLACK_PAWN_CHAR;
				break;
			case rook:
				shownChar = (team == white) ? WHITE_ROOK_CHAR : BLACK_ROOK_CHAR;
				break;
			case king:
				shownChar = (team == white) ? WHITE_KING_CHAR : BLACK_KING_CHAR;
				break;
			case queen:
				shownChar = (team == white) ? WHITE_QUEEN_CHAR : BLACK_QUEEN_CHAR;
				break;
		}
		return shownChar;
	}
	vector<int> getMovement() const { return movements; }
	bool contMove() const { return continuousMove; }
	Team getTeam() { return team; }
	Type getType() const { return type; }
};
#endif
