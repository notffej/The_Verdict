
/* ============================================================================
 *  FILE        : game.c
 *  PROJECT     : THE VERDICT - A Detective Mystery Game
 *  CASE        : CASE FILE 05 - THE LAST PIECE
 *
 *  PURPOSE
 *  -------
 *  Handles the main game logic and screen rendering. Each screen has its own
 *  function, while update_and_draw() selects which screen to display.
 *
 *  Also handles:
 *      1. Clue and suspect progress
 *      2. Ending evaluation
 *      3. Saving and loading game progress
 *      4. Returning to the main menu
 *
 *  DEPENDS ON  : game.h, ui.h, raylib.h
 * ========================================================================= */

#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include <stdlib.h>
#include <direct.h>
#include "game.h"
#include "ui.h"

#define TYPE_SPEED 45.0f
#define TXT 20


/* ==========================H==================================================
 *  SECTION 0:  EFFECTS
 * ========================================================================= */


/* ============================================================================
 * SECTION 0: RAIN EFFECT
 * ========================================================================= */

void initializeRain(Rain rain[])
{
    for (int i = 0; i < MAX_RAIN; i++)
    {
        rain[i].x = GetRandomValue(0, SCREEN_W);
        rain[i].y = GetRandomValue(0, SCREEN_H);

        rain[i].speed = GetRandomValue(300, 600);
        rain[i].length = GetRandomValue(10, 20);
    }
}

void updateRain(Rain rain[])
{
    float deltaTime = GetFrameTime();

    for (int i = 0; i < MAX_RAIN; i++)
    {
        rain[i].y += rain[i].speed * deltaTime;

        if (rain[i].y > SCREEN_H)
        {
            rain[i].y = -rain[i].length;
            rain[i].x = GetRandomValue(0, SCREEN_W);
        }
    }
}

void drawRain(Rain rain[])
{
    for (int i = 0; i < MAX_RAIN; i++)
    {
        DrawLine(
            (int)rain[i].x,
            (int)rain[i].y,
            (int)(rain[i].x - 3),
            (int)(rain[i].y + rain[i].length),
            Fade((Color){150, 170, 190, 255}, 0.5f)
        );
    }
}


/* ============================================================================
 *  SECTION 1: HELPER FUNCTIONS
 * ========================================================================= */

/*
 * Converts the actual mouse position into the fixed virtual game resolution.
 * This keeps clickable areas aligned when the game window is resized.
 */
static Vector2 get_virtual_mouse_position(void)
{
    float scale_x = (float)GetScreenWidth() / SCREEN_W;
    float scale_y = (float)GetScreenHeight() / SCREEN_H;
    float scale = (scale_x < scale_y) ? scale_x : scale_y;

    float width = SCREEN_W * scale;
    float height = SCREEN_H * scale;

    float offset_x = (GetScreenWidth() - width) / 2.0f;
    float offset_y = (GetScreenHeight() - height) / 2.0f;

    Vector2 mouse_position = GetMousePosition();

    return (Vector2){
        (mouse_position.x - offset_x) / scale,
        (mouse_position.y - offset_y) / scale
    };
}


/* Returns the number of clues collected by the player. */
int count_clues(const GameState *game_state)
{
    int count = 0;

    for (int i = 0; i < TOTAL_CLUES; i++)
    {
        count += game_state->clues[i].collected;
    }

    return count;
}

/* Returns the number of clues that have been analyzed. */
int count_analyzed(const GameState *game_state)
{
    int count = 0;

    for (int i = 0; i < TOTAL_CLUES; i++)
    {
        count += game_state->clues[i].analyzed;
    }

    return count;
}


/* Checks whether every suspect has been questioned completely. */
static int all_suspects_questioned(const GameState *game_state)
{
    for (int i = 0; i < TOTAL_SUSPECTS; i++)
    {
        if (game_state->suspects[i].questioned < QUESTIONS_PER)
        {
            return 0;
        }
    }

    return 1;
}


/* Evaluates the player's accusation and determines the ending type. */
EndingType evaluate_ending(const GameState *game_state)
{
    /* A wrong accusation results in the bad ending. */
    if (game_state->accused != CULPRIT_INDEX)
    {
        return ENDING_BAD;
    }

    /* A correct accusation with an incomplete investigation is partial. */
    if (count_clues(game_state) != TOTAL_CLUES ||
        count_analyzed(game_state) != TOTAL_CLUES ||
        !all_suspects_questioned(game_state))
    {
        return ENDING_PARTIAL;
    }

    /* A correct accusation and complete investigation result in success. */
    return ENDING_GOOD;
}


/* Draws an ending background, or a black screen if the texture is unavailable. */
static void draw_ending_background(Texture2D background)
{
    if (background.id != 0)
    {
        DrawTexturePro(
            background,
            (Rectangle){
                0, 0,
                (float)background.width,
                (float)background.height
            },
            (Rectangle){0, 0, SCREEN_W, SCREEN_H},
            (Vector2){0, 0},
            0.0f,
            WHITE
        );
    }
    else
    {
        ClearBackground(BLACK);
    }
}

/*
 * Draws a translucent text panel with a gold border.
 *
 * Parameters:
 *     x, y - Panel position
 *     width, height - Panel dimensions
 *
 * Returns: void
 */
static void draw_text_panel(float x, float y, float width, float height)
{
    Rectangle panel = {x, y, width, height};

    DrawRectangleRec(
        panel,
        (Color){0, 0, 0, 175}
    );

    DrawRectangleLinesEx(
        panel,
        2,
        (Color){212, 175, 55, 255}
    );
}

/*
 * Resets gameplay progress and returns to the main menu.
 * Loaded textures are temporarily preserved so they do not need to be loaded
 * again after the game state is initialized.
 */
static void reset_to_main_menu(GameState *game_state)
{
    /* Preserve all loaded background textures. */
    Texture2D saved_menu = game_state->menu_background;
    Texture2D saved_instruction = game_state->instruction_background;
    Texture2D saved_crime = game_state->crime_scene_background;
    Texture2D saved_interview = game_state->interview_background;
    Texture2D saved_case_select = game_state->case_select_background;
    Texture2D saved_briefing = game_state->case_briefing_background;
    Texture2D saved_accuse = game_state->case_accuse_background;
    Texture2D saved_notebook = game_state->case_detective_notebook_background;
    Texture2D saved_lab = game_state->case_lab_background;
    Texture2D saved_case_menu = game_state->case_menu_background;
    Texture2D saved_good = game_state->good_ending_background;
    Texture2D saved_partial = game_state->partial_ending_background;
    Texture2D saved_bad = game_state->bad_ending_background;

    Texture2D saved_portraits[TOTAL_SUSPECTS];

    for (int i = 0; i < TOTAL_SUSPECTS; i++)
    {
        saved_portraits[i] = game_state->suspect_portraits[i];
    }

    /* Reset gameplay data and reload the case information. */
    initialize_game(game_state);

    /* Restore the loaded background textures. */
    game_state->menu_background = saved_menu;
    game_state->instruction_background = saved_instruction;
    game_state->crime_scene_background = saved_crime;
    game_state->interview_background = saved_interview;
    game_state->case_select_background = saved_case_select;
    game_state->case_briefing_background = saved_briefing;
    game_state->case_accuse_background = saved_accuse;
    game_state->case_detective_notebook_background = saved_notebook;
    game_state->case_lab_background = saved_lab;
    game_state->case_menu_background = saved_case_menu;
    game_state->good_ending_background = saved_good;
    game_state->partial_ending_background = saved_partial;
    game_state->bad_ending_background = saved_bad;
    

    /* Restore the suspect portraits. */
    for (int i = 0; i < TOTAL_SUSPECTS; i++)
    {
        game_state->suspect_portraits[i] = saved_portraits[i];
    }

    game_state->screen = SCREEN_MENU;
}


/* ============================================================================
 *  SECTION 2: MAIN MENU AND INTRODUCTORY SCREENS
 * ========================================================================= */

