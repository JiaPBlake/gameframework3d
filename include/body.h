#ifndef __BODY_H__
#define __BODY_H__

//may not even need this   or-  I can save fully implementing it for after the midterm

#include "gfc_text.h"
#include "gfc_list.h"
#include "gfc_primitives.h"


typedef enum {
	CFM_none = 0,
	CFM_Player = 1,
	CFM_World = 2,
	CFM_Monster = 4,
	CFM_Object = 8
}CollisionFilterMask;
//Makes more sense to have it in here, as opposed to in space.   e.g. If you don't have an appropriate layer, you wouldn't even TEST for overlap

typedef struct Body_S {
	GFC_TextLine			name;
	GFC_Vector3D			position;
	GFC_Vector3D			velocity;
	GFC_Vector3D			acceleration;
	GFC_List			   *volumes;


	CollisionFilterMask		 mask;	 /**only collide when there's overlap*/
	void				   *data;
	void					(*onCollide)(struct Body_S *self, struct Body_S *other, void *data);
	// Where each thing will most likely have its own Collision function for its own purposes


	// Instead of taking one giant leap to the place I want ot end up,  I am going to divide it into smaller steps -- like a tenth, and make little baby 
	GFC_Vector3D	stepPosition;	//where I am at that particular step -- every iteration FROM point a to goal endpoint b
	GFC_Vector3D	stepVelocity;	//and how fast it's moving at that particular step

	Uint8			stopped;
}Body;

// in GFC list there's a   'gfc_work_function'  that's a type definition   ??
typedef void body_collide_func(Body *self, Body *other, void *data); /**<prototype for a work function */

Body* body_new();
void body_free();


//"I WILL need to set a callback function"
	// Takes a function pointer  AS a paramter.  figure out this syntax
void body_set_collision(Body* b, body_collide_func* collide, void* data);

void body_reset_for_updates(Body* b, float factor);

// 0 = no collide
// 1 = collide
int body_test_body(Body *a, Body *b);

#endif