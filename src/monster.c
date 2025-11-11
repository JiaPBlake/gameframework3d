#include "simple_logger.h"
#include "gfc_text.h"

#include "player.h"
#include "projectile.h"
#include "monster.h"
/*typedef enum {
	MS_Idle,
	MS_Patrol,
	MS_Hunt,
	MS_Attack,
	MS_MAX
}MonsterStates; //In class demo of Monster States. Instead of States, I'll be using this to implement my Types*/

typedef enum {
	MT_None = 0,
	MT_Mover = 1,
	MT_Floor = 2,
	MT_Projectile = 4,
	MT_Tracker = 8,
	MT_Tower = 16,
	
	MT_MAX
}MonsterType; //dk if they should be bit flags tho


typedef struct {
	GFC_List		*pathToPlayer; //list of world coordinates to the player  :0 woah
	MonsterType		 monsterType;   //specific to the monster.  and NO ONE outside the Monster world needs to know what these are
	GFC_Vector3D	 destination;
	float			 range;
	float			 verticalRange;
	Uint8			_targetInRange;
	
	Entity			*projectile;
	Uint8			_projectileFired;
	float			projectileCooldown;
	float			projectileCounter;


	GFC_Vector3D	originalScale;
	GFC_Vector3D	originalPosition;
	float			growthFactor;
	float			maxHeight;
	GFC_Box			originalBounds;

	Entity			*playerRef;
	void			(*getPlayerRef)(Entity* self);
	//List of Attacking Moves		should be configured with configure_attack
	//List of possible dialogue options

}MonsterEntityData;

void monster_data_free(Entity* self);
void monster_set_type(Entity* self, MonsterType typeValue);

void monster_think_generic(Entity* self);
void monster_update_generic(Entity* self);

void monster_think_mover(Entity* self);
void monster_update_mover(Entity* self);

void monster_think_floor_bound(Entity* self);
void monster_update_floor_bound(Entity* self);

void monster_think_projectile(Entity* self);
void monster_update_projectile(Entity* self);

void monster_think_tracker(Entity* self);
void monster_update_tracker(Entity* self);

void monster_think_tower(Entity* self);
void monster_update_tower(Entity* self);

void monster_recalc_bounds(Entity* self);

void monster_configure(Entity* self, SJson* json);
void monster_configure_behavior_functions(Entity* self);

//Create the data upon spawn and SET the free function
void monster_data_free(Entity *self) {
	MonsterEntityData* data;
	if ((!self) || (!self->data)) {
		return;
	}

	data = self->data;

	//Clean up the data here.
	data->monsterType = 0;
	if (data->pathToPlayer) {
		gfc_list_delete(data->pathToPlayer);
		slog("Monter's path to player has been freed");
	}

	free(data);  //free the pointer itself bc we malloc'ed it
	self->data = NULL;
}

Entity* monster_spawn_test(GFC_Vector3D position, GFC_Color color) {
	Entity* self;
	MonsterEntityData *data;
	self = entity_new();
	if (!self) return;

	//populate the data
	gfc_line_cpy(self->name, "notAgumon");
	self->mesh = gf3d_mesh_load_obj("models/dino/dino.obj");
	self->texture = gf3d_texture_load("models/dino/dino.png");

	self->color = color;
	self->position = position;
	self->rotation.z = GFC_PI;
	self->velocity.z = gfc_crandom();


	self->think = monster_think_generic;

//	entity_get_floor_position(self, world_get_the(), self);

	return self;
}


void monster_set_type(Entity* self, MonsterType typeValue) {
	MonsterEntityData* data;
	if ((!self) || (!self->data)) return;
	data = self->data;
	data->monsterType = typeValue;
}

