#ifndef __ENTITY_H__
#define __ENTITY_H__
// These ^ are "include guards"  :D

#include "gfc_text.h" //Text includes Types  *Fun fact Unit8 is an SDL type
#include "gfc_matrix.h"


#include "gf3d_mesh.h"

#include "world.h" //For the sake of collission:  get_floor_position()

//entity time


//Forward declaration of the structure:


//  If I want a list of Entities, I use a gfc_list() instead of ACCESSED EntitySystem's .entityList,   because entityList is OWNED by the EntitySystem...  and if accessed in literally any other file - world or otherwise - the WORLD will not own those entities. 

// Defining TYPE  "Entity"  BASED on this structure "Entity_S"
typedef struct Entity_S {
	Uint8				_inuse;
	GFC_TextLine		name;
	int					health;


	//Actually we want a model, but for now we're gonna call it Mesh
	Mesh			   *mesh;
	Texture			   *texture;
	GFC_Color			color;

	GFC_Matrix4			matrix;			//may or may not end up using
	GFC_Vector3D		position;   /**< Position of my Entity, based on the OBJECT data's 0,0,0 origin */
	GFC_Vector3D		rotation;
	GFC_Vector3D		scale;
	
	//	COLLISION:

	GFC_Vector3D		drawOffset;  //hm. wait I don't need to implement it like this
	/**< If I do use this to implement it, I would use it purely as a draw offset..
	i.e. the Agumon's Blender model had its origin like partway through its head.
	SO!  For me to draw it iteracting with the floor, to ensure it's head doesn't act like it's feet, I would set the draw offset.

	Which means all my collision math would use the Object's origin. Which in terms of its model IS it's head...
	   but I'd be DRAWING it some 10 units up, so that the feet are drawn where the head are.
	
	However. All that being said,  I plan to use Bounds based on the Blender-made origin anyway.

	*/

	//That being said further.. I have no idea how to extract the Center of an OBJ file bc I am SO UNFAMILIAR WITH BLENDER!! WOOPIEE!!

	//GFC_Primitive		collision;  //For later.
	GFC_Box				bounds;

	Uint16				drawShadow;  // ohhh boy..  Oct 23   a FLAG to draw it. Needs to be set in monster.spawn
	Uint16				drawBounds;

	
	//Physics related:
	float				maxSpeed;
	GFC_Vector3D		velocity;
	float				maxDownwardAccel;
	GFC_Vector3D		acceleration;

	void				(*draw)(struct Entity_S *self );
	void				(*think)(struct Entity_S *self);
	void				(*update)(struct Entity_S *self);

	//ohh yeah.  Data
	void			   *data;
	void				(*data_free)(struct Entity_S* self);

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
 * @brief: configure an entity using a json object
 * @param: self - pointer to ent to be configured (so, it must be entity_new()'d first.)
 * @param: json - pointer to the json object to use
*/
void entity_configure(Entity* self, SJson* json);

/**
 * @brief: configure an entity using a definition file
 * @param: self - pointer to ent to be configured (so, it must be entity_new()'d first.)
 * @param: filename - the name of the def file
*/
void entity_configure_from_file(Entity* self, const char* filename);

/**
 * @brief: Set the local world variable for entites to check the ground
*/
void entity_system_set_world();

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
