
/* ============================================================================
 *  FILE        : ui.c
 *  PROJECT     : THE VERDICT - A Detective Mystery Game
 *
 *  PURPOSE
 *  -------
 *  Implements reusable drawing and sound functions declared in ui.h:
 *      1. Clickable buttons
 *      2. Automatically wrapped paragraphs
 *      3. Typing-animation text
 *      4. Screen title headers
 *      5. UI click sound effects
 *
 *  DEPENDS ON : ui.h, game.h, raylib.h, stdio.h, string.h
 * ========================================================================= */

#include <stdio.h>
#include <string.h>
#include "raylib.h"
#include "game.h"
#include "ui.h"


/* ============================================================================
 *  SECTION 1: UI SOUND VARIABLES
 * ========================================================================= */

/* Stores the click sound and whether it was successfully loaded. */
static Sound click_sound;
static int click_loaded = 0;


/* ============================================================================
 *  SECTION 2: UI SOUND FUNCTIONS
 * ========================================================================= */

/*
 * Initializes and loads the UI click sound.
 *
 * Parameters:
 *      None
 *
 * Returns:
 *      None
 */
void init_ui_sounds(void)
{
    click_sound = LoadSound("assets/sounds/click.wav");

    /* Check whether the sound was successfully loaded. */
    if (click_sound.frameCount > 0)
    {
        SetSoundVolume(click_sound, 0.5f);
        click_loaded = 1;
    }
    else
    {
        click_loaded = 0;
        TraceLog(LOG_WARNING, "Failed to load UI click sound.");
    }
}


/*
 * Unloads the UI click sound from memory.
 *
 * Parameters:
 *      None
 *
 * Returns:
 *      None
 */
void unload_ui_sounds(void)
{
    if (click_loaded)
    {
        UnloadSound(click_sound);
        click_loaded = 0;
    }
}


/*
 * Plays the UI click sound if it has been loaded.
 *
 * Parameters:
 *      None
 *
 * Returns:
 *      None
 */
void play_click(void)
{
    if (click_loaded)
    {
        PlaySound(click_sound);
    }
}


/* ============================================================================
 *  SECTION 3: BUTTON DRAWING
 * ========================================================================= */

/*
 * Draws a button and checks whether the player clicks it.
 *
 * Mouse coordinates are converted into the virtual game screen's coordinate
 * system so button detection remains accurate when the window is resized
 * or displayed in fullscreen mode.
 *
 * The text automatically becomes smaller if it is too wide for the button.
 *
 * Parameters:
 *      rectangle : position and dimensions of the button
 *      label     : text displayed inside the button
 *
 * Returns:
 *      true if the player clicks the button
 *      false otherwise
 */
bool draw_button(Rectangle rectangle, const char *label)
{
    Vector2 mouse_position = GetMousePosition();

    /* Calculate the scaling applied to the virtual game screen. */
    float scale_x = (float)GetScreenWidth() / SCREEN_W;
    float scale_y = (float)GetScreenHeight() / SCREEN_H;

    float scale = (scale_x < scale_y) ? scale_x : scale_y;

    /* Calculate the offsets used to center the virtual game screen. */
    float offset_x = (GetScreenWidth() - SCREEN_W * scale) / 2.0f;
    float offset_y = (GetScreenHeight() - SCREEN_H * scale) / 2.0f;

    /* Convert the mouse position into virtual game coordinates. */
    mouse_position.x = (mouse_position.x - offset_x) / scale;
    mouse_position.y = (mouse_position.y - offset_y) / scale;

    /* Check whether the mouse cursor is inside the button. */
    bool is_hovered =
        CheckCollisionPointRec(mouse_position, rectangle);

    /* Change the button color depending on the hover state. */
    Color background_color = is_hovered
        ? (Color){90, 110, 160, 255}
        : (Color){55, 70, 105, 255};

    /* Draw the button background and its border. */
    DrawRectangleRec(rectangle, background_color);

    DrawRectangleLinesEx(
        rectangle,
        2,
        (Color){150, 170, 210, 255}
    );

    /* Reduce the font size if the label is wider than the button. */
    int font_size = 20;
    int max_width = (int)rectangle.width - 24;

    while (MeasureText(label, font_size) > max_width &&
           font_size > 10)
    {
        font_size--;
    }

    /* Calculate the text position to center it inside the button. */
    int text_width = MeasureText(label, font_size);

    DrawText(
        label,
        (int)(rectangle.x + (rectangle.width - text_width) / 2),
        (int)(rectangle.y + (rectangle.height - font_size) / 2),
        font_size,
        RAYWHITE
    );

    /* Check whether the player clicked the button. */
    bool is_clicked =
        is_hovered && IsMouseButtonReleased(MOUSE_BUTTON_LEFT);

    /* Play the click sound when the button is clicked. */
    if (is_clicked)
    {
        play_click();
    }

    return is_clicked;
}