/* Displays the main menu and handles its button selections. */
static void screen_menu(GameState *game_state)
{
    

    DrawTexturePro(
        game_state->menu_background,
        (Rectangle){
            0, 0,
            (float)game_state->menu_background.width,
            (float)game_state->menu_background.height
        },
        (Rectangle){0, 0, SCREEN_W, SCREEN_H},
        (Vector2){0, 0},
        0.0f,
        WHITE
    );
    //draw the rain effect
   drawRain(game_state->rain);

    DrawText("THE VERDICT", 360, 30, 40, GOLD);
    DrawText("A DETECTIVE MYSTERY GAME", 340, 110, 24, LIGHTGRAY);
    DrawText("A suspicious death has occurred.", 340, 170, TXT, RAYWHITE);
    DrawText("The police need your help solving it.", 340, 196, TXT, RAYWHITE);

    if (draw_button(BTN(350, 245, 300, 50), "Start New Case"))
    {
        game_state->detective_name[0] = '\0';
        game_state->name_length = 0;
        game_state->screen = SCREEN_NAME_INPUT;
    }

    if (draw_button(BTN(350, 310, 300, 50), "Load Game"))
    {
        if (load_game(game_state))
        {
            game_state->screen = SCREEN_CASE_MENU;
        }
        else
        {
            TraceLog(LOG_WARNING, "No valid saved game found.");
        }
    }

    if (draw_button(BTN(350, 375, 300, 50), "Instructions"))
    {
        game_state->screen = SCREEN_INSTRUCTIONS;
    }


    if (draw_button(BTN(350, 440, 300, 50 ), "Credits"))
    {
        game_state->creditsY = SCREEN_H; // Reset credits position
        game_state->screen = SCREEN_CREDITS;
    }

    if (draw_button(BTN(350, 505, 300, 50), "About"))
    {
        game_state->aboutPage = 0; // Reset about page index
        game_state->screen = SCREEN_ABOUT;

    }


    if (draw_button(BTN(350, 570, 300, 50), "Exit Game"))
    {
        game_state->should_quit = 1;
    }
}

/* Displays the instructions screen and handles its button selections. */
static void screen_instructions(GameState *game_state)
{
    DrawTexturePro(
        game_state->instruction_background,
        (Rectangle){
            0, 0,
            (float)game_state->instruction_background.width,
            (float)game_state->instruction_background.height
        },
        (Rectangle){0, 0, SCREEN_W, SCREEN_H},
        (Vector2){0, 0},
        0.0f,
        WHITE
    );

    DrawText("INSTRUCTIONS", 350, 70, 38, GOLD);

    DrawText(
        "You are the detective assigned to solve this case.",
        180, 105, 20, RAYWHITE
    );

    DrawText("1. INVESTIGATE THE CRIME SCENE", 180, 165, 20, GOLD);
    DrawText(
        "   Examine the crime scene and click all 6 objects to collect evidence.",
        180, 195, 18, RAYWHITE
    );

    DrawText("2. QUESTION THE SUSPECTS", 180, 245, 20, GOLD);
    DrawText(
        "   Question all 5 suspects and compare their alibis and answers.",
        180, 275, 18, RAYWHITE
    );

    DrawText("3. ANALYZE THE EVIDENCE", 180, 325, 20, GOLD);
    DrawText(
        "   Collect all 6 clues to unlock the Laboratory and analyze each clue.",
        180, 355, 18, RAYWHITE
    );

    DrawText("4. REVIEW THE NOTEBOOK", 180 , 405, 20, GOLD);
    DrawText(
        "   Cross-reference the clues, laboratory results, and suspect statements.",
        180, 435, 18, RAYWHITE
    );

    DrawText("5. MAKE YOUR ACCUSATION", 180, 485, 20, GOLD);
    DrawText(
        "   Choose who you believe is guilty. Your ending depends on your investigation.",
        180, 515, 18, RAYWHITE
    );

    if (draw_button(BTN(350, 575, 300, 45), "Back"))
    {
        game_state->screen = SCREEN_MENU;
    }
}

static void drawCenteredText(const char *text, int y,
                             int fontSize, Color color)
{
    int x = (SCREEN_W - MeasureText(text, fontSize)) / 2;

    DrawText(text, x, y, fontSize, color);
}


static void screen_credits(GameState *game_state)
{
    ClearBackground(BLACK);

    // Limit scrolling credits to the upper part of the screen
    BeginScissorMode(0, 0, SCREEN_W, SCREEN_H - 85);

    // ==========================================
    // TITLE
    // ==========================================

    drawCenteredText("THE VERDICT",
                     (int)game_state->creditsY,
                     40, GOLD);

    drawCenteredText("CREDITS",
                     (int)game_state->creditsY + 55,
                     25, WHITE);

    // ==========================================
    // DEVELOPMENT TEAM
    // ==========================================

    drawCenteredText("DEVELOPMENT TEAM",
                     (int)game_state->creditsY + 130,
                     25, GOLD);

    // MEMBER 1
    drawCenteredText("Calixtro Benedict Josias D. Tuazon",
                     (int)game_state->creditsY + 180,
                     22, WHITE);

    drawCenteredText("Game Logic and Programming",
                     (int)game_state->creditsY + 210,
                     18, LIGHTGRAY);

    // MEMBER 2
    drawCenteredText("Yenessa Maroto",
                     (int)game_state->creditsY + 260,
                     22, WHITE);

    drawCenteredText("Graphics and User Interface",
                     (int)game_state->creditsY + 290,
                     18, LIGHTGRAY);

    // MEMBER 3
    drawCenteredText("Jeff Hardy A. Surigao",
                     (int)game_state->creditsY + 340,
                     22, WHITE);

    drawCenteredText("File Handling and Programming",
                     (int)game_state->creditsY + 370,
                     18, LIGHTGRAY);

    // ==========================================
    // COURSE INSTRUCTOR
    // ==========================================

    drawCenteredText("COURSE INSTRUCTOR",
                     (int)game_state->creditsY + 450,
                     25, GOLD);

    drawCenteredText("John Ultra",
                     (int)game_state->creditsY + 490,
                     20, WHITE);

    // ==========================================
    // AI-ASSISTED ASSETS
    // ==========================================

    drawCenteredText("AI-ASSISTED ASSETS",
                     (int)game_state->creditsY + 570,
                     25, GOLD);

    drawCenteredText("ChatGPT",
                     (int)game_state->creditsY + 610,
                     20, WHITE);

    drawCenteredText("Backgrounds, Evidence, and Character Images",
                     (int)game_state->creditsY + 640,
                     18, LIGHTGRAY);

    // ==========================================
    // TOOLS AND TECHNOLOGIES
    // ==========================================

    drawCenteredText("TOOLS AND TECHNOLOGIES",
                     (int)game_state->creditsY + 720,
                     25, GOLD);

    drawCenteredText("C Programming Language",
                     (int)game_state->creditsY + 760,
                     18, WHITE);

    drawCenteredText("Raylib Library",
                     (int)game_state->creditsY + 790,
                     18, WHITE);

    drawCenteredText("Visual Studio Code",
                     (int)game_state->creditsY + 820,
                     18, WHITE);

    drawCenteredText("Canva - Background and Graphics Editing",
                     (int)game_state->creditsY + 850,
                     18, WHITE);

    // ==========================================
    // MUSIC AND SOUND CREDITS
    // ==========================================

    drawCenteredText("MUSIC AND SOUND CREDITS",
                     (int)game_state->creditsY + 920,
                     25, GOLD);

    // MAIN BACKGROUND MUSIC
    drawCenteredText("MAIN BACKGROUND MUSIC",
                     (int)game_state->creditsY + 965,
                     20, WHITE);

    drawCenteredText("Black Fingerprint - Dylan Owens",
                     (int)game_state->creditsY + 995,
                     18, LIGHTGRAY);

    // ENDING MUSIC
    drawCenteredText("ENDING MUSIC",
                     (int)game_state->creditsY + 1040,
                     20, WHITE);

    drawCenteredText("Good Ending Music - Paul Reeves - Topic",
                     (int)game_state->creditsY + 1070,
                     18, LIGHTGRAY);

    drawCenteredText("Bad Ending Music - David Fesliyan - Topic",
                     (int)game_state->creditsY + 1100,
                     18, LIGHTGRAY);

    drawCenteredText("Partial Ending Music - FNAF 3 Bad Ending",
                     (int)game_state->creditsY + 1130,
                     18, LIGHTGRAY);

    // ADDITIONAL MUSIC
    drawCenteredText("ADDITIONAL MUSIC",
                     (int)game_state->creditsY + 1175,
                     20, WHITE);

    drawCenteredText("Interview Background Music",
                     (int)game_state->creditsY + 1205,
                     18, LIGHTGRAY);

    // SOUND EFFECTS
    drawCenteredText("SOUND EFFECTS",
                     (int)game_state->creditsY + 1250,
                     20, WHITE);

    drawCenteredText("Interface and Button-Click Sound Effects",
                     (int)game_state->creditsY + 1280,
                     18, LIGHTGRAY);

    // ==========================================
    // AUDIO OWNERSHIP ACKNOWLEDGMENT
    // ==========================================

    drawCenteredText("AUDIO OWNERSHIP ACKNOWLEDGMENT",
                     (int)game_state->creditsY + 1330,
                     22, GOLD);

    drawCenteredText("Some music and sound effects used in THE VERDICT",
                     (int)game_state->creditsY + 1370,
                     16, LIGHTGRAY);

    drawCenteredText("are third-party audio materials. The development team",
                     (int)game_state->creditsY + 1395,
                     16, LIGHTGRAY);

    drawCenteredText("does not claim ownership of these materials.",
                     (int)game_state->creditsY + 1420,
                     16, LIGHTGRAY);

    drawCenteredText("All rights belong to their respective owners.",
                     (int)game_state->creditsY + 1445,
                     16, LIGHTGRAY);

    drawCenteredText("Some original creators and sources could not be verified.",
                     (int)game_state->creditsY + 1470,
                     16, LIGHTGRAY);

    // ==========================================
    // SPECIAL THANKS
    // ==========================================

    drawCenteredText("SPECIAL THANKS",
                     (int)game_state->creditsY + 1540,
                     25, GOLD);

    drawCenteredText("University of the Philippines Tacloban",
                     (int)game_state->creditsY + 1585,
                     18, WHITE);

    drawCenteredText("CMSC 11 - Fundamentals of Programming 1",
                     (int)game_state->creditsY + 1615,
                     18, WHITE);

    // ==========================================
    // CLOSING MESSAGE
    // ==========================================

    drawCenteredText("THANK YOU FOR PLAYING THE VERDICT",
                     (int)game_state->creditsY + 1690,
                     22, GOLD);

    // Stop clipping before drawing the Back button
    EndScissorMode();

    // ==========================================
    // FIXED BACK BUTTON
    // ==========================================

    if (draw_button(BTN(350, 575, 300, 45), "Back"))
    {
        game_state->screen = SCREEN_MENU;
    }
}


