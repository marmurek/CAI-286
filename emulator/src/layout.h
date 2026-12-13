/* Element positions on the board photo, in pixels of the 726x1000 reference
 * image (emulator/assets/board.jpg). Images of another size are mapped by
 * scaling these coordinates. */
#ifndef LAYOUT_H
#define LAYOUT_H

#define REF_W 726
#define REF_H 1000

/* LED matrix: 8 columns, 16 rows (LED1 on top, LED2 below). */
#define MTX_X0 113.0      /* center of the leftmost column */
#define MTX_DX 37.9       /* column pitch */
#define MTX_Y0_TOP 54.0   /* center of screen row 0 (LED1) */
#define MTX_Y0_BOT 369.0  /* center of screen row 8 (LED2) */
#define MTX_DY 38.0       /* row pitch inside one module */
#define MTX_CELL 31.0     /* lit square size */

/* 3-digit 7-segment display (LED3). */
#define SMG_BOX_X 420.0
#define SMG_BOX_Y 33.0
#define SMG_BOX_W 214.0
#define SMG_BOX_H 84.0
#define SMG_DIGIT_X0 465.0  /* center of the first digit */
#define SMG_DIGIT_DX 66.0
#define SMG_DIGIT_Y 75.0
#define SMG_DIGIT_W 42.0
#define SMG_DIGIT_H 62.0
#define SMG_SEG_T 8.0

/* Buttons: center and radius of the red caps. */
#define BTN_R 58.0
#define BTN_UP_X 225.0     /* S2, P3.2 */
#define BTN_UP_Y 738.0
#define BTN_LEFT_X 103.0   /* S3, P3.0 */
#define BTN_LEFT_Y 822.0
#define BTN_RIGHT_X 347.0  /* S4, P3.3 */
#define BTN_RIGHT_Y 822.0
#define BTN_DOWN_X 225.0   /* S6, P3.6 */
#define BTN_DOWN_Y 905.0
#define BTN_OK_X 625.0     /* S5, P3.7 */
#define BTN_OK_Y 816.0

/* Buzzer LS1. */
#define BUZZER_X 485.0
#define BUZZER_Y 815.0
#define BUZZER_R 42.0

#endif
