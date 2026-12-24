/* BrickUI unified menu specification v1.
 * Shared by the five TrimUI Brick / NextUI games in this collection.
 * Define BRICK_MENU_UNIT to 1 for a 320x240 logical screen, or 2 for 640x480,
 * before including this header. Every menu uses the same panel geometry, row
 * slots, labels and handheld button map so the collection feels like one UI.
 */
#ifndef BRICK_MENU_H
#define BRICK_MENU_H

#ifndef BRICK_MENU_UNIT
#define BRICK_MENU_UNIT 1
#endif
#define BM_U BRICK_MENU_UNIT

/* Fixed panel: 65% of the screen width, 80% of the height, centred.
   The panel never changes size with the number of items. */
#define BM_PANEL_X (56*BM_U)
#define BM_PANEL_Y (24*BM_U)
#define BM_PANEL_W (208*BM_U)
#define BM_PANEL_H (192*BM_U)
#define BM_PANEL_RIGHT (BM_PANEL_X+BM_PANEL_W)
#define BM_PANEL_BOTTOM (BM_PANEL_Y+BM_PANEL_H)

#define BM_TITLE_X (66*BM_U)
#define BM_TITLE_Y (32*BM_U)
#define BM_TITLE_SCALE (2*BM_U)
#define BM_SUB_X (66*BM_U)
#define BM_SUB_Y (52*BM_U)
#define BM_SUB_SCALE BM_U

/* Up to six rows with fixed spacing. Geometry is identical in every menu. */
#define BM_ROW_MAX 6
#define BM_ROW_Y(i) ((66+23*(i))*BM_U)
#define BM_ROW_H (19*BM_U)
#define BM_ROW_X (64*BM_U)
#define BM_ROW_W (192*BM_U)
#define BM_ROW_BAR_W (2*BM_U)
#define BM_ROW_DOT_X (70*BM_U)
#define BM_ROW_DOT_Y(i) (BM_ROW_Y(i)+8*BM_U)
#define BM_ROW_DOT_W (3*BM_U)
#define BM_ROW_TEXT_X (78*BM_U)
#define BM_ROW_TEXT_DY (6*BM_U)
#define BM_ROW_SCALE BM_U

/* Denser variant for long list pages (e.g. the mines map-size picker). */
#define BM_LIST_ROW_Y(i) ((66+16*(i))*BM_U)
#define BM_LIST_ROW_H (14*BM_U)
#define BM_LIST_ROW_TEXT_DY (3*BM_U)

#define BM_LINE_X (64*BM_U)
#define BM_LINE_Y (202*BM_U)
#define BM_LINE_W (192*BM_U)
#define BM_LINE_H BM_U
#define BM_HINT_X (66*BM_U)
#define BM_HINT_Y (207*BM_U)
#define BM_HINT_SCALE BM_U
#define BM_HINT "A SELECT  B BACK"

/* Fixed slot order: main action, sound, music, secondary action, then EXIT.
   EXIT is always the last row, so its index is count-1. */
#define BM_SLOT_MAIN 0
#define BM_SLOT_SOUND 1
#define BM_SLOT_MUSIC 2
#define BM_SLOT_ALT 3
#define BM_EXIT_INDEX(count) ((count)-1)

#define BM_LABEL_START "START"
#define BM_LABEL_RESUME "RESUME"
#define BM_LABEL_RETRY "RETRY"
#define BM_LABEL_RESTART "RESTART"
#define BM_LABEL_TITLE "TITLE"
#define BM_LABEL_EXIT "EXIT"
#define BM_LABEL_SOUND_ON "SOUND ON"
#define BM_LABEL_SOUND_OFF "SOUND OFF"
#define BM_LABEL_MUSIC_ON "MUSIC ON"
#define BM_LABEL_MUSIC_OFF "MUSIC OFF"

/* Raw tg5040 button indices. A/START confirm, B/SELECT/MENU go back. */
#define BM_BTN_A 1
#define BM_BTN_B 0
#define BM_BTN_SELECT 6
#define BM_BTN_START 7
#define BM_BTN_MENU 8
#define BM_AXIS_THRESHOLD 18000

#endif
