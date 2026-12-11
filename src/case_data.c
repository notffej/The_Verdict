
/* ============================================================================
 *  FILE        : case_data.c
 *  PROJECT     : THE VERDICT - A Detective Mystery Game
 *  CASE        : CASE FILE 05 - THE LAST PIECE
 *
 *  PURPOSE
 *  -------
 *  Stores the story and case-specific information, including:
 *      1. Evidence descriptions and laboratory results
 *      2. Suspect information and alibis
 *      3. Interview questions and answers
 *      4. Initial game state configuration
 *
 *  To modify the case story, edit this file and CULPRIT_INDEX in game.h.
 *
 *  SUSPECT ORDER:
 *      0 - Eleanor Whitmore
 *      1 - Richard Blackwood
 *      2 - Victoria Hale
 *      3 - Thomas Reed
 *      4 - Dr. Adrian Cross
 *
 *  CLUE ORDER:
 *      0 - Burned Letter
 *      1 - Broken Pocket Watch
 *      2 - Cracked Wax Cylinder
 *      3 - Brass Key
 *      4 - Torn Notebook Page
 *      5 - Dark Fabric Fiber
 *
 *  DEPENDS ON : game.h, stdio.h, string.h
 * ========================================================================= */

#include <stdio.h>
#include <string.h>
#include "game.h"


/* ============================================================================
 *  SECTION 1: HELPER FUNCTIONS
 * ========================================================================= */

/*
 * Initializes an evidence entry with its description and analysis.
 *
 * Parameters:
 *      evidence   : pointer to the evidence entry
 *      name       : name of the evidence
 *      observation: description visible to the player
 *      analysis   : laboratory findings
 *      points_to  : index of the suspect associated with the evidence
 */
static void set_clue(
    Evidence *evidence,
    const char *name,
    const char *observation,
    const char *analysis,
    int points_to
)
{
    snprintf(evidence->name, sizeof evidence->name, "%s", name);
    snprintf(evidence->description, sizeof evidence->description, "%s", observation);
    snprintf(evidence->analysis, sizeof evidence->analysis, "%s", analysis);

    evidence->points_to = points_to;
    evidence->collected = 0;
    evidence->analyzed = 0;
}


/*
 * Initializes a suspect's information, interview questions, and answers.
 *
 * Parameters:
 *      suspect : pointer to the suspect entry
 *      name    : suspect's name
 *      role    : relationship or position in the estate
 *      alibi   : suspect's account of their whereabouts
 *      q1-q3   : interview questions
 *      a1-a3   : corresponding answers
 */
static void set_suspect(
    Suspect *suspect,
    const char *name,
    const char *role,
    const char *alibi,
    const char *question_1,
    const char *answer_1,
    const char *question_2,
    const char *answer_2,
    const char *question_3,
    const char *answer_3
)
{
    /* Stores the questions and answers in arrays for easier initialization. */
    const char *questions[QUESTIONS_PER] = {
        question_1, question_2, question_3
    };

    const char *answers[QUESTIONS_PER] = {
        answer_1, answer_2, answer_3
    };

    snprintf(suspect->name, sizeof suspect->name, "%s", name);
    snprintf(suspect->role, sizeof suspect->role, "%s", role);
    snprintf(suspect->alibi, sizeof suspect->alibi, "%s", alibi);

    /* Copy each question and answer into the suspect's interview records. */
    for (int i = 0; i < QUESTIONS_PER; i++)
    {
        snprintf(suspect->questions[i],
                 sizeof suspect->questions[i], "%s", questions[i]);

        snprintf(suspect->answers[i],
                 sizeof suspect->answers[i], "%s", answers[i]);

        suspect->asked[i] = 0;
    }

    suspect->questioned = 0;
}


/* ============================================================================
 *  SECTION 2: CASE DATA INITIALIZATION
 * ========================================================================= */

/*
 * Loads all evidence and suspect information for Case File 05.
 *
 * The evidence descriptions are shown during investigation, while the
 * laboratory results provide additional findings after analysis.
 */