/* ============================================================================
 *  SECTION 4: TYPING-ANIMATION HELPER
 * ========================================================================= */

/*
 * Draws only the currently visible portion of a line of text.
 *
 * Parameters:
 *      line           : text line to display
 *      x              : horizontal starting position
 *      y              : vertical starting position
 *      font_size      : size of the text
 *      color          : color of the text
 *      remaining_chars: pointer to the number of characters still visible
 *
 * Returns:
 *      None
 */
static void draw_line_partial(
    const char *line,
    int x,
    int y,
    int font_size,
    Color color,
    int *remaining_chars
)
{
    /* Draw the complete line when typing animation is disabled. */
    if (*remaining_chars < 0)
    {
        DrawText(line, x, y, font_size, color);
        return;
    }

    int line_length = (int)strlen(line);

    int visible_count = (line_length < *remaining_chars)
        ? line_length
        : *remaining_chars;

    char visible_text[512];

    memcpy(visible_text, line, visible_count);
    visible_text[visible_count] = '\0';

    DrawText(visible_text, x, y, font_size, color);

    /* Update the remaining visible character count. */
    *remaining_chars -= visible_count + 1;

    if (*remaining_chars < 0)
    {
        *remaining_chars = 0;
    }
}


/* ============================================================================
 *  SECTION 5: WRAPPED TEXT DRAWING
 * ========================================================================= */

/*
 * Draws a paragraph with automatic word wrapping and an optional
 * typing animation.
 *
 * Words move to the next line when adding them would exceed max_width.
 *
 * Parameters:
 *      text           : paragraph to display
 *      x              : horizontal starting position
 *      y              : vertical starting position
 *      max_width      : maximum width of each line in pixels
 *      font_size      : size of the text
 *      color          : color of the text
 *      visible_chars  : number of characters currently displayed
 *                       Use -1 to display the complete paragraph.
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
)
{
    char line[512] = "";
    char word[128] = "";
    char test[700] = "";

    const char *position = text;

    /* Set the vertical spacing between consecutive lines. */
    int line_height = font_size + 6;
    int remaining_chars = visible_chars;

    while (*position)
    {
        /* Skip whitespace before reading the next word. */
        while (*position == ' ' ||
               *position == '\t' ||
               *position == '\n')
        {
            position++;
        }

        if (*position == '\0')
        {
            break;
        }

        /* Extract the next word from the paragraph. */
        int word_length = 0;

        while (*position &&
               *position != ' ' &&
               *position != '\t' &&
               *position != '\n' &&
               word_length < 127)
        {
            word[word_length++] = *position++;
        }

        word[word_length] = '\0';

        /* Add the first word directly to the current line. */
        if (line[0] == '\0')
        {
            snprintf(line, sizeof line, "%s", word);
        }
        else
        {
            /* Check whether the next word fits on the current line. */
            snprintf(test, sizeof test, "%s %s", line, word);

            if (MeasureText(test, font_size) <= max_width)
            {
                snprintf(line, sizeof line, "%s", test);
            }
            else
            {
                /* Draw the current line and begin a new one. */
                draw_line_partial(
                    line,
                    x,
                    y,
                    font_size,
                    color,
                    &remaining_chars
                );

                y += line_height;

                snprintf(line, sizeof line, "%s", word);
            }
        }

        /* Draw a word that exceeds the allowed line width. */
        if (MeasureText(line, font_size) > max_width &&
            line[0] != '\0')
        {
            draw_line_partial(
                line,
                x,
                y,
                font_size,
                color,
                &remaining_chars
            );

            y += line_height;
            line[0] = '\0';
        }
    }

    /* Draw any remaining text in the final line. */
    if (line[0] != '\0')
    {
        draw_line_partial(
            line,
            x,
            y,
            font_size,
            color,
            &remaining_chars
        );

        y += line_height;
    }

    return y;
}


/*
 * Draws a paragraph with automatic word wrapping.
 *
 * This function displays the complete paragraph without a typing animation.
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
)
{
    return draw_text_wrapped_typed(
        text,
        x,
        y,
        max_width,
        font_size,
        color,
        -1
    );
}


/* ============================================================================
 *  SECTION 6: HEADER DRAWING
 * ========================================================================= */

/*
 * Draws the title bar at the top of the current game screen.
 *
 * The title is centered horizontally and displayed in gold.
 *
 * Parameters:
 *      title : text displayed in the center of the header
 *
 * Returns:
 *      None
 */
void draw_header(const char *title)
{
    /* Draw the dark background of the header. */
    DrawRectangle(
        0,
        0,
        SCREEN_W,
        70,
        (Color){35, 42, 60, 255}
    );

    /* Calculate the horizontal position of the centered title. */
    int text_width = MeasureText(title, 36);

    DrawText(
        title,
        (SCREEN_W - text_width) / 2,
        17,
        36,
        GOLD
    );
}
