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

int incrementValue;

Uint8 _drawWorld;
World *worldToMake; //singleton value; as a player can only work on one world at a time.
//(Its configuration can be SAVED to different json files... but the world itself as it exists in memory need only be 1 world)

Entity* currentObstacle;
Entity* ringObstacle;
Entity* air_mineObstacle;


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
	if (currentObstacle) {
		slog("Freeing the currentObstacle");
		entity_free(currentObstacle);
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
	slog("\n\nBeginning Content Editor initialization");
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
	c = gfc_list_count(window->element_list);
	//slog("The buttonCount for the window is: %i",c);
	for (i; i < c; i++) {
		elem = gfc_list_nth(window->element_list, i);
		if (!elem) continue;

		button = &elem->ui.button;
		if (button->actionType & BT_CloseWindow) {
			// Nahh nvm.. I'm not gonna make any buttons be responsible for close()ing... just do that in game.c
		}

		if (button->actionType & BT_Increment || button->actionType & BT_Decrement) {
			//slog("Arrow button action function assigned");
			button->action = change_parameter;
		}

		if (button->actionType & BT_PickObstacle) {
			//slog("Button with sprite filename '%s' should PICK obstacle", button->sprite->filename);
			button->action = pick_obstacle;
		}

		if (button->actionType & BT_PlaceObstacle) {
			//slog("Button with sprite filename '%s' should PLACE AN obstacle", button->sprite->filename);
			button->action = place_obstacle;
		}

		if (button->actionType & BT_SaveMap) {
			//slog("Button with sprite filename '%s' IS THE SAVE BUTTON!!!", button->sprite->filename);
			button->action = content_save;
		}

	}
	slog("Content editor configured all its buttons");

	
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
	//obstacles_initialize();   //matter of fact..  don't even do this here.. I JUST implemented the flag to check, but just in case
	// get a new reference to a Ring:
	ringObstacle = obstacle_new_entity(OBT_Ring);

	// *Don't add them to the world yet.  Only do that on PLACE
	air_mineObstacle = obstacle_new_entity(OBT_Air_Mine);
	
	currentObstacle = ringObstacle;


	// ======== CAMERA
	if(!cam_ent){
		cam_ent = camera_entity_spawn(NULL, "defs/camera_entity.def");
		SJson* json = NULL;
		if(configFile){
			json = sj_load(configFile);
			if (json) {
				float speed;
				sj_object_get_vector3d(json, "camera_position", &camera_position);
				//slog("\n\n set with param \n\n");
				sj_object_get_float(json, "camera_speed", &speed);
				camera_set_speed(cam_ent, speed);

				sj_object_get_int(json, "increment_value", &incrementValue);
			}
		}
		else { //default values
			camera_position = gfc_vector3d(worldToMake->worldBounds.x, -worldToMake->worldBounds.y, 50);
			incrementValue = 1;
			//slog("\n\n AAAAAAAAAAAA \n\n");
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




void pick_obstacle(UI_Button* button) {
	if (!button) return;
	if (!button->obstacle_name) return;

	GFC_TextLine obst_str = {0};
	gfc_line_cpy(obst_str, button->obstacle_name);
	slog("Obstacle I should open is '%s'", obst_str);
	int obstType = 0;

	// every single time I make an obsacle_new_entity(),  the obstType is set FOR me.  so grab it:
	obstType = obstacle_get_type(currentObstacle);
	//and compare:
	if (gfc_strlcmp(obst_str, "ring") == 0) {
		// if it's NOT currently a ring, set it to point TO the ring object
		if( !(obstType & OBT_Ring) ) {
			currentObstacle = ringObstacle;
		}
		else {
			slog("Current obstacle is already a ring");
		}
	}

	else if (gfc_strlcmp(obst_str, "air_mine") == 0) {
		// if it's NOT currently a ring, set it to point TO the ring object
		if (!(obstType & OBT_Air_Mine)) {
			currentObstacle = air_mineObstacle;
		}
		else {
			slog("Current obstacle is already an air mine");
		}
	}

}

void change_parameter(UI_Button* button) {
	if (!button) return;
	if (!button->parameter) return; // All buttons have their parameter set to 0 by default
	// so if it's not a parameter-changing button,  don't change it

	// POSITION
	if (button->parameter & OP_Position) {
		if (button->actionType & BT_Increment) {
			//increment position of the current Obstacle
			if(button->value == 0){
				currentObstacle->position.x+= incrementValue;
			}
			else if (button->value == 1) {
				currentObstacle->position.y+= incrementValue;
			}
			else if (button->value == 2) {
				currentObstacle->position.z+= incrementValue;
			}
		}
		else if (button->actionType & BT_Decrement) {
			if (button->value == 0) {
				currentObstacle->position.x -= incrementValue;
			}
			else if (button->value == 1) {
				currentObstacle->position.y -= incrementValue;
			}
			else if (button->value == 2) {
				currentObstacle->position.z -= incrementValue;
			}
		}
	}
	// ROTATION
	else if (button->parameter & OP_Rotation) {
		if (button->actionType & BT_Increment) {
			//increment position of the current Obstacle
			if (button->value == 0) {
				currentObstacle->rotation.x += (incrementValue*GFC_DEGTORAD);
			}
			else if (button->value == 1) {
				currentObstacle->rotation.y += (incrementValue * GFC_DEGTORAD);
			}
			else if (button->value == 2) {
				currentObstacle->rotation.z += (incrementValue * GFC_DEGTORAD);
			}
		}
		else if (button->actionType & BT_Decrement) {
			if (button->value == 0) {
				currentObstacle->rotation.x -= incrementValue;
			}
			else if (button->value == 1) {
				currentObstacle->rotation.y -= incrementValue;
			}
			else if (button->value == 2) {
				currentObstacle->rotation.z -= incrementValue;
			}
		}
	}

}


void place_obstacle(UI_Button* button) {
	if (!button) return;
	world_add_obstacle(worldToMake, currentObstacle);
	slog("obstacle added");

	int obstType = 0;

	// every single time I make an obsacle_new_entity(),  the obstType is set FOR me.  so grab it:
	obstType = obstacle_get_type(currentObstacle);
	//and compare:
	// if the obstacle we just placed WAS A RING,  create a new one
	if (obstType & OBT_Ring) {
		ringObstacle = obstacle_new_entity(OBT_Ring);
		currentObstacle = ringObstacle;
	}

	if (obstType & OBT_Air_Mine) {
		air_mineObstacle = obstacle_new_entity(OBT_Air_Mine);
		currentObstacle = air_mineObstacle;
	}
	// copy / paste for other obstacles

}






// SAVE FILE:     Have the Save World button  BRING UP the new window:   with 3 buttons. One for each save file

// Once the world is saved,  don't delete it
void content_save(UI_Button* button) {
	if (!button) return;
	int save_file_index = 0;
	// figure out save files HERE in this function

	// including changing the  worldToMake->name


	// change up the filename accordingly,  then pass it into the world_save function:

	const char* filename[GFCTEXTLEN];  //this needs to be a BUFFERRRR silly ! Not a string you already defined 	
	// save INTO (buffer,  "printf args", varaibles)
	gfc_block_sprintf(filename, "New Test World %i.def", save_file_index);
	slog("Calling world save");
	world_save(worldToMake, filename);

	//draw text..?
	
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

	if (!currentObstacle) {
		currentObstacle = ringObstacle;
	}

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
			//slog("The name of the button I pressed is: %s", buttonPressed->name);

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
	if (currentObstacle) {
		currentObstacle->draw(currentObstacle, worldToMake->lightPos, worldToMake->lightColor);
	}

}