Entity* monster_spawn(GFC_Vector4D position, const char* filename) {
	Entity* self;
	SJson* json;
	MonsterEntityData* data;

	self = entity_new();
	if (!self) return NULL;
	json = sj_load(filename);
	if (!json) return NULL;
	data = gfc_allocate_array(sizeof(MonsterEntityData), 1);
	if (!data) {
		slog("Monster entity could not allocate any data");
	}
	data->playerRef = player_get_the();
	
	self->data = data;
	self->data_free = monster_data_free;

	self->think = monster_think_generic;
	self->update = monster_update_generic;
	monster_configure(self, json);
	self->team = ETT_monsters;
	slog("Monster with name, '%s' fully configured", self->name);
	// Just in case this somehow either 1)  doesn't work to begin with,  or 2) gets messed up after Monster_configure ation
	if (!data->playerRef) {
		slog("PLAYER REFERENCE FOR THE MONSTER, '%s' COULD NOT BE FOUND", self->name);
	}

	//position override from the parameters:
	if (position.w > 0) { //if position is a negative vector, don't override, just use the one from the def file
		//slog("Position override for Monster %s.  Should be at X position: %f",self->name, position.x);
		gfc_vector3d_copy(self->position, gfc_vector4dxyz(position));
		if (data->monsterType & MT_Tower) {
			data->originalPosition = self->position;
		}
	}

	sj_free(json);
	return self;
}

void monster_configure_behavior_functions(Entity* self) {
	MonsterEntityData* data;
	if ((!self) || (!self->data)) return;
	data = self->data;
	//slog("About to configure the monster's behavior functions");
	//Else if because it can only have one think funciton..  I doubt I'm going to have any monsters with type 'all', but even if I do I shouldn't try to assign more than 1 think function
	if ( data->monsterType & MT_Mover ) {
		//slog("Mover monster found: %s. Setting Think and Update", self->name);
		
		self->think = monster_think_mover;
		self->update = monster_update_mover;
		//Consider configuring  i.e. Declaring the  pathToPlayer list of coordinates here

	}
	else if (data->monsterType & MT_Floor) {
		//slog("Floor monster found: %s. Setting Think and Update", self->name);

		self->think = monster_think_floor_bound;
		self->update = monster_update_floor_bound;
	}
	else if (data->monsterType & MT_Projectile ) {
		//slog("Projectile monster found: %s. Setting Think and Update", self->name);
		
		self->think = monster_think_projectile;
		self->update = monster_update_projectile;
		slog("The Projectile entity's Think and Update function have been set");
		
	}
	else if (data->monsterType & MT_Tracker ) {
		//slog("Tracking monster found: %s. Setting Think and Update", self->name);
		
		self->think = monster_think_tracker;
		self->update = monster_update_tracker;
	}
	else if (data->monsterType & MT_Tower) {
		//slog("Tracking monster found: %s. Setting Think and Update", self->name);

		self->think = monster_think_tower;
		self->update = monster_update_tower;
	}
}


