#ifndef __OBSTACLES_H__
#define __OBSTACLES_H__

#include "entity.h"

// lmfao I just copy pasted straight from projectile.. I might wanna rename this Obstacle.h  since I'll have 5 different obstacles and want to pre-load them

typedef enum {
	OBT_None = 0,
	OBT_Ring = 1,
	OBT_Tunnel = 2,
	OBT_Air_Mine = 4,
	OBT_Pillar = 8,
	OBT_EndPoint = 16,
	OBT_MAX = 31
}ObstacleType; //bit flags even though they shouldn't ever overlap

/**
 * @brief: Configure the static refences for the 4 different types of obstacles in the game
 * @note: should definitely be called in world. Since the world will be responsible for placing ("spawning") them.
*/
void obstacles_initialize();


/**
 * @brief: For use in spawn.h.  Will override the position from the def file with the position given based on whoever spawns this obstacle (usually the World)
 * @param: position - position to spawn the obstacle
 * @param: filename - the def file for the obstacle.
	NOTE: the filename is ONLY used to determine what the type of the obstacle is.  All obstacles are configured once - when the world loads - and are saved for the duration of the whole game.
			i.e. the filename is used to determine what obstacle we use copy into this new instance we want to spawn
 * @return: a pointer to the obstacle that was just configured.

*/

Entity* obstacle_spawn(GFC_Vector4D position, const char* filename);

/**
 * @brief: Create a new obstacle which will be configured by copying
 * @param: obstacle - the flag corresponding to the ObstacleType flag: 1 = Ring; 2 = Tunell; 4 = Air_Mine;  8 = Pillar;  16 = EndPoint;  31 = MAX
 * @return: a pointer to the obstacle that was just configured.
 * 
*/
Entity* obstacle_new_entity(int obstacle);


/**
 * @brief: Free the obstacle copy (NOT the singleton references that hold the config data)
 * @param: self - pointer to the you want to copy.
 * @note: The type of the obstacle is handled internally (within this function)
*/
void obstacle_copy_free(Entity* self);

/**
 * @brief: Return the ObstacleType of the provided obstacle entity
 * @param: obstacle - pointer to the obstacle
 * @return: the ObstacleType that matches that of the obstacle - as defined in its data, or OBT_None = 0 if it didn't match
*/
ObstacleType obstacle_get_type(Entity* obstacle);

/**
 * @brief: Return the ObstacleType of the provided obstacle entity -- as a string
 * @param: obstacle - pointer to the obstacle
 * @param: str - pointer to the string you want to hold the output 
*/
void obstacle_get_type_string(Entity* obstacle, GFC_TextLine *str);

#endif