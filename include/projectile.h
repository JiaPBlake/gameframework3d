#ifndef __PROJECTILE_H__
#define __PROJECTILE_H__

#include "entity.h"

/**
 * @brief: Create AND Configure a new projectile, with a reference to the Entity who fired it
 * @param: parent - pointer to the entity that is firing/creating this projectile
 * @param: filename - the definition file used to confgure this projectile (e.g. Monsters will have different projectiles than the Player)
 * @NOTE: Since Projectiles will nearly ALWAYS be fired from some other entity. This function should really only be used in another entity's file,
	 thus the parameter passed should be the thing FIRING the projectile. not the projectile itself
*/
Entity* projectile_new_entity(Entity* parent, const char* filename);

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