#include <SDL.h>

#include "simple_logger.h"

#include "gfc_input.h"
#include "gfc_audio.h"

#include "camera_entity.h"
#include "player.h"

#include "projectile.h" // Both to spawn the player's projectile, and ALSO! To configure the projectiles before any other entity needs the
#include "obstacles.h" //god please don't break..

/*
#include "camera.h"
#include "collision.h"
#include "world.h"
//#include "window.h" //to set selected AND for everything about Player input in the god damn think function..
#include "inventory.h"
#include "battle.h"

//extern Entity *otherEnt;  //artifact of old thinking (me trying to implement collision before we went over it in class
Uint8 _INBATTLE = 0;
//Uint8 _NEWENCOUNTER = 0;  //I can now take care of this fully within Object.c
extern Uint32 _MOUSEBUTTON;
Uint8 health_frame = 5;
int keySelectTimer = 0; //10 frames
int jumpKeyTimer = 0; //Can only hold for 300 frames
Uint8 _INVENTORY_FLAG = 0;
Uint8 rightKey = 0;
Uint8 leftKey = 0;

extern GFC_Sound* test_sound;


void player_damage(Entity* self, Entity* other, Entity* creit, float damage, Uint8 damageType);
*/


void player_data_free(Entity* self);
void player_think(Entity* self);
void player_move_test(Entity* self);
void player_handle_obstacle_collission(Entity* self, Entity* other, ObstacleType type);

Uint8	_moving = 0;
Uint8	_dead = 0;
Uint8	_flying = 0;
Uint8	_attacking = 0; //definitely gonna wanna make more than one of these  for the TYPE of attack.  but.. yeah !

int		animation_flight_timer = 0;  //The cap that we reset timer to

// ==========  ABILITIES & LEVELS

Uint8 _unlockedSprinting = 0;

Uint8 _unlockedShield = 0;
Uint8 shieldUp = 0;
int shieldDuration;
int shieldDurationTimer = 0;
int shieldCooldown;
int shieldTimer = 0;
//

//This could also be an entity thing:
int healthDecreaseCooldown = 20;
int healthDecreaseTimer = 0;

//if you want to make the player a global entity for other files to access
Entity* thePlayer = NULL;


// "Rule of 3"s in programming: if ever we need a constant Constructor -  we'll need a Deconstructor  as well as a co-? Constructor
typedef struct {
	Entity			*camera;  //Camera entity that will follow us around. In case I need to access it
	GFC_Color		originalColor;
	float			originalMaxSpeed;  // for SPRINTING.   If I level up, this value should change too
	Mesh			*mesh_original; // The original (T-posing) mesh of the dino
	Mesh			*mesh_flying_wing_up; // The mesh to use when flying  (Wing up)
	Mesh			*mesh_flying_wing_down; // The mesh to use when flying  (Wing down)
	Mesh			*mesh_breath_attack;	// Mesh to use when attacking (breath attacks)
	Mesh			*mesh_tail_attack;	// Mesh to use when attacking (tail attacks)

	int				animation_flight_time; // The number of frames that should pass before we flap our wings -- the cap that we reset the timer (global variable ^) to.

	Entity			*projectile;
	Uint8			_projectileFired;
	float			projectileCooldown;
	float			projectileCounter;

	GFC_Vector3D	forward_vector;
	GFC_Vector3D	up_vector;
	GFC_Vector3D	right_vector;
	GFC_Vector3D	movement_vector; //This should be a normal vector
	
	GFC_Vector3D	angle_vector;
	float			turn;


	float			radar_scale;  // The scale between my radar's Screen space and 3D World space


	int				level_Exp; // every 100 we'll level up
	int				level;		// my actual level  (Level 1, level 2, etc)

	int				collissionTimer;
	int				collissionCooldown;

}PlayerEntityData;



void player_data_free(Entity* self) {
	//slog("Made it to the player_data_free function even though it's a void pointer");
	if ((!self) || (!self->data)) return;

	PlayerEntityData* data;
	data = (PlayerEntityData*)self->data; //cast the Void pointer specifically to a PlayerEntityData* pointer

	if(data->mesh_original){
		self->mesh = data->mesh_original;
	}
	//slog("data->mesh_original filename: '%s' is: %p\nself->mesh filename: '%s' is: %p", data->mesh_original->filename, data->mesh_original, self->mesh->filename, self->mesh); //Jlog
	data->mesh_original = NULL;
	// hrm.  Yeah. Free the alternate meshes HERE, since they were my responsibility...
		// AND THEN  SET MY MESH equal to my original one.   So that once I'm back in entity_free() -  I have THAT FILE be responsible for freeing that mesh.
		// Since I'm error proofing, I COULD free it here.. and I won't fail nor crash buuut :P  idk. I wanna be consistent
	if (data->mesh_flying_wing_up) {
		//slog("data->mesh_flying_up filename: '%s' is: %pp", data->mesh_flying_wing_up->filename, data->mesh_flying_wing_up); //Jlog
		gf3d_mesh_free(data->mesh_flying_wing_up);
	}
	if (data->mesh_flying_wing_down) {
		//slog("data->mesh_flying_up filename: '%s' is: %pp", data->mesh_flying_wing_down->filename, data->mesh_flying_wing_down); //Jlog
		gf3d_mesh_free(data->mesh_flying_wing_down);
	}
	if (data->mesh_breath_attack) {
		//slog("data->mesh_flying_up filename: '%s' is: %pp", data->mesh_breath_attack->filename, data->mesh_breath_attack); //Jlog
		gf3d_mesh_free(data->mesh_breath_attack);
	}
	if (data->mesh_tail_attack) {
		//slog("data->mesh_flying_up filename: '%s' is: %pp", data->mesh_tail_attack->filename, data->mesh_tail_attack); //Jlog
		gf3d_mesh_free(data->mesh_tail_attack);
	}

	//free the data once we're done with it
	free(data);	//BECAUSEE   my Entity, self.  ONLY knows "data"  as a void pointer.  It does not know that it's a PlayerEntityData
	self->data = NULL; //could have just done   free(self->data),  but!  if we have other things to be cleaned up,  like a Sprite !!  making a PlayerEntityData pointer is (the only...?) best way to access it
}

Entity* player_get_the() {
	return thePlayer;
}


// mein GOTT  it works.
void player_animation(Entity* player) {
	if ((!player) || (!player->data)) return;

	PlayerEntityData* data;
	data = (PlayerEntityData*)player->data; //cast the Void pointer specifically to a PlayerEntityData* pointer

	if (_flying) {
		animation_flight_timer--; // decrease the timer
		if (animation_flight_timer < 0) {
			if (player->mesh == data->mesh_original || player->mesh == data->mesh_flying_wing_up) {
				player->mesh = data->mesh_flying_wing_down;
			}
			else if (player->mesh == data->mesh_original || player->mesh == data->mesh_flying_wing_down) {
				player->mesh = data->mesh_flying_wing_up;
			}
			animation_flight_timer = data->animation_flight_time; //reset the timer
		}
	}
	else {
		player->mesh = data->mesh_original;
	}

}

// I STRAIGHT UP COPIED THIS FROM 2D LMFAOO   get to work on changing it

