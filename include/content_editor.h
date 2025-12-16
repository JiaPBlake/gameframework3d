#ifndef __CONTENT_EDITOR_H__
#define __CONTENT_EDITOR_H__

#include "gfc_config.h"

#include "obstacles.h"

#include "world.h" // which should have window too


//The map (world) that the player is working on will be a singleton.   And when it's saved,  the file to which it's saved will be based on the name provided. (holy FUCK idk how to do that,, just default it)
//	OR !!  PROVIDE 3 save slots and just mfing click on them LOL

// int for a success status of 1
int content_editor_initialize(const char* configFile);

/**
 * @brief Close the content editor -- called when the player exits out to go back to the main menu
 * @NOTE: NOT a function called axexit().  The function called atexit() has instead been named content_editor_destroy() - to clean the world and currentObstacle it was using
*/
void content_editor_close();


/** (Button Action function)
 * @brief: Swap the currentObstacle to the obstacle referred to by the button
 * @param: button - pointer to the button performing the action
*/
void pick_obstacle(UI_Button* button);


/** (Button Action function)
 * @brief: PLACE down the currentObstacle, adding it to the worldToMake's osbtacleList
 * @param: button - pointer to the button performing the action
*/
void place_obstacle(UI_Button* button);

/** (Button Action function)
 * @brief Will increment or decrement their respective parameter (supports Position or Rotation)
 * @param butotn - pointer to the button doing the changing
*/
void change_parameter(UI_Button* button);


// or maybeI could use enumerated types..? idk :/
void set_parameter(const char* param_name);




//		==============   SAVING    THINKING / UPDATING





/**
 * @brief Save the world being created (uses the singleton value in the .c file)
 * @param filename - what to name the file of your saved world
 * @Note: save files handled internally within this function.  Will append a number 1, 2, or 3 based on save file chosen
*/
void content_save();

void content_editor_think();


void content_editor_update();

/**
 * @brief Draw the things needed by the content editor (just called world_draw with the worldToMake)
*/
void content_editor_draw();

#endif