static void screen_about(GameState *game_state)
{
    ClearBackground(BLACK);

    // ==========================================
    // PAGE 1: GAME OVERVIEW AND DEVELOPMENT
    // ==========================================

    if (game_state->aboutPage == 0)
    {
        // MAIN TITLE
        drawCenteredText("ABOUT THE GAME (1/2)",
                         35, 30, GOLD);

        drawCenteredText("THE VERDICT",
                         95, 36, WHITE);

        drawCenteredText("A Detective Mystery Game",
                         140, 20, GOLD);

        // GAME OVERVIEW
        drawCenteredText("GAME OVERVIEW",
                         200, 24, GOLD);

        drawCenteredText("THE VERDICT is an interactive detective mystery game",
                         240, 18, LIGHTGRAY);

        drawCenteredText("where players take on the role of an investigator",
                         268, 18, LIGHTGRAY);

        drawCenteredText("tasked with solving mysterious cases. Through careful",
                         296, 18, LIGHTGRAY);

        drawCenteredText("observation, logical reasoning, and critical thinking,",
                         324, 18, LIGHTGRAY);

        drawCenteredText("players examine evidence and uncover the truth.",
                         352, 18, LIGHTGRAY);

        // GAME DEVELOPMENT
        drawCenteredText("GAME DEVELOPMENT",
                         410, 24, GOLD);

        drawCenteredText("Developed as a group programming project for",
                         450, 18, WHITE);

        drawCenteredText("CMSC 11 - Fundamentals of Programming 1",
                         478, 18, WHITE);

        drawCenteredText("University of the Philippines Tacloban",
                         506, 18, WHITE);

        drawCenteredText("Programmed using C and the Raylib library.",
                         534, 18, LIGHTGRAY);

        // NAVIGATION
        if (draw_button(BTN(150, 580, 250, 45), "Back to Menu"))
        {
            game_state->screen = SCREEN_MENU;
        }

        if (draw_button(BTN(600, 580, 250, 45), "Next"))
        {
            game_state->aboutPage = 1;
        }
    }

    // ==========================================
    // PAGE 2: GAMEPLAY AND OBJECTIVE
    // ==========================================

    else if (game_state->aboutPage == 1)
    {
        // MAIN TITLE
        drawCenteredText("ABOUT THE GAME (2/2)",
                         35, 30, GOLD);

        // GAMEPLAY AND FEATURES
        drawCenteredText("GAMEPLAY AND FEATURES",
                         95, 25, GOLD);

        // FEATURE 1
        drawCenteredText("CRIME SCENE INVESTIGATION",
                         145, 20, WHITE);

        drawCenteredText("Explore crime scenes and search for important clues.",
                         170, 18, LIGHTGRAY);

        // FEATURE 2
        drawCenteredText("EVIDENCE COLLECTION",
                         205, 20, WHITE);

        drawCenteredText("Discover and collect items relevant to each case.",
                         230, 18, LIGHTGRAY);

        // FEATURE 3
        drawCenteredText("SUSPECT INTERVIEWS",
                         265, 20, WHITE);

        drawCenteredText("Question suspects and examine their statements.",
                         290, 18, LIGHTGRAY);

        // FEATURE 4
        drawCenteredText("LABORATORY ANALYSIS",
                         325, 20, WHITE);

        drawCenteredText("Analyze collected evidence for additional information.",
                         350, 18, LIGHTGRAY);

        // FEATURE 5
        drawCenteredText("DETECTIVE NOTEBOOK",
                         385, 20, WHITE);

        drawCenteredText("Review clues and track your investigation progress.",
                         410, 18, LIGHTGRAY);

        // FEATURE 6
        drawCenteredText("FINAL ACCUSATION",
                         445, 20, WHITE);

        drawCenteredText("Use your findings to identify the person responsible.",
                         470, 18, LIGHTGRAY);

        // GAME OBJECTIVE
        drawCenteredText("YOUR OBJECTIVE",
                         505, 22, GOLD);

        drawCenteredText("Connect the evidence and uncover the truth.",
                         535, 18, LIGHTGRAY);

        // NAVIGATION
        if (draw_button(BTN(150, 580, 250, 45), "Previous"))
        {
            game_state->aboutPage = 0;
        }

        if (draw_button(BTN(600, 580, 250, 45), "Back to Menu"))
        {
            game_state->screen = SCREEN_MENU;
        }
    }
}








/*
 * Handles keyboard input for the detective name.
 * Accepts letters and spaces, supports backspace, and confirms the name
 * when ENTER is pressed.
 */
static void handle_name_input(GameState *game_state)
{
    int key = GetCharPressed();

    while (key > 0)
    {
        if (key < 128 &&
            (isalpha((unsigned char)key) || key == ' ') &&
            game_state->name_length < 49)
        {
            /* Prevent leading and consecutive spaces. */
            if (key != ' ' ||
                (game_state->name_length > 0 &&
                 game_state->detective_name[game_state->name_length - 1] != ' '))
            {
                if (game_state->name_length == 0 ||
                    game_state->detective_name[game_state->name_length - 1] == ' ')
                {
                    game_state->detective_name[game_state->name_length] =
                        (char)toupper((unsigned char)key);
                }
                else
                {
                    game_state->detective_name[game_state->name_length] =
                        (char)tolower((unsigned char)key);
                }

                game_state->name_length++;
                game_state->detective_name[game_state->name_length] = '\0';
            }
        }

        key = GetCharPressed();
    }

    if (IsKeyPressed(KEY_BACKSPACE) && game_state->name_length > 0)
    {
        game_state->name_length--;
        game_state->detective_name[game_state->name_length] = '\0';
    }

    if (IsKeyPressed(KEY_ENTER) && game_state->name_length > 0)
    {
        /* Remove a trailing space, if present. */
        if (game_state->detective_name[game_state->name_length - 1] == ' ')
        {
            game_state->name_length--;
            game_state->detective_name[game_state->name_length] = '\0';
        }

        if (game_state->name_length > 0)
        {
            game_state->screen = SCREEN_CASE_SELECT;
        }
    }
}