/*Entity* player_new_entity(GFC_Vector2D position, const char* defFile) //added def file const char *
{
	Entity *self;

	PlayerEntityData *data; //lmfao make sure this is a pointer

	if (thePlayer) {
		gfc_vector2d_copy(thePlayer->position, position);
		slog("The Player already exists");
		return thePlayer;
	}

	self = entity_new();  //create the new entity [spot in our total Entity List]. Where-in its _inuse flag will be set.
	//now, we have an empty section of memory to work with, to fill in all the data members of our Entity class
	if (!self) {
		slog("failed to spawn a new player entity");
		return NULL;
	}
	entity_configure_from_file(self, defFile);  //Configure the entity (Loading the sprite and setting spawn position)
	if (position.x >= 0) { gfc_vector2d_copy(self->position, position); } //position override from the parameters
	//if position is a negative vector, don't override, just use the one from the def file

	//Gravity is a constant.
	self->gravity.x = self->acceleration.x;  //X I will use to give the player that upward boost in initial velocity while they hold Up
	self->gravity.y = self->acceleration.y;  //Y is normal gravity. which should only start taking place after the key is released
	self->acceleration.x = 0;

	self->layer = ECL_Entity;
	self->layer |= ECL_ALL; //The Player should collide with all possible things. Other Entities, the World, AND Items
	self->team = ETT_player;
	self->think = player_think;  //Set my entity's Think function   TO the function we make in this file!
	self->update = player_update;
	//self->damage = player_damage;

	//Feb 24:
	self->data_free = player_data_free;
	//Feb 24:   Polymorphism --  our Player IS an Entity, but we're adding more to it
//And I don't have to worry about trying to implement this into entity_configure,  because all this upcoming info is SPECIFIC to the player
	data = gfc_allocate_array(sizeof(PlayerEntityData), 1);
	if (data) {
		data->fierce_points = 0;
		data->docile_points = 0;
		data->cunning_points = 0;
		data->attack_stat = 5;
		data->persuasion_stat = 5;
		data->worthiness_stat = 5;

		slog("Trying to initialize the player's inventory");
		inventory_init(&data->inventory); //Player Entity Data's inventory

		//inventory_add_item(&data->inventory, "item_resounding_artifact");  //Just did this for testing purposes
		self->data = data;   //"data" is the type-associated version.
	}
	

	//Set my global variable. So others can find me with the player_get_the() function
	thePlayer = self;
	test_sound = gfc_sound_load("audio/dink.mp3", 0.3, 1);
	if (!test_sound) {
		slog("What the!! :(  Player new  no loaded test sound");
	}
	else {
		slog("HEYOOO soundies work");
	}

	return self;
}*/
Entity* player_new_entity(GFC_Vector4D position, const char* defFile) //added def file const char *
{
	//slog("Made it to the player_new_entity function"); //Jlog
	Entity* self;
	PlayerEntityData* data; //lmfao make sure this is a pointer
	if (thePlayer) {
		gfc_vector3d_copy(thePlayer->position, gfc_vector4dxyz(position));
		slog("The Player already exists");
		return thePlayer;
	}

	// Since the player will almost always be the first entity made, configure the projectiles before it spawns.  (should.. DEFINITELY have architected this better but whatever)
	//projectiles_initialize();  //moved to world because that makes infinitely more sense; I just hope it doesn't cause a circular dependency :||
	
	self = entity_new();  //create the new entity [spot in our total Entity List]. Where-in its _inuse flag will be set.
	//now, we have an empty section of memory to work with, to fill in all the data members of our Entity class
	if (!self) {
		slog("failed to spawn a new player entity");
		return NULL;
	}
	SJson* json;
	json = sj_load(defFile);
	if (!json) {
		slog("Could not load JSon from Player definition file");
		return NULL;
	}
	//entity_configure_from_file(self, defFile); // Now that I'm implementing the player's projectile... my player.def has extra things that I need to extract from THIS funciton.
	entity_configure(self, json);


	//position override from the parameters:
	if (position.w > 0) { //if position is a negative vector, don't override, just use the one from the def file
		//slog("Position override for Monster %s.  Should be at X position: %f",self->name, position.x);
		gfc_vector3d_copy(self->position, gfc_vector4dxyz(position));
		//slog("Position override from World file: x: %f, y: %f, z: %f, w: %f", position.x, position.y, position.z, position.w); //Jlog - Position override
	}

//Player-specific things to set.  AFTER the generic entity configuration:

	//draw, think, update
	self->think = player_think;  //Set my entity's Think function   TO the function we make in this file!
	self->doGenericUpdate = 0;
	//self->update = player_update;
	self->update = player_update;
	self->draw = player_draw;


	self->team = ETT_player;


	GFC_Vector3D fd = gfc_vector3d(0, 1, 0); // initialize it to be facing toward the screen.	
	// but ACTUALLY USE my rotation, as defined in my config file to set it.  (incase I change my mind:)
	gfc_vector3d_rotate_about_z(&fd, self->rotation.z); // Because I could initialize my player to have either  0* or 180* rottaion ABOUT z.. IN my config file.
	//slog("My player forward vector is: x: %f, y:%f, z:%f", gfc_vector3d_to_slog(fd)); //J log

	self->forward_direction = fd; // THIS value will be the one that changes every frame, so that my camera can access it

	self->data_free = player_data_free;

	data = gfc_allocate_array(sizeof(PlayerEntityData), 1);
	if (!data) {
		slog("Player entity could not allocate any data");
	}
	//now initialize all the player data I need to.
	sj_object_get_float(json, "radar_scale", &data->radar_scale);	//How fast I should turn

	// ======== Sequence of Meshes ==========
	// I'm gonna use drawBuonds as a flag for whether I should even load up the anims.. because it takes a little bit lol
	sj_object_get_int(json, "draw_anims", &self->drawBounds);
	
	if(self->drawBounds){
		const char* filename = NULL;
		data->mesh_original = self->mesh;  // holy fuck I think it's because I implemented get it by filename . SPECIFICALLY BECAUSE I FREE THE TEST MONSTER'S MESH FIRST THING!! RAAHHH
	
		sj_object_get_int(json, "animation_flight_timer", &data->animation_flight_time);
		animation_flight_timer = data->animation_flight_time;
		//slog("\n\nFlight time is set to: %i", data->animation_flight_time);

		filename = sj_object_get_string(json, "mesh_fly_up");
		if (filename) { //if it has a mesh
			data->mesh_flying_wing_up = gf3d_mesh_load_obj(filename);
			if (!data->mesh_flying_wing_up) {
				slog("Flying (UP) Mesh did not load for the player from obj file: %s", filename);
			}
		}
		else {
			slog("Filename could not be read for Flying (UP) Mesh");
		}
		filename = NULL;
		filename = sj_object_get_string(json, "mesh_fly_down");
		if (filename) { //if it has a mesh
			data->mesh_flying_wing_down = gf3d_mesh_load_obj(filename);
			if (!data->mesh_flying_wing_down) {
				slog("Flying (DOWN) Mesh did not load for the player from obj file: %s", filename);
			}
		}
		else {
			slog("Filename could not be read for Flying (DOWN) Mesh");
		}
	}

	
	data->level = 1;
	data->level_Exp = 0;
	sj_object_get_int(json, "collission_cooldown", &data->collissionCooldown);
	
	sj_object_get_int(json, "shield_duration", &shieldDuration);
	sj_object_get_int(json, "shield_cooldown", &shieldCooldown);
	shieldTimer = shieldCooldown;
	shieldUp = 0;


	// =============================  Save original values into data

	data->originalColor = self->color;
	data->originalMaxSpeed = self->maxSpeed;
	sj_object_get_float(json, "turn", &data->turn);	//How fast I should turn

	
	// ================= PLAYER ROTATION =========================

	data->angle_vector = gfc_vector3d(0, 0, 0); // initialize the angle_vector to be 0.  Used for turning
	
	//self->quat = get_camera_quaternion_struct(data->camera); // I don't want to use the Camera's quaternion
	GFC_Vector3D quat_norm = {0};
	float angleToUse = 0;
	sj_object_get_vector3d(json, "quaternion_normal", &quat_norm);
	sj_object_get_float(json, "quaternion_angle", &angleToUse);
	angleToUse *= GFC_DEGTORAD;
	self->quat = jb_quaternion(quat_norm, angleToUse); // Try to initialize it as a Eular Right Vector
	self->quatVec = jb_quaternion_vector(self->quat.normalVector, self->quat.angle);
	quaternion_rotate(&self->quatVec, gfc_vector3d(0, 0, 1), 180 * GFC_DEGTORAD); // rotate me to face away from the camera
	
// ================================     Direction Initialization    ======================================================
	// The DATA value: `forward_vector` will serve as the forward-facing direction in which they SPAWN!!!
	// it is used as a reference point:  Something to reset back to every update frame, such that when we use quaternions (or even matrices, for that matter) to rotate, we MAP TO the place.
		// as opposed to being stuck in an infinite rotation, even when no movement/camera panning is occurring
	data->camera = camera_entity_spawn(self, "defs/camera_entity.def");

	data->forward_vector = self->forward_direction;
	//slog("My player's forward vector has values:  x:%f, y:%f, z:%f", gfc_vector3d_to_slog(data->forward_vector)); //Jlog
	data->up_vector = gfc_vector3d(0, 0, 1); //initialize it as global up to start with
	// Right vector we can always re-calculate. Because forward is going to be moving a LOTT.
	gfc_vector3d_cross_product(&data->right_vector, data->forward_vector, data->up_vector); //Right is F X U
	//slog("My player's right vector is:  x:%f, y:%f, z:%f", gfc_vector3d_to_slog(data->right_vector));	//Jlog

	self->up_direction = data->up_vector;
	self->right_direction = data->right_vector;

	
// =======================================  PROJECTILES
	/*
	sj_object_get_float(json, "projectile_cooldown", &data->projectileCooldown);
	//slog("Player has a Projectile Cooldown set to %f", data->projectileCooldown);
	slog("Creating the Players's projectile ENTITY now:");
	//data->projectile = projectile_new_entity(self, "defs/projectile_straight.def");
	data->projectile = projectile_new_entity(self, PT_Player_Spike);

	data->_projectileFired = 1;
	data->projectileCounter = 0;
	*/
// =====================

	self->data = data;   //"data" is the type-associated version.
	//Set my global variable. So others can find me with the player_get_the() function
	thePlayer = self;

	//slog("Player done"); //Jlog
	sj_free(json);
	return self;
}


