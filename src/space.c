#include "simple_logger.h"

#include "space.h"

static Space* theSpace;

void space_step(Space* space);

// Mainly to free all the different Lists that the Space has
void space_free(Space* space) {
	if (!space) {
		slog("No space to free");
		return;
	}

	//RIGHT!  ok.   GFC Lists do not OWN any of the data in them.
	//  And in both of these cases, I should not be responsible for trying to free any individual things in these lists.  Because Meshses are owned by mesh.c, and Bodies are owned by body.c--
				//wait.  I take that back for Bodies.

	if (space->StaticMeshes) gfc_list_delete(space->StaticMeshes);


	// ...  hmm. no. Because if Bodies are bound to a Space, then I want them to be cleaned up when the space is.  And I know I said I wasn't doing multiple worlds/levels but.. just in case
	// so I'm going to make a Manager for Bodies.  Such that I can clean up my whole list of them when needed.

	if (space->bodies) gfc_list_delete(space->bodies);
	
	// :|  matter of fact. I'll just leave it to the manager, yeah.  Do NOT attempt to free_all bodies here
	
	//if (space->staticBodies) gfc_list_delete(space->staticBodies);

	
	free(space);
}

//yeah. Realistically, I should only ever need ONE space.  esp since my world is primarily
Space* space_new(){
	Space *space;

	space = gfc_allocate_array(sizeof(Space), 1);
	if (!space) {
		slog("Space was not able to be allocated");
	}
	space->StaticMeshes = gfc_list_new();
	space->bodies = gfc_list_new();
	//space->staticBodies = gfc_list_new();  //I'm not using static bodies

	space->iterations = 1; //Just set default values.  Upon getting the returned 'space',  you can then set_iterations() later
	space->steps = 1;
	theSpace = space;
	return space;
}

Space* get_the_space() {
	return theSpace;
}


void set_the_space(Space* spaceToSet) {
	theSpace = spaceToSet;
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

			body_test_body(b1, b2);

		}

		

	}

}


void space_add_body(Space *space, Body *body) {
	if ((!space)) return;
	if (!space->bodies) {
		slog("The space has no list of bodies");
		return;
	}
	if (!body) {
		slog("No body provided to add to the space");
		return;
	}

	gfc_list_append(space->bodies, body);
	slog("Body added to list");
}

/*void space_add_static_body(Space* space, Body* body) {
	if ((!space) || (!space->bodies) || (!body)) return;
	gfc_list_append(space->staticBodies, body);
}*/