/* Displays the screen where the player enters the detective's name. */
static void screen_name_input(GameState *game_state)
{
    DrawTexturePro(
        game_state->case_select_background,
        (Rectangle){
            0, 0,
            (float)game_state->case_select_background.width,
            (float)game_state->case_select_background.height
        },
        (Rectangle){0, 0, SCREEN_W, SCREEN_H},
        (Vector2){0, 0},
        0.0f,
        WHITE
    );

    DrawText("THE VERDICT", 350, 65, 42, GOLD);
    DrawText("BEFORE WE BEGIN...", 390, 165, 22, LIGHTGRAY);

    DrawText(
        "ENTER YOUR DETECTIVE NAME:",
        330, 235, 22, RAYWHITE
    );

    DrawRectangle(300, 285, 400, 60, DARKGRAY);
    DrawRectangleLines(300, 285, 400, 60, GOLD);

    DrawText(game_state->detective_name, 320, 303, 25, WHITE);

    DrawText(
        "TYPE YOUR NAME AND PRESS ENTER",
        340, 365, 17, LIGHTGRAY
    );

    DrawText(
        "BACKSPACE: DELETE CHARACTER",
        365, 390, 15, GRAY
    );

    if (draw_button(BTN(350, 450, 300, 50), "CONTINUE"))
    {
        if (game_state->name_length > 0)
        {
            /* Remove trailing spaces. */
            while (game_state->name_length > 0 &&
                   game_state->detective_name[game_state->name_length - 1] == ' ')
            {
                game_state->name_length--;
                game_state->detective_name[game_state->name_length] = '\0';
            }

            if (game_state->name_length > 0)
            {
                game_state->screen = SCREEN_CASE_SELECT;
            }
        }
    }

    if (draw_button(BTN(350, 565, 300, 45), "BACK TO MAIN MENU"))
    {
        game_state->screen = SCREEN_MENU;
    }
}


/* Displays the available case files. */
static void screen_case_select(GameState *game_state)
{
    DrawTexturePro(
        game_state->case_select_background,
        (Rectangle){
            0, 0,
            (float)game_state->case_select_background.width,
            (float)game_state->case_select_background.height
        },
        (Rectangle){0, 0, SCREEN_W, SCREEN_H},
        (Vector2){0, 0},
        0.0f,
        WHITE
    );

    DrawText("CASE SELECTION", 320, 60, 40, RAYWHITE);
    DrawText("Select a case to play.", 60, 100, TXT, RAYWHITE);

    DrawText(
        TextFormat("DETECTIVE: %s", game_state->detective_name),
        60, 140, 20, GOLD
    );

    if (draw_button(BTN(350, 200, 300, 50), "Case File 05: The Last Piece"))
    {
        load_case_data(game_state);
        game_state->screen = SCREEN_BRIEFING;
    }

    if (draw_button(BTN(350, 560, 300, 50), "Back"))
    {
        game_state->screen = SCREEN_MENU;
    }
}


/* Displays the case background information before gameplay begins. */
static void screen_briefing(GameState *game_state)
{
    DrawTexturePro(
        game_state->case_briefing_background,
        (Rectangle){
            0, 0,
            (float)game_state->case_briefing_background.width,
            (float)game_state->case_briefing_background.height
        },
        (Rectangle){0, 0, SCREEN_W, SCREEN_H},
        (Vector2){0, 0},
        0.0f,
        WHITE
    );

    DrawText("CASE BRIEFING", 360, 30, 40, RAYWHITE);

    DrawText("CASE FILE 05: THE LAST PIECE", 160, 95, 24, GOLD);
    DrawText("VICTIM: Alexander Whitmore", 160, 140, TXT, RAYWHITE);
    DrawText("LOCATION: Whitmore Estate, private study", 160, 172, TXT, RAYWHITE);
    DrawText("TIME DISCOVERED: 10:00 PM", 160, 204, TXT, RAYWHITE);
    DrawText("DIFFICULTY: Easy", 160, 236, TXT, RED);

    int y = 265;

    y = draw_text_wrapped(
        "   Alexander Whitmore, a wealthy collector of historical artifacts, was found dead "
        "in his private study. Pieces of physical evidence were left in the room.",
        160, y, 720, TXT, RAYWHITE
    );

    y = draw_text_wrapped(
        "   Five people were present at the estate that evening. Each one is hiding something, "
        "but only one of them is a murderer.",
        160, y + 12, 720, TXT, RAYWHITE
    );

    y = draw_text_wrapped(
        "   No single clue will name the killer. Investigate the scene, question the suspects, "
        "run laboratory analysis, and connect the evidence.",
        160, y + 12, 720, TXT, RAYWHITE
    );

    DrawText(
        TextFormat("Good luck, Detective %s!", game_state->detective_name),
        160, y + 20, TXT, GOLD
    );

    if (draw_button(BTN(350, 560, 300, 50), "Continue"))
    {
        game_state->screen = SCREEN_CASE_MENU;
    }
}


/* ============================================================================
 *  SECTION 3: CASE MENU AND INVESTIGATION SCREENS
 * ========================================================================= */

/* Displays the main case menu and the player's investigation progress. */
static void screen_case_menu(GameState *game_state)
{
    DrawTexturePro(
        game_state->case_menu_background,
        (Rectangle){
            0, 0,
            (float)game_state->case_menu_background.width,
            (float)game_state->case_menu_background.height
        },
        (Rectangle){0, 0, SCREEN_W, SCREEN_H},
        (Vector2){0, 0},
        0.0f,
        WHITE
    );

    char buffer[96];
    int unlocked = (count_clues(game_state) == TOTAL_CLUES);

    DrawText("CASE MENU", 360, 30, 40, RAYWHITE);

    snprintf(
        buffer, sizeof buffer,
        "Clues collected: %d/%d      Lab analyses: %d/%d",
        count_clues(game_state), TOTAL_CLUES,
        count_analyzed(game_state), TOTAL_CLUES
    );

    DrawText(buffer, 60, 90, TXT, LIGHTGRAY);

    if (draw_button(BTN(350, 115, 300, 45), "Investigate Crime Scene"))
    {
        game_state->screen = SCREEN_CRIME_SCENE;
    }

    if (draw_button(BTN(350, 170, 300, 45), "Question Suspects"))
    {
        game_state->screen = SCREEN_SUSPECTS;
    }

    if (draw_button(
            BTN(350, 225, 300, 45),
            unlocked ? "Laboratory Analysis" : "Laboratory (locked)")
        && unlocked)
    {
        game_state->lab_sel = -1;
        game_state->screen = SCREEN_LAB;
    }

    if (draw_button(BTN(350, 280, 300, 45), "Detective Notebook"))
    {
        game_state->nb_tab = 0;
        game_state->nb_sel = 0;
        game_state->screen = SCREEN_NOTEBOOK;
    }

    if (draw_button(BTN(350, 335, 300, 45), "Accuse a Suspect"))
    {
        game_state->screen = SCREEN_ACCUSE;
    }

    if (draw_button(BTN(350, 390, 300, 45), "Save Game"))
    {
        save_game(game_state);
    }

    if (draw_button(BTN(350, 445, 300, 45), "Back"))
    {
        game_state->screen = SCREEN_CASE_SELECT;
    }

    if (!unlocked)
    {
        DrawText(
            "Collect all pieces of evidence to unlock the laboratory.",
            290, 515, 18, LIGHTGRAY
        );
    }
}