// This will call entity configure.  Passed INTO this function - presumably from spawn.c  wil be the appropriate Def file
//   e.g: (self, "defs/enemy_mover.def");
void monster_configure(Entity* self, SJson* json) {
	if ((!self) || (!json)) return;
	
	GFC_Vector3D anglesTest = { 0 };

	MonsterEntityData* data;
	const char* ent_type = { 0 };
	entity_configure(self, json);
	// By here,  the self->body should have been A) new()'d;  B)  it's volume set to the boundingBox;  and C) added to the Space's list

	//slog("Entity configured. Back in monster");
	data = self->data;
	if (!data) return;

	sj_object_get_float(json, "range", &data->range);
	data->growthFactor = 0;
//Determine entity's type
	data->monsterType = MT_None;
	//slog("Entity %s Configured to have type none",self->name);
	ent_type = sj_object_get_string(json, "type");
	if (ent_type) {
		//Mover enemies are monsters that fly and move toward the player
		if (gfc_strlcmp(ent_type, "mover") == 0) {
			//slog("Mover monster found: %s. Assigning Type MOVER", self->name);
			data->monsterType = MT_Mover;
			self->doGenericUpdate = 0;
			//Consider configuring  i.e. Declaring the  pathToPlayer list of coordinates here

			//self->body->onCollide = monster_damage_player; //The Collision callback has been set.  Now, it's up to body.c to call THIS function - WITH THE proper parameters

		}
		//Floor-bound enemies are bound to the ground, and will try to follow the player (until a certain vertical threshold)
		else if (gfc_strlcmp(ent_type, "floor_bound") == 0) {
			//slog("Projectile monster found: %s", self->name);
			data->monsterType = MT_Floor;
			sj_object_get_float(json, "vertical_range", &data->verticalRange);
		}
		//Projectile enemies move side to side and fire straight-line projectiles at the player
		else if (gfc_strlcmp(ent_type, "projectile") == 0) {
			//slog("Projectile monster found: %s", self->name);
			data->monsterType = MT_Projectile;
			sj_object_get_float(json, "projectile_cooldown", &data->projectileCooldown);
			//slog("The projectile monster with name '%s' has a Projectile Cooldown set to %f",self->name, data->projectileCooldown);
			slog("Creating the Projectile monster's projectile ENTITY now:");
			data->projectile = projectile_new_entity(self, "defs/projectile_straight.def");


			//==============  TESTING ANGLES ======================
			/*slog("The rotation vector is:  x: %f, y: %f, z: %f", self->rotation.x, self->rotation.y, self->rotation.z);
			slog("The rotation degrees r:  x: %f, y: %f, z: %f",self->rotation.x*GFC_RADTODEG, self->rotation.y * GFC_RADTODEG, self->rotation.z * GFC_RADTODEG);
			gfc_vector3d_angles(self->rotation, &anglesTest);
			slog("The value of anglesTest: x: %f, y: %f, z: %f", anglesTest.x, anglesTest.y, anglesTest.z);
			*/

			data->_projectileFired = 1;
			data->projectileCounter = 0;
		}
		//Tracker enemies are stationary, fire heat-syncing (tracking) projectiles.
		else if (gfc_strlcmp(ent_type, "tracker") == 0) {
			slog("Tracker monster found: %s. Assigning Type TRACKER", self->name);
			data->monsterType = MT_Tracker;
			sj_object_get_float(json, "projectile_cooldown", &data->projectileCooldown);

			data->projectile = projectile_new_entity(self, "defs/projectile_tracking.def");

			data->_projectileFired = 0;
			data->projectileCounter = 0;


		}
		//'Tower' enemies are monsters that stay burrowed under the ground, and will shoot up, vertically, to try and pierce the play once they cross into the enemy's range
		else if (gfc_strlcmp(ent_type, "tower") == 0) {
			//slog("Tower monster found: %s. Assigning Type TOWER", self->name);
			data->monsterType = MT_Tower;
			sj_object_get_float(json, "vertical_range", &data->verticalRange);
			sj_object_get_float(json, "growth_factor", &data->growthFactor);
			sj_object_get_float(json, "max_height", &data->maxHeight);
			data->originalPosition = self->position;
			//slog("Tower's position: x:%f, y:%f, z:%f", self->position.x, self->position.y, self->position.z);
			data->originalScale = self->scale;
			//slog("Tower monster found. Recalculating bounds");
			//data->originalBounds = self->bounds;
			//monster_recalc_bounds(self);
			//slog("Configured. Rest is Update:");
		}
		//else if (gfc_strlcmp(ent_type, "item") == 0) {
		//	//slog("Treasure entity found");
		//	data->monsterType = MT_treasure;
		//}
		//else if (gfc_strlcmp(ent_type, "npc") == 0) {
		//	//slog("Treasure entity found");
		//	data->monsterType = MT_npc;
		//}
		//else if (gfc_strlcmp(ent_type, "all") == 0) {
		//	slog("Alpha entity found");
		//	data->monsterType = MT_Mover | MT_Projectile | MT_Tracker;

		//}
		//else if (gfc_strlcmp(ent_type, "test") == 0) {
		//	slog("Test cave found");
		//	data->monsterType = MT_test;

		monster_configure_behavior_functions(self);
		
	}
	else {
		slog("Monster type could not be read from the json");
	}

	//Based on the scale that we read,  set the bounds
	data->originalBounds = self->bounds;
	monster_recalc_bounds(self);
	self->data = data; //I literally don't HAVE to do this but something in my brain flags me when I don't have the line here.
}


