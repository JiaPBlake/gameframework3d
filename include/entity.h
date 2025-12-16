#ifndef __ENTITY_H__
#define __ENTITY_H__
// These ^ are "include guards"  :D

#include "gfc_text.h" //Text includes Types  *Fun fact Unit8 is an SDL type
#include "gfc_matrix.h"


#include "gf3d_mesh.h"

#include "world.h" //For the sake of collission:  get_floor_position()
#include "physics.h" //QuatnerionNNN


typedef enum {
	CFM_none = 0,
	CFM_Player = 1,
	CFM_World = 2,
	CFM_Monster = 4,
	CFM_Projectile = 8
}CollisionFilterMask;

typedef enum {
	ETT_none = 0,
	ETT_player = 1,
	ETT_monsters = 2,
	ETT_obstacles = 4,
	ETT_MAX = 7
}EntityTeamType;

//  If I want a list of Entities, I use a gfc_list() instead of ACCESSED EntitySystem's .entityList,   because entityList is OWNED by the EntitySystem...  and if accessed in literally any other file - world or otherwise - the WORLD will not own those entities. 

//Forward declaration of the structure:
// Defining TYPE  "Entity"  BASED on this structure "Entity_S"
typedef struct Entity_S {
	Uint8				_inuse;
	GFC_TextLine		name;
	int					health;
	int					damage;


	//Actually we want a model, but for now we're gonna call it Mesh
	Mesh				   *mesh;
	Texture				   *texture;
	GFC_Color				color;

	GFC_Matrix4				matrix;			//may or may not end up using
	GFC_Vector3D			position;   /**< Position of my Entity, based on the OBJECT data's 0,0,0 origin */
	GFC_Vector3D			rotation;
	Quaternion				quat;		//For quaternion rotation (Namely just for my Player entity and Camera entity)
	GFC_Vector4D			quatVec;
	GFC_Vector3D			scale;
	
	//	COLLISION:
	GFC_Vector3D			center;
	GFC_Vector3D			drawOffset;  //hm. wait I don't need to implement it like this
	/**< If I do use this to implement it, I would use it purely as a draw offset..
	i.e. the Agumon's Blender model had its origin like partway through its head.
	SO!  For me to draw it iteracting with the floor, to ensure it's head doesn't act like it's feet, I would set the draw offset.

	Which means all my collision math would use the Object's origin. Which in terms of its model IS it's head...
	   but I'd be DRAWING it some 10 units up, so that the feet are drawn where the head are.
	
	However. All that being said,  I plan to use Bounds based on the Blender-made origin anyway.

	*/

	//That being said further.. I have no idea how to extract the Center of an OBJ file bc I am SO UNFAMILIAR WITH BLENDER!! WOOPIEE!!

	EntityTeamType			team;
	CollisionFilterMask		mask;				/**only collide when there's overlap*/
	GFC_Box					bounds;
	float					groundToleranceValue;	/**< To check to see if I should actually be teleported (stuck) to the ground or not*/

	Uint16					drawShadow;  // ohhh boy..  Oct 23   a FLAG to draw it. Needs to be set in monster.spawn
	Uint16					drawBounds;

	// Each entity will have a Body.  that is just the same thing as it's bounding box
	Body				*body;
	
	//Physics related:
	GFC_Vector3D		forward_direction;	/**< A constant reference value for the entity's SPAWNING forward-facing direction. Used as a way to reset the forward for calculations in the update function*/
	GFC_Vector3D		right_direction;	/**< A constant reference value for the entity's SPAWNING forward-facing direction. Used as a way to reset the forward for calculations in the update function*/
	GFC_Vector3D		up_direction;	/**< A constant reference value for the entity's SPAWNING forward-facing direction. Used as a way to reset the forward for calculations in the update function*/
	float				maxSpeed;
	float				minSpeed;
	GFC_Vector3D		velocity;
	float				maxDownwardAccel;
	float				accelerationFactor;
	float				acceleration;		/**< Constant acceleartion because I, for the life of me, cannot conceive working with an ACTUAL acceleration vector for any purpose that's not circular motion */
	GFC_Vector3D		acceleration_vector; /**< In case I... FOR SOME REASON need this??? Or I can use each value as a container for something whacky*/

	void				(*draw)(struct Entity_S *self, GFC_Vector3D lightPos, GFC_Color lightColor);
	void				(*think)(struct Entity_S *self);
	void				(*update)(struct Entity_S *self);

	void				(*collide_callback)(struct Entity_S* self);

	//ohh yeah.  Data
	void			   *data;
	void				(*data_free)(struct Entity_S* self);

	Uint8				doGenericThink;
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
 * @brief: free all entities in given world
 * @param: world - pointer to the world whose entities (including obstacles) you want to free
*/
void entity_free_all_in_world(World* world);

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
 * @returns: The active world
*/
World *entity_system_set_world();


// ==========  Collision =============

int entity_collision_check(Entity* self, Entity* other);

GFC_List* entity_collide_all(Entity* self);

/**
 * @brief: Set the collision Mask of the Entity
 * @param: self - pointer to ent to set the mask of
 * @param: collFilterMask - the string value of the mask, as defined in its definition file
*/
void entity_set_collision_mask(Entity* self, const char* collFilterMask);

/**
 * @brief: Use hardcoded values to make the entity bounce back if it hits the edge of the terrain world
 * @param: ent - pointer to ent that's thinking
 * @return: 1 if it did leave the world, 0 if it didn't
*/
int entity_basic_world_bounds_check(Entity* ent);

void entity_stay_in_world_bounds(Entity* ent);

/**
 * @brief: Set the floor position. Upon colliding with the floor, this function also takes on the responsibility of setting their position to be just above the floor.
 * @param: ent - pointer to ent
 * @param: world - pointer to the world
 * @contactPoint - Pointer to the vector output you'd like to use to store the contact point of the collision
 * @return: 1 if the entity collided anywhere with the ground, 0 if it didn't
*/
Uint8 entity_world_floor_collision(Entity* ent, World* world, GFC_Vector3D* contactPoint);


/**
 * @brief: GET the (z, mainly) position of the floor
 * @return: The vector representing the world's floor
*/
GFC_Vector3D entity_get_floor_position();



/**
 * @brief: Return the radar information that the entity system is using.  (I know I'm doing this a little backwards.. I just need it work, okay??)
 * @param: rangeOutput - pointer to the float you want to house the range of the radar (Also acts as a return value)
 * @return: pointer to the radar element from the Flight UI's Window element_list
*/
UI_Element* entity_get_radar(float *rangeOutput);

/**
 * @brief: Update the player's radar based on near enough enemies
*/
void entity_update_radar();

/**
 * @brief: Set the range of the radar (based on its sprite) for the entity system to determine who is near me
*/
void entity_set_radar_range();


//  Callback functions for collision

void monster_damage_player(Entity* self, Entity* collidedEnt);



/**
 * @brief: Thinked all the ents :D
*/
void entity_system_think_all();

/**
 * @brief: Update le ents
*/
void entity_system_update_all();


/**
 * @brief: draw an entity
 * @param: ent - pointer to ent to draw
*/
void entity_draw(Entity* ent, GFC_Vector3D lightPos, GFC_Color lightColor);

/**
 * @brief: draw an entity who uses Quaternions to rotate
 * @param: ent - pointer to ent to draw
*/
void entity_draw_q(Entity* ent, GFC_Vector3D lightPos, GFC_Color lightColor);

/**
 * @brief: draw the player, changing its mesh to achieve animation
 * @param: ent - pointer to ent to draw
*/
void player_draw(Entity* ent, GFC_Vector3D lightPos, GFC_Color lightColor);

/**
 * @brief: Draw all the entities in the system  (J note:  I want to have a _toBeDrawn flag, I think.. perhaps that would be nice?)
 * @NOTE:  LIGHTING MUST BE PROVIDED
 * @param: lightPost - where the light is in world spapce
 * @param: lightColor - color of the light
*/
void entity_system_draw_all(GFC_Vector3D lightPos, GFC_Color lightColor);



#endif
