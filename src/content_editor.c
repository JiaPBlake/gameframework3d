#include "simple_logger.h"

#include "gf2d_mouse.h"

#include "content_editor.h" // world includes window thank goodness


extern Uint8 _MOUSEBUTTON;

char* filename;

World *worldToMake; //singleton value; as a player can only work on one world at a time.
//(Its configuration can be SAVED to different json files... but the world itself as it exists in memory need only be 1 world)

Entity* currentObstacle;


void content_editor_close();
// ======== Forward declaration of local functions ^^


// RASSSSSS  BECAUSE keep in mind, my worlds are not managed by anything!!! I don't have a masterlist!!
	// :/// that's giving me anxiety .  I'ma do that rn
void content_editor_close() {
	if (worldToMake) {
		slog("Freeing content editor's world");
		world_free(worldToMake);
	}
	else {
		slog("WorldToMake is NULL...");
	}
}



//  ** I also need to INITIALIZE a global obstacle :/

// int for a success status of 1	should really be called "_start"..?  ig?
int content_editor_initialize() {
	
	UI_Window* window = {0};
	window = window_search_by_name("Content Editor");
	if (!window) {
		slog("ERROR : Content Editor window could not be found. Not initializing.");
		return 0;
	}
	// assign all the buttons
	int i, c = 0;
	UI_Element* elem = {0};
	UI_Button* button = {0};
	i = get_window_button_index(window); // get the index to start iterating from
	// and then literally just iterate through them right here...  can't conceivably make a function IN Window :/
	c = window->buttonCount;
	for (i; i < c; i++) {
		elem = gfc_list_nth(window->element_list, i);
		if (!elem) continue;

		button = &elem->ui.button;
		button->action = change_parameter;

	}

	
	worldToMake = world_new();
	if (!worldToMake) {
		slog("Could not create a new world. Cannot edit content");
		return 0;
	}
	worldToMake->space = NULL;

	// Look into appending a number to the end of this name for the sake of save slots
	gfc_line_cpy(worldToMake->name, "New World");

	worldToMake->terrain = gf3d_mesh_load_obj("models/terrain/biggerTerrain.obj");
	if (!worldToMake->terrain) {
		slog("Default world terrain cuold not be loaded... Content editor not initialized");
		return 0;
	}
	// texture filename: models/terrain/biggerTerrainTexture.png
	worldToMake->texture = gf3d_texture_load("models/terrain/biggerTerrainTexture.png");
	
	// pos is ofc  0, 0, 0
	worldToMake->position = gfc_vector3d(10,10,10);
	// just gonna test some values other than 0 to make sure I'm saving arrays correctly

	worldToMake->worldBounds = gfc_box(-600,-600, -60, 1200, 1200, 2000);

	worldToMake->lightColor = GFC_COLOR_WHITE;

	/*
	// and just set the position to like 30 units above the origin ig
	GFC_Vector3D		lightPos;
	


	// oh fuck me.  entity list NEEDS to have a player, at least.  yeahh yeah just the player :/  no monsters
		// consider this a free roaming obstacle course-maker! :D
	GFC_List* entity_list; //*<List of entities to be contained in our world/
	
	// I'm not in charge of initalizing this-  well.  it's initialized in the header file... ALL worlds have this max amount of blips
	GFC_Vector3D		radar_list[MAX_RADAR_BLIPS];
	
	
	int					radar_list_count;
	worldToMake->radar_list_count = 0;



	// this is the one that'll change the most.  don't even initalie it
	GFC_List* obstacle_list; //*<List of objects to be contained in our world/
	*/
	atexit(content_editor_close);
	return 1;
}





void change_parameter(UI_Button* button) {
	if (!button) return;
	if (!button->parameter) return; // All buttons have their parameter set to 0 by default
	// so if it's not a parameter-changing button,  don't change it

	if (button->parameter & OP_Position) {
		if (button->actionType & BT_Increment) {
			//increment position of the current Obstacle
		}
		else if (button->actionType & BT_Decrement) {
			//decrement position of the current Obstacle
		}
	}
	else if (button->parameter & OP_Rotation) {
		if (button->actionType & BT_Increment) {
			//increment
		}
		else if (button->actionType & BT_Decrement) {
			//increment
		}
	}

}














// SAVE FILE:     Have the Save World button  BRING UP the new window:   with 3 buttons. One for each save file

// Once the world is saved,  don't delete it
void content_save() {
	int save_file_index = 0;
	// figure out save files HERE in this function

	// including changing the  worldToMake->name


	// change up the filename accordingly,  then pass it into the world_save function:

	const char* filename[GFCTEXTLEN];  //this needs to be a BUFFERRRR silly ! Not a string you already defined 	
	// save INTO (buffer,  "printf args", varaibles)
	gfc_block_sprintf(filename, "New Test World %i.def", save_file_index);
	slog("Calling world save");
	world_save(worldToMake, filename);
}


int is_cursor_overlapping() {
	GFC_Vector2D mousePosition = gf2d_mouse_get_position();
	//is_point_overlapis_point_overlapping_buttonping(mousePosition, );
}

void content_editor_think() {

}

// need constant access to the mouse state
void content_editor_update() {
	UI_Element* buttonPressed = { 0 };

	if (_MOUSEBUTTON) {
		buttonPressed = get_button_overlap(gf2d_mouse_get_position());
		if (buttonPressed) {
			slog("The name of the button I pressed is: %s", buttonPressed->name);

			// CALL THE ACTION FUNCTION HERE
			if(buttonPressed->ui.button.action){
				buttonPressed->ui.button.action(&buttonPressed->ui.button);
			}
		}
	}

}