void monster_think_generic(Entity* self) {
	entity_world_floor_collision(self, get_world(), NULL);
}


void monster_think_mover(Entity* self) {	
	if (!self || !self->data) return;
	MonsterEntityData* data;
	GFC_Vector3D destinationVector = { 0 };

	data = self->data;

	data->destination = data->playerRef->position;
	//slog("Destination's coord's:  x: %f,  y: %f,  z: %f", data->destination.x, data->destination.y, data->destination.z);

	gfc_vector3d_sub(destinationVector, data->destination, self->position);
	//If the player is in range
	if (gfc_vector3d_magnitude_squared(destinationVector) < (data->range * data->range)) {
		data->_targetInRange = 1;
	}
	else {
		data->destination = gfc_vector3d(0, 0, 2);
		data->_targetInRange = 0;
	}
	
	//slog("Destination's coord's:  x: %f,  y: %f,  z: %f", data->destination.x, data->destination.y, data->destination.z);
}

void monster_think_floor_bound(Entity* self) {
	if (!self || !self->data) return;
	MonsterEntityData* data;
	GFC_Vector3D destinationVector = { 0 };
	float distance_away = 0;

	data = self->data;

	data->destination = data->playerRef->position;
	//slog("Destination's coord's:  x: %f,  y: %f,  z: %f", data->destination.x, data->destination.y, data->destination.z);

	gfc_vector3d_sub(destinationVector, data->destination, self->position);

	distance_away = gfc_vector3d_magnitude_squared(destinationVector);
	//If the player is in range -- especially the vertical range bc this one is bound to the floor anyway, no use trying to chase when they're all the way in the air
	if ( (destinationVector.z < data->verticalRange) && (distance_away < (data->range * data->range))) {
		data->_targetInRange = 1;
	}
	else {
		data->_targetInRange = 0;
	}

	//slog("Destination's coord's:  x: %f,  y: %f,  z: %f", data->destination.x, data->destination.y, data->destination.z);
}

void monster_think_projectile(Entity* self) {
	if (!self || !self->data) return;
	MonsterEntityData* data;
	GFC_Vector3D destinationVector = { 0 };

	data = self->data;

	data->destination = data->playerRef->position;
	//slog("Destination's coord's:  x: %f,  y: %f,  z: %f", data->destination.x, data->destination.y, data->destination.z);

	gfc_vector3d_sub(destinationVector, data->destination, self->position);
	//If the player is in range
	if (gfc_vector3d_magnitude_squared(destinationVector) < (data->range * data->range)) {
		data->_targetInRange = 1;
	}
	else {
		data->_targetInRange = 0;
	}


	if (data->projectileCounter >= 0) {
		data->projectileCounter--;
	}

	//slog("Destination's coord's:  x: %f,  y: %f,  z: %f", data->destination.x, data->destination.y, data->destination.z);

}

// Projectile-based tracking
void monster_think_tracker(Entity* self) {
	if (!self || !self->data) return;
	MonsterEntityData* data;
	GFC_Vector3D destinationVector = { 0 };
	data = self->data;

	data->destination = data->playerRef->position;
	//slog("Destination's coord's:  x: %f,  y: %f,  z: %f", data->destination.x, data->destination.y, data->destination.z);

	gfc_vector3d_sub(destinationVector, data->destination, self->position);
	//If the player is in range
	if (gfc_vector3d_magnitude_squared(destinationVector) < (data->range * data->range)) {
		data->_targetInRange = 1;
	}
	else {
		data->_targetInRange = 0;
	}


	if (data->projectileCounter >= 0) {
		data->projectileCounter--;
	}

	//slog("Destination's coord's:  x: %f,  y: %f,  z: %f", data->destination.x, data->destination.y, data->destination.z);
}