//Deprecated
/*Entity* player_new_entity_test(/*GFC_Vector3D position, const char* defFile asterisk/) //added def file const char *
{
	Entity* self;
	PlayerEntityData* data; //lmfao make sure this is a pointer
	
	if (thePlayer) {
		slog("The Player already exists");
		return thePlayer;
	}
	
	
	self = entity_new();  //create the new entity [spot in our total Entity List]. Where-in its _inuse flag will be set.
	//now, we have an empty section of memory to work with, to fill in all the data members of our Entity class
	if (!self) {
		slog("failed to spawn a new player entity");
		return NULL;
	}
	//populate the data manually (no longer needed now that I've implemented entity configure
	/*gfc_line_cpy(self->name, "Player");
	self->mesh = gf3d_mesh_load_obj("models/dino/dino.obj");
	self->texture = gf3d_texture_load("models/dino/dino.png");
	
	self->color = gfc_color8(47, 10, 107, 255); // 2f036b  whicih is  47, 3, 107

	gfc_matrix4_identity(self->matrix); //may or may not end up using
	//self->position = position;
	self->position = gfc_vector3d(0, 5, 0);
	self->drawOffset = gfc_vector3d(0, 0, 0);

	self->rotation.z = GFC_PI;

	self->velocity.z = gfc_crandom(); aseterisk/
	
	entity_configure_from_file(self, "defs/player.def");
	//entity_configure_from_file(self, defFile);
	//if (position.x >= 0) { gfc_vector2d_copy(self->position, position); } //position override from the parameters
	//if position is a negative vector, don't override, just use the one from the def file


//Player-specific things to set.  AFTER the generic entity configuration:

	//draw, think, update
	self->think = player_think;  //Set my entity's Think function   TO the function we make in this file!
	self->doGenericUpdate = 1;
	//self->update = player_update;
	self->update = player_update;
	
	
	self->data_free = player_data_free;

	data = gfc_allocate_array(sizeof(PlayerEntityData), 1);
	if (!data) {
		slog("Player entity could not allocate any data");
	}
	//now initialize all the player data I need to.

	data->camera = camera_entity_spawn(self);

	self->data = data;   //"data" is the type-associated version.
	//Set my global variable. So others can find me with the player_get_the() function
	thePlayer = self;

	self->drawBounds = 1; //Testing bounds

	slog("Player done");
	return self;
}*/

/*
//==============================	CONFIGURING MOVES

	//I want to make a list of the strings we extract from the def file...   OR
self->move_list = gfc_list_new();
GFC_List* moveNames;

SJson* moveList, * movy;
int i, c;


moveNames = gfc_list_new();
//Test this first,  but honestly I think I wanna use gfc_text_word for this..
const char* move_name = NULL;

//Extract the list of Move Names
moveList = sj_object_get_value(json, "moveList"); //This is now a list/array of N objects
if (moveList) {
	c = sj_array_get_count(moveList);
	//slog("The number of entities that belong to this World's list is: %i",entCount);	//Jlog

	for (i = 0; i < c; i++) {

		movy = sj_array_get_nth(moveList, i); //Get the specific json object, which.. only contains the name for now

		//I  doo think I kinda wanna split it up into     key: AttackList    and key: ConverseList once I implement dialogue


		if (movy) {
			move_name = sj_object_get_string(movy, "name");    //Get the name of the entity/JSon object
			if (move_name) {  //append the string to the list
				//slog("On iteration: %i,  the name for the move is: %s", i, move_name);
				gfc_list_append(moveNames, move_name);
			}

		}
	}

	configure_moves_for_ent(moveNames, self->move_list);
}
else { slog("Entity name %s dose not have a moveList", self->name); }
gfc_list_delete(moveNames);

}
*/

// uhhh idk just in case I need to do it again..?
void player_set_camera_ent(Entity* self, Entity* cam) {
	PlayerEntityData* data;
	if ((!self) || (!self->data)) return;
	data = self->data;
	data->camera = cam;
}

// instead of trying to display text, I might just made my own color red lmfao
/*void player_display_health() {
	gf2d_font_draw_line_tag(char* text, FontTypes tag, GFC_Color color, GFC_Vector2D position);

}*/


//This should probably be an entity function..  so all my ents can take damage lol
void player_take_damage(Entity* self, int damage) {
	
	if(healthDecreaseTimer <= 0) {
		self->health = self->health - damage;
		healthDecreaseTimer = healthDecreaseCooldown;
		slog("Player health is now: %i",self->health);
	}
	else {
		healthDecreaseTimer--;
	}
}

float player_get_radar_scale() {
	if (!thePlayer || !thePlayer->data) return;

	PlayerEntityData* data;
	data = thePlayer->data;

	return data->radar_scale;
}

GFC_Vector3D player_get_forward_vector(GFC_Vector3D* out) {
	if (!thePlayer || !thePlayer->data) {
		slog("No player to return the forward vector of...");
		return;
	}
	PlayerEntityData* data;
	data = thePlayer->data;
	if(out){
		out->x = thePlayer->forward_direction.x;
		out->y = thePlayer->forward_direction.y;
		out->z = thePlayer->forward_direction.z;
	}
	return thePlayer->forward_direction;
}

GFC_Vector3D player_get_up_vector(GFC_Vector3D* out) {
	if (!thePlayer || !thePlayer->data) {
		slog("No player to return the forward vector of...");
		return;
	}
	PlayerEntityData* data;
	data = thePlayer->data;
	out->x = thePlayer->up_direction.x;
	out->y = thePlayer->up_direction.y;
	out->z = thePlayer->up_direction.z;
	return thePlayer->up_direction;
}

