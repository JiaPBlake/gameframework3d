#include "simple_logger.h"

#include "space.h"

void space_step(Space* space);

// Mainly to free all the different Lists that the Space has
void space_free(Space* space) {
	if (!space) {
		slog("No space to free");
		return;
	}
	if (space->StaticMeshes) gfc_list_delete(space->StaticMeshes);
	if (space->bodies) gfc_list_delete(space->bodies);
	if (space->staticBodies) gfc_list_delete(space->staticBodies);

	
	free(space);
}

//yeah. Realistically, I should only ever need ONE space.  esp since my world is primarily
Space* space_new(){
	Space *space;

	space = gfc_allocate_array(sizeof(Space), 1);

	space->StaticMeshes = gfc_list_new();
	space->bodies = gfc_list_new();
	space->staticBodies = gfc_list_new();

	space->iterations = 1; //Just set default values.  Upon getting the returned 'space',  you can then set_iterations() later
	space->steps = 1;
	return space;
}


void space_set_iterations(Space *space, Uint32 iterations){
	if (!space) return;
	if (iterations == 0) {
		slog("Your iterations are set to 0! Cannot make a space have 0  iterations");
		return;
	} 
	space->iterations = iterations;
	space->steps = 1/iterations;

}

//step update   for steps.  To be called (is NOT yet..) in the main game loop,  to ensure that this iteration is being done WITH THE SAME STATE DATA
void step_update(Space *space) {
	int i;
	if (!space) return;

	for (i = 0; i < space->iterations; i++) {

		space_step(space);
	}

}

//This is the step loop.  So, each individual step: iterates through all the bodies and checks EACH against every other body.
void space_step(Space* space){
	Body* b1;
	Body* b2;
	int i, c;
	if (!space) return;
	//prepare the space for an iteration - lowkey have no idea if this means anything MORE than resetting bodies,,, 'cause if it does, idk what else to reset.
	c = gfc_list_count(space->bodies);

	// o oOHHh  we're going through ALL the bodies in my space  hence why it's simultaneous -- or.  at least simultaneous by means of the state / locations of everything in a given frame
	//For every body:
	for (i = 0; i < c; i++) {
		b1 = gfc_list_get_nth(space->bodies, i);

		// Set my position to a temp position ???   and then carve up my velocity into steps


		//  OH! also chop up the steps
		body_reset_for_updates(b1, space->steps);

		//This function is where  we go:  "Hey, I wanna move in this direction. _Can_ I?"

		//LOOP AGAIN.   Each body will be tested against EVERY OTHER body :D
		for (i = 0; i < c; i++) {
			b2 = gfc_list_get_nth(space->bodies, i);
			if (b2 == b1) continue; //Don't test against myself



		}

		

	}

}


void space_add_body(Space *space, Body *body) {
	if ((!space) || (!space->bodies) || (!body)) return;
	gfc_list_append(space->bodies, body);
}

void space_add_static_body(Space *space, Body *body) {
	if ((!space) || (!space->bodies) || (!body)) return;
	gfc_list_append(space->bodies, body);
}