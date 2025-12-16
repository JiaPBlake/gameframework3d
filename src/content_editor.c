#include "simple_logger.h"

#include "gfc_input.h"
#include "gf2d_mouse.h"
#include "camera_entity.h"


#include "content_editor.h" // world includes window thank goodness


extern Uint8 _MOUSEBUTTON;

Uint8 _contentStarted;

char* filename;

Entity* cam_ent;
GFC_Vector3D camera_position;
float camera_speed;

Uint8 _drawWorld;
World *worldToMake; //singleton value; as a player can only work on one world at a time.
//(Its configuration can be SAVED to different json files... but the world itself as it exists in memory need only be 1 world)

Entity* currentObstacle;


void content_editor_destroy();
// ======== Forward declaration of local functions ^^


// RASSSSSS  BECAUSE keep in mind, my worlds are not managed by anything!!! I don't have a masterlist!!
	// :/// that's giving me anxiety .  I'ma do that rn
void content_editor_destroy() {
	if (worldToMake) {
		slog("Freeing content editor's world");
		world_free(worldToMake);
	}
	else {
		slog("WorldToMake is NULL...");
	}
}

void content_editor_close() {
	
	entity_free_all_in_world(worldToMake);
	_contentStarted = 0;
	cam_ent->think = NULL;
	cam_ent->update = NULL;
}

//  ** I also need to INITIALIZE a global obstacle :/

// int for a success status of 1	should really be called "_start"..?  ig?
int content_editor_initialize(const char *configFile) {
	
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
		if(button->actionType & BT_Increment || button->actionType & BT_Decrement) {
			button->action = change_parameter;
		}
		if (button->actionType & BT_CloseWindow) {
			// Nahh nvm.. I'm not gonna make any buttons be responsible for close()ing... just do that in game.c

			// Save button
			if (button->parameter == 2) {
				button->action = window_transition; //Save button should ALWAYS open new window
			}
		}
	}

	
	if(!worldToMake) worldToMake = world_new();
	if (!worldToMake) {
		slog("Could not create a new world. Cannot edit content");
		return 0;
	}
	worldToMake->space = NULL;
	worldToMake->radar_list_count = 0; //unnecessary value tbh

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

	worldToMake->lightPos = gfc_vector3d(0,0, 30);

	// (Do not bother making an entity_list)

	// Make a new list so we may add obstacles to it whenever the player Place's them
	worldToMake->obstacle_list = gfc_list_new();

	// ========== OBSTACLE
	//obstacles_initialize();
	//currentObstacle = obstacle_new_entity(OBT_Ring);


	// ======== CAMERA
	if(!cam_ent){
		cam_ent = camera_entity_spawn(NULL, "defs/camera_entity.def");
		SJson* json = NULL;
		if(configFile){
			json = sj_load(configFile);
			if (json) {
				float speed;
				sj_object_get_vector3d(json, "camera_position", &camera_position);
				slog("\n\n set with param \n\n");
				sj_object_get_float(json, "camera_speed", &speed);
				camera_set_speed(cam_ent, speed);
			}
		}
		else { //default values
			camera_position = gfc_vector3d(worldToMake->worldBounds.x, -worldToMake->worldBounds.y, 50);
			slog("\n\n AAAAAAAAAAAA \n\n");
		}
		sj_free(json);

	}
	else {
		slog("Camera entity already made for content editor");
	}
	cam_ent->think = camera_entity_think;
	cam_ent->update = camera_entity_update;
	gf3d_camera_look_at(gfc_vector3d(0, 0, 10), &camera_position);

	_drawWorld = 1;
	_contentStarted = 1;

	atexit(content_editor_destroy);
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
	if (!cam_ent) {
		slog("ERROR (T): NO CAMERA");
		return;
	}
	if(cam_ent->think) cam_ent->think(cam_ent);

	UI_Window *currentWin = NULL;

	if (gfc_input_command_down("cancel")) {  //World Forward = +Y  Camera Forward is facing -Y
		window_go_back();
		currentWin = window_get_active();
		// If I just escaped to the main menu, don't draw the world
		if (gfc_strlcmp(currentWin->name, "Start Screen") == 0) {
			_drawWorld = 0;
			//_contentStarted = 0;  // don't set this here... it'd be easier to ONLY turn this flag off
				//once the game has ACTUALLY started
		}
	}


}

// need constant access to the mouse state
void content_editor_update() {
	UI_Element* buttonPressed = { 0 };

	if (!cam_ent) {
		slog("ERROR (U): NO CAMERA");
		return;
	}
	if (cam_ent->update) cam_ent->update(cam_ent);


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


// Draw the world we're working on
void content_editor_draw() {
	if (!worldToMake) {
		slog("Bro... :(");
	}
	if(_drawWorld){
		world_draw(worldToMake, worldToMake->lightPos, worldToMake->lightColor);
	}
	// draw the current Obstacle,  AS WELL ASS  any of the world's current entities
	if (!currentObstacle) {
		//slog("Bro... :(");
	}

}
