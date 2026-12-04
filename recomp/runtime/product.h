// The names this PC version goes by, in one place. tools/install/product.py holds the same names for the
// installer; keep the two in step.
#pragma once

#define GAME_NAME      "Fatal Fury: Wild Ambition" // the arcade game: window title, error boxes, file headers
#define GAME_NAME_CAPS "FATAL FURY: WILD AMBITION" // the pause menu's heading
// The pause menu's colours (0xRRGGBBAA): the slanted strip on the left, the bright accent (its edge, the chosen
// section, values), the accent's darker end, and text drawn on the accent. Fatal Fury: red and gold.
#define MENU_STRIP     0xB3121BFFu
#define MENU_ACCENT    0xFFD84AFFu
#define MENU_ACCENT2   0xF29D05FFu
#define MENU_INK       0x1A0B00FFu
#define PRODUCT_NAME   "ReFury"                    // this PC version (the name its owner chose)
#define ROM_SET        "fatfurwa"                  // the MAME set, and the folder its ROMs sit in under roms/
#define LOG_NAME       "fatfurwa.log"              // next to the exe; the run before is kept as LOG_OLD_NAME
#define LOG_OLD_NAME   "fatfurwa.old.log"

// The part of the board's 512x448 picture that is shown: rows PICTURE_TOP to PICTURE_TOP + PICTURE_H - 1.
// Fatal Fury: Wild Ambition shows 432 lines from row 16 (tcram 0x04 = 0000 0010, 0x08 = 0200 01B0; MAME
// hng64_v.cpp, which sizes its screen from these); the other HNG64 games show all 448 from row 0.
// The game draws into the whole 448-line picture as MAME does; only the window, the frame dumps and the
// enhanced renderer use this part.
#define PICTURE_TOP    16
#define PICTURE_H      432

// The board's frame rate. MAME gives Fatal Fury: Wild Ambition 61.651673 Hz (hng64_v.cpp, "not verified"),
// on the idea that fewer lines are a faster frame. But its timing register (tcram 0x00 = 0007 00E4) is the
// same as Beast Busters 2nd Nightmare's, a 448-line game at 59.43 Hz: only the shown part of the raster
// differs (it starts 16 lines lower and is 16 shorter), so the frame takes as long. The game's own fight
// clock counts 60 frames a second. Until a real board is measured: the HNG64's usual 59.43 Hz.
#define FRAME_HZ       59.430077
#define FRAME_HZ_TEXT  "59.43"