void player_increase_EXP(int exp) {
	if (!thePlayer || (!thePlayer->data)) return;
	PlayerEntityData* data;
	data = thePlayer->data;

	data->level_Exp += exp;
	slog("Exp increased by %i",exp);
	if (data->level_Exp > 100 * data->level*0.5) {
		data->level++;
		slog("Player leveled up! (Current EXP: %i)", data->level_Exp);
	}

	if (data->level > 1) {
		if (!_unlockedSprinting) {
			slog("You've unlocked sprinting!");
			//set_mission_text("Mission: Pass through all the rings");
		}
		_unlockedSprinting = 1;
	}

	if (data->level > 2) {
		if (!_unlockedShield) {
			slog("You've unlocked a shield!");
		}
		_unlockedShield = 1;
	}

}

int player_get_collission_timer() {
	if (!thePlayer || (!thePlayer->data)) return;
	PlayerEntityData* data;
	data = thePlayer->data;

	return data->collissionTimer;
}

void reset_player_collission_timer() {
	if (!thePlayer || (!thePlayer->data)) return;
	PlayerEntityData* data;
	data = thePlayer->data;

	data->collissionTimer = data->collissionCooldown;
}


int player_get_shield_status() {
	return shieldUp;
}

void player_handle_obstacle_collission(Entity* self, Entity* other, ObstacleType type) {
	if ((!self) || (!other) || (!type)) return;
	switch (type)
	{
	case OBT_Ring:
		slog("not yet fully supported");
		//player_increase_points();   //both for leveling up AND for keeping track of how many rings passed.  prob won't be a 1:1 ratio but, who knows !
		break;
	case OBT_Tunnel:
		slog("not yet supported");
		break;
	case OBT_Air_Mine:
		player_take_damage(self, other->damage);
		break;
	case OBT_Pillar:
		slog("not yet supported");
		break;
	case OBT_EndPoint:
		slog("not yet supported");
		break;
	default:
		break;
	}

}