void monster_think_tower(Entity* self) {
	if (!self || !self->data) return;
	MonsterEntityData* data;
	GFC_Vector3D destinationVector = { 0 };
	GFC_Vector2D planeDistance = { 0 };
	float distance_away = 0;

	data = self->data;

	data->destination = data->playerRef->position;
	//slog("Destination's coord's:  x: %f,  y: %f,  z: %f", data->destination.x, data->destination.y, data->destination.z);

	gfc_vector3d_sub(destinationVector, data->destination, data->originalPosition);

	planeDistance = gfc_vector3dxy(destinationVector);
	distance_away = gfc_vector2d_magnitude_squared(planeDistance); //Just in case the z component of the 3d one messes with the number
	//If the player is in range -- where Plane range will be much smaller than vertical range
	if ((destinationVector.z < data->verticalRange) && (distance_away < (data->range * data->range))) {
		data->_targetInRange = 1;
	}
	else {
		// I don't wanna reset my destination vector here...  instead I just want to make sure that: in Update, I don't
		data->_targetInRange = 0;
	}

	//slog("Destination's coord's:  x: %f,  y: %f,  z: %f", data->destination.x, data->destination.y, data->destination.z);
}

// ===== UPDATE FUNCTIONS =======

void monster_update_generic(Entity* self) {
	gfc_vector3d_add(self->position, self->position, gfc_vector3d(0, 0, 0));
}

//and then his Update function is just the foor test.
void monster_update_mover(Entity* self) {
	MonsterEntityData* data;
	GFC_Vector3D destinationVector = { 0 };

	if (!self) return;
	data = self->data;
	if (!self->data) return;


	gfc_vector3d_sub(destinationVector, data->destination, self->position);
	gfc_vector3d_normalize(&destinationVector);

	//If the player is in range   -- I did the math for this if conditional in my Think function. No need to do it here, just access the flag
	if (data->_targetInRange) { //Move with max speed toward them
		gfc_vector3d_scale(destinationVector, destinationVector, self->maxSpeed);
	}
	//Move to the origin, slower
	else {
		//Move with acceleration = 0.  Constant REALLY SLOW speed
		gfc_vector3d_scale(destinationVector, destinationVector, self->minSpeed);
	}
	gfc_vector3d_add(self->position, self->position, destinationVector);

	// Otherwise, dont' move anywhere
}

void monster_update_floor_bound(Entity* self) {
	MonsterEntityData* data;
	GFC_Vector3D destinationVector = { 0 };
	GFC_Vector3D floor = { 0 };

	if (!self) return;
	data = self->data;
	if (!self->data) return;

	//I want my Floor monsters to just .  be on the floor and chase the player.  so I would call the entity_get_floor(world) function

	//If the player is in range   -- I did the math for this if conditional in my Think function. No need to do it here, just access the flag
	if (data->_targetInRange) {  //Move with max speed toward them
		gfc_vector3d_sub(destinationVector, data->destination, self->position);
		gfc_vector3d_normalize(&destinationVector);
		gfc_vector3d_scale(destinationVector, destinationVector, self->maxSpeed);
		gfc_vector3d_add(self->position, self->position, destinationVector);
		floor = entity_get_floor_position();
		self->position.z = floor.z;
	}

	// Otherwise, dont' move anywhere
}

void monster_update_projectile(Entity* self) {
	MonsterEntityData* data;
	if (!self) return;
	data = self->data;
	if (!self->data) return;

	//If the player is in range   -- I did the math for this if conditional in my Think function. No need to do it here, just access the flag
	if (data->_targetInRange) { //Move with max speed toward them
		//slog("in range");
		//If the flag is 0 (We have not fired the proj), fire it
		if (!data->_projectileFired) {
			slog("PEW PEW");
			set_projectile_active(data->projectile, 1);  //Make MY projectile active.
			data->_projectileFired = 1;
		}
	}
	//else slog("NOTTTTTTTT in range");
	//Once the cooldown is done,   and projectile is fired,  reset it to give us grace before we create a new one
	if (data->projectileCounter <= 0 && data->_projectileFired) {
		data->_projectileFired = 0;  //If the cooldown is done.  We can fire another one
		data->projectileCounter = data->projectileCooldown; //reset the counter to be the cooldown specified in the def file
	}

}