/* Displays the crime scene and handles clicks on the invisible evidence areas. */
static void screen_crime_scene(GameState *game_state)
{

    
    DrawTexturePro(
        game_state->crime_scene_background,
        (Rectangle){
            0, 0,
            (float)game_state->crime_scene_background.width,
            (float)game_state->crime_scene_background.height
        },
        (Rectangle){0, 0, SCREEN_W, SCREEN_H},
        (Vector2){0, 0},
        0.0f,
        WHITE
    );


    DrawText("CRIME SCENE", 360, 30, 40, RAYWHITE);
    DrawText("Click an object to inspect it.", 60, 85, TXT, LIGHTGRAY);

    /* Invisible clickable areas corresponding to the six evidence items. */
    Rectangle evidence_bounds[TOTAL_CLUES] = {
        {195, 408, 78, 65},   /* 0 - Burned Letter */
        {738, 400, 76, 55},   /* 1 - Broken Pocket Watch */
        {640, 334, 68, 50},   /* 2 - Cracked Wax Cylinder */
        {435, 530, 92, 20},   /* 3 - Brass Key */
        {862, 548, 125, 75},  /* 4 - Torn Notebook Page */
        {742, 496, 102, 97}   /* 5 - Dark Fabric Fiber */
    };

    


    

    Vector2 mouse_position = get_virtual_mouse_position();

    for (int i = 0; i < TOTAL_CLUES; i++)
    {
        Rectangle bounds = evidence_bounds[i];

        if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) &&
            CheckCollisionPointRec(mouse_position, bounds))
        {
            PlaySound(game_state->click_sound);

            game_state->selected = i;
            game_state->new_clue = !game_state->clues[i].collected;
            game_state->clues[i].collected = 1;
            game_state->screen = SCREEN_EVIDENCE;
        }
    }

    if (draw_button(BTN(350, 560, 300, 50), "Return to Case Menu"))
    {
        game_state->screen = SCREEN_CASE_MENU;
    }
}



/* Displays the details of the currently selected piece of evidence. */
static void screen_evidence(GameState *game_state)
{
    if (game_state->selected < 0 ||
        game_state->selected >= TOTAL_CLUES)
    {
        return;
    }

    Evidence *evidence = &game_state->clues[game_state->selected];

    DrawText("EVIDENCE DETAILS", 330, 30, 40, GOLD);
    DrawText(evidence->name, 60, 110, 28, GOLD);

    DrawText("OBSERVATION:", 60, 165, TXT, LIGHTGRAY);

    int y = draw_text_wrapped(
        evidence->description,
        60, 195, 880, TXT, RAYWHITE
    );

    if (evidence->analyzed)
    {
        DrawText("LABORATORY RESULT:", 60, y + 20, TXT, SKYBLUE);

        draw_text_wrapped(
            evidence->analysis,
            60, y + 50, 880, TXT, RAYWHITE
        );
    }
    else
    {
        DrawText("Laboratory analysis pending.", 60, y + 20, TXT, LIGHTGRAY);
    }

    if (game_state->new_clue)
    {
        DrawText("NEW EVIDENCE COLLECTED!", 60, 520, TXT, GREEN);
    }

    if (draw_button(BTN(350, 570, 300, 50), "Return to Crime Scene"))
    {
        game_state->new_clue = 0;
        game_state->screen = SCREEN_CRIME_SCENE;
    }
}


/* ============================================================================
 *  SECTION 4: SUSPECT INTERVIEWS
 * ========================================================================= */

/* Displays the list of suspects available for questioning. */
static void screen_suspects(GameState *game_state)
{
    DrawTexturePro(
        game_state->interview_background,
        (Rectangle){
            0, 0,
            (float)game_state->interview_background.width,
            (float)game_state->interview_background.height
        },
        (Rectangle){0, 0, SCREEN_W, SCREEN_H},
        (Vector2){0, 0},
        0.0f,
        WHITE
    );

    DrawText("SUSPECT INTERVIEWS", 260, 30, 40, GOLD);

    for (int i = 0; i < TOTAL_SUSPECTS; i++)
    {
        char label[120];

        snprintf(
            label, sizeof label,
            "%s%s",
            game_state->suspects[i].name,
            game_state->suspects[i].questioned ? "  (interviewed)" : ""
        );

        if (draw_button(BTN(330, 100 + i * 80, 340, 48), label))
        {
            game_state->selected = i;
            game_state->selected_q = -1;

            game_state->alibi_chars = 0;
            game_state->answer_chars = 0;
            game_state->screen = SCREEN_INTERVIEW;
        }

        DrawText(
            game_state->suspects[i].role,
            345, 100 + i * 80 + 52, 16, LIGHTGRAY
        );
    }

    if (draw_button(BTN(350, 560, 300, 50), "Return to Case Menu"))
    {
        game_state->screen = SCREEN_CASE_MENU;
    }
}


/* Displays a suspect's portrait, alibi, questions, and selected answer. */
static void screen_interview(GameState *game_state)
{
    if (game_state->selected < 0 ||
        game_state->selected >= TOTAL_SUSPECTS)
    {
        game_state->screen = SCREEN_SUSPECTS;
        return;
    }

    DrawTexturePro(
        game_state->interview_background,
        (Rectangle){
            0, 0,
            (float)game_state->interview_background.width,
            (float)game_state->interview_background.height
        },
        (Rectangle){0, 0, SCREEN_W, SCREEN_H},
        (Vector2){0, 0},
        0.0f,
        WHITE
    );

    Suspect *suspect = &game_state->suspects[game_state->selected];
    char buffer[160];

    DrawText("SUSPECT INTERVIEW", 260, 30, 40, GOLD);

    /* Display the selected suspect's portrait. */
    Texture2D portrait =
        game_state->suspect_portraits[game_state->selected];

    if (portrait.id != 0)
    {
        Rectangle portrait_bounds;

        if (game_state->selected == 0) /* Eleanor */
        {
            portrait_bounds = (Rectangle){365, 80, 270, 570};
        }
        else if (game_state->selected == 1) /* Richard */
        {
            portrait_bounds = (Rectangle){250, 110, 500, 570};
        }
        else if (game_state->selected == 2) /* Victoria */
        {
            portrait_bounds = (Rectangle){180, 80, 700, 570};
        }
        else if (game_state->selected == 3) /* Thomas */
        {
            portrait_bounds = (Rectangle){300, 80, 420, 570};
        }
        else /* Adrian */
        {
            portrait_bounds = (Rectangle){350, 80, 300, 570};
        }

        DrawTexturePro(
            portrait,
            (Rectangle){
                0, 0,
                (float)portrait.width,
                (float)portrait.height
            },
            portrait_bounds,
            (Vector2){0, 0},
            0.0f,
            WHITE
        );
    }

    /* Display the suspect's name and alibi. */
    DrawText(suspect->name, 50, 320, 24, GOLD);

    DrawText("ALIBI:", 50, 355, TXT, LIGHTGRAY);

    /* Animate the alibi text to appear gradually, simulating typing. */
    game_state->alibi_chars += TYPE_SPEED * GetFrameTime();
    
    if (IsKeyPressed(KEY_SPACE))
    {
    game_state->alibi_chars = 9999;
    game_state->answer_chars = 9999;
}
    
    
    draw_text_wrapped_typed(
    suspect->alibi,
    50, 380, 410, TXT, RAYWHITE,
    (int)game_state->alibi_chars

);



    /* Display the available interview questions. */
    DrawText("ASK A QUESTION:", 520, 320, TXT, LIGHTGRAY);

    Vector2 mouse_position = get_virtual_mouse_position();

    for (int q = 0; q < QUESTIONS_PER; q++)
    {
        Rectangle question_box = {
            500,
            350 + q * 55,
            470,
            48
        };

        DrawRectangleRec(
            question_box,
            (Color){55, 72, 110, 255}
        );

        DrawRectangleLinesEx(
            question_box,
            2,
            (Color){140, 165, 205, 255}
        );

        draw_text_wrapped(
            suspect->questions[q],
            512,
            question_box.y + 5,
            446,
            16,
            RAYWHITE
        );

        /* Record a question when the player clicks its box. */
    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) &&
        CheckCollisionPointRec(mouse_position, question_box))
        {
        PlaySound(game_state->click_sound);

        /* Restart the answer typewriter when a different question is selected. */
        if (game_state->selected_q != q)
        {
            game_state->answer_chars = 0;
        }

        game_state->selected_q = q;

            if (!suspect->asked[q])
            {
                suspect->asked[q] = 1;
                suspect->questioned++;
            }
        }
    
    }

   /* Display the answer to the currently selected question. */
    if (game_state->selected_q >= 0 &&
        game_state->selected_q < QUESTIONS_PER)
    {
        DrawRectangle(
            50, 510, 900, 70,
            (Color){35, 30, 18, 245}
        );

        DrawRectangleLinesEx(
            (Rectangle){50, 510, 900, 70},
            3,
            GOLD
        );

        snprintf(
            buffer, sizeof buffer,
            "%s:", suspect->name
        );

        DrawText(buffer, 70, 515, 16, GOLD);

        game_state->answer_chars += TYPE_SPEED * GetFrameTime();

        draw_text_wrapped_typed(
            suspect->answers[game_state->selected_q],
            70, 538, 860, 16, RAYWHITE,
            (int)game_state->answer_chars
        );
    }
        /* Return to the suspect selection screen. */
    if (draw_button(BTN(350, 590, 300, 45), "Back to Suspects"))
    {
        game_state->screen = SCREEN_SUSPECTS;
    }
}

