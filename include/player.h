#ifndef __PLAYER_H__
#define __PLAYER_H_

#include "entity.h"


// I STRAIGHT UP COPIED THIS FROM 2D LMFAOO   get to work on changing it



/*
 * @brief spawn a new player entity
 * @param position where to spawn the player, defFile - definition file that defines all of the player entity attributes
 * @return NULL on error,  or a pointer to the spawned player entity
*/
Entity* player_new_entity(GFC_Vector4D position, const char* defFile);

Entity* player_new_entity_test();

/*
 * @brief return the player
 * @return NULL on error,  or a pointer to the player entity
*/
Entity* player_get_the();


/*
 * @brief increase the player's EXP by an alloted amount
 * @return: returns the timer's value
*/
void player_increase_EXP(int exp);

/*
 * @brief Get the current collission timer of the player
 * @return: returns the timer's value
*/
int player_get_collission_timer();

/*
 * @brief reset the collission timer back to the cooldown (for Pillar obstacles)
*/
void reset_player_collission_timer();


int player_get_shield_status();

/*
 * @brief cause damage to the player
*/
void player_take_damage(Entity* self, int damage);

/*
 * @brief get the range of the data as defined by the player's data
 * @return 0 on error, otherwise: the scale at which the radar reflects world space.
	Ex:  if an enemy is 10 units away from me in world space, and my radar_scale is 5, then they should be 2 units away from me in screen_space
*/
float player_get_radar_scale();

/*
 * @brief get the player's current forward-facing direction
 * @param: out - optional pointer to an output vector
 * @return NULL on error,  or the forward 3D vector
*/

GFC_Vector3D player_get_forward_vector(GFC_Vector3D *out);

/*
 * @brief get the player's current upward direction
 * @param: out - optional pointer to an output vector
 * @return NULL on error,  or the up 3D vector
*/

GFC_Vector3D player_get_up_vector(GFC_Vector3D* out);

/*
 * @brief return the points of the type provided that the player currently has
 * @param type - the ETT type of points to retrieve
 * @return the number of points the player has.  -1 if something went wrong
*/
//int get_player_points(EntityType type);

/*
 * @brief increment the points of the type provided that the player currently has
 * @param type - the ETT type of points to increment
*/
//void inc_player_points(EntityType type);

/**
 * @brief player think function -- evaluate what decisions should be made based on the world state
 * @param self, pointer to the entity to be thinking
*/
//void player_think(Entity* self);

/**
 * @brief player think function (FOR BATTLE) -- a different think function for when the Player is in battl
 * @param self, pointer to the entity to be thinking
*/
//void player_think_battle(Entity* self);


/**
 * @brief player update function -- execute the decisions that were made in think, _actually_ update it to make it happen on screen.
 * @param self, pointer to the entity to be updated-ing
*/
void player_update(Entity* self);

/**
 * @brief set the player's camera entity (through PlayerData)
 * @param self - pointer to the entity
 * @param cam - pointer to the camera entity that will be assigned to the player
*/
void player_set_camera_ent(Entity* self, Entity* cam);

/**
 * @brief free function to clean up the various pieces of Player-specific entity data
 * @param self, pointer to the entity whose data needs to be cleaned
*/
void player_data_free(Entity* self);

/**
 * @brief Set the mesh of the player entity based on the state of the player (all handled interally, through the use of player flag)
 * @param player, pointer to the player
*/
void player_animation(Entity* player);

//Inventory testing
void player_show_inven(Entity* self);


#endif