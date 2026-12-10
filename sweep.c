#include <stdio.h>
#include <windows.h>
#include <stdint.h>

#define MAX_WIDTH	32
#define MAX_HEIGHT	32

#define BASEADDR 0x01000000
#define OFFSET_GRID_START	(BASEADDR+0x5361) // First playable cell to x565e
// Entire buffer: x5360-x565f

// Game state, mirrored (readonly?): uint32_t: Gamemode, (a4)#mines, (a8)height, (ac)width.
#define OFFSET_GAME_STATE	(BASEADDR+0x56A0)
#define GI_SIZE 4

// #define BYTE_BORDER 0x10

enum { // Game types.
	GAME_BEGINNER		= 0,
	GAME_INTERMEDIATE	= 1,
	GAME_EXPERT			= 2,
	GAME_CUSTOM			= 3
};

enum { // LEFT NIBBLE: Tile states (what is behind).
	STILE_UNKNOWN	= 0x00, // Not calculated yet, not ready to be displayed.
	STILE_VISIBLE	= 0x40, // Calculated, ready to be displayed.
	STILE_BOMB		= 0X80	// Bomb.
};

enum { // RIGHT NIBBLE: Tile visibility (what is shown).
	VTILE_COVERED 			= 0x0F, // Hides tile.
	VTILE_FLAG_COVERED		= 0x0E, // Mark with a flag.
	VTILE_QUESTION_COVERED	= 0x0D, // Mark with a question mark.
	VTILE_EXPLODED		= 0x0C, // Bomb on a red background.
	VTILE_CROSSED 		= 0x0B, // Crossed out bomb.
	VTILE_UNEXPLODED	= 0x0A,	// Plain bomb.
	VTILE_QUESTION		= 0X09,
	VTILE_8		= 0X08,	// 8 light grey.
	VTILE_7		= 0X07, // 7 black.
	VTILE_6		= 0X06,	// 6 cyan.
	VTILE_5		= 0X05, // 5 dark red.
	VTILE_4		= 0X04, // 4 dark blue.
	VTILE_3		= 0X03, // 3 red.
	VTILE_2		= 0X02, // 2 green.
	VTILE_1		= 0X01,	// 1 blue.
	VTILE_0		= 0X00	// 0 clear.
};

enum { // Exit codes.
	ERR_NOTRUNNING	= 1,
	ERR_FAILEDPROC	= 2,
	ERR_NOMEM		= 3
};


int main() {
	HWND hwnd = FindWindowA("Minesweeper", NULL);
	if (!hwnd) { return ERR_NOTRUNNING; }

	DWORD pid = 0;
	GetWindowThreadProcessId(hwnd, &pid);
	HANDLE proc = OpenProcess(
			PROCESS_VM_READ | PROCESS_VM_WRITE | PROCESS_VM_OPERATION,
			FALSE,
			pid
	);
	if (!proc) { return ERR_FAILEDPROC; }

	int32_t gameInfo[GI_SIZE] = {0}; // Type, mines, height, width.
	int32_t width = 0;
	int32_t height = 0;
	ReadProcessMemory(proc, (const void *)OFFSET_GAME_STATE, &gameInfo, sizeof(int32_t)*GI_SIZE, NULL);

	height = gameInfo[2];
	width = gameInfo[3];
	
	uint8_t *grid = malloc(sizeof(uint8_t) * (MAX_WIDTH*height));
	if (!grid) {
		CloseHandle(proc);
		return ERR_NOMEM;
	}

	ReadProcessMemory(proc, (const void *)OFFSET_GRID_START, grid, sizeof(uint8_t)*MAX_WIDTH*height, NULL);

	int32_t index = 0;
	for (int32_t y = 0; y < height; y++) {
		for (int32_t x = 0; x < width; x++) {
			index = y*MAX_WIDTH+x;
			
			if ( !(grid[index]&STILE_BOMB) ) { continue; }
			grid[index] = (uint8_t)(STILE_BOMB | VTILE_EXPLODED);
		}
	}

	WriteProcessMemory(proc, (void *)OFFSET_GRID_START, grid, sizeof(uint8_t)*MAX_WIDTH*height, NULL);
	InvalidateRect(hwnd, NULL, FALSE);
	free(grid);
	CloseHandle(proc);
	return 0;
}

