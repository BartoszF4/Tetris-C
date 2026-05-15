# Tetris in C

A terminal-based implementation of the classic Tetris game written in C, utilizing the Simple Graphics Library (SGL). Developed as a university project for the Programming and Data Structures course.

## Features
* Standard 10x20 game field.
* Fully responsive controls (no jumping or freezing of pieces during movement).
* Implemented collision detection and boundary checks.
* Dynamic game speed and "Game Over" state handling.

## Controls
* **Left / Right Arrow**: Move piece
* **Down Arrow**: Accelerate falling
* **Space**: Rotate piece
* **Enter / Escape**: Quit game (when finished)

## Compilation
Use the provided `makefile` to compile the project. The program is strictly checked for boundary errors using UndefinedBehaviorSanitizer.
