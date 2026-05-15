#include "pieces.h"
#include "primlib.h"
#include <stdbool.h>
#include <stdlib.h>
#include <time.h>

#define PIECE_TYPES_COUNT 7
#define PIECE_DIMENSION 4
#define GRID_COLUMNS 18
#define GRID_ROWS 37
#define FALL_SPEED_MS 800
#define REFRESH_DELAY_MS 15
#define SLIDE_SPEED_MS 60
#define ROTATION_COUNT 4
#define BORDER_THICKNESS 2
#define NEXT_PIECE_OFFSET_X 50
#define NEXT_PIECE_OFFSET_Y 50
#define TEXT_OFFSET_Y 30
#define TEXT_OFFSET_X 70
#define EMPTY_CELL 0
#define OCCUPIED_CELL 1
#define PIVOT_CELL 2

typedef struct {
	int type;
	int rotation;
	int gridX;
	int gridY;
} TetrisPiece;

typedef struct {
	int board[GRID_ROWS][GRID_COLUMNS];
	int screenStartX;
	int screenStartY;
	int screenEndX;
	int screenEndY;
} GameBoard;

GameBoard mainBoard;
TetrisPiece activePiece;
TetrisPiece upcomingPiece;
bool isGameOver = false;
int previousDropTime = 0;
int pieceSize = 30;
bool wasSpacePressed = false;
bool wasDownPressed = false;
int nextMoveTime = 0;
bool checkCollision(int pieceType, int pieceRotation, int targetX, int targetY)
{
	for (int row = 0; row < PIECE_DIMENSION; row++) {
		for (int col = 0; col < PIECE_DIMENSION; col++) {
			if (pieces[pieceType][pieceRotation][row][col]) {
				int boardX = targetX + col;
				int boardY = targetY + row;
				if (boardX < 0 || boardX >= GRID_COLUMNS ||
					boardY >= GRID_ROWS) {
					return true;
				}
				if (boardY >= 0 && mainBoard.board[boardY][boardX]) {
					return true;
				}
			}
		}
	}
	return false;
}
void spawnNewPiece()
{
	activePiece = upcomingPiece;
	activePiece.gridX = (GRID_COLUMNS / 2) - 1;
	activePiece.gridY = 0;
	upcomingPiece.type = rand() % PIECE_TYPES_COUNT;
	upcomingPiece.rotation = 0;
	upcomingPiece.gridX = 0;
	upcomingPiece.gridY = 0;
	if (checkCollision(activePiece.type, activePiece.rotation,
					   activePiece.gridX, activePiece.gridY)) {
		isGameOver = true;
	}
}
bool findPivotOffset(int pieceType, int pieceRotation, int* offsetX,
					 int* offsetY)
{
	for (int row = 0; row < PIECE_DIMENSION; row++) {
		for (int col = 0; col < PIECE_DIMENSION; col++) {
			if (pieces[pieceType][pieceRotation][row][col] == PIVOT_CELL) {
				*offsetX = col;
				*offsetY = row;
				return true;
			}
		}
	}
	return false;
}
void rotateActivePiece()
{
	int previousRotation = activePiece.rotation;
	int nextRotation = (activePiece.rotation + 1) % ROTATION_COUNT;
	int oldPivotX, oldPivotY;
	findPivotOffset(activePiece.type, previousRotation, &oldPivotX, &oldPivotY);
	int newPivotX, newPivotY;
	findPivotOffset(activePiece.type, nextRotation, &newPivotX, &newPivotY);
	int targetX = activePiece.gridX + oldPivotX - newPivotX;
	int targetY = activePiece.gridY + oldPivotY - newPivotY;
	if (!checkCollision(activePiece.type, nextRotation, targetX, targetY)) {
		activePiece.rotation = nextRotation;
		activePiece.gridX = targetX;
		activePiece.gridY = targetY;
	}
}
void freezeActivePiece()
{
	for (int row = 0; row < PIECE_DIMENSION; row++) {
		for (int col = 0; col < PIECE_DIMENSION; col++) {
			if (pieces[activePiece.type][activePiece.rotation][row][col]) {
				int boardY = activePiece.gridY + row;
				int boardX = activePiece.gridX + col;
				if (boardY >= 0) {
					mainBoard.board[boardY][boardX] = OCCUPIED_CELL;
				}
			}
		}
	}
	spawnNewPiece();
}
void moveActivePiece(int deltaX, int deltaY)
{
	if (!checkCollision(activePiece.type, activePiece.rotation,
						activePiece.gridX + deltaX,
						activePiece.gridY + deltaY)) {
		activePiece.gridX += deltaX;
		activePiece.gridY += deltaY;
	}
	else if (deltaY == 1) {
		freezeActivePiece();
	}
}
void dropPieceOneRow()
{
	moveActivePiece(0, 1);
}
void dropPieceToBottom()
{
	while (!checkCollision(activePiece.type, activePiece.rotation,
						   activePiece.gridX, activePiece.gridY + 1)) {
		activePiece.gridY++;
	}
	moveActivePiece(0, 1);
}
bool isRowCompletelyFull(int rowIndex)
{
	for (int col = 0; col < GRID_COLUMNS; col++) {
		if (mainBoard.board[rowIndex][col] == EMPTY_CELL) {
			return false;
		}
	}
	return true;
}
void clearSpecificRow(int rowIndex)
{
	for (int row = rowIndex; row > 0; row--) {
		for (int col = 0; col < GRID_COLUMNS; col++) {
			mainBoard.board[row][col] = mainBoard.board[row - 1][col];
		}
	}
	for (int col = 0; col < GRID_COLUMNS; col++) {
		mainBoard.board[0][col] = EMPTY_CELL;
	}
}
void clearCompletedLines()
{
	for (int row = GRID_ROWS - 1; row >= 0; row--) {
		if (isRowCompletelyFull(row)) {
			clearSpecificRow(row);
			row++;
		}
	}
}
void drawGameBordersAndBlocks()
{
	gfx_filledRect(0, 0, gfx_screenWidth(), gfx_screenHeight(), BLACK);
	gfx_line(mainBoard.screenStartX - 1, mainBoard.screenStartY,
			 mainBoard.screenStartX - 1, mainBoard.screenEndY, YELLOW);
	gfx_line(mainBoard.screenEndX, mainBoard.screenStartY, mainBoard.screenEndX,
			 mainBoard.screenEndY, YELLOW);
	for (int row = 0; row < GRID_ROWS; row++) {
		for (int col = 0; col < GRID_COLUMNS; col++) {
			if (mainBoard.board[row][col] == OCCUPIED_CELL) {
				int screenX = mainBoard.screenStartX + col * pieceSize;
				int screenY = mainBoard.screenStartY + row * pieceSize;
				gfx_filledRect(screenX, screenY, screenX + pieceSize,
							   screenY + pieceSize, RED);
			}
		}
	}
}
void drawActivePiece()
{
	for (int row = 0; row < PIECE_DIMENSION; row++) {
		for (int col = 0; col < PIECE_DIMENSION; col++) {
			int currentCellState =
				pieces[activePiece.type][activePiece.rotation][row][col];
			if (currentCellState) {
				int screenX = mainBoard.screenStartX +
							  (activePiece.gridX + col) * pieceSize;
				int screenY = mainBoard.screenStartY +
							  (activePiece.gridY + row) * pieceSize;
				if (currentCellState == PIVOT_CELL) {
					gfx_filledRect(screenX, screenY, screenX + pieceSize,
								   screenY + pieceSize, YELLOW);
				}
				else {
					gfx_filledRect(screenX, screenY, screenX + pieceSize,
								   screenY + pieceSize, GREEN);
				}
			}
		}
	}
}
void drawUpcomingPiece()
{
	int startX = mainBoard.screenEndX + NEXT_PIECE_OFFSET_X;
	int startY = mainBoard.screenStartY + NEXT_PIECE_OFFSET_Y;
	gfx_textout(startX, startY - TEXT_OFFSET_Y, "Next:", WHITE);
	for (int row = 0; row < PIECE_DIMENSION; row++) {
		for (int col = 0; col < PIECE_DIMENSION; col++) {
			int currentCellState =
				pieces[upcomingPiece.type][upcomingPiece.rotation][row][col];
			if (currentCellState) {
				int screenX = startX + col * pieceSize;
				int screenY = startY + row * pieceSize;
				if (currentCellState == PIVOT_CELL) {
					gfx_filledRect(screenX, screenY, screenX + pieceSize,
								   screenY + pieceSize, YELLOW);
				}
				else {
					gfx_filledRect(screenX, screenY, screenX + pieceSize,
								   screenY + pieceSize, GREEN);
				}
			}
		}
	}
}
void clearPendingKeys()
{
	while (gfx_pollkey() != -1) {
	}
}
void handleExitInput()
{
	if (gfx_isKeyDown(SDLK_ESCAPE)) {
		exit(0);
	}
}
void handleRotationInput()
{
	if (gfx_isKeyDown(SDLK_SPACE)) {
		if (!wasSpacePressed) {
			rotateActivePiece();
			wasSpacePressed = true;
		}
	}
	else {
		wasSpacePressed = false;
	}
}
void handleDropInput()
{
	if (gfx_isKeyDown(SDLK_DOWN)) {
		if (!wasDownPressed) {
			dropPieceToBottom();
			wasDownPressed = true;
		}
	}
	else {
		wasDownPressed = false;
	}
}
void handleHorizontalMovementInput(int currentTime)
{
	if (gfx_isKeyDown(SDLK_LEFT)) {
		if (currentTime >= nextMoveTime) {
			moveActivePiece(-1, 0);
			nextMoveTime = currentTime + SLIDE_SPEED_MS;
		}
	}
	else if (gfx_isKeyDown(SDLK_RIGHT)) {
		if (currentTime >= nextMoveTime) {
			moveActivePiece(1, 0);
			nextMoveTime = currentTime + SLIDE_SPEED_MS;
		}
	}
	else {
		nextMoveTime = 0;
	}
}
void handlePlayerInput()
{
	int currentTime;
	clearPendingKeys();
	if (isGameOver) {
		return;
	}
	currentTime = SDL_GetTicks();
	handleExitInput();
	handleRotationInput();
	handleDropInput();
	handleHorizontalMovementInput(currentTime);
}
void initializeGameEnvironment()
{
	for (int row = 0; row < GRID_ROWS; row++) {
		for (int col = 0; col < GRID_COLUMNS; col++) {
			mainBoard.board[row][col] = EMPTY_CELL;
		}
	}
	int margin = 60;
	int hSize = (gfx_screenHeight() - margin) / GRID_ROWS;
	int wSize = (gfx_screenWidth() / 2) / GRID_COLUMNS;
	pieceSize = (hSize < wSize) ? hSize : wSize;
	int gridPixelWidth = pieceSize * GRID_COLUMNS;
	int gridPixelHeight = pieceSize * GRID_ROWS;
	mainBoard.screenStartX = (gfx_screenWidth() - gridPixelWidth) / 2;
	mainBoard.screenStartY =
		gfx_screenHeight() - gridPixelHeight - (margin / 2);
	mainBoard.screenEndX = mainBoard.screenStartX + gridPixelWidth;
	mainBoard.screenEndY = mainBoard.screenStartY + gridPixelHeight;
	upcomingPiece.type = rand() % PIECE_TYPES_COUNT;
	upcomingPiece.rotation = 0;
	spawnNewPiece();
}
int main(int argc, char* argv[])
{
	if (gfx_init()) {
		exit(3);
	}
	srand(time(NULL));
	initializeGameEnvironment();
	while (true) {
		if (isGameOver) {
			gfx_textout((gfx_screenWidth() / 2) - TEXT_OFFSET_X,
						gfx_screenHeight() / 2,
						"Game Over! Press Enter or ESC.", RED);
			gfx_updateScreen();
			while (gfx_pollkey() != -1) {
			}
			if (gfx_isKeyDown(SDLK_ESCAPE) || gfx_isKeyDown(SDLK_RETURN)) {
				exit(0);
			}
			SDL_Delay(REFRESH_DELAY_MS);
			continue;
		}
		handlePlayerInput();
		int currentTimerValue = SDL_GetTicks();
		if (currentTimerValue - previousDropTime > FALL_SPEED_MS) {
			dropPieceOneRow();
			previousDropTime = currentTimerValue;
		}
		clearCompletedLines();
		drawGameBordersAndBlocks();
		drawActivePiece();
		drawUpcomingPiece();
		gfx_updateScreen();
		SDL_Delay(REFRESH_DELAY_MS);
	}
	return 0;
}
