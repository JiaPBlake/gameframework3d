#ifndef __MONSTER_H_
#define __MONSTER_H__

#include "entity.h"

Entity* monster_spawn_test(GFC_Vector3D position, GFC_Color color);

void monster_spawn(Entity* self, const char* filename);

#endif