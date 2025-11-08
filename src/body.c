

#include "body.h"

Body* body_new() {
	Body* b;
	b = gfc_allocate_array(sizeof(Body), 1);
	if (!b) return NULL;

	b->volumes = gfc_list_new(); //TO BE FREED
	return b;
}

void body_free(Body* b) {
	if (!b) return;

	if (b->volumes) {
		gfc_list_foreach(b->volumes, free);  //where free is the name of the function we're passting in to OPERATE on each.
		gfc_list_delete(b->volumes);
	}

	//THE COLLISION function is not owned by this particular Body.   ALSO DO NOT free the data bc it's not owned by us  ..?

	free(b);
}

void body_add_volume(Body* b, GFC_Primitive v) {
	GFC_Primitive* p;
	if (!b) return;

	p = gfc_allocate_array(sizeof(GFC_Primitive), 1); //Made a brand new copy of the shape provided as a paramter,   Gave you a pointer to it: p
	memcpy(p, &v, sizeof(GFC_Primitive));
	gfc_list_append(b->volumes, p);

}

void body_set_collision(Body* b, body_collide_func *collide, void *data) {
	if ((!b) || (!collide)) return 0;
	b->onCollide = collide;
	b->data = data;

}

//factor  or stepSize
void body_reset_for_updates(Body* b, float factor) {
	if (!b) return;

	//"It's a new day. I wanna be moving in that direction. Let's go:
	gfc_vector3d_scale(b->stepPosition, b->ent->position, factor);
	gfc_vector3d_scale(b->stepVelocity, b->ent->velocity, factor);
	b->stopped = 0;
}


// This is done in the Body loop OF the step loop.  For every Step that my body takes to try and get from Position A to Position B,  I run this test with myself, A,  vs every other body: b
int body_test_body(Body *a, Body *b) {
	int i, c;
	int j, d;
	GFC_Primitive *ap, *bp;
	GFC_Primitive apTest, bpTest;   //These will be what we ACTUALLY use to do the collision test

	if ((!a) || (!b)) return 0;
	//for each primitive in a,  test each primitive in b
	c = gfc_list_count(a->volumes);
	for (i = 0; i < c; i++) {
		
		ap = gfc_list_nth(a->volumes, i);
		apTest = gfc_primitive_offset(*ap, a->stepPosition);  //the offset needs to be My current Body position.

		d = gfc_list_count(b->volumes);
		for (j = 0; j < d; j++) {
			bp = gfc_list_nth(b->volumes, j);
			bpTest = gfc_primitive_offset(*bp, b->stepPosition);


			// "Test if the two primitives, now in world space, collide"
			// 
			// uhhh  do the sphere-sphere collide or the cube-cube collide
			// 
			// if so, call the callback on A AND B   so they both know.
			//if so, return 1

		}

	}

	return 0;
}