void load_case_data(GameState *game_state)
{
    /* ------------------------------------------------------------------------
     *  EVIDENCE
     * --------------------------------------------------------------------- */

    /* Clue 0: The Burned Letter */
    set_clue(&game_state->clues[0], "The Burned Letter",
        "A partially burned letter lies among the ashes in the fireplace. "
        "Most of its contents have been destroyed, but one sentence remains "
        "legible: \"You will regret changing the will.\" The paper is charred "
        "along its edges, and part of the signature is missing.",
        "LAB RESULT: The handwriting matches Eleanor's. The surviving portions "
        "refer to a disagreement over the divorce settlement and inheritance. "
        "The letter establishes a personal dispute.", 0);


    /* Clue 1: The Broken Pocket Watch */
    set_clue(&game_state->clues[1], "The Broken Pocket Watch",
        "A damaged pocket watch lies beside the victim's desk. Its glass is "
        "cracked, its casing is scratched, and its hands have stopped at "
        "9:27 PM. The initials R.B. are engraved on its back.",
        "LAB RESULT: The watch belongs to Richard. Examination reveals that "
        "its internal spring was damaged by impact. Its stopped hands cannot "
        "establish the time of Alexander's death. The damage is consistent "
        "with the earlier argument Richard described.", 1);


    /* Clue 2: The Cracked Wax Cylinder */
    set_clue(&game_state->clues[2], "The Cracked Wax Cylinder",
        "An old brown wax cylinder is discovered inside a wooden case beneath "
        "a stack of documents. Its outer surface is cracked, and portions of "
        "its label have worn away. The remaining handwriting includes the "
        "name Alexander Whitmore and a date. The cylinder appears to contain "
        "an old voice recording.",
        "LAB RESULT: The cylinder was too fragile for ordinary playback. "
        "Optical examination recovered portions of the original recording. "
        "Alexander can be heard discussing falsified ownership documents "
        "and warning someone that the truth would be exposed before midnight. "
        "A damaged section prevents the identity of the other speaker from "
        "being established. The recording confirms that Alexander knew about "
        "the forged documents, but it does not identify the murderer.", 2);


    /* Clue 3: The Brass Key */
    set_clue(&game_state->clues[3], "The Brass Key",
        "A brass key lies on the floor near the study's secondary entrance. "
        "Its surface carries faint smudges, and its teeth show signs of wear. "
        "There is no visible label or name to identify its owner.",
        "LAB RESULT: The key matches the secondary entrance lock and came "
        "from the estate's security key cabinet. Records indicate it was "
        "removed at 8:10 PM. The key was wiped, preventing useful fingerprint "
        "identification. Its presence near the entrance does not establish "
        "who removed or used it.", 3);


    /* Clue 4: The Torn Notebook Page */
    set_clue(&game_state->clues[4], "The Torn Notebook Page",
        "A torn sheet of paper is found beneath a stack of documents. It "
        "contains handwritten notes, crossed-out entries, and references "
        "to historical records. One sentence remains readable: "
        "\"He knows everything.\" The rest of the page is incomplete.",
        "LAB RESULT: The handwriting matches Dr. Adrian Cross. The notes "
        "refer to missing historical records and discrepancies in the "
        "ownership of a collection connected to Alexander. The page suggests "
        "that its writer was concerned about something Alexander had discovered, "
        "but it does not establish involvement in the death.", 4);


    /* Clue 5: The Dark Fabric Fiber */
    set_clue(&game_state->clues[5], "The Dark Fabric Fiber",
        "A small dark fiber is caught on the edge of the victim's desk. "
        "It appears to have separated from a piece of clothing. Its material "
        "and origin cannot be determined through ordinary visual inspection.",
        "LAB RESULT: The fiber is consistent with the fabric of Dr. Cross's "
        "archival work coat. Traces of restoration wax on the fiber are also "
        "consistent with the material used in his workshop. Neither finding "
        "is conclusive alone, but both place material associated with his "
        "work in the study.", 4);


    /* ------------------------------------------------------------------------
     *  SUSPECTS
     * --------------------------------------------------------------------- */

    /* Suspect 0: Eleanor Whitmore */
    set_suspect(&game_state->suspects[0],
        "Eleanor Whitmore",
        "Alexander's estranged wife",
        "Eleanor claims she spent most of the evening in the drawing room. "
        "Their marriage had deteriorated, but she denies entering the study.",

        "When did you last speak with Alexander?",
        "Earlier that evening. He mentioned changes to the estate, "
        "but we disagreed about them.",

        "What was your relationship like recently?",
        "It was hardly a marriage anymore. He made decisions without me. "
        "I intended to challenge his will, not harm him.",

        "Can anyone confirm where you were?",
        "I was alone for part of the evening. A housemaid passed by, "
        "but I cannot recall exactly when."
    );


    /* Suspect 1: Richard Blackwood */
    set_suspect(&game_state->suspects[1],
        "Richard Blackwood",
        "Alexander's business partner",
        "Richard admits arguing with Alexander. He claims he left the study "
        "and remained on the garden terrace until the commotion.",

        "What happened during your last meeting with Alexander?",
        "We argued over the company's ownership records. "
        "He accused me of withholding information.",

        "Why were you arguing about the records?",
        "He wanted to investigate old transactions. "
        "I warned him that reopening the matter could damage the company.",

        "Where were you after the argument?",
        "On the garden terrace. I checked my pocket watch before leaving. "
        "It was working then. I never returned to the study."
    );


    /* Suspect 2: Victoria Hale */
    set_suspect(&game_state->suspects[2],
        "Victoria Hale",
        "Alexander's financial secretary",
        "Victoria claims she spent most of the evening in the accounts office. "
        "She admits briefly leaving but denies entering the study.",

        "What was your responsibility in Alexander's estate?",
        "I handled his financial correspondence and private records. "
        "Some documents were accessible only to me and Alexander.",

        "Did you know about the wax cylinder?",
        "Yes. I helped organize his recordings. One concerned ownership "
        "records that contradicted the official accounts.",

        "Did you leave the accounts office that evening?",
        "Briefly. I retrieved a document from the records room, "
        "then returned. I never entered the private study."
    );


    /* Suspect 3: Thomas Reed */
    set_suspect(&game_state->suspects[3],
        "Thomas Reed",
        "Head of estate security",
        "Thomas claims he monitored the security system at the gatehouse. "
        "However, records show that a key was removed earlier that evening.",

        "What were your duties that evening?",
        "I monitored the entrances and security records. "
        "Everything seemed normal until the alarm sounded.",

        "Why was a key removed from the security cabinet?",
        "The secondary entrance key was taken at 8:10 PM. "
        "I did not authorize it. Someone bypassed the proper procedure.",

        "Can the security records establish who entered the study?",
        "They show movement through the archive wing between 9:05 and 9:55. "
        "Dr. Cross was registered there, but his exact movements are unknown."
    );


    /* Suspect 4: Dr. Adrian Cross */
    set_suspect(&game_state->suspects[4],
        "Dr. Adrian Cross",
        "Archivist and restorer",
        "Adrian claims he spent the evening cataloguing documents in the "
        "archive wing. He denies having any reason to visit the study.",

        "How long have you known Alexander Whitmore?",
        "Several years. I restored and catalogued his historical documents. "
        "He valued my expertise.",

        "Were you aware of Alexander's recent investigation?",
        "I knew he was examining ownership documents. "
        "He kept the matter private, and I stayed out of it.",

        "Can anyone confirm that you remained in the archive wing?",
        "I was there for most of the evening. I may have stepped out "
        "to retrieve restoration materials, but I cannot recall when."
    );
}


/* ============================================================================
 *  SECTION 3: GAME INITIALIZATION
 * ========================================================================= */

/*
 * Resets the game state and loads the case information.
 *
 * The memory occupied by the GameState structure is cleared before its
 * initial screen and selection values are assigned.
 */
void initialize_game(GameState *game_state)
{
    /* Reset all game variables and progress indicators. */
    memset(game_state, 0, sizeof *game_state);

    /* Set the initial screen and default selection values. */
    game_state->screen = SCREEN_MENU;
    game_state->selected = 1;
    game_state->selected_q = 0;
    game_state->lab_sel = -1;
    game_state->accused = -1;

    /* Load the evidence and suspect information for the case. */
    load_case_data(game_state);
}
