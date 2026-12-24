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
#define BM_SUB_Y (50*BM_U)
#define BM_SUB_SCALE BM_U

/* Up to six rows with fixed spacing. Geometry is identical in every menu.
   Rows end at 62+21*5+17 = 184, leaving >=8 units before the footer line. */
#define BM_ROW_MAX 6
#define BM_ROW_Y(i) ((62+21*(i))*BM_U)
#define BM_ROW_H (17*BM_U)
#define BM_ROW_X (64*BM_U)
#define BM_ROW_W (192*BM_U)
#define BM_ROW_BAR_W (2*BM_U)
#define BM_ROW_DOT_X (70*BM_U)
#define BM_ROW_DOT_Y(i) (BM_ROW_Y(i)+(BM_ROW_H-BM_ROW_DOT_W)/2)
#define BM_ROW_DOT_W (3*BM_U)
#define BM_ROW_TEXT_X (78*BM_U)
#define BM_ROW_TEXT_DY (5*BM_U)
#define BM_ROW_SCALE BM_U

/* Denser variant for long list pages (e.g. the mines map-size picker).
   Eight rows end at 62+16*7+14 = 188, never touching the footer. */
#define BM_LIST_ROW_Y(i) ((62+16*(i))*BM_U)
#define BM_LIST_ROW_H (14*BM_U)
#define BM_LIST_ROW_TEXT_DY (3*BM_U)

/* Reserved footer band: divider + A/B hint. Both are derived from the panel
   bottom so the hint can never land on the divider or on the panel border.
   Font is 5x7 at scale BM_U, so the hint occupies BM_HINT_Y .. +7*BM_U. */
#define BM_FOOTER_H (24*BM_U)
#define BM_LINE_X (64*BM_U)
#define BM_LINE_Y (BM_PANEL_BOTTOM-BM_FOOTER_H)
#define BM_LINE_W (192*BM_U)
#define BM_LINE_H BM_U
#define BM_HINT_X (BM_LINE_X+2*BM_U)
#define BM_HINT_Y (BM_LINE_Y+BM_LINE_H+4*BM_U)
#define BM_HINT_SCALE BM_U
#define BM_HINT "A SELECT  B BACK"
/* Bottom of the hint: BM_LINE_Y+12*BM_U = 204*BM_U; the tightest inner
   border (panel inset of 4) ends at 212*BM_U, leaving 8*BM_U of padding. */
#define BM_HINT_BOTTOM (BM_HINT_Y+7*BM_HINT_SCALE)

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