/* ============================================================================
 *  SECTION 5: LABORATORY AND NOTEBOOK
 * ========================================================================= */

/* Allows the player to analyze collected evidence. */
static void screen_lab(GameState *game_state)
{
    DrawTexturePro(
        game_state->case_lab_background,
        (Rectangle){
            0, 0,
            (float)game_state->case_lab_background.width,
            (float)game_state->case_lab_background.height
        },
        (Rectangle){0, 0, SCREEN_W, SCREEN_H},
        (Vector2){0, 0},
        0.0f,
        WHITE
    );

    char buffer[64];

    DrawText("LABORATORY ANALYSIS", 360, 30, 40, GOLD);
    DrawText("Select an item to analyze it.", 40, 82, 18, LIGHTGRAY);

    for (int i = 0; i < TOTAL_CLUES; i++)
    {
        char label[80];

        snprintf(
            label, sizeof label,
            "%s%s",
            game_state->clues[i].name,
            game_state->clues[i].analyzed ? "  [done]" : ""
        );

        if (draw_button(BTN(40, 110 + i * 58, 280, 50), label))
        {
            game_state->lab_sel = i;
            game_state->clues[i].analyzed = 1;
        }
    }

    snprintf(
        buffer, sizeof buffer,
        "Analyzed: %d/%d",
        count_analyzed(game_state), TOTAL_CLUES
    );

    DrawText(buffer, 40, 470, TXT, GOLD);

    DrawRectangle(340, 110, 620, 440, (Color){35, 42, 60, 255});

    if (game_state->lab_sel < 0)
    {
        DrawText("No item selected.", 360, 130, TXT, LIGHTGRAY);
    }
    else
    {
        const Evidence *evidence =
            &game_state->clues[game_state->lab_sel];

        DrawText(evidence->name, 360, 125, 26, GOLD);
        DrawText("OBSERVATION:", 360, 170, 18, LIGHTGRAY);

        int y = draw_text_wrapped(
            evidence->description,
            360, 196, 580, 18, RAYWHITE
        );

        draw_text_wrapped(
            evidence->analysis,
            360, y + 20, 580, 18, SKYBLUE
        );
    }

    if (draw_button(BTN(350, 580, 300, 50), "Return to Case Menu"))
    {
        game_state->screen = SCREEN_CASE_MENU;
    }
}


/* Displays collected clues and recorded suspect statements. */
static void screen_notebook(GameState *game_state)
{
    DrawTexturePro(
        game_state->case_detective_notebook_background,
        (Rectangle){
            0, 0,
            (float)game_state->case_detective_notebook_background.width,
            (float)game_state->case_detective_notebook_background.height
        },
        (Rectangle){0, 0, SCREEN_W, SCREEN_H},
        (Vector2){0, 0},
        0.0f,
        WHITE
    );

    char buffer[96];

    int item_count = (game_state->nb_tab == 0)
        ? TOTAL_CLUES
        : TOTAL_SUSPECTS;

    DrawText("DETECTIVE NOTEBOOK", 360, 30, 40, GOLD);

    if (draw_button(BTN(40, 82, 220, 40), "Collected Evidence"))
    {
        game_state->nb_tab = 0;
        game_state->nb_sel = 0;
    }

    if (draw_button(BTN(270, 82, 220, 40), "Suspect Statements"))
    {
        game_state->nb_tab = 1;
        game_state->nb_sel = 0;
    }

    for (int i = 0; i < item_count; i++)
    {
        const char *label;

        if (game_state->nb_tab == 0)
        {
            label = game_state->clues[i].collected
                ? game_state->clues[i].name
                : "???";
        }
        else
        {
            label = game_state->suspects[i].name;
        }

        if (draw_button(BTN(40, 140 + i * 56, 260, 46), label))
        {
            game_state->nb_sel = i;
        }
    }

    DrawRectangle(330, 140, 630, 430, (Color){35, 42, 60, 255});

    if (game_state->nb_tab == 0)
    {
        const Evidence *evidence =
            &game_state->clues[game_state->nb_sel];

        if (evidence->collected)
        {
            DrawText(evidence->name, 350, 155, 26, GOLD);

            int y = draw_text_wrapped(
                evidence->description,
                350, 195, 590, 18, RAYWHITE
            );

            if (evidence->analyzed)
            {
                draw_text_wrapped(
                    evidence->analysis,
                    350, y + 12, 590, 18, SKYBLUE
                );
            }
            else
            {
                DrawText(
                    "Lab analysis pending.",
                    350, y + 12, 18, LIGHTGRAY
                );
            }
        }
        else
        {
            DrawText("Not yet discovered.", 350, 155, TXT, LIGHTGRAY);
        }

        snprintf(
            buffer, sizeof buffer,
            "Clues collected: %d/%d     Analyzed: %d/%d",
            count_clues(game_state), TOTAL_CLUES,
            count_analyzed(game_state), TOTAL_CLUES
        );

        DrawText(buffer, 350, 540, 18, LIGHTGRAY);
    }
    else
    {
        const Suspect *suspect =
            &game_state->suspects[game_state->nb_sel];

        if (suspect->questioned == 0)
        {
            snprintf(
                buffer, sizeof buffer,
                "You have not interviewed %s yet.",
                suspect->name
            );

            DrawText(buffer, 350, 155, TXT, LIGHTGRAY);
        }
        else
        {
            int y = 155;

            snprintf(
                buffer, sizeof buffer,
                "SUSPECT: %s",
                suspect->name
            );

            DrawText(buffer, 350, y, 24, GOLD);

            y = draw_text_wrapped(
                suspect->alibi,
                350, y + 32, 590, 16, RAYWHITE
            ) + 6;

            for (int q = 0; q < QUESTIONS_PER; q++)
            {
                if (!suspect->asked[q])
                {
                    continue;
                }

                y = draw_text_wrapped(
                    suspect->questions[q],
                    350, y, 590, 16, SKYBLUE
                );

                y = draw_text_wrapped(
                    suspect->answers[q],
                    350, y, 590, 16, RAYWHITE
                ) + 6;
            }
        }
    }

    if (draw_button(BTN(350, 585, 300, 45), "Return to Case Menu"))
    {
        game_state->screen = SCREEN_CASE_MENU;
    }
}


/* ============================================================================
 *  SECTION 6: FINAL ACCUSATION AND ENDINGS
 * ========================================================================= */

/* Displays the suspects and allows the player to make a final accusation. */
static void screen_accuse(GameState *game_state)
{
    DrawTexturePro(
        game_state->case_accuse_background,
        (Rectangle){
            0, 0,
            (float)game_state->case_accuse_background.width,
            (float)game_state->case_accuse_background.height
        },
        (Rectangle){0, 0, SCREEN_W, SCREEN_H},
        (Vector2){0, 0},
        0.0f,
        WHITE
    );

    char buffer[96];

    DrawText("FINAL ACCUSATION", 310, 30, 40, GOLD);
    DrawText("You have reached the end of your investigation.", 60, 85, TXT, RAYWHITE);
    DrawText("Review your evidence carefully before proceeding.", 60, 111, TXT, RAYWHITE);

    snprintf(
        buffer, sizeof buffer,
        "Collected clues: %d/%d     Lab analyses: %d/%d",
        count_clues(game_state), TOTAL_CLUES,
        count_analyzed(game_state), TOTAL_CLUES
    );

    DrawText(buffer, 60, 145, TXT, GOLD);
    DrawText("Who do you believe is responsible?", 60, 180, TXT, RAYWHITE);

    for (int i = 0; i < TOTAL_SUSPECTS; i++)
    {
        if (draw_button(
                BTN(330, 215 + i * 60, 340, 50),
                game_state->suspects[i].name))
        {
            game_state->accused = i;
            game_state->end_stage = 0;
            game_state->screen = SCREEN_ENDING;
        }
    }

    if (draw_button(BTN(325, 545, 350, 50), "Cancel and return to Case Menu"))
    {
        game_state->screen = SCREEN_CASE_MENU;
    }
}


