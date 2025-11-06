#ifndef __SPACE_H__
#define __SPACE_H__

#include "gfc_list.h"

#include "body.h" //to konw what a body is



typedef struct {
	GFC_List		*StaticMeshes;		//terrain(s)
	GFC_List		*bodies;			//for entities and the like
	GFC_List		*staticBodies;		//for non-moving platforms
	Uint32			iterations;		//how many movement subdivisions to use
	float			step;		//should be 1 per iteration

}Space;

/*
 * @brief free a (collision physics) Space
 * @param space - pointer to the Space to be freed
*/
void space_free(Space* space);

/*
 * @brief increment the points of the type provided that the player currently has
 * @param type - the ETT type of points to increment
*/
Space* space_new();

void space_set_iterations(Space* space, Uint32 iterations);
//void space_run(Space* space);

void space_add_body(Space* space, Body* body);

void space_add_static_body(Space* space, Body* body);

//.. do I even need this..?
void space_add_static_meshes();


//Something that's also important to add is collision WITH the space
//int space_edge_test(Space* space, GFC_Edge3D test, CollisionFilterMask /*ONLY collide against things with the matching mask*/);

#endif