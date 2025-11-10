#ifndef __MONSTER_H_
#define __MONSTER_H__

#include "entity.h"

Entity* monster_spawn_test(GFC_Vector3D position, GFC_Color color);

/**
 * @brief: Returns an entity because when I call the spawn function in World,  I need to append a reference to the entity I just spawned TO my World's ent_list
 * @param: position - Position as determined by the World's coordinates - will override the position listed in the individual entity's definiton file
 * @filename - the def file to use to spawn it
 * @return: Pointer to an entity that was spawned.
*/
Entity* monster_spawn(GFC_Vector4D position, const char* filename);

#endif