
/* ============================================================================
 *  FILE        : main.c
 *  PROJECT     : THE VERDICT - A Detective Mystery Game
 *
 *  PURPOSE
 *  -------
 *  Handles:
 *      1. Game window initialization
 *      2. Game state initialization
 *      3. Loading game assets and background music
 *      4. Main game loop and screen rendering
 *      5. Switching background music
 *      6. Rain animation
 *      7. Resource cleanup
 * ========================================================================= */

#include "raylib.h"
#include "game.h"
#include "ui.h"

/* ============================================================================
 *  FUNCTION: main
 * ========================================================================= */

int main(void)
{
    /* ------------------------------------------------------------------------
     *  SECTION 1: WINDOW INITIALIZATION
     * --------------------------------------------------------------------- */

    InitWindow(
        SCREEN_W,
        SCREEN_H,
        "The Verdict - Case File 05: The Last Piece"
    );

    ToggleFullscreen();

    SetExitKey(KEY_NULL);
    SetTargetFPS(60);

    ChangeDirectory(GetApplicationDirectory());


    /* ------------------------------------------------------------------------
     *  SECTION 2: GAME INITIALIZATION
     * --------------------------------------------------------------------- */

    GameState game_state;

    /* Initialize the main game state. */
    initialize_game(&game_state);

    /* Initialize the rain stored inside GameState. */
    initializeRain(game_state.rain);


    /* ------------------------------------------------------------------------
     *  SECTION 3: BACKGROUND TEXTURE LOADING
     * --------------------------------------------------------------------- */

    game_state.menu_background =
        LoadTexture("assets/background/mainmenu_BG.png");

    game_state.crime_scene_background =
        LoadTexture("assets/background/case01_crimescene.png");

    game_state.instruction_background =
        LoadTexture("assets/background/instructions_BG.png");

    game_state.interview_background =
        LoadTexture("assets/background/interview_BG.png");

    game_state.case_select_background =
        LoadTexture("assets/background/case_selection_BG.png");

    game_state.case_briefing_background =
        LoadTexture("assets/background/case_briefing_BG.png");

    game_state.case_menu_background =
        LoadTexture("assets/background/case_menu_BG.png");

    game_state.case_accuse_background =
        LoadTexture("assets/background/case_accuse_BG.png");

    game_state.case_detective_notebook_background =
        LoadTexture("assets/background/case_notebook_BG.png");

    game_state.case_lab_background =
        LoadTexture("assets/background/case_lab_BG.png");

    game_state.good_ending_background =
        LoadTexture("assets/background/good_ending_BG.png");

    game_state.partial_ending_background =
        LoadTexture("assets/background/partial_ending_BG.png");

    game_state.bad_ending_background =
        LoadTexture("assets/background/bad_ending_BG.png");


    /* ------------------------------------------------------------------------
     *  SECTION 4: SUSPECT PORTRAIT LOADING
     * --------------------------------------------------------------------- */

    game_state.suspect_portraits[0] =
        LoadTexture("assets/Suspects/Eleanor.png");

    game_state.suspect_portraits[1] =
        LoadTexture("assets/Suspects/Richard.png");

    game_state.suspect_portraits[2] =
        LoadTexture("assets/Suspects/Victoria.png");

    game_state.suspect_portraits[3] =
        LoadTexture("assets/Suspects/Thomas.png");

    game_state.suspect_portraits[4] =
        LoadTexture("assets/Suspects/Adrian.png");


    /* ------------------------------------------------------------------------
     *  SECTION 5: AUDIO INITIALIZATION
     * --------------------------------------------------------------------- */

    InitAudioDevice();

    init_ui_sounds();

    game_state.click_sound =
        LoadSound("assets/sounds/click.wav");

    SetSoundVolume(game_state.click_sound, 0.5f);


    /* Load background music. */

    Music background_music =
        LoadMusicStream("assets/music/main_bgm.mp3");

    Music interview_music =
        LoadMusicStream("assets/music/interview_bgm.mp3");

    Music good_ending_music =
        LoadMusicStream("assets/music/good_ending_bgm.mp3");

    Music partial_ending_music =
        LoadMusicStream("assets/music/partial_ending_bgm.mp3");

    Music bad_ending_music =
        LoadMusicStream("assets/music/bad_ending_bgm.mp3");


    /* Set background music volume. */

    SetMusicVolume(background_music, 0.35f);
    SetMusicVolume(interview_music, 0.35f);
    SetMusicVolume(good_ending_music, 0.35f);
    SetMusicVolume(partial_ending_music, 0.35f);
    SetMusicVolume(bad_ending_music, 0.35f);


    /* Start with the main menu music. */

    Music *current_music = &background_music;

    PlayMusicStream(*current_music);


    /* ------------------------------------------------------------------------
     *  SECTION 6: VIRTUAL GAME SCREEN
     * --------------------------------------------------------------------- */

    RenderTexture2D game_canvas =
        LoadRenderTexture(SCREEN_W, SCREEN_H);

    SetTextureFilter(
        game_canvas.texture,
        TEXTURE_FILTER_BILINEAR
    );


    /* =========================================================================
     *  SECTION 7: MAIN GAME LOOP
     * ========================================================================= */

    while (!WindowShouldClose() && !game_state.should_quit)
    {
        /* Toggle fullscreen using F11. */

        if (IsKeyPressed(KEY_F11))
        {
            ToggleFullscreen();
        }


        /* --------------------------------------------------------------------
         *  BACKGROUND MUSIC MANAGEMENT
         * ----------------------------------------------------------------- */

        Music *next_music = &background_music;

        if (game_state.screen == SCREEN_INTERVIEW)
        {
            next_music = &interview_music;
        }
        else if (game_state.screen == SCREEN_ENDING)
        {
            int ending = evaluate_ending(&game_state);

            if (ending == ENDING_GOOD)
            {
                next_music = &good_ending_music;
            }
            else if (ending == ENDING_PARTIAL)
            {
                next_music = &partial_ending_music;
            }
            else
            {
                next_music = &bad_ending_music;
            }
        }


        /* Change music when the screen requires different music. */

        if (next_music != current_music)
        {
            StopMusicStream(*current_music);

            current_music = next_music;

            PlayMusicStream(*current_music);
        }

        UpdateMusicStream(*current_music);


        /* --------------------------------------------------------------------
         *  RAIN ANIMATION UPDATE
         * ----------------------------------------------------------------- */

        /* Update the position of every raindrop once per frame. */

        updateRain(game_state.rain);


        /* --------------------------------------------------------------------
         *  GAME SCREEN RENDERING
         * ----------------------------------------------------------------- */

        BeginTextureMode(game_canvas);

            ClearBackground((Color){20, 24, 32, 255});

            /* Draw the current game screen. */
            update_and_draw(&game_state);

        EndTextureMode();


        /* --------------------------------------------------------------------
         *  SCREEN SCALING
         * ----------------------------------------------------------------- */

        float scale_x = (float)GetScreenWidth() / SCREEN_W;
        float scale_y = (float)GetScreenHeight() / SCREEN_H;

        float scale = (scale_x < scale_y) ? scale_x : scale_y;

        float width = SCREEN_W * scale;
        float height = SCREEN_H * scale;

        float offset_x = (GetScreenWidth() - width) / 2.0f;
        float offset_y = (GetScreenHeight() - height) / 2.0f;


        /* --------------------------------------------------------------------
         *  DISPLAY FINAL GAME SCREEN
         * ----------------------------------------------------------------- */

        BeginDrawing();

            ClearBackground(BLACK);

            DrawTexturePro(
                game_canvas.texture,
                (Rectangle){0, 0, SCREEN_W, -SCREEN_H},
                (Rectangle){offset_x, offset_y, width, height},
                (Vector2){0, 0},
                0.0f,
                WHITE
            );

        EndDrawing();
    }


    /* =========================================================================
     *  SECTION 8: RESOURCE CLEANUP
     * ========================================================================= */

    StopMusicStream(*current_music);

    /* Unload music. */

    UnloadMusicStream(background_music);
    UnloadMusicStream(interview_music);
    UnloadMusicStream(good_ending_music);
    UnloadMusicStream(partial_ending_music);
    UnloadMusicStream(bad_ending_music);


    /* Unload virtual canvas. */

    UnloadRenderTexture(game_canvas);


    /* Unload sound effects. */

    UnloadSound(game_state.click_sound);

    unload_ui_sounds();

    CloseAudioDevice();


    /* Unload background textures. */

    UnloadTexture(game_state.menu_background);
    UnloadTexture(game_state.crime_scene_background);
    UnloadTexture(game_state.instruction_background);
    UnloadTexture(game_state.case_select_background);
    UnloadTexture(game_state.case_menu_background);
    UnloadTexture(game_state.interview_background);
    UnloadTexture(game_state.case_briefing_background);
    UnloadTexture(game_state.case_accuse_background);
    UnloadTexture(game_state.case_detective_notebook_background);
    UnloadTexture(game_state.case_lab_background);
    UnloadTexture(game_state.good_ending_background);
    UnloadTexture(game_state.partial_ending_background);
    UnloadTexture(game_state.bad_ending_background);


    /* Unload suspect portraits. */

    for (int i = 0; i < TOTAL_SUSPECTS; i++)
    {
        if (game_state.suspect_portraits[i].id != 0)
        {
            UnloadTexture(game_state.suspect_portraits[i]);
        }
    }


    /* Close the game. */

    CloseWindow();

    return 0;
}