/* Handles the different stages of the game's ending sequence. */
static void screen_ending(GameState *game_state)
{
    EndingType ending = evaluate_ending(game_state);

    char buffer[160];

    /* ------------------------------------------------------------------------
     *  STAGE 0: FINAL ACCUSATION
     * --------------------------------------------------------------------- */

    if (game_state->end_stage == 0)
    {
        draw_ending_background(game_state->case_accuse_background);

        DrawText("FINAL ACCUSATION", 310, 30, 40, GOLD);

        snprintf(
            buffer,
            sizeof buffer,
            "You have accused %s.",
            game_state->suspects[game_state->accused].name
        );

        DrawText(buffer, 300, 250, 26, GOLD);

        if (draw_button(BTN(350, 560, 300, 50), "Reveal the Verdict"))
        {
            game_state->end_stage = 1;
        }

        return;
    }


    /* ------------------------------------------------------------------------
     *  STAGE 1: ENDING RESULT
     * --------------------------------------------------------------------- */

    if (game_state->end_stage == 1)
    {
        const char *title;
        const char *message;

        if (ending == ENDING_BAD)
        {
            draw_ending_background(game_state->bad_ending_background);
            draw_text_panel(60, 55, 880, 300);
            title = "BAD ENDING";
             DrawText(title, 370, 70, 40, GOLD);

            snprintf(
                buffer,
                sizeof buffer,
                "Your accusation against %s is incorrect. "
                "This person is not the culprit. "
                "The real culprit remains unidentified.",
                game_state->suspects[game_state->accused].name
            );

            message = buffer;
        }
        else if (ending == ENDING_PARTIAL)
        {
            draw_ending_background(game_state->partial_ending_background);
            draw_text_panel(60, 55, 880, 300);

            title = "PARTIAL SUCCESS";
             DrawText(title, 300, 70, 40, GOLD);

            message =
                "Your accusation is correct. "
                "Dr. Adrian Cross is responsible for "
                "Alexander Whitmore's death. "
                "However, your investigation was incomplete. "
                "You have identified the culprit, but you have "
                "not established how or why the crime happened.";
        }
        else
        {
            draw_ending_background(game_state->good_ending_background);
            draw_text_panel(60, 55, 880, 300);

            title = "GOOD ENDING";
             DrawText(title, 300, 70, 40, GOLD);

            message =
                "Your investigation is complete. "
                "You identified the culprit, collected every clue, "
                "analyzed the evidence, and questioned every suspect. "
                "You have uncovered the truth behind "
                "Alexander Whitmore's death.";
        }


        draw_text_wrapped(
            message,
            100, 180, 800, 23, RAYWHITE
        );

        /* Only the good ending allows the player to reveal the full solution. */
        if (ending == ENDING_GOOD)
        {
            if (draw_button(
                    BTN(350, 560, 300, 50),
                    "Reveal the Complete Solution"))
            {
                game_state->end_stage = 2;
            }
        }
        else
        {
            if (draw_button(BTN(350, 560, 300, 50), "Back to Main Menu"))
            {
                reset_to_main_menu(game_state);
            }
        }

        return;
    }


    /* ------------------------------------------------------------------------
     *  STAGE 2: WHY ADRIAN COMMITTED THE CRIME
     *  GOOD ENDING ONLY
     * --------------------------------------------------------------------- */

    if (game_state->end_stage == 2)
    {
        draw_ending_background(game_state->good_ending_background);

        DrawText("CASE SOLUTION", 310, 30, 40, GOLD);
        draw_text_panel(40, 85, 920, 455);

        DrawText("THE MOTIVE", 60, 100, 22, GOLD);

        int y = draw_text_wrapped(
            "Dr. Adrian Cross had been involved in falsifying "
            "ownership records connected to Alexander Whitmore's "
            "historical collection. His work as an archivist and "
            "restorer gave him access to valuable documents.",
            60, 140, 880, 20, RAYWHITE
        );

        y = draw_text_wrapped(
            "Alexander discovered discrepancies in the records "
            "and intended to expose the truth before midnight. "
            "The recovered wax cylinder confirms that Alexander "
            "knew about the falsified ownership documents.",
            60, y + 15, 880, 20, RAYWHITE
        );

        y = draw_text_wrapped(
            "The torn notebook page, written in Adrian's handwriting, "
            "shows his connection to the missing records and "
            "Alexander's discovery. Together, these clues establish "
            "the motive behind the crime.",
            60, y + 15, 880, 20, RAYWHITE
        );

        DrawText("THE CRIME", 60, y + 30, 22, GOLD);

        draw_text_wrapped(
            "Adrian had a reason to prevent Alexander from exposing "
            "the falsified records. He was responsible for "
            "Alexander's death and attempted to maintain the "
            "appearance that he had remained occupied in the "
            "archive wing.",
            60, y + 65, 880, 20, RAYWHITE
        );

        if (draw_button(BTN(350, 560, 300, 50), "Next"))
        {
            game_state->end_stage = 3;
        }

        return;
    }


    /* ------------------------------------------------------------------------
     *  STAGE 3: HOW THE EVIDENCE EXPOSED ADRIAN
     *  GOOD ENDING ONLY
     * --------------------------------------------------------------------- */

    if (game_state->end_stage == 3)
    {
        draw_ending_background(game_state->good_ending_background);

        DrawText("THE FINAL VERDICT", 310, 30, 40, GOLD);
        draw_text_panel(40, 85, 920, 455);

        DrawText("THE EVIDENCE CONNECTIONS", 60, 100, 22, GOLD);

        int y = draw_text_wrapped(
            "The fabric fiber found on Alexander's desk was "
            "consistent with Adrian's archival work coat. "
            "Restoration wax on the fiber was also consistent "
            "with materials used in his workshop. These findings "
            "connected his work to the study.",
            60, 140, 880, 19, RAYWHITE
        );

        y = draw_text_wrapped(
            "The wax cylinder revealed Alexander's concern about "
            "falsified ownership records. The notebook page "
            "connected Adrian's handwriting to the missing "
            "historical records.",
            60, y + 12, 880, 19, RAYWHITE
        );

        y = draw_text_wrapped(
            "Thomas's security records placed Adrian in the "
            "archive wing during the relevant period, but could "
            "not establish his exact movements. Adrian himself "
            "admitted that he might have stepped out briefly. "
            "His alibi therefore could not account for every moment.",
            60, y + 12, 880, 19, RAYWHITE
        );

        y = draw_text_wrapped(
            "The other clues provided alternative explanations "
            "for the other suspects' suspicious behavior. "
            "Eleanor's dispute concerned the will, Richard's "
            "argument concerned business records, Victoria knew "
            "about the recordings, and Thomas was responsible "
            "for the security irregularity.",
            60, y + 12, 880, 19, RAYWHITE
        );

        DrawText(
            "DR. ADRIAN CROSS WAS RESPONSIBLE.",
            60, y + 25, 22, GOLD
        );

        DrawText(
            "CASE STATUS: SOLVED",
            60, y + 60, 20, GREEN
        );

        if (draw_button(BTN(350, 560, 300, 50), "Back to Main Menu"))
        {
            reset_to_main_menu(game_state);
        }

        return;
    }
}

/* Generates the save-file path inside the user's AppData folder. */
static int get_save_path(char *path, size_t size)
{
    const char *app_data = getenv("APPDATA");

    if (app_data == NULL)
    {
        return 0;
    }

    /* Create the game's save directory. */
    int length = snprintf(
        path,
        size,
        "%s\\THE VERDICT",
        app_data
    );

    if (length < 0 || (size_t)length >= size)
    {
        return 0;
    }

    _mkdir(path);

    /* Generate the complete save-file path. */
    length = snprintf(
        path,
        size,
        "%s\\THE VERDICT\\savegame.dat",
        app_data
    );

    if (length < 0 || (size_t)length >= size)
    {
        return 0;
    }

    return 1;
}


