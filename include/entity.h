#ifndef __ENTITY_H__
#define __ENTITY_H__
// These ^ are "include guards"  :D

#include "gfc_text.h" //Text includes Types  *Fun fact Unit8 is an SDL type
#include "gfc_matrix.h"


#include "gf3d_mesh.h"

#include "world.h" //For the sake of collission:  get_floor_position()

//entity time


//Forward declaration of the structure:


// Defining TYPE  "Entity"  BASED on this structure "Entity_S"
typedef struct Entity_S {
	Uint8				_inuse;
	GFC_TextLine		name;

	//Actually we want a model, but for now we're gonna call it Mesh
	Mesh			   *mesh;
	Texture			   *texture;
	GFC_Color			color;

	GFC_Matrix4			matrix;			//may or may not end up using
	GFC_Vector3D		position;
	GFC_Vector3D		rotation;
	GFC_Vector3D		scale;
	//New:
	GFC_Vector3D		velocity;

	//GFC_Primitive		collision;  //For later.
	GFC_Box				bounds;

	void				(*draw)(struct Entity_S *self );
	void				(*think)(struct Entity_S *self);
	void				(*update)(struct Entity_S *self);

	Uint8				doGenericUpdate;

}Entity;

/**
 * @brief: get a pointer to a new, blank entity
 * @return: NULL on out of memory or other orrer; a pointer to the blank entity otherwise.
*/
Entity* entity_new();

/**
 * @brief: free an entity previously allocated from the masterlist
 * @param: ent - pointer to the entity to free
 * @NOTE: the memory address should be set to NULL
*/
void entity_free(Entity* ent);

/** 
 * @brief: initializes the entity subsystem
 * @param: max_ents - how many entities to support "concurrently"
*/
void entity_system_init(Uint32 max_ents);

/**
 * @brief: draw an entity
 * @param: ent - pointer to ent to draw
*/
void entity_draw(Entity* ent);

/**
 * @brief: Draw all the entities in the system  (J note:  I want to have a _toBeDrawn flag, I think.. perhaps that would be nice?)
 * @NOTE:  LIGHTING MUST BE PROVIDED
 * @param: lightPost - where the light is in world spapce
 * @param: lightColor - color of the light
*/
void entity_system_draw_all(GFC_Vector3D lightPos, GFC_Color lightColor);

/**
 * @brief: Thinked all the ents :D
*/
void entity_system_think_all();

/**
 * @brief: Update le ents
*/
void entity_system_update_all();




#endif