void player_think(Entity* self) {
	if (!self) return;

	PlayerEntityData* data;
	data = self->data;

	self->acceleration_vector = gfc_vector3d(0, 0, 0);
	_moving = 0;
	if (self->health <= 0) {
		_dead = 1;
	}


	if (_unlockedSprinting) {
		if (gfc_input_command_down("sprint")) {
			self->maxSpeed = self->maxSpeed * 3;
		}
		else {
			self->maxSpeed = data->originalMaxSpeed;
		}
	}

	if (_unlockedShield) {
		// if the cooldown timer lets me:
		if ( (shieldTimer <= 0) && gfc_input_command_down("shield")) {
			slog("activating shield");
			shieldUp = 1;
			shieldTimer = shieldCooldown; //reset the cooldown
		}
		// if I have my shield up,  the shield duration should go down
		if (shieldUp) {
			shieldDurationTimer--;
			if (shieldDurationTimer <= 0) {
				slog("Your shield expired!");

				shieldUp = 0;

				shieldDurationTimer = shieldDuration; //reset the duration timer
			}

		}
	}


	if (gfc_input_command_down("walkforward")) {  //World Forward = +Y  Camera Forward is facing -Y
		self->acceleration_vector.y = -self->acceleration;
		_moving = 1;
		//slog("Player's acceleration vector now has values:\nx: %f, y: %f, z: %f", self->acceleration_vector.x, self->acceleration_vector.y, self->acceleration_vector.z);
	}
	else if (gfc_input_command_down("walkbackward")) { //wait no this checks out actually. I just happen to be LOOKING in the negative y direction.

		self->acceleration_vector.y = self->acceleration;
		_moving = 1;
	}
	else {
		self->acceleration_vector.y = 0;
	}
	if (gfc_input_command_down("walkright")) {
		self->acceleration_vector.x = -self->acceleration;
		_moving = 1;
	}
	else if (gfc_input_command_down("walkleft")) {
		self->acceleration_vector.x = self->acceleration;
		_moving = 1;
	}
	else {
		self->acceleration_vector.x = 0;
	}

	// This block, primarily, is the one that's going to change once I implement gravity  (WHICH IS DIFFERENT FOR FLYING VS NOT FLYING LMFAO)
	if (gfc_input_command_down("jump")) {
		self->acceleration_vector.z = self->acceleration;
		_moving = 1;
	}
	else if (gfc_input_command_down("crouch")) {
		self->acceleration_vector.z = -self->acceleration;
		_moving = 1;
	}
	else {
		self->acceleration_vector.z = 0;
	}




	// =======================================	Rotate me
	//data->angle_vector = gfc_vector3d(0, 0, 0);
	gfc_angle_clamp_radians(&data->angle_vector.x);
	gfc_angle_clamp_radians(&data->angle_vector.y);
	gfc_angle_clamp_radians(&data->angle_vector.z);
	//Lookies:
	if (gfc_input_command_down("panleft")) {
		//data->alpha += data->turn;

		//When I pan left,  my ->right vector is going to rotate about my up.
		data->angle_vector.z += data->turn;
	}

	else if (gfc_input_command_down("panright")) {
		//data->alpha -= data->turn;
		data->angle_vector.z -= data->turn;
	}

	if (gfc_input_command_down("rollLeft")) {
		data->angle_vector.y -= data->turn;
	}

	else if (gfc_input_command_down("rollRight")) {
		data->angle_vector.y += data->turn;
	}

	if (gfc_input_command_down("panup")) {
		data->angle_vector.x += data->turn;
	}
	else if (gfc_input_command_down("pandown")) {
		data->angle_vector.x -= data->turn;
	}



	// ============================================


	//world Edge test is:    Start is MY position. End would be where I wanna go.
	//---------------------------------------------------------------------------  COLLISION
	//Collision in class:    (Works !)
	Entity* other;
	GFC_List* others;
	int i, c; //i for iterating.   c for getting the  gfc_list_count(others);  so that we can iterate  i < c
	data->collissionTimer--;

	others = entity_collide_all(self);  //BE SURE TO DELETE THIS LIST ONCE WE'RE DONE WITH IT
	if (others) { //if I'm colliding with ANYTHING:
		c = gfc_list_count(others);
		//slog("Colliding with %i entities", c);
		for (i = 0; i < c; i++) {
			other = gfc_list_get_nth(others, i); //in my game, the player will really only be colliding with 1 thing at a time

			if (other->team & ETT_monsters) {
				// if I monster collides with me, I should take damage
				if (healthDecreaseTimer <= 0) {
					player_take_damage(self, other->damage);
					healthDecreaseTimer = healthDecreaseCooldown;
				}
				//slog("Colliding with %s", other->name);
			}

			if (other->team & ETT_obstacles) {
				ObstacleType type = OBT_None;
				type = obstacle_get_type(other);
				//player_handle_obstacle_collission(self, other, type);
				// if I monster collides with me, I should take damage
				if (other->collide_callback) {
					//slog("Ring callback called");
					other->collide_callback(other);
					//player_point();
				}
				//slog("Colliding with %s", other->name);
			}
		}
	}
	healthDecreaseTimer--;
	if(!shieldUp) shieldTimer--;

	gfc_list_delete(others);
	//slog("collision list deleted");

	if (data->collissionTimer <= 0) {
		data->collissionTimer = data->collissionCooldown;
	}

	// ------------------------------------------ MOVES

	/*if (gfc_input_command_down("attack_spike")) {  //World Forward = +Y  Camera Forward is facing -Y
		perform_move();  //WHAT THE-  ANIMATIONS!?
		//slog("Player's acceleration vector now has values:\nx: %f, y: %f, z: %f", self->acceleration_vector.x, self->acceleration_vector.y, self->acceleration_vector.z);
	}*/



}
void player_update(Entity* self) {
	if ( !self || !self->data ) return;
	float speed = 0;
	PlayerEntityData* data;
	data = self->data;
	if (_dead && data) {
		self->color = GFC_COLOR_RED;
	}
	else {
		if(data) self->color = data->originalColor;
	}


	//slog("updating");
	//player_move_test(self);
	if (self->position.z < -30) {
		slog("I'm negative");
	}
	
	// ================================  MOVEMENT ===============================================

	// Remember,  my acceleration_vector is a DIRECTIONAL vector...  if I have a value in any direction that's not 0:
		// .x = move along RIGHT vector
		// .y = move along my FORWARD vector		BY that much.  So I do kinda want to retain the exact value of each dimension
		// .z = move along my UP vect

	GFC_Vector3D accely = gfc_vector3d(0, 0, 0);
	GFC_Vector3D accelx = gfc_vector3d(0, 0, 0);
	GFC_Vector3D accelz = gfc_vector3d(0, 0, 0);
	// if I'm moving in the y,  set the direction to be forward instead
	if (self->acceleration_vector.y) {
		gfc_vector3d_add(accely, accely, self->forward_direction);
		gfc_vector3d_normalize(&accely);
		gfc_vector3d_scale(accely, accely, self->acceleration_vector.y);
		//slog("My accel is:\nVEL x:%f, y:%f, z:%f", gfc_vector3d_to_slog(accel));
		////if ( < 0) {
		//	slog("Acceleration vector y value is: %f", );
		////}
	}
	if (self->acceleration_vector.x) {
		gfc_vector3d_add(accelx, accelx, self->right_direction);
		gfc_vector3d_normalize(&accelx);
		gfc_vector3d_scale(accelx, accelx, self->acceleration_vector.x);
	}
	if (self->acceleration_vector.z) {
		gfc_vector3d_add(accelz, accelz, self->up_direction);
		gfc_vector3d_normalize(&accelz);
		gfc_vector3d_scale(accelz, accelz, self->acceleration_vector.z);
	}
	GFC_Vector3D accel = { 0 };
	gfc_vector3d_add(accel, accel, accely);
	gfc_vector3d_add(accel, accel, accelx);
	gfc_vector3d_add(accel, accel, accelz);
	if(accel.x > 0 || accel.y > 0 || accel.z > 0) gfc_vector3d_normalize(&accel);

// this takes care of increasing our speed.
	gfc_vector3d_scale(accel, accel, 1/self->accelerationFactor);
	gfc_vector3d_add(self->velocity, self->velocity, accel/*self->acceleration_vector*/);
	//slog("Player's velocity vector now has values:\nx: %f, y: %f, z: %f", self->velocity.x, self->velocity.y, self->velocity.z); //Jlog
	//slog("accel:\nACC x:%f, y:%f, z:%f", gfc_vector3d_to_slog(accel));
	//slog("self->velocity:\nVEL x:%f, y:%f, z:%f", gfc_vector3d_to_slog(self->velocity));
	speed = gfc_vector3d_magnitude(self->velocity); //.. fuck. Yeah there's no way to avoid doing square root here
	if (speed > self->maxSpeed) {
		speed = self->maxSpeed;
	}
	//if I'm not moving I want my velocity to slow down
	if (!_moving) {
		speed -= self->acceleration; // Change my speed so that eventually I get down to 0!! :D
		if (speed < 0) speed = 0;
		//and, ofc, if I wanted to implement a minimum speed,  the check for min_speed would go right here
		
		//slog("Slowing down");
	}
	//slog("Speed is: %f", speed);
	
	//Ignore this If block.  I was just testing something:  There would be times where I could keep difting even when I wasn't moving. And it was because I allowed `speed` to drift into the negatives as I slowed down.
	//if(!_moving && self->velocity.x && self->velocity.y && self->velocity.z){
		//slog("My speed is: %f",speed);
		//slog("(after scaling) velocity vector now has values:\nx: %f, y: %f, z: %f", self->velocity.x, self->velocity.y, self->velocity.z);	
		//slog("Which is strange because my acceleration is:\nx: %f, y: %f, z: %f", self->acceleration_vector.x, self->acceleration_vector.y, self->acceleration_vector.z);
	//}
	
	gfc_vector3d_normalize(&self->velocity);
	gfc_vector3d_scale(self->velocity, self->velocity, speed);
// But, even though I have speed, I want to go in the PROPER direction, as per my forward-facing direction.
	//GFC_Vector3D velocity = {0};
	//if (self->acceleration_vector.y) {
	//	gfc_vector3d_add(velocity, velocity, self->forward_direction);
	//	gfc_vector3d_normalize(&velocity);
	//	gfc_vector3d_scale(velocity, velocity, self->acceleration_vector.y);
	//	//slog("My velocity is:\nVEL x:%f, y:%f, z:%f", gfc_vector3d_to_slog(velocity));
	//	////if ( < 0) {
	//	//	slog("Acceleration vector y value is: %f", );
	//	////}
	//}
	//if (self->acceleration_vector.x) gfc_vector3d_add(velocity, velocity, self->right_direction);
	//if (self->acceleration_vector.z) gfc_vector3d_add(velocity, velocity, self->up_direction);
	//gfc_vector3d_normalize(&velocity);
//gfc_vector3d_scale(velocity, velocity, speed); // No longer scaling my entity's speed..  because that's stuck in Euler coordinates

	// GRAVITY???
	//self->velocity.z -= self->maxDownwardAccel; //holy fuck flight sim gravity does NOTTTTT WORK LIKE THISS


	//and then I would do any and all collision checking that limits my position HERE
	gfc_vector3d_add(self->position, self->position, self->velocity);
	entity_stay_in_world_bounds(self);
	// If I touch the floor I can gain some health back
	if (entity_world_floor_collision(self, get_world(), NULL)) {
		_dead = 0;
		_flying = 0;
		self->health += 20;
	}
	else {
		_flying = 1;
	}
	


	// =========================================  CAMERA PANNING ===============================================
	
	GFC_Vector4D delta;
	GFC_Vector3D axis;
	GFC_Vector4D newQuat = gfc_vector4d(0,0,0,1); // Make a new, default quaternion.
	

	//  :/  yknow.. maybe it's not even broken.  and I'm just tripping because I have nothing more than a skybox to determine my orientation.

	// Z
	axis = gfc_vector3d(0, 0, 1);
	delta = jb_quaternion_vector(axis, data->angle_vector.z);
	jb_quaternion_multiply(&newQuat, newQuat, delta); // Rotate it on LOCAL z axis
	quaternion_normalize(&newQuat);

	// Y
	axis = gfc_vector3d(0, 1, 0);  // it doesn't fucking matter which axis I use  I STILL get that WEIRD FUCKING gimble lock shit
	delta = jb_quaternion_vector(axis, data->angle_vector.y);
	jb_quaternion_multiply(&newQuat, newQuat, delta); // Rotate it on LOCAL y axis

	// X
	axis = gfc_vector3d(1, 0, 0);
	delta = jb_quaternion_vector(axis, data->angle_vector.x);
	jb_quaternion_multiply(&newQuat, newQuat, delta); // Rotate it on LOCAL x axis -- the locality I owe simply to the nature of quaternions


	/*  after my short talk with classmate... this shit is worse tho
	// X - Pitch (Right)
	axis = gfc_vector3d(1, 0, 0);
	delta = jb_quaternion_vector(axis, data->angle_vector.x);
	jb_quaternion_multiply(&newQuat, newQuat, delta); // Rotate it on LOCAL x axis -- the locality I owe simply to the nature of quaternions
	quaternion_normalize(&newQuat);

	// Y - Roll (Forward)
	axis = gfc_vector3d(0, 1, 0);  // it doesn't fucking matter which axis I use  I STILL get that WEIRD FUCKING gimble lock shit
	delta = jb_quaternion_vector(axis, data->angle_vector.y);
	jb_quaternion_multiply(&newQuat, newQuat, delta); // Rotate it on LOCAL y axis
	quaternion_normalize(&newQuat);

	// Z - Yaw (Up)
	axis = gfc_vector3d(0, 0, 1);
	delta = jb_quaternion_vector(axis, data->angle_vector.z);
	jb_quaternion_multiply(&newQuat, newQuat, delta); // Rotate it on LOCAL z axis
	quaternion_normalize(&newQuat);
	*/



// The rotation matrix mighttt?? work?  From what I remember, it's 90* off..
	/*GFC_Matrix4 quatRotationMatrix = {0};
	if (gfc_input_command_down("log")) {
		slog("My Quaternion is: x:%f, y:%f, z:%f, w:%f", gfc_vector3d_to_slog(self->quatVec), self->quatVec.w);
	}
	gfc_matrix4_from_quaternion(&quatRotationMatrix, self->quatVec); // NOT using self->quatVec,  just because, to rotate the model,  I ...  hrm.  no I really should just fix this to be forward facing, but let's see if  forward being initalized differently changes anything
	GFC_Vector4D resultMultiplication = { 0 };
	gfc_matrix4_multiply_v(&resultMultiplication, quatRotationMatrix, gfc_vector4d(moveThisMuch.x, moveThisMuch.y, moveThisMuch.z, 0));
	//why is it 90 degrees off .*/


	// now that I have newQuat,  That should represent my World-space rotation every frame.
	// Which means, if I rotate my forward vector  BY that quat, -- if I started looking in -y -- I should rotate properly.
			// whereas.. if I started +y I think it would negate me..?

	GFC_Vector3D newForward = {0};
	gfc_vector3d_copy(newForward, (data->forward_vector));
	if (gfc_input_command_down("log")) {
		slog("My original forward_vec is:\nORG x:%f, y:%f, z:%f", gfc_vector3d_to_slog(newForward));
	}
	// YEAAAHHHHHHHHHHHHHH MFF  I'M GOOOOD    
	// using newQuat keeps forward in the realm I declared.
	// if I use self-quatVec to rotate Forward, naturally it will be off by 180*... meaininggg I can use both !!!
		//essentially, I rotate data->forward_vector by self->quatVec to get my backwards lol.  I couldddd use it for camera !!! :D
	jb_quaternion_rotate_point(newQuat, newForward, &newForward);
	if (gfc_input_command_down("log")) {
		//slog("My new vector is:  x:%f, y:%f, z:%f", gfc_vector3d_to_slog(gfc_vector4dxyz(resultMultiplication)));
		slog("My new vector is:\nNEW x:%f, y:%f, z:%f", gfc_vector3d_to_slog(newForward));
	}
	gfc_vector3d_copy(self->forward_direction, newForward);
	// This forward_vector stored in my player data will be fetched by the camera to follow right behind me
	gfc_vector3d_normalize(&self->forward_direction);
	
	
	GFC_Vector3D newUp = { 0 };
	gfc_vector3d_copy(newUp, (data->up_vector));
	if (gfc_input_command_down("log")) {
		slog("My original up_vec is:\nORG U x:%f, y:%f, z:%f", gfc_vector3d_to_slog(newUp));
	}
	jb_quaternion_rotate_point(newQuat, newUp, &newUp);
	if (gfc_input_command_down("log")) {

		slog("My player's up vector is: \nU: x:%f, y:%f, z:%f", gfc_vector3d_to_slog(self->up_direction));
	}
	gfc_vector3d_copy(self->up_direction, newUp);
	gfc_vector3d_normalize(&self->up_direction);
	

	gfc_vector3d_cross_product(&self->right_direction, self->forward_direction, self->up_direction); //Right is F X U
	gfc_vector3d_normalize(&self->right_direction);

	if (gfc_input_command_down("log")) {
		slog("My player's right vector is: \nR: x:%f, y:%f, z:%f", gfc_vector3d_to_slog(self->right_direction));
	}
	
	// Now update MY quaternion so that MY model's rotation is away from the camera.
	quaternion_rotate(&newQuat, gfc_vector3d(0, 0, 1), 180 * GFC_DEGTORAD);
	gfc_vector4d_copy(self->quatVec, newQuat);
	// I want my agumon to rotate 180 degrees
	
	//player_display_health();

	return;
}