/* ============================================================================
 *  SECTION 7: SAVE AND LOAD SYSTEM
 * ========================================================================= */

/*
 * Saves the player's progress to savegame.dat.
 * The SaveData structure stores progress and navigation information.
 */
void save_game(GameState *game_state)
{
    char save_path[512];

    if (!get_save_path(save_path, sizeof(save_path)))
    {
        printf("Error: Could not generate save path.\n");
        return;
    }

    FILE *file = fopen(save_path, "wb");

    if (file == NULL)
    {
        printf("Error: Could not open save file.\n");
        return;
    }

    SaveData data = {0};

    /* Save clue collection and analysis progress. */
    for (int i = 0; i < TOTAL_CLUES; i++)
    {
        data.clue_collected[i] = game_state->clues[i].collected;
        data.clue_analyzed[i] = game_state->clues[i].analyzed;
    }

    /* Save suspect interview progress and asked questions. */
    for (int i = 0; i < TOTAL_SUSPECTS; i++)
    {
        data.suspect_questioned[i] =
            game_state->suspects[i].questioned;

        for (int j = 0; j < QUESTIONS_PER; j++)
        {
            data.question_asked[i][j] =
                game_state->suspects[i].asked[j];
        }
    }

    /* Save navigation and player information. */
    data.current_screen = (int)game_state->screen;
    data.accused = game_state->accused;

    data.selected = game_state->selected;
    data.selected_q = game_state->selected_q;
    data.lab_sel = game_state->lab_sel;
    data.nb_tab = game_state->nb_tab;
    data.nb_sel = game_state->nb_sel;
    data.end_stage = game_state->end_stage;
    data.new_clue = game_state->new_clue;

    snprintf(
        data.detective_name,
        sizeof(data.detective_name),
        "%s",
        game_state->detective_name
    );

    data.name_length = game_state->name_length;

    /* Write the complete save structure. */
    size_t written = fwrite(&data, sizeof(SaveData), 1, file);

    fclose(file);

    if (written == 1)
    {
        printf("Game saved successfully!\n");
        TraceLog(LOG_INFO, "Game saved successfully: %s", save_path);
    }
    else
    {
        printf("Error: Could not write save file.\n");
    }
}

/*
 * Loads saved progress from savegame.dat.
 * Validates the saved data before restoring the player's progress.
 *
 * Returns:
 *      1 if the save file is valid and loaded successfully
 *      0 if the file is missing, invalid, or unreadable
 */
int load_game(GameState *game_state)
{
    char save_path[512];

    if (!get_save_path(save_path, sizeof(save_path)))
    {
        printf("Error: Could not generate save path.\n");
        return 0;
    }

    FILE *file = fopen(save_path, "rb");

    if (file == NULL)
    {
        printf("No saved game found.\n");
        return 0;
    }

    SaveData data;

    size_t bytes_read = fread(&data, sizeof(SaveData), 1, file);

    fclose(file);

    if (bytes_read != 1)
    {
        printf("Error: Invalid save file.\n");
        return 0;
    }

    /* Validate general navigation and player information. */
    if (data.current_screen < SCREEN_MENU ||
        data.current_screen > SCREEN_ENDING ||
        data.accused < -1 ||
        data.accused >= TOTAL_SUSPECTS ||
        data.selected < -1 ||
        data.selected >= TOTAL_SUSPECTS ||
        data.selected_q < -1 ||
        data.selected_q >= QUESTIONS_PER ||
        data.lab_sel < -1 ||
        data.lab_sel >= TOTAL_CLUES ||
        data.nb_tab < 0 || data.nb_tab > 1 ||
        data.nb_sel < 0 ||data.nb_sel >= (data.nb_tab == 0 ? TOTAL_CLUES : TOTAL_SUSPECTS) ||
        data.end_stage < 0 || data.end_stage > 3 ||
        data.name_length < 0 || data.name_length >= 50 ||
        memchr(data.detective_name, '\0',
               sizeof(data.detective_name)) == NULL ||
        strlen(data.detective_name) != (size_t)data.name_length)
    {
        printf("Error: Invalid save data.\n");
        return 0;
    }

    /* Validate clue progress before modifying the game state. */
    for (int i = 0; i < TOTAL_CLUES; i++)
    {
        if (data.clue_collected[i] > 1 ||
            data.clue_analyzed[i] > 1 ||
            (data.clue_analyzed[i] && !data.clue_collected[i]))
        {
            printf("Error: Invalid clue data.\n");
            return 0;
        }
    }

    /* Validate question records and suspect interview counts. */
    for (int i = 0; i < TOTAL_SUSPECTS; i++)
    {
        int question_count = 0;

        for (int j = 0; j < QUESTIONS_PER; j++)
        {
            if (data.question_asked[i][j] > 1)
            {
                printf("Error: Invalid question data.\n");
                return 0;
            }

            question_count += data.question_asked[i][j];
        }

        if (data.suspect_questioned[i] != question_count)
        {
            printf("Error: Invalid suspect progress.\n");
            return 0;
        }
    }

    /* Load the original case information before restoring progress. */
    load_case_data(game_state);

    /* Restore clue collection and analysis progress. */
    for (int i = 0; i < TOTAL_CLUES; i++)
    {
        game_state->clues[i].collected = data.clue_collected[i];
        game_state->clues[i].analyzed = data.clue_analyzed[i];
    }

    /* Restore suspect interview progress and asked questions. */
    for (int i = 0; i < TOTAL_SUSPECTS; i++)
    {
        game_state->suspects[i].questioned =
            data.suspect_questioned[i];

        for (int j = 0; j < QUESTIONS_PER; j++)
        {
            game_state->suspects[i].asked[j] =
                data.question_asked[i][j];
        }
    }

    /* Restore the detective's name. */
    memcpy(
        game_state->detective_name,
        data.detective_name,
        sizeof(game_state->detective_name)
    );

    game_state->name_length = data.name_length;

    /* Restore the player's navigation and selection information. */
    game_state->screen = (GameScreen)data.current_screen;
    game_state->accused = data.accused;

    game_state->selected = data.selected;
    game_state->selected_q = data.selected_q;
    game_state->lab_sel = data.lab_sel;
    game_state->nb_tab = data.nb_tab;
    game_state->nb_sel = data.nb_sel;
    game_state->end_stage = data.end_stage;
    game_state->new_clue = data.new_clue;

    printf("Game loaded successfully!\n");

    return 1;
}


/* ============================================================================
 *  SECTION 8: SCREEN DISPATCHER
 * ========================================================================= */

/*
 * Updates and draws the screen corresponding to the current game state.
 * Called repeatedly from the main game loop in main.c.
 */
void update_and_draw(GameState *game_state)
{

    if (game_state->screen == SCREEN_CREDITS)
    {
         game_state->creditsY -= 35.0f * GetFrameTime();
    }
    switch (game_state->screen)
    {

        case SCREEN_MENU:
            screen_menu(game_state);
            break;

        case SCREEN_NAME_INPUT:
            handle_name_input(game_state);
            screen_name_input(game_state);
            break;

        case SCREEN_CREDITS:
            screen_credits(game_state);
            break;
        
        case SCREEN_ABOUT:
            screen_about(game_state);
            break;

        case SCREEN_INSTRUCTIONS:
            screen_instructions(game_state);
            break;

        case SCREEN_CASE_SELECT:
            screen_case_select(game_state);
            break;

        case SCREEN_BRIEFING:
            screen_briefing(game_state);
            break;
            

        case SCREEN_CASE_MENU:
            screen_case_menu(game_state);
            break;

        case SCREEN_CRIME_SCENE:
            screen_crime_scene(game_state);
            break;

        case SCREEN_EVIDENCE:
            screen_evidence(game_state);
            break;

        case SCREEN_SUSPECTS:
            screen_suspects(game_state);
            break;

        case SCREEN_INTERVIEW:
            screen_interview(game_state);
            break;

        case SCREEN_LAB:
            screen_lab(game_state);
            break;

        case SCREEN_NOTEBOOK:
            screen_notebook(game_state);
            break;

        case SCREEN_ACCUSE:
            screen_accuse(game_state);
            break;

        case SCREEN_ENDING:
            screen_ending(game_state);
            break;
    }
}







