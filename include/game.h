
/* ============================================================================
 *  FILE        : game.h
 *  PROJECT     : THE VERDICT - A Detective Mystery Game
 *  CASE        : CASE FILE 05 - THE LAST PIECE
 *  COURSE      : CMSC 11 - Fundamentals of Programming 1
 *                University of the Philippines Tacloban
 *
 *  PURPOSE
 *  -------
 *  The central header of the project. It defines:
 *      1. Constants used throughout the game
 *      2. Data structures and enumerations
 *      3. Function prototypes shared across source files
 *
 *  INCLUDED BY : main.c, game.c, case_data.c, ui.c
 *  DEPENDS ON  : raylib.h, stdbool.h
 * ========================================================================= */

#ifndef GAME_H
#define GAME_H

#include "raylib.h"
#include <stdbool.h>


/* ============================================================================
 *  SECTION 0: EFFECTS
 * ========================================================================= */

 #define MAX_RAIN 300

typedef struct {
    float x;
    float y;
    float speed;
    float length;
} Rain;


/* ============================================================================
 *  SECTION 1: CONSTANTS
 * ========================================================================= */

/* Defines the total number of clues, suspects, and questions per suspect. */
#define TOTAL_CLUES       6
#define TOTAL_SUSPECTS    5
#define QUESTIONS_PER     3

/* Identifies the index of the actual culprit in the suspects array. */
#define CULPRIT_INDEX     4

/* Defines the fixed dimensions of the game window. */
#define SCREEN_W          1000
#define SCREEN_H          650


/* ============================================================================
 *  SECTION 2: DATA STRUCTURES
 * ========================================================================= */

/* Stores information and investigation status for each piece of evidence. */
typedef struct {
    char name[50];
    char description[500];
    char analysis[700];

    int points_to;  /* Identifies the suspect or detail connected to the clue. */
    int collected;  /* Indicates whether the player has collected the clue. */
    int analyzed;   /* Indicates whether the clue has been analyzed. */
} Evidence;

/* Stores a suspect's personal information and interview records. */
typedef struct {
    char name[50];
    char role[60];
    char alibi[500];

    char questions[QUESTIONS_PER][100];
    char answers[QUESTIONS_PER][500];

    int asked[QUESTIONS_PER]; /* Tracks which interview questions were asked. */
    int questioned;           /* Indicates whether the suspect was questioned. */
} Suspect;

/* Defines the different screens available in the game. */
typedef enum {
    SCREEN_MENU,
    SCREEN_NAME_INPUT,
    SCREEN_CREDITS,
    SCREEN_ABOUT,
    SCREEN_INSTRUCTIONS,
    SCREEN_BRIEFING,
    SCREEN_CASE_SELECT,
    SCREEN_CASE_MENU,
    SCREEN_CRIME_SCENE,
    SCREEN_EVIDENCE,
    SCREEN_SUSPECTS,
    SCREEN_INTERVIEW,
    SCREEN_LAB,
    SCREEN_NOTEBOOK,
    SCREEN_ACCUSE,
    SCREEN_ENDING
} GameScreen;

/* Defines the possible outcomes of the investigation. */
typedef enum {
    ENDING_BAD,
    ENDING_PARTIAL,
    ENDING_GOOD
} EndingType;

/* Stores the information required to save and restore game progress. */
typedef struct {
    bool clue_collected[TOTAL_CLUES];
    bool clue_analyzed[TOTAL_CLUES];

    bool question_asked[TOTAL_SUSPECTS][QUESTIONS_PER];
    int suspect_questioned[TOTAL_SUSPECTS];

    int current_screen;
    int accused;

    int selected;
    int selected_q;
    int lab_sel;
    int nb_tab;
    int nb_sel;
    int end_stage;
    int new_clue;

    char detective_name[50];
    int name_length;
} SaveData;

/* Stores the main game state, assets, clues, and suspect information. */
typedef struct {
    GameScreen screen;

    /* Background textures used by the different game screens. */
    Texture2D menu_background;
    Texture2D crime_scene_background;
    Texture2D interview_background;
    Texture2D case_select_background;
    Texture2D case_briefing_background;
    Texture2D case_menu_background;
    Texture2D case_accuse_background;
    Texture2D case_detective_notebook_background;
    Texture2D case_lab_background;
    Texture2D instruction_background;

    /* Background textures used for the different ending screens. */
    Texture2D good_ending_background;
    Texture2D partial_ending_background;
    Texture2D bad_ending_background;
    Texture2D screen_ending;

    /* Stores the sound effect used for button and selection clicks. */
    Sound click_sound;

    /* Stores the portrait texture of each suspect. */
    Texture2D suspect_portraits[TOTAL_SUSPECTS];

    /* Stores the case evidence and suspect information. */
    Evidence clues[TOTAL_CLUES];
    Suspect suspects[TOTAL_SUSPECTS];
    Rain rain[MAX_RAIN];

    /* Tracks the player's current selections and game progress. */
    int selected;
    int selected_q;
    int new_clue;
    int lab_sel;
    int nb_tab;
    int nb_sel;
    int accused;
    int end_stage;
    int should_quit;
    int aboutPage;


    /* Tracks the number of visible characters for typing animations. */
    float alibi_chars;
    float answer_chars;

    /* Stores the detective's name and its current character count. */
    char detective_name[50];
    int name_length;

    /*stores vertical position of credits*/
    float creditsY;
} GameState;


/* ============================================================================
 *  SECTION 3: FUNCTION PROTOTYPES
 * ========================================================================= */

/* ----- case_data.c ------------------------------------------------------- */

/* Initializes the game state and loads the case information. */
void initialize_game(GameState *game_state);

/* Loads the clues, suspects, questions, and other case-specific data. */
void load_case_data(GameState *game_state);


/* ----- game.c ------------------------------------------------------------ */
/*RAIN*/
void initializeRain(Rain rain[]);
void updateRain(Rain rain[]);
void drawRain(Rain rain[]);

/* Updates the game logic and draws the current screen. */
void update_and_draw(GameState *game_state);

/* Returns the total number of clues collected by the player. */
int count_clues(const GameState *game_state);

/* Returns the total number of clues that have been analyzed. */
int count_analyzed(const GameState *game_state);

/* Saves the current game progress to a file. */
void save_game(GameState *game_state);

/* Loads previously saved game progress from a file. */
int load_game(GameState *game_state);

/* Evaluates the player's accusation and determines the ending. */
EndingType evaluate_ending(const GameState *game_state);

#endif /* GAME_H */
