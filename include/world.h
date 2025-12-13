#ifndef __WORLD_H__
#define __WORLD_H__

#include "gfc_vector.h"
#include "gfc_color.h"

#include "gf3d_mesh.h"
#include "space.h"

typedef struct {
	GFC_TextLine		name;
	Mesh				*terrain;
	Texture				*texture;
	GFC_Vector3D		position;
	GFC_Box				worldBounds;			/**< Bounds of the world. */

	GFC_Color			lightColor;
	GFC_Vector3D		lightPos;
	//down the road:
	GFC_List			*entity_list; /**<List of entities to be contained in our world*/
	Space				*space;

}World;


/**
 * @brief Create new world object
 * @return NULL if unable to allocate, returns a pointer to the World otherwise
 *For testing purposes,  namely while using the world_test_new() funciton, this function took Uint32 width, Uint32 height  as parameters
*/
World* world_new();

/**
 * @brief Load/Configure a World
 * @param filename - name of the world to load
 * @return NULL on error, or a pointer to the world that was loaded
*/
World* world_load(const char* filename);

void world_free(World* world);

/**
 * @brief Get the active world (bc activeWorld is static)
 * @return NULL if it failed, else a pointer to the active world,
*/
World* get_world();

void set_world(World* worldToSet);


void world_draw(World* world);


Uint8 world_edge_test(World* world, GFC_Vector3D start, GFC_Vector3D end, GFC_Vector3D* contact);

#endif
