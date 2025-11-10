#ifndef __SPACE_H__
#define __SPACE_H__

#include "gfc_list.h"

#include "body.h" //to konw what a body is



typedef struct {
	GFC_List		*StaticMeshes;		//terrain(s)
	GFC_List		*bodies;			//for entities and the like
	//GFC_List		*staticBodies;		//for non-moving platforms
	Uint32			iterations;		//how many movement subdivisions to use
	float			steps;		//should be 1 per iteration

}Space;

/*
 * @brief free a (collision physics) Space
 * @param space - pointer to the Space to be freed
*/
void space_free(Space* space);

/*
 * @brief create a new space with default steps/iterations set to 1
 * @returns a pointer to the space created; otherwise NULL on error.
*/
Space* space_new();


/*
 * @brief Get the static global variable for the active space
 * @returns a pointer to the active space (NULL if this is not set)
*/
Space* get_the_space();

/*
 * @brief Set the active space
 * @param - spaceToSet - a pointer to the space to set active
*/
void set_the_space(Space* spaceToSet);
/*
 * @brief Set the number of iterations a Space should use when determining collisions
 * @param space - pointer to the Space
 * @param iterations - the number of iterations to do.  This number should be  >1. The number of steps will be the reciprocal of iterations.
*/
void space_set_iterations(Space* space, Uint32 iterations);
//void space_run(Space* space);


/*
 * @brief The update function for a Space -- tests each Body against each other, in increments of Steps
 * @param space - pointer to the Space
*/
void step_update(Space* space);

/*
 * @brief add a (dynamic) body to the Space's list of bodies
 * @param space - pointer to the Space
 * @param body - pointer to the body to add.
*/
void space_add_body(Space* space, Body* body);

/*
 * @brief add a static body (e.g. a non-moving platform) to the Space's list of static bodies
 * @param space - pointer to the Space
 * @param body - pointer to the body to add.
*/
void space_add_static_body(Space* space, Body* body);

//.. do I even need this..?
void space_add_static_meshes();


//Something that's also important to add is collision WITH the space
//int space_edge_test(Space* space, GFC_Edge3D test, CollisionFilterMask /*ONLY collide against things with the matching mask*/);

#endif