#ifndef __SPAWN_H__
#define __SPAWN_H__

#include "entity.h"


/**
 * @brief spawn an entity by its name
 * @param name the name of the entity
 * @param position - the position provided through the map def file. It is a 4D vector because the w value will serve as a flag to use the World's 
	@NOTE: If no position is specified in the LEVEL, then the default position specified by the ENTITY's def file will be used
 *
*/
Entity* spawn_entity(const char* name, GFC_Vector4D position);

/**
 * @brief Parse through the list of spawn coordinates (given to us by the world/map)
 * @param name - the name of the entity
 * @param spawn_coords -- the list of Spawn Coordinates
 * @return - the 3D vector representing the position of the entity to be spawned
*/
GFC_Vector3D find_entity_spawn_location(const char* name, GFC_List* spawn_coords);
//Entity* spawn_entity_from_json(SJson* item);



#endif