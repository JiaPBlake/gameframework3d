#ifndef __BODY_H__
#define __BODY_H__

//may not even need this   or-  I can save fully implementing it for after the midterm

#include "gfc_text.h"
#include "gfc_list.h"
#include "gfc_primitives.h"


//#include "entity.h" // only including it in the C file. It will be a void pointer here


//Makes more sense to have it in here, as opposed to in space.   e.g. If you don't have an appropriate layer, you wouldn't even TEST for overlap

typedef struct Body_S {
	GFC_TextLine			name;
	Uint8					_inuse;  //Because I AM making a management system for Bodies
	void					*ent;	 /**<Refernce to the Entity this Body belongs to*/  //consider getting rid of position and velocity here, and just always using the ent's
	//oh good god. this causes a circular dependency .  nvm. Just gonna have to keep updating position and whatnot when I test it FROM entity.. or,, where ever
	
	// by the gods.  we're gonna use a void pointer
	void					*data;
	void					(*onCollide)(void* self, void* other/*, void* data*/);
	// Where each thing will most likely have its own Collision function for its own purposes

	GFC_Vector3D			position;
	GFC_Vector3D			velocity;
	GFC_Vector3D			acceleration;
	
	
	// ==== Bounding stuff
	GFC_Primitive			*volume;	// uhhhhh pointer to  because whenever I make a body,  my Box shape will already exist IN Ent.
								//I just need to declare a Primitive, set the type, set the prim.s = boundingBox and then When I set_body_volume()? I give the address of the prim I just declared. (in my configur function most likely)
	//GFC_List			   *volumes;  //In the event I want to get specific with my Bodies' shapes


	// Instead of taking one giant leap to the place I want ot end up,  I am going to divide it into smaller steps -- like a tenth, and make little baby 
	GFC_Vector3D		stepPosition;	//where I am at that particular step -- every iteration FROM point a to goal endpoint b
	GFC_Vector3D		stepVelocity;	//and how fast it's moving at that particular step

	Uint8				_stopped;
}Body;

// in GFC list there's a   'gfc_work_function'  that's a type definition   ??
typedef void body_collide_func(Body *self, Body *other, void *data); /**<prototype for a work function */

Body* body_new();
void body_free(Body* b);
void body_free_all();

// To be used in Space, methinks
void body_system_init(Uint32 max_bodies);

// Set the volume of the body.
void body_set_volume(Body* b, GFC_Primitive* v);

//"I WILL need to set a callback function"
	// Takes a function pointer  AS a paramter.  figure out this syntax
void body_set_collision(Body* b, body_collide_func* collide/*, void* data*/);

void body_reset_for_updates(Body* b, float factor);


/**
 * @brief: Test two bodies to see if their volumes (boxes) collide
 * @param: a - pointer to the host body
 * @param: b - pointer to the body I'm testing against
 * @return: 1 if body a overlaps with body b, 0 if it doesn't

*/
int body_test_body(Body *a, Body *b);

#endif