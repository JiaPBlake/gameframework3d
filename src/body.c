#include "simple_logger.h"


#include "entity.h"
#include "body.h"

typedef struct {
	Body* body_list;
	Uint32 body_max;

}BodySystem;

static BodySystem body_system = { 0 };

// Forward declaration of functions:
void body_system_close();


Body* body_new(void* entParent) {
	/*Body* b; //This was from before I made the management system
	b = gfc_allocate_array(sizeof(Body), 1);
	if (!b) return NULL;*/

	int i;

	if (body_system.body_list) {
		for (i = 0; i < body_system.body_max; i++) {
			if (!body_system.body_list[i]._inuse) {
				//Set all the defaults   (We will generate the Matrix on a per-usage basis)
				body_system.body_list[i]._inuse = 1;
				//Let's try to set up the relationship between Bodies and Entities:
				if (entParent != NULL) {
					body_system.body_list[i].data = (Entity*)entParent; //NO IDEA if this type casting is going to work lmfao.  //JBody
				} // it's possible that I should go about this by making the BodyData structure,  and having the data's only data member be the Entity..?


				slog("Created a new body. Index: %i",i);
			// I'm going to use a SINGLE box (or.. circle ig) per Body just to be sure this works.  Maybe one day I'll implement more than 1 volume per body.. (I am lying so hard)
				//body_system.body_list[i].volumes = gfc_list_new(); //TO BE FREED
				
				return &body_system.body_list[i];
			}
		}
	}
	//otherwise
	return NULL;
}

void body_free(Body* b) {
	if (!b) return;

	// Since I'm only using a single Volume (GFC_Primitive),  and it's only a couple of floats, I don't need to free the single volume either
	/*if (b->volumes) {
		gfc_list_foreach(b->volumes, free);  //where free is the name of the function we're passting in to OPERATE on each.
		gfc_list_delete(b->volumes);
	}*/



	//THE COLLISION function is not owned by this particular Body.   ALSO DO NOT free the data bc it's not owned by us  ..?
	memset(b, 0, sizeof(Body));
	//free(b); //hm. If I'm understanding this Stack Overflow comment correctly..  Since free hands the memory block off to the OS to be used in smth else,, I think it should be okay if I just free() the entire List in the system_close function
}

void body_free_all() {
	int i;
	slog("Freeing all bodies");
	for (i = 0; i < body_system.body_max; i++) {
		if (body_system.body_list[i]._inuse) {
			body_free(&body_system.body_list[i]);
		}
	}
}

void body_system_close() {
	slog("Cleaning up the body system");
	//free all bodies
	if (body_system.body_list) {
		body_free_all();
		//free the body list we allocated
		free(body_system.body_list);   //consider adding this line into the first if block,  if the slog hits
	}

	memset(&body_system, 0, sizeof(BodySystem));
	//if (__DEBUG) slog("body system closed");
	slog("Body system closed");
}

void body_system_init(Uint32 max_bodies) {
	if (!max_bodies) {
		slog("Cannot initialize a body system with zero bodies");
	}

	body_system.body_list = gfc_allocate_array(sizeof(Body), max_bodies);
	if (!body_system.body_list) {
		slog("Failed to allocate %i bodies for the system", max_bodies);
		return;
	}
	body_system.body_max = max_bodies;
	atexit(body_system_close);
	slog("Body system initialized");
}


// shit.  I really don't know how I should handle this, bc idk if passing in a BOX to this paramteer is 1) Possible,  and 2) if possible, idk if it'll cause problems.
// Really consider looking back at how I handled this with Shape ..... ider which file that was in tho ngl to you
void body_set_volume(Body* b, GFC_Primitive *v) {
	if (!b || !v) return;

	// Let it be known that the box configures perfectly.  But the type is never properly set considering we just .  magic'd a bigger structure
	v->type = 5; //bc box equals 5
	b->volume = v; //Set my volume pointer to the ADDRESS of the Primitive (it will be a box) I just passed in
}

//ADD volume was for when I had a LIST of volumeS
/*void body_add_volume(Body* b, GFC_Primitive v) {
	GFC_Primitive* p;
	if (!b) return;

	p = gfc_allocate_array(sizeof(GFC_Primitive), 1); //Made a brand new copy of the shape provided as a paramter,   Gave you a pointer to it: p
	memcpy(p, &v, sizeof(GFC_Primitive));
	gfc_list_append(b->volumes, p);

}*/

// Set the callback function for when this body collides
void body_set_collision(Body* b, body_collide_func *collide/*, void* data*/) {
	if ((!b) || (!collide)) return 0;
	slog("The body's collision function has been set");
	b->onCollide = collide;
	
	//b->data = data;   //oh.. I'm not using data..

}

//factor  or stepSize
void body_reset_for_updates(Body* b, float factor) {
	if (!b) return;

	//"It's a new day. I wanna be moving in that direction. Let's go:
	gfc_vector3d_scale(b->stepPosition, b->position, factor);
	gfc_vector3d_scale(b->stepVelocity, b->velocity, factor);
	b->_stopped = 0;
}


// This is done in the Body loop OF the step loop.  For every Step that my body takes to try and get from Position A to Position B,  I run this test with myself, A,  vs every other body: b
int body_test_body(Body *a, Body *b) {
	//int i, c;
	//int j, d;
	GFC_Primitive *ap, *bp;  //The Primitives (shapes)
	GFC_Primitive apTest, bpTest;   //The shapes translated into World space, so we can test if they overlap
	int result;

	if ((!a) || (!b)) return 0;
	//for each primitive in a,  test each primitive in b
	//c = gfc_list_count(a->volumes);
	//for (i = 0; i < c; i++) {
		
	ap = a->volume; /*gfc_list_nth(a->volumes, i);*/
	apTest = gfc_primitive_offset(*ap, a->stepPosition);  //"the offset needs to be My current Body position."
	// ah!  I getchu.  Because the primitive (my box) is defined as a Corner & W,H,D   FROM my center...  I want the coordinates of the box (THE PRIMITIVE< 'ap') to now be in worldspace instead.

	//d = gfc_list_count(b->volumes);
	//for (j = 0; j < d; j++) {
	bp = b->volume; /*gfc_list_nth(b->volumes, j);*/
	bpTest = gfc_primitive_offset(*bp, b->stepPosition);


	// "Test if the two primitives, now in world space, collide"
	// 
	// uhhh  do the sphere-sphere collide or the cube-cube collide
	result = gfc_box_overlap(apTest.s.b, bpTest.s.b);
	if (result) {
		slog("BOXES COLLIDING");
		// if so, call the callback on A AND B   so they both know.
		//a->onCollide(a->ent,b);
		//monster_damage_player(Entity * self, Entity * collidedEnt);
		//ent->update(ent)


		
		//if so, return 1
		return 1;
	}


	

	//}

	//}

	return 0;
}