//TODO:  WHEN I DO COLLISION, I have to fUCk with this thing's bounds :melting:
// heheee I thinkk I achieved this while I was working on tower
void monster_update_tracker(Entity* self) {
	MonsterEntityData* data;
	GFC_Vector3D destinationVector = { 0 };
	if (!self) return;
	data = self->data;
	if (!self->data) return;
	//If the player is in range   -- I did the math for this if conditional in my Think function. No need to do it here, just access the flag
	if (data->_targetInRange) { 
		//slog("in range");
		
		//If the flag is 0 (We have not fired the proj), fire it
		if (!data->_projectileFired) {
			slog("PEW PEW - TRACKING");
			set_projectile_active(data->projectile, 1);  //Make MY projectile active.
			data->_projectileFired = 1;
		}
	}
	//Once the cooldown is done,   and projectile is fired,  reset it to give us grace before we create a new one
	if (data->projectileCounter <= 0 && data->_projectileFired) {
		data->_projectileFired = 0;  //If the cooldown is done.  We can fire another one
		data->projectileCounter = data->projectileCooldown; //reset the counter to be the cooldown specified in the def file
	}

}

// It has come to my attention that this doesn't even achieve the effect I wanted it to because the god damn object data doesn't MOVE
void monster_recalc_bounds(Entity* self) {
	if (!self) return;
	GFC_Box originalBounds = {0};
	gfc_box_cpy(originalBounds, self->bounds);
	MonsterEntityData* data;
	data = self->data;
	if (data) {
		originalBounds = data->originalBounds;
	}

	//  Origin:      [ 0, -0.25, -1.5 ],  The origin never changes.
	//  Bounds: "m": [ -7, -4.5, -6.8 ],
	//			"s": [ 14,  8.5, 10.5]
	
	self->bounds.w = originalBounds.w * self->scale.x;
	if (self->bounds.w < 0.01) self->bounds.w = 0.01;
	self->bounds.x = (self->bounds.w * -1)*0.5 + self->center.x;
	self->bounds.h = originalBounds.h * self->scale.y;
	if (self->bounds.h < 0.01) self->bounds.h = 0.01;
	self->bounds.y = (self->bounds.h * -1)*0.5 + self->center.y;
	self->bounds.d = originalBounds.z * self->scale.z;
	if (self->bounds.d < 0.01) self->bounds.d = 0.01;
	self->bounds.z = (self->bounds.d * -1)*0.5 + self->center.z;
	//slog("Monster center is:  x: %f, y: %f, z: %f", self->center.x, self->center.y, self->center.z);
	//slog("Monster, with scale y: %f, should now have a bounds.y = %f, and bounds.h = %f",self->scale.y, self->bounds.y, self->bounds.h);

}

void monster_update_tower(Entity* self) {
	MonsterEntityData* data;
	GFC_Vector3D destinationVector = { 0 };
	GFC_Vector3D floor = { 0 };
	if (!self) return;
	data = self->data;
	if (!self->data) return;
	// hrm.  I have 
	//gfc_vector3d_sub(destinationVector, data->destination, data->originalPosition);

	//If the player is in range   -- I did the math for this if conditional in my Think function. No need to do it here, just access the flag
	if (data->_targetInRange) {
		// I want to stretch myself out to try and hit them.
		if (self->position.z < data->maxHeight) {
			self->position.z += data->growthFactor * 2;
			self->scale.z += data->growthFactor;
			monster_recalc_bounds(self);
		}
	}
	else {
		//go back down gradually  (this is how I'm gonna do animations... LOL)
		if (self->position.z > data->originalPosition.z) {
			self->position.z -= data->growthFactor*2;
			self->scale.z -= data->growthFactor;
			monster_recalc_bounds(self);
		}
		else {
			self->scale = data->originalScale;
			self->position = data->originalPosition;
			self->bounds = data->originalBounds;
		}
	}
}

// eof