/*
int get_player_points(EntityType type) {
	Entity* self;
	self = thePlayer;

	if (!self) {
		slog("something is seriously wrong,,,"); return -1;
	}

	else {
		PlayerEntityData* data;
		data = (PlayerEntityData*)self->data;
		int total_points = 0;
		//Alphe first since it will be all 3
		if (type & ENT_fierce & ENT_docile & ENT_docile) {			//I'm.... an idiot :sob:  I DON'T EVEN NEED THIS LMFAOOO  this shit is flat out wrong.  if I tame an alpha then I just INCREMENT all 3!!!
			slog("Returning ALL");
			total_points = data->fierce_points + data->docile_points + data->cunning_points;
			return data->fierce_points;
		}

		else
		if (type & ENT_fierce) {   //... :|  for some reason this always equates to 1..
			//slog("Returning FIERCE");
			return data->fierce_points;
		}
		else if (type & ENT_docile) {   //... :|  for some reason this always equates to 1..
			//slog("Returning DOCILE");
			return data->docile_points;
		}
		else if (type & ENT_cunning) {   //... :|  for some reason this always equates to 1..
			//slog("Returning CUNNING");
			return data->cunning_points;
		}
		
	}
	slog("uh oh. made it to the end of get points");
	return -1;
}

void inc_player_points(EntityType type) {
	Entity* self;
	self = thePlayer;

	if (!self) {
		slog("something is seriously wrong,,,"); return;
	}

	else {
		PlayerEntityData* data;
		data = (PlayerEntityData*)self->data;
		int total_points = 0;
		//Alphe first since it will be all 3
		if (type & ENT_fierce & ENT_docile & ENT_docile) {			//I'm.... an idiot :sob:  I DON'T EVEN NEED THIS LMFAOOO  this shit is flat out wrong.  if I tame an alpha then I just INCREMENT all 3!!!
			slog("Returning ALL");
			total_points = data->fierce_points + data->docile_points + data->cunning_points;
			return data->fierce_points;
		}

		else
		if (type & ENT_fierce) {   //... :|  for some reason this always equates to 1..
			//slog("Returning FIERCE");
			data->fierce_points++;
		}
		if (type & ENT_docile) {   //... :|  for some reason this always equates to 1..
			//slog("Returning DOCILE");
			data->docile_points++;
		}
		if (type & ENT_cunning) {   //... :|  for some reason this always equates to 1..
			//slog("Returning CUNNING");
			data->cunning_points++;
		}

	}
	slog("uh oh. made it to the end of get points");
	return;
}

void player_think(Entity* self) {
	
	if (!self) return;  //if I no am, then can not think!
	
	PlayerEntityData* data = {0};

//---------------------------------------------------------------------------  PLAYER INPUT MOVEMENT
	//gfc_input_update();  //I have since learned that gfc_input_init being in game.c WAS the correct place.  And the reason it didn't work off the bat was because there was a specific SDL update function call and not gfc_input_update().
			//This has since been moved.	
	self->acceleration.y = self->gravity.y;

	if (gfc_input_command_down("right")) {  //if I'm pressin'  right
		//self->velocity.x = 1.0;
		self->acceleration.x = 0.5;
		self->flip.x = 1;
	}
	else if (gfc_input_command_down("left")) {  //if I'm pressin'  left
		//self->velocity.x = -1.0;
		self->acceleration.x = -0.5;
		self->flip.x = 0;
	}
	else { self->velocity.x = 0; self->acceleration.x = 0; }

	if (gfc_input_command_down("down")) {  //if I'm pressin'  down
		//self->velocity.y = 1.0;
		self->acceleration.y = 2;
	}
	else if ( (gfc_input_command_down("up") || gfc_input_command_down("jump")) && jumpKeyTimer < 20 ) {  //if I'm pressin'  up
		//self->velocity.y = -5.0;
		self->acceleration.y = self->gravity.x; //go up!
		jumpKeyTimer++; //WHILE holding UP.  You can only jump for a max amount of time
	}
	else { self->velocity.y = 0; self->acceleration.y = self->gravity.y;  }	//stop movement if we're not holding down a button

	//if ( gfc_input_command_down("jump") && jumpKeyTimer < 300  ) {  //if I'm pressin'  down
	//	self->acceleration.y = self->gravity.x; //go up!
	//	jumpKeyTimer++; //WHILE holding UP.  You can only jump for a max amount of time
	//}
	//else { self->velocity.y = 0; self->acceleration.y = self->gravity.y; }

	 This was for diagonal screen bouncing
	if (self->position.x <= 0) self->velocity.x = 1;
	if (self->position.y <= 0) self->velocity.y = 1;
	if (self->position.x > 800) self->velocity.x = -1;
	if (self->position.y > 650) self->velocity.y = -1;

	
//---------------------------------------------------------------------------  PLAYER INVENTORY

	if (gfc_input_command_down("inventory")) {
		_INVENTORY_FLAG = 1;
	}
	else {
		_INVENTORY_FLAG = 0;
	}
	//Feb 24:
	if (self->data) {  //for Point handling.  amongst other things ofc
		data = (PlayerEntityData*)self->data;
	}


//---------------------------------------------------------------------------  COLLISION

	//slog("Printing out something about the Other Entity in the Player_new function. to make sure we can see it: Position.x = %f", otherEnt->position.x);
	//this is the collision function I tried to make myself, but uhhhh.   Yeah that's not fleshed out much at all lol
	if (collision_check(self, otherEnt)) { 
		slog("collision in PLAYER.C!!!");
		gfc_vector2d_scale(self->velocity, self->velocity, -2);
	}
	//Collission test !!   Single collision grabbing one other entity through a global variable
	if (entity_collision_check(self, otherEnt)) {
		//slog("Collision using the function defined in entity!"); //WORKS
		_INBATTLE = 1;
	}
	else { _INBATTLE = 0; }

	
	//Collision in class:    (Works !)
	Entity* other;
	GFC_List* others;
	int i, c; //i for iterating.   c for getting the  gfc_list_count(others);  so that we can iterate  i < c

	others = entity_collide_all(self);  //BE SURE TO DELETE THIS LIST ONCE WE'RE DONE WITH IT
	
	if (others) { //if I'm colliding with ANYTHING:
		
		other = gfc_list_get_nth(others, 0); //in my game, the player will really only be colliding with 1 thing at a time
		if (other->team & ETT_monsters && other->firstCombat == 1) {
			slog("Colliding with %s",other->name);
			
			if (!_INBATTLE) {
				if (health_frame == 0) { health_frame = 5; slog("Health reset"); }
				else health_frame--;
					
			}
			
			//instead, I would like to just:   
			battle_start(self, other);
			
			
			_INBATTLE = 1;  //I only want health to decrease ONCE PER collision.  not while I'm colliding
			//self->velocity.x = 0;
			self->think = player_think_battle;
			reset_selected();

			other->firstCombat = 0;

		}
	
		if (other->team & ETT_cave) {		//Aha ! I don't need to take care of gfc_input  here in player.c ONLY. I can do it anywhere :)
			if (gfc_input_command_down("proceed") && !_NEWENCOUNTER) { //no idea why the fuck gfc_input_command_pressed isn't working .
				if(other->name) slog("Entering cave: %s",other->name);
				_NEWENCOUNTER = 1;  //figure out when to set this to 0. probably in the World funciton ONCE the world is loaded
			}
		}

		if (other->team & ETT_item) {
			if (keySelectTimer <= 0) { //Perform Action.  Then reset timer
				slog("Pick up item");
				if (test_sound) gfc_sound_play(test_sound, 0, 0.1, -1, -1);
				if(data) inventory_add_item(&data->inventory, other->name);//update the player's INVENTORY  and free the ENTITY
				entity_free(other); 
				keySelectTimer = 10;
			}
			else if (keySelectTimer > 0) {  //No aciton. Just wait
				keySelectTimer--;
			}

		}
	}
	else {
		_INBATTLE = 0;
	}
	
	gfc_list_delete(others);
	//slog("collision list deleted");
	
}

void player_update(Entity* self) {
	if (!self) return;
	//GFC_Vector2D screen; //instead of the screen = gf2d_graphics_get_resolution(); //should be 1200 by 720... I'm gonna make it the camera a.k.a world
	float speed = 0;
	GFC_Rect screen;
	GFC_Rect rect = { 0 };
	GFC_Rect* tile = { 0 };
	GFC_List* tiles;
	int i, c;
	GFC_Vector2D ground = { 0 };
	GFC_Vector4D direction = { 0 };
	float distInGround = 0;
	GFC_Vector2D center;
	Uint8 tileIndex;

//==========================================================================================  ANIMATION & MOVEMENT

	if(self->velocity.x != 0) {
		//Move forward animation
		self->frame += 0.5;
		//if I'm slowing down,,,  frame should be decreasing ?  (Perhaps From a set point ?)
		if (((self->velocity.x > 0) && (self->acceleration.x < 0)) || ((self->velocity.x < 0) && (self->acceleration.x > 0))) {
			self->frame -= 0.5;
			//or should I split the FPL in half to see if I'm closer to the End or Beginning of my anim cycle..?
		}
		if (self->frame >= self->framesPerLine) self->frame = 0;
	}

	if (self->velocity.y < 0) {
		self->frame = 0;
	}

	//Update position using the velocity that was determined through Think()ing  'cause what is velocity?? METERS per unit second [frame] :D
	//if (self->velocity.y != 0) slog("My y velocity is: %f",self->velocity.y);
	
	//What happens here is that acceleration (Y ONLY)   decreases my velocity in the Y.
	//slog("My acceleration is: %f , %f", self->acceleration.x, self->acceleration.y);
	//slog("My X velocity is: %f", self->velocity.x);
	//slog("My Y velocity is: %f", self->velocity.y);
	gfc_vector2d_add(self->velocity, self->velocity, self->acceleration);   //GRAVITY
	//slog("\nMy velocity is NOW: X: %f  Y: %f\n", self->velocity.x, self->velocity.y);

	//slog("Velocity is: %f", self->velocity.x);
	if (fabs(self->velocity.x) > self->speedMax.x) {
		
		if(self->velocity.x > 0) self->velocity.x = self->speedMax.x;
		
		if (self->velocity.x < 0) {
			self->velocity.x = 0 - self->speedMax.x;
		}
	}

	if (fabs(self->velocity.y) > self->speedMax.y) {

		if (self->velocity.y > 0) self->velocity.y = self->speedMax.y;

		if (self->velocity.y < 0) {
			self->velocity.y = 0 - self->speedMax.y;
		}
	}

	//speed = gfc_vector2d_magnitude(self->velocity);
	

	//  LMAO  HELP   IT DOESN'T DROP ME ONCE I SPAWN  BECAUSE WHEN I SPAWN MY X VEL == 0
	//speed = self->velocity.x;  //Because my speed on the GROUND   is the speed stored in my x component..   the addition of acceleration is gonna 'cause that horizontal component to FEEL less than it actually is.
	//	//so SAVE IT in this varaible !.  and scale the normalized vector so I can feel as fast as I normally am! :D
	//slog("My speed is: %f", speed);
	//gfc_vector2d_normalize(&self->velocity);  //takes a pointer 
	//gfc_vector2d_scale(self->velocity, self->velocity, fabs(speed));  //Scale the velocity

	//Before  !  I update my position,,  in the event I'm falling downward too fast..  run the world_Test_shape with a dummy shape to see if I WOULD be colliding into that tile
	gfc_vector2d_add(self->position, self->position, self->velocity);
	// ...  I actually wanna do this on different axises  explicitly
	//self->position.x += self->velocity.x


//==========================================================================================  SCREEN BOUNDS

	screen = camera_get_bounds();
	//WORLD Bounds.  So that when I'm updating,  I don't update to a position where I'm offscreen. instead I will not cross that border
	if (self->position.x + self->bounds.x < 0) self->position.x = 0 - self->bounds.x;
	if (self->position.y + self->bounds.y < 0) self->position.y = 0 - self->bounds.y;
	if (self->position.x - self->bounds.x > screen.w) self->position.x = screen.w + self->bounds.x;
	if (self->position.y - self->bounds.y > screen.h) self->position.y = screen.h + self->bounds.y;


//==========================================================================================  WORLD BOUNDS

	//Testing World bounds:
	gfc_rect_copy(rect, self->bounds); //copy our bounds rectangle into our new rect
	gfc_vector2d_add(rect, rect, self->position); //ALL OF MY ENTITIES.  have their position determined with the camera offset included, because that's how I'm. DRAWING them.
	//now, rect serves as the Player's moving Bounds rectangle
	
	direction.z = self->velocity.x;
	direction.w = 0;
	world_collision_handle(self, gfc_shape_from_rect(rect), &direction);
	if (direction.w) { jumpKeyTimer = 0; }
	tiles = world_get_collided(world_get_active(), gfc_shape_from_rect(rect));
	
	if (tiles) {
		c = gfc_list_count(tiles);
		//For every tile in the list of collisions.  Do the EXTRA WORK  of figuring out the direction  USING that tile.
		
		for (i = 0; i < c; i++) {
			/*distInGround = (rect.y + rect.h) - tile.y;
			slog("I am %f pixels into the ground", distInGround);  //At my current speed, this number doesn't seem to go over 3.0

			//idea.   IF I'm colliding.  Get the direction I collided FROM.
			  //Player collides on the Left of a Tile.   Conidering I'm already overlapping:  my Right edge JUST barely became > tile's Left edge
			if ((rect.x + rect.w) > (tile.x)) {
				slog(" (R) PLAYER RIGHT EDGE collision ON tile's Left");
				direction.x = 1;
			}
			else if ((rect.x) < (tile.x + tile.w)) {
				slog(" (L) PLAYER LEFT EDGE collision ON tile's Right");
				direction.x = -1;
			}


			direction.x = 0;
			direction.y = 0;
			direction.z = self->velocity.x;
			direction.w = self->velocity.y;  //this will always be down UNLESS I am jumping.

			tile = gfc_list_get_nth(tiles, i);
			
			if (tile) {
				tile_collide_check(tile, gfc_shape_from_rect(rect), &direction);
				slog("Tile's x position is: %f", tile->x);
				slog(" MY x position is: %f", self->position.x);

				if (direction.y != 0 || direction.x != 0) { //my y position (taking into account my bounds) should be 614 compared to ground's 640 
					slog("Checkpoint 2");
					//I have to handle collision here .   tile_collide_check tells me IF I am colliding.  AND the rect I'm colliding with. but only one at a time,,,

					slog("Player's X position is: %f", self->position.x);

					//I return BOTH x & y dimensions for direction.  I choose whether I want to act on them, tho.

							//dir.z let's me know that I'm moving Right on the ground.
					if (direction.x > 0 && direction.z != 0) {   //if I'm colliding right 
						self->position.x = tile->x + self->bounds.x;
						direction.y = 0;
						slog("You have been stopped .");
						//direction.z = self->velocity.x;
					}

					if (direction.y > 0 && direction.z == 0) {  //if I'm colliding top.  and top ONLY.  Don't let me go into the ground.
						//We turned z off.  Because we don't want GROUND telporting me Left.
						self->position.y = tile->y + self->bounds.y;
						slog("You have been raised");
					}

					slog("Colliding");

				}
			}
			else { slog("literally what the fuck are we doing."); }
		}

		gfc_list_delete(tiles);
	}
	//entity_update_position();  //he has this single function here.  I don't.. REALLY need to implement this since the dragons aren't doing any moving. 


//slog("MY y position = %f",self->position.y); 
	ground = world_get_ground();
	//slog("Ground's y value is: %f", ground.y);
	//slog("Player's y position is: %f", self->position.y);
	//slog("Ground y position = %f", ground.y);
	if (self->position.y > ground.y) { slog("what the FUCK WE'RE UNDERGROUND??? at PLAYER POS: %f   ground pos: %f",self->position.y, ground.y); self->position.y = ground.y - self->bounds.h; }



//==========================================================================================  CAMERA CENTER
	center = gfc_vector2d(self->position.x, self->position.y - 200);
	camera_center_on(/*self->position center);


}

/*void player_think_battle(Entity* self) {
	//We should ONLY be in this function if the _INBATTLE flag is on.
	if (!_INBATTLE) {
		slog("Not in battle.  Exiting Battle Think function and setting player think back to normal");
		self->think = player_think;
	}

	self->position = gfc_vector2d(400, 620);
	
	
	//Select UI box
	if (gfc_input_command_down("right")) {  //if I'm pressin'  right
		if (keySelectTimer <= 0) { //Less than or equal to 0  just in case we miss 0
			//slog("Going right");
			inc_selected();
			keySelectTimer = 10;
		}
		if (keySelectTimer > 0) {  //ONLY decrement if it's positive.   Just in case
			keySelectTimer--;
		}
	}
	else if (gfc_input_command_down("left")) {  //if I'm pressin'  left
		if (keySelectTimer <= 0) { //Less than or equal to 0  just in case we miss 0
			dec_selected();
			keySelectTimer = 10;
		}
		if (keySelectTimer > 0) {  //ONLY decrement if it's positive.   Just in case
			keySelectTimer--;
		}
	}

	if (gfc_input_command_down("down")) {  //if I'm pressin'  right
		//self->velocity.x = 1.0;
		reset_selected();
		_INBATTLE = 0;
		self->think = player_think;
	}

	if (gfc_input_command_down("enter")) {  //if I'm pressin'  right
		
		if (keySelectTimer <= 0) { //Less than or equal to 0  just in case we miss 0
			
			slog("Performing action");
			button_perform_action(get_selected(), window_get_active());

			keySelectTimer = 10;
		}
		if (keySelectTimer > 0) {  //ONLY decrement if it's positive.   Just in case
			keySelectTimer--;
		}
	}
	
	if (gfc_input_command_down("back")) {
		
		if (keySelectTimer <= 0) { //Less than or equal to 0  just in case we miss 0

			slog("Trying to back out to last window");
			window_go_back();	

			keySelectTimer = 10;
		}
		if (keySelectTimer > 0) {  //ONLY decrement if it's positive.   Just in case
			keySelectTimer--;
		}
	}

	//I  want toooooooo   call  battle_start()   in my Think
			//and battle_end  in THIS think
	

}

//Using this to try and draw the sprite of any 1 item just to see what purpose I could give that
void player_show_inven(Entity* self) {	//This is essentially a draw() function
	PlayerEntityData* data;
	data = self->data;
	data->inventory;

	//I think I wanna make this an entire surface.  To make it look nice, y'know?   little boxes  nice and neat for things to fit in :)  and then whenever I pick it up be sure to draw it to the surface alongside adding it to the inventory.
	//Matter of fact,  maybe Inventory could have it's own sprite. So I draw Inven then Items on top.  like Window then Buttons on top.  (my ass will NOT be making the Inventory a UI_Window...   MUCH easier to keep the 2 separate).

	//slog("Trying to display Resounding Artifact from the player inventory");
	//display_item(&data->inventory, "item_resounding_artifact");
	inventory_draw(&data->inventory);  //not finished just yet but use this instead

}
*/