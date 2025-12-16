#ifndef __WORLD_H__
#define __WORLD_H__

#include "gfc_vector.h"
#include "gfc_color.h"

#include "gf3d_mesh.h"
#include "space.h"
#include "window.h"


#define MAX_RADAR_BLIPS 20

typedef struct {
	Uint8				_inuse;
	GFC_TextLine		name;
	Mesh				*terrain;
	Texture				*texture;
	GFC_Vector3D		position;
	GFC_Box				worldBounds;			/**< Bounds of the world. */

	GFC_Color			lightColor;
	GFC_Vector3D		lightPos;
	
	GFC_List			*obstacle_list; /**<List of objects to be contained in our world*/
	GFC_List			*entity_list; /**<List of entities to be contained in our world*/
	//GFC_List			*radar_list;   //no longer using a GFC list for this, because the void *data   it points to isn't stored anywhere...
	GFC_Vector3D		radar_list[MAX_RADAR_BLIPS];
	int					radar_list_count;
	Space				*space;

}World;


void set_world_radar_list_length(World* world);

// =========  UPDATE !
	// now that I'm doing content editing, and saving worlds.. I'm paranoid that I'm going to forget to free one
	// so let's make a manager!

/**
 * @brief: initializes the world subsystem
 * @param: max_world - how many worlds to support at once
*/
void world_system_init(Uint32 max_worlds);


// ====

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
 * @brief Save a player-created world into a Json file
 * @param world - pointer to the world whose config details you want to save
 * @param filename - what to name the file of your saved world
*/
void world_save(World* world, const char* filename);

/**
 * @brief Add an obstacle to the world's obstacle_list
 * @param world - pointer to the world
 * @param obst - pointer to the obstacle you want to add
 * 
 *  :/ idk why it's still giving me an "Entity is undefined warning".. I made you a void pointer! update already!
*/
void world_add_obstacle(World* world, void* obst);

/**
 * @brief Set up the radar('s range) (as per the entity system)
*/
void world_setup_radar();

/**
 * @brief Get the active world (bc activeWorld is static)
 * @return NULL if it failed, else a pointer to the active world,
*/
World* get_world();

void set_world(World* worldToSet);


/**
 * @brief: Draw the world['s mesh]  AND  all the entities in the world
 * @param: world - pointer to the world to be drawn
 * 
 * @NOTE:  The lighting parameters are to be sent to the Entity system's draw call.
 * @NOTE: LIGHTING MUST BE PROVIDED
 * @param: lightPost - where the light is in world space
 * @param: lightColor - color of the light
*/
void world_draw(World* world, GFC_Vector3D lightPos, GFC_Color lightColor);

/**
 * @brief: Using a list that belongs to the world, 
 * @Note:  world->radar_list  is a list of 3D positions
 *			where the (x,y) is the Screen-space to draw the dot,  and the z coord serves as the frame (if I wanna be cool and make the rectangles blink).

*/
void sprite_draw_enemies_on_radar();


Uint8 world_edge_test(World* world, GFC_Vector3D start, GFC_Vector3D end, GFC_Vector3D* contact);

#endif
