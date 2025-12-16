#ifndef __PROJECTILE_H__
#define __PROJECTILE_H__

#include "entity.h"


typedef enum {
	PT_None = 0,
	PT_Player_Spike = 1,
	PT_Monster_Straight = 2,
	PT_Monster_Tracking = 4,
	PT_MAX = 7
}ProjectileType; //dk if they should be bit flags tho

/**
 * @brief: Configure the static refences for the 3 different types of projectiles in the game
 * @NOTE: Since Projectiles will nearly ALWAYS be fired from some other entity. This function should really only be used in another entity's file,
	 thus the parameter passed should be the thing FIRING the projectile. not the projectile itself
*/
void projectiles_initialize();

/**
 * @brief: Add the static refences for the 3 different types of projectiles in the game
 * (so they can be drawn by world_draw)
 * @param: world - poiner to the world whose entlist you want to add them to
*/
void projectile_entity_add_to_world(World* world);

/**
 * @brief: Create a new projectile, with a reference to the Entity who fired it
 *			- it will be configured by copying
 * @param: parent - pointer to the entity that is firing/creating this projectile
 * @param: projectileType - the flag corresponding to the ProjectileType flag: 1 = Spike; 2 = Straight; 4 = Tracking;
 
 * @NOTE: Since Projectiles will nearly ALWAYS be fired from some other entity. This function should really only be used in another entity's file,
	 thus the parameter passed should be the thing FIRING the projectile. not the projectile itself
*/
Entity* projectile_new_entity(Entity* parent, int projectileType);


/**
 * @brief: Free the projectile that was just fired (NOT the singleton references that hold the config data)
 * @param: self - pointer to the you want to copy.
 * @note: The type of the projectile is handled internally (within this function)
*/
void projectile_copy_free(Entity* self);

/**
 * @brief: Set the destination of a projectile
 * @param: projectile - pointer to the projectile
 * @param: destination - the vector to set the destination to
*/
void set_projectile_destination(Entity* projectile, GFC_Vector3D destination);

/**
 * @brief: Set the a projectile to be active or not (So that it may Think() and Update()
 * @param: projectile - pointer to the projectile
 * @param: flagValue [boolean] - the value (1 OR 0) to set the flag to
*/
void set_projectile_active(Entity* projectile, Uint8 flagValue);


#endif