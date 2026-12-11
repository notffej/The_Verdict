
/* ============================================================================
 *  FILE        : ui.h
 *  PROJECT     : THE VERDICT - A Detective Mystery Game
 *
 *  PURPOSE
 *  -------
 *  Declares reusable drawing and sound helpers used throughout the game:
 *      1. Clickable buttons
 *      2. Automatically wrapped paragraphs
 *      3. Typing-animation text
 *      4. Screen title bars
 *      5. UI sound effects
 *
 *  These functions are implemented in ui.c to maintain a consistent
 *  appearance across screens and keep game.c organized.
 *
 *  INCLUDED BY : game.c, ui.c
 *  DEPENDS ON  : raylib.h, stdbool.h
 * ========================================================================= */

#ifndef UI_H
#define UI_H

#include <stdbool.h>
#include "raylib.h"


/* ============================================================================
 *  SECTION 1: MACROS
 * ========================================================================= */

/* Creates a raylib Rectangle using its position and dimensions. */
#define BTN(x, y, w, h) ((Rectangle){ (x), (y), (w), (h) })


/* ============================================================================
 *  SECTION 2: FUNCTION PROTOTYPES
 * ========================================================================= */

/*
 * Draws a clickable button with centered text.
 *
 * The button changes color when the mouse cursor hovers over it.
 *
 * Parameters:
 *      rectangle : position and dimensions of the button
 *      label     : text displayed inside the button
 *
 * Returns:
 *      true  if the player clicks the button
 *      false otherwise
 */
bool draw_button(Rectangle rectangle, const char *label);


/*
 * Draws a paragraph with automatic word wrapping.
 *
 * Parameters:
 *      text      : paragraph to display
 *      x         : horizontal starting position
 *      y         : vertical starting position
 *      max_width : maximum width of each line in pixels
 *      font_size : size of the text
 *      color     : color of the text
 *
 * Returns:
 *      The y-coordinate immediately below the last line drawn.
 */
int draw_text_wrapped(
    const char *text,
    int x,
    int y,
    int max_width,
    int font_size,
    Color color
);


/*
 * Draws a paragraph with automatic word wrapping and a typing animation.
 *
 * Parameters:
 *      text          : paragraph to display
 *      x             : horizontal starting position
 *      y             : vertical starting position
 *      max_width     : maximum width of each line in pixels
 *      font_size     : size of the text
 *      color         : color of the text
 *      visible_chars : number of characters currently displayed
 *
 * Returns:
 *      The y-coordinate immediately below the last line drawn.
 */
int draw_text_wrapped_typed(
    const char *text,
    int x,
    int y,
    int max_width,
    int font_size,
    Color color,
    int visible_chars
);


/*
 * Draws the title bar at the top of the current screen.
 *
 * Parameters:
 *      title : text displayed in the center of the header
 */
void draw_header(const char *title);


/* ============================================================================
 *  SECTION 3: UI SOUND FUNCTION PROTOTYPES
 * ========================================================================= */

/*
 * Initializes and loads the UI sound effects.
 *
 * Parameters:
 *      None
 *
 * Returns:
 *      None
 */
void init_ui_sounds(void);


/*
 * Unloads the UI sound effects.
 *
 * Parameters:
 *      None
 *
 * Returns:
 *      None
 */
void unload_ui_sounds(void);


/*
 * Plays the UI click sound.
 *
 * Parameters:
 *      None
 *
 * Returns:
 *      None
 */
void play_click(void);

#endif /* UI_H */