/*
Entity* monster_new_entity(GFC_Vector2D position, const char* defFile) //Now that I'm configuring the spawn.h file, I'm going to iterate through my list of Spawnable entities
{															// and call this function providing the position to spawn it AND the DefFile to be used in Configuring this entity
	Entity* self;
	self = entity_new();  //create the new entity [spot in our total Entity List]. Where-in its _inuse flag will be set.
	if (!self) {
		slog("failed to spawn a new monster entity");
		return NULL;
	}


	//Feb 24:   Then,  you would need to allocate the MonsterEntityData here   ANDDD CLEAN IT UP!!   Especially that GFC_List
	MonsterEntityData* data;

	self->layer = ECL_Entity;
	self->team = ETT_monsters;
	self->think = monster_think;  //Set my entity's Think function   TO the function we make in this file!
	self->update = monster_update;

	//Def file section
	entity_configure_from_file(self, defFile);  //INSTEAD OF this Sprite loading bock underneath
	//position override from the parameters:
	if (position.x >= 0) { //if position is a negative vector, don't override, just use the one from the def file
		//slog("Position override for Monster %s.  Should be at X position: %f",self->name, position.x);
		gfc_vector2d_copy(self->position, position);
	}
	/*Calling Sprite hard-coded
		self->velocity = gfc_vector2d(1, 0);
		self->sprite = gf2d_sprite_load_all(
			"images/fierce.png",  //change this picture to smth silly
			214,
			200,
			1,		//this works :((  why no configure work
			0
		); //all the sprite info here

		self->sprite = gf2d_sprite_load_all(
			"images/enemy.png",  //change this picture to smth silly
			300,
			300,
			1,
			0
		); //all the sprite info here
		self->frame = 0;*


	self->firstCombat = 1;
	//Me trying to implement data with monsters...  (from all the stuff that was first introduced on Feb 24:
	self->data_free = monster_data_free;   //set the data free function   (y'know.. once I make one)

	/*data = gfc_allocate_array(sizeof(MonsterEntityData), 1);
	if (data) {
		data->monsterType = 1000;
	}

	self->data = data;*



	return self;
}



void example_monster_think(Entity* self) {
	//GFC_Vector2D screen;
	//if (!self) return;			//if I no am, then can not think!

	//if (self->position.x + self->bounds.x <= 0) self->velocity.x = 1;		//this was for when I had it bouncing back and forth on the screen
	//if (self->position.x - self->bounds.x >= 1200) self->velocity.x = -1;
	//gfc_vector2d_normalize(&self->velocity);
	//gfc_vector2d_scale(self->velocity, self->velocity, 1);

}

void example_monster_update(Entity* self) {
	/*gfc_vector2d_add(self->position, self->position, self->velocity);
	if (self->position.x + self->bounds.x < 0) self->position.x = 0 - self->bounds.x;
	if (self->position.y + self->bounds.y < 0) self->position.y = 0 - self->bounds.y;
	if (self->position.x - self->bounds.x > 1200) self->position.x = 1200 + self->bounds.x;
	if (self->position.y - self->bounds.y > 700) self->position.y = 700 + self->bounds.y;*/

	//I was going to implement a special bounds check, so that each monster could be like.. 20 pixels IN the ground, but... nah it's way easier to just do it based on def file
	//since each monster (1 dragon per domain btw)  will be especially placed into the map
	/*GFC_Rect rect = { 0 };
	GFC_Vector2D ground = { 0 };
	gfc_rect_copy(rect, self->bounds); //copy our bounds rectangle into our new rect
	gfc_vector2d_add(rect, rect, self->position); //ALL OF MY ENTITIES.  have their position determined with the camera offset included, because that's how I'm. DRAWING them.

	if (world_test_shape(world_get_active(), gfc_shape_from_rect(rect))) { //my y position (taking into account my bounds) should be 614 compared to ground's 640
		//slog("MY y position = %f",self->position.y);
		ground = world_get_ground();
		//slog("Ground y position = %f", ground.y);
		self->position.y = ground.y + self->bounds.y;
	}
	*
}
*/