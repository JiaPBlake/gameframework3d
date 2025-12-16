#include "simple_logger.h"


#include "player.h" //To get player reference.  Monster.c includes this too, for the exact same reason. But this shouldn't be a circular dependency, so it's ok
#include "projectile.h"

//moved it to the header
/*typedef enum {
	PT_None = 0,
	PT_Player_Spike = 1,
	PT_Monster_Straight = 2,
	PT_Monster_Tracking = 4,
	PT_MAX = 7
}ProjectileType; //dk if they should be bit flags tho
*/

typedef struct {
	Entity				*parent;  //Camera entity that will follow us around. In case I need to access it
	Entity				*playerRef;
	ProjectileType		projType;

	Uint8				_fired;  // Basically. _inUse  but not for the purposes of Memory organization... instead, for the purposes of Thinking or Updating
	GFC_Vector3D		originalScale;
	GFC_Vector3D		originalVelocity;
	float				accel_seconds; // acceleartion is so weird..


	Uint8				_targetLocked; /**< Flag to determine whether my straight-flying projectile has determined its direction. Because once it has, I need not change my direction at all*/
	Uint8				_targetHit;		//repurposed.	/**< Flag to determine whether I got close to the target entity (so that if I miss, I can blow up earlier than my TTL)*/
	int					ttl; /**< The Time To Live of my projectile. Will be ent_free'd when this value is 0 or less*/
	int					time; //to store the tll cap for when I reset it lol

	GFC_Vector3D		destination;

}ProjectileData;


Entity* spike_projectile = NULL;
Entity* straight_projectile = NULL;
Entity* tracking_projectile = NULL;

void projectile_data_free(Entity* self);
void projectile_configure(Entity* self, SJson* json);
void projectile_configure_behavior_functions(Entity* self);

// Reworking how I configure the projectiles:
void projectiles_clean();

void projectile_copy(Entity* self, Entity* projToCopy);

void projectile_copy_free(Entity* self);  // DO NOT FREE THE MESH. I am borrowing the mesh of the 3 global projectiles

// =====  Think & Update =====

void projectile_spike_think(Entity* self);
void projectile_straight_think(Entity* self);
void projectile_straight_update(Entity* self);

void projectile_spike_update(Entity* self);
void projectile_homing_think(Entity* self);
void projectile_homing_update(Entity* self);

// Forward Declareations ^



void projectile_data_free(Entity* self) {
	//slog("Made it to the projectile_data_free function even though it's a void pointer");
	if ((!self) || (!self->data)) return;

	ProjectileData* data;
	data = (ProjectileData*)self->data; //cast the Void pointer specifically to a ProjectileData* pointer

	//other cleanup goes here

	// * The reference to the projectile's parent entity need not be cleaned, on account of the fact that it's OWNED by the Entity Mangaer. The Entity Manager is primarily responsible for all entities' cleanup

	
	//free the data once we're done with it
	free(data);	//BECAUSEE   my Entity, self.  ONLY knows "data"  as a void pointer.  It does not know that it's a PlayerEntityData
	memset(data, 0, sizeof(ProjectileData));
	self->data = NULL; //could have just done   free(self->data),  but!  if we have other things to be cleaned up,  like a Sprite !!  making a PlayerEntityData pointer is (the only...?) best way to access it

}

void projectile_configure_behavior_functions(Entity* self) {
	ProjectileData* data;
	if ((!self) || (!self->data)) return;
	data = self->data;
	//slog("About to configure the projectile's behavior functions");
	//Else if because it can only have one think funciton..  I doubt I'm going to have any monsters with type 'all', but even if I do I shouldn't try to assign more than 1 think function
	if (data->projType & PT_Player_Spike) {
		slog("Spike projectile found. Parent that created it is: %s. Functions not yet set up. Not setting", data->parent->name);

	}
	else if (data->projType & PT_Monster_Straight) {
		//slog("Straight projectile found: %s. Parent that createdi t is: %s. Setting Think and Update", self->name, data->parent->name); //Jlog

		self->think = projectile_straight_think;
		self->update = projectile_straight_update;

		//slog("Entity %s's type is: %i", self->name, data->projType);
		//if (data->projType & MT_Projectile) slog("Docile's y position is: %f. Center is: %f", self->position.y,self->center.y);
	}
	else if (data->projType & PT_Monster_Tracking) {
		//slog("Tracking projectile found: %s. Parent that createdi t is: %s. Setting Think and Update", self->name, data->parent->name); //Jlog

		self->think = projectile_homing_think;
		self->update = projectile_homing_update;

		//slog("Entity %s's type is: %i", self->name, data->projType);
		//if (data->projType & MT_Projectile) slog("Docile's y position is: %f. Center is: %f", self->position.y,self->center.y);
	}
	
}


// Post Midterm:  Configure the projectile entities when the game starts, and keep their configured values stored in the singleton global variables in this file.
	// as such,  whenever I free new projectiles, I need two new free functions.  One ot explicitly free the global singletons AND, more importantly:
	// - one to free the COPIED references.. which should not free the mesh

void projectiles_clean() {
	entity_free(spike_projectile);
	entity_free(straight_projectile);
	entity_free(tracking_projectile);
}


//  "One copy in memory and then a bunch of REFERENCES TO IT !!!" Figure out how to handle this...

void projectile_entity_add_to_world(World *world) {
	if (!world) return;
	if (!world->entity_list) return;

	if(spike_projectile) {
		gfc_list_append(world->entity_list, spike_projectile);
	}
	if(straight_projectile) {
		gfc_list_append(world->entity_list, straight_projectile);
	}
	if(tracking_projectile) {
		gfc_list_append(world->entity_list, tracking_projectile);
	}

}

void projectiles_initialize() {
	SJson* json;
	const char* proj_type = { 0 };
	Uint16 ttl = 0;
	ProjectileData* data;
	/*SJson* projectiles = {0};
	projectiles = sj_object_get_value(json, "projectile_List");
	if (!projectiles) return;
	*/

	/*int i, c;
	//c = sj_array_get_count(projectiles);

	for (i = 0; i <c; i++) {
		entity_configure(spike, json);
		entity_configure(spike, json);
	}*/

	//========= Spike =========
	json = sj_load("defs/projectile_spike.def");
	if (!json) {
		slog("Spike Def file could not be loaded");
	}
	
	else{
		slog("\nSpike Projectile Configuring\n"); //JLog
		spike_projectile = entity_new();
		if (!spike_projectile) {
			slog("Spike entity could not be allocated");
		}	
		else {
			entity_configure(spike_projectile, json);
			slog("Spike Entity configured. Back in projectile");

			spike_projectile->data_free = projectile_data_free;
			data = gfc_allocate_array(sizeof(ProjectileData), 1);
			if (!data) {
				slog("Spike Projectile entity could not allocate any data");
			}
			else {
				gfc_vector3d_copy(data->originalScale, spike_projectile->scale);
				gfc_vector3d_copy(data->originalVelocity, spike_projectile->velocity);

				slog("Configuring Spike Projectile's data"); //J Log
				sj_object_get_int(json, "TTL", &ttl);
				data->ttl = ttl;
				data->time = data->ttl;
				data->accel_seconds = spike_projectile->accelerationFactor;
				//if (data->ttl) slog("The projectile's TTL is: %i",data->ttl); //J Log

				//Determine entity's type
				data->projType = PT_None;
				//slog("Entity %s Configured to have type none",spike_projectile->name);
				proj_type = sj_object_get_string(json, "type");
				if (gfc_strlcmp(proj_type, "spike") == 0) {
					slog("Spike projectile found: %s. Assigning PROJECTILE Type SPIKE", spike_projectile->name);
					data->projType = PT_Player_Spike;
					//Consider configuring  i.e. Declaring the  pathToPlayer list of coordinates here
					projectile_configure_behavior_functions(spike_projectile);
				}
				else { slog("DID NOT MATCH THE 'TYPE' KEY FOR THE [Spike] PROJECTILE"); }
				spike_projectile->data = data; //(just in case)
			}
		}
	}
	proj_type = NULL;
	ttl = 0;

	data = NULL;	//I'm reusing the same pointer,  but allocating new space
	json = NULL;
//========= Straight =========
	json = sj_load("defs/projectile_straight.def");
	if (!json) {
		slog("Straight Def File couldn't be loaded");
	}
	
	else {
		slog("\nStraight Projectile Configuring\n"); //JLog
		straight_projectile = entity_new();
		if (!straight_projectile) {
			slog("Straight entity could not be allocated");
		}
		else {
			entity_configure(straight_projectile, json);
			slog("Straight proj. Entity configured. Back in projectile");
			
			straight_projectile->data_free = projectile_data_free;
			data = gfc_allocate_array(sizeof(ProjectileData), 1);
			if (!data) {
				slog("Straight Projectile entity could not allocate any data");
			}
			else{
				gfc_vector3d_copy(data->originalScale, straight_projectile->scale);
				gfc_vector3d_copy(data->originalVelocity, straight_projectile->velocity);

				slog("Configuring Straight Projectile's data"); //J Log
				sj_object_get_int(json, "TTL", &ttl);
				data->ttl = ttl;
				data->time = data->ttl;
				data->accel_seconds = straight_projectile->accelerationFactor;
				//if (data->ttl) slog("The projectile's TTL is: %i",data->ttl); //J Log

				//Determine entity's type
				data->projType = PT_None;
				//slog("Entity %s Configured to have type none",straight_projectile->name);
				proj_type = sj_object_get_string(json, "type");
				if (gfc_strlcmp(proj_type, "straight") == 0) {
					slog("Straight projectile found: %s. Assigning PROJECTILE Type STRAIGHT", straight_projectile->name);
					data->projType = PT_Monster_Straight;
					//Consider configuring  i.e. Declaring the  pathToPlayer list of coordinates here
					projectile_configure_behavior_functions(straight_projectile);
				}
				else { slog("DID NOT MATCH THE 'TYPE' KEY FOR THE [Straight] PROJECTILE"); }
				straight_projectile->data = data; //(just in case)
			}
		}
	}
	proj_type = NULL;
	ttl = 0;

	data = NULL;
	json = NULL;
//========= Tracking =========
	json = sj_load("defs/projectile_tracking.def");
	if (!json) {
		slog("Tracking Def File couldn't be loaded");
	}
	
	else {
		slog("\nTracking Projectile Configuring\n"); //JLog
		tracking_projectile = entity_new();
		if (!tracking_projectile) {
			slog("Tracking entity could not be allocated");
			return;
		}

		entity_configure(tracking_projectile, json);
		slog("Tracking Entity configured. Back in projectile");
		tracking_projectile->data_free = projectile_data_free;
		data = gfc_allocate_array(sizeof(ProjectileData), 1);
		if (!data) {
			slog("Tracking Projectile entity could not allocate any data");
			return;
		}
		gfc_vector3d_copy(data->originalScale, tracking_projectile->scale);
		gfc_vector3d_copy(data->originalVelocity, tracking_projectile->velocity);

		slog("Configuring Tracking Projectile's data"); //J Log
		sj_object_get_int(json, "TTL", &ttl);
		data->ttl = ttl;
		data->time = data->ttl;
		data->accel_seconds = tracking_projectile->accelerationFactor;
		//if (data->ttl) slog("The projectile's TTL is: %i",data->ttl); //J Log

		//Determine entity's type
		data->projType = PT_None;
		//slog("Entity %s Configured to have type none",tracking_projectile->name);
		proj_type = sj_object_get_string(json, "type");
		if (gfc_strlcmp(proj_type, "tracking") == 0) {
			slog("Tracking projectile found: %s. Assigning PROJECTILE Type TRACKING", tracking_projectile->name);
			data->projType = PT_Monster_Tracking;
			//Consider configuring  i.e. Declaring the  pathToPlayer list of coordinates here
			projectile_configure_behavior_functions(tracking_projectile);
		}
		else { slog("DID NOT MATCH THE 'TYPE' KEY FOR THE [Tracking] PROJECTILE"); }
		tracking_projectile->data = data; //(just in case)
	}

	atexit(projectiles_clean);
}

// ONLY pass the inumerable copies of projectiles into this function.  The Global 3 will be deleted elsewhere
void projectile_copy_free(Entity* self) {
	if (!self) return;
	slog("Freeing");
	if (self->name) slog("Projectile, '%s', is about to be freed", self->name);
	if (self->data_free) self->data_free(self);  //IF I have a free function (for my internal data).

	/*
	
	I am NOT freeing the mesh, nor the texture
	
	*/

	//free the ent itself
	memset(self, 0, sizeof(Entity));
	self = NULL;
	slog("Projectile copy was freed");
}

// FUCK me  I have to make sure I DO NOT FREE THE MESH NOW !! LMAO  'cause I'm referencing the pointer of the global Spike entity 
void projectile_copy(Entity* self, Entity* projToCopy) {
	if (!self) {
		slog("Entity pointer not provided. Cannot copy projectile.");
		return;
	}
	if (!projToCopy) {
		slog("There is no projectile to copy from. Perhpas they were not initialized properly?");
		return;
	}

	if (projToCopy->name) {
		gfc_line_cpy(self->name, projToCopy->name);  //Copy A into B  and make sure it's not longer than the length of a Line.
	}
	else {
		slog("FUCK me we don't have a name >:(");
	}

	self->health = projToCopy->health;

	self->damage = projToCopy->damage;

	self->mesh = projToCopy->mesh; // This mesh should NOT be freed.  We're just referencing it to use it to render THIS distinct, individual Entity
	if (!self->mesh) { slog("Mesh could not be copied for projectile '%s'", self->name); return; }

	self->center = projToCopy->center;
	self->bounds = projToCopy->bounds;

	//Abandoning body for now
		/*self->body = body_new();
		// holy fuck. Body
		body_set_volume(self->body, &self->bounds);

		if(theWorld) {
			space_add_body(theWorld->space, self->body);
		}
		else {
			slog("Holy fuck no world.  Can't add the body to the world's list. Entity name: '%s'", self->name);
		}
		//slog("Entity with name '%s' HAS SET ITS BODY!\nx: %f"/*, y: % f, z : % f, w : % f, h : % f, d : % f"/, self->name, self->body->volume->s.b.x); //Jlog
		*/

	self->texture = projToCopy->texture;
	if (!self->texture) { slog("Texture did not load for projectile %s", self->name); }

	self->color = projToCopy->color;

	self->mask = projToCopy->mask;

	self->position = projToCopy->position;
	self->rotation = projToCopy->rotation;
	self->scale = projToCopy->scale;

	self->maxSpeed = projToCopy->maxSpeed;
	self->minSpeed = projToCopy->minSpeed;
	self->maxDownwardAccel = projToCopy->maxDownwardAccel;
	self->accelerationFactor = projToCopy->accelerationFactor;
	self->acceleration = projToCopy->acceleration;
	//slog("Entity with name '%s', has acceleration: %f", self->name, self->acceleration); //Jlog

	self->velocity = projToCopy->velocity;

	self->acceleration_vector = projToCopy->acceleration_vector;
	gfc_vector3d_normalize(&self->acceleration_vector);
	//slog("Entity with name '%s', has acceleration vector: x: %f, y: %f, z: %f", self->name, vec.x, vec.y, vec.z); //Jlog

	self->drawShadow = 0;
	self->drawBounds = 0;
	self->draw = projToCopy->draw;

	// ==================================================================
	ProjectileData* data;
	ProjectileData* originalData;
	data = self->data;
	originalData = projToCopy->data;
	if (!data) return;
	gfc_vector3d_copy(data->originalScale, self->scale);
	gfc_vector3d_copy(data->originalVelocity, self->velocity);


	data->ttl = originalData->ttl;
	data->time = data->ttl;
	data->accel_seconds = self->accelerationFactor;
	//if (data->ttl) slog("The projectile's TTL is: %i",data->ttl); //J Log

	//slog("Entity %s Configured to have type none",self->name);
	self->data = data; //(just in case)
}


// I mean. I still need to think about it but .  The idea is to make new entities and then free them so yeAh !  I can allocate a new entity for it, since I will free it later
Entity* projectile_new_entity(Entity* parent, int projectileType)
{
	Entity* self;
	ProjectileData* data;
	self = entity_new();  //create the new entity [spot in our total Entity List]. Where-in its _inuse flag will be set.
	//now, we have an empty section of memory to work with, to fill in all the data members of our Entity class
	if (!self) {
		slog("Failed to spawn a new projectile entity for parent entity '%s'", parent->name);
		return NULL;
	}
	//slog("Made it into Projectile_new_entity().  Entity_new() has been called"); //JLog

	self->data_free = projectile_data_free;
	data = gfc_allocate_array(sizeof(ProjectileData), 1);
	if (!data) {
		slog("Projectile entity could not allocate any data");
	}
	//now initialize all the data I need to.
	data->playerRef = player_get_the();
	data->parent = parent;
	data->_targetHit = 0; //Instead of risking things breaking by turning _inuse on and off,  I'm just gonna use this flag to enable or disable the think functions
	data->_fired = 0;
	self->data = data;   //"data" is the type-associated version.
	self->team = ETT_monsters;

	if (projectileType) {
		//The player will fire projectiles (spikes)
		if (projectileType & PT_Player_Spike) {
			slog("Copying Spike projectile");
			projectile_copy(self, spike_projectile);
			data->projType = PT_Player_Spike;
		}
		//Monsters will have 2 types of projectiles.  Those that move straight, and those that track the player
		else if (projectileType & PT_Monster_Straight) {
			//slog("Monster projectile found: %s. Assigning PROJECTILE Type STRAIGHT", self->name);
			slog("Copying Straight projectile");
			projectile_copy(self, straight_projectile);
			data->projType = PT_Monster_Straight;
		}
		//Tracker projectile
		else if (projectileType & PT_Monster_Tracking) {
			//slog("Projectile monster found: %s", self->name);
			slog("Copying Tracking projectile");
			projectile_copy(self, tracking_projectile);
			data->projType = PT_Monster_Tracking;
		}
		projectile_configure_behavior_functions(self);
	}
	else {
		slog("WE'RE FUCKED!!\WE'RE FUCKED!!\N WE ARE ABSOLUTELY FUCKED");
	}
	//slog("The configured projectile has a position at:  x: %f, y: %f, z: %f", self->position.x, self->position.y, self->position.z);

	//Space & Bodies:  (COLLISION)
	//space_add_body(get_the_space(), self->body);

	//which means I need to assign the callback function
	//body_set_collision(self->body, body_collide_func * collide);

	return self;
}


///// =====================  Depreciated =========================

// technically I should never need to call this function again, since -- so far -- I've just hardcoded the 3 tpes into configure_projectiles();
void projectile_configure(Entity* self, SJson* json) {
	if ((!self) || (!json)) return;
	ProjectileData* data;
	const char* proj_type = { 0 };
	Uint16 ttl = 0;
	//slog("In projectile configure"); //JLog
	entity_configure(self, json);
	//slog("Entity configured. Back in projectile");

	data = self->data;
	if (!data) return;
	gfc_vector3d_copy(data->originalScale, self->scale);
	gfc_vector3d_copy(data->originalVelocity, self->velocity);

	//slog("Configuring Projectile's data"); //J Log
	sj_object_get_int(json, "TTL", &ttl);
	data->ttl = ttl;
	data->time = data->ttl;
	data->accel_seconds = self->accelerationFactor;
	//if (data->ttl) slog("The projectile's TTL is: %i",data->ttl); //J Log

	//Determine entity's type
	data->projType = PT_None;
	//slog("Entity %s Configured to have type none",self->name);
	proj_type = sj_object_get_string(json, "type");
	if (proj_type) {
		//The player will fire projectiles (spikes)
		if (gfc_strlcmp(proj_type, "spike") == 0) {
			slog("Spike projectile found: %s. Assigning PROJECTILE Type SPIKE", self->name);
			data->projType = PT_Player_Spike;
			//Consider configuring  i.e. Declaring the  pathToPlayer list of coordinates here

		}
		//Monsters will have 2 types of projectiles.  Those that move straight, and those that track the player
		else if (gfc_strlcmp(proj_type, "straight") == 0) {
			//slog("Monster projectile found: %s. Assigning PROJECTILE Type STRAIGHT", self->name);
			data->projType = PT_Monster_Straight;
		}
		//Tracker projectile
		else if (gfc_strlcmp(proj_type, "tracking") == 0) {
			//slog("Projectile monster found: %s", self->name);
			data->projType = PT_Monster_Tracking;
		}
		else { slog("DID NOT MATCH THE 'TYPE' KEY FOR THE PROJECTILE"); }

		projectile_configure_behavior_functions(self);

	}
	else {
		slog("Projectile type could not be read from the json");
	}
	self->data = data; //(just in case)
}

  // Post Midterm: I want to store all the values I configured upon launch,  so that if I ever need another one of these things I don't have to OPEN AND READ FROM a json file every time,,,
// Projectiles will always belong (be fired by) a parent entity
Entity* projectile_new_entity_old(Entity *parent, const char* filename) // Yeah I'll pass the def file in when I call this in monster, why not? In case I want to try out different projectiles. Esp for Monster vs Player proj.s
{
	Entity* self;
	SJson* json;
	ProjectileData *data;
	self = entity_new();  //create the new entity [spot in our total Entity List]. Where-in its _inuse flag will be set.
	//now, we have an empty section of memory to work with, to fill in all the data members of our Entity class
	if (!self) {
		slog("Failed to spawn a new projectile entity for parent entity '%s'",parent->name);
		return NULL;
	}
	//slog("Made it into Projectile_new_entity().  Entity_new() has been called"); //JLog
	json = sj_load(filename);
	if (!json) return;
	//slog("Json has been loaded from the provided filename"); //JLog
	self->data_free = projectile_data_free;

	data = gfc_allocate_array(sizeof(ProjectileData), 1);
	if (!data) {
		slog("Projectile entity could not allocate any data");
	}
	//now initialize all the data I need to.
	data->playerRef = player_get_the();
	data->parent = parent;
	data->_targetHit = 0; //Instead of risking things breaking by turning _inuse on and off,  I'm just gonna use this flag to enable or disable the think functions
	data->_fired = 0;

	self->data = data;   //"data" is the type-associated version.
	self->team = ETT_monsters;
	projectile_configure(self, json);
	//slog("The configured projectile has a position at:  x: %f, y: %f, z: %f", self->position.x, self->position.y, self->position.z);

	//Space & Bodies:  (COLLISION)
	//space_add_body(get_the_space(), self->body);

	//which means I need to assign the callback function
	//body_set_collision(self->body, body_collide_func * collide);


	return self;
}

///// =====================  Depreciated ^^^ =========================


//I need a function that will set the destination.  EXPLICITLY. 
	//because my projectile's destination will be one of it's dATA members.. and I don't feel like #including projectile IN monster..
	//So without this funciton I wouldn't have a proper way of accessing the Projectile_Data when I need to typecast the void pointer

void set_projectile_destination(Entity* projectile, GFC_Vector3D destination) {
	//Should be called ON THE PROJECTILE itself.

}


void set_projectile_active(Entity* projectile, Uint8 flagValue) {
	ProjectileData* data;
	if (!projectile) return;
	data = projectile->data;
	if (!data) return;

	data->ttl = data->time;		// reset the ttl
	data->_targetLocked = 0;	// Consider only setting this if the projectile has a ProjectileType (make the numeratred value) that corresponds to it
	data->_fired = flagValue;	// Did I just shoot it?
	//if (data->parent->team & ETT_monsters) {
		projectile->position = data->parent->position; // Set my position back to the stationary monster
	//}

	if (flagValue == 0) {
		//projectile->scale = gfc_vector3d(0, 0, 0);		// Make it invisible lol
		projectile->velocity = gfc_vector3d(0, 0, 0);	// Stop is from moving
		//projectile->position = data->parent->position;
		//slog("Projectile's postion is: x:%f, y:%f, z:%f", projectile->position.x, projectile->position.y, projectile->position.z);
		data->_targetHit = 0;
	}
	else {
		
		gfc_vector3d_copy(projectile->scale, data->originalScale);
		gfc_vector3d_copy(projectile->velocity, data->originalVelocity);
		slog("Projectile refreshed. Set active with a scale of: x: %f, y: %f, z: %f", gfc_vector3d_to_slog(projectile->scale));
	}

}

void projectile_spike_think(Entity* self) {
	ProjectileData* data;
	data = self->data;
	if (!data->_fired) return;
	//Copied from straight..  But I sohuld probably just use my Forward direction, right?

	//slog("PROJECTILE THINKING");

	data->destination = gfc_vector3d(0,0,0);;
	//gfc_vector3d_normalize(&data->destination);
	gfc_vector3d_sub(data->destination, data->destination, self->position);
	gfc_vector3d_scale(data->destination, data->destination, 100); //For straight-moving projectiles.  I want them to launch off into the distance as far as they can go.
	//Since  destination  serves as the direction I want to move..!  I'm just gonna scale it to stretch really far out right here.

	data->_targetLocked = 1;

	if (data->ttl > 0) {
		data->ttl--;
		//slog("TTL decreased");
	}
}

// IF the projectile already exists,  then the player is close enough (determined at the Monster level).  Which means, JUST go ahead and get the direction I gotta fly. Don't worry about distance
void projectile_straight_think(Entity* self) {
	ProjectileData* data;
	data = self->data;
	if (!data->_fired) return;
	//This works.  Fantastic

	//slog("PROJECTILE THINKING");

	if (!data->_targetLocked) {
		data->playerRef = player_get_the();
		data->destination = data->playerRef->position;
		//gfc_vector3d_normalize(&data->destination);
		gfc_vector3d_sub(data->destination, data->destination, self->position);
		gfc_vector3d_scale(data->destination, data->destination, 100); //For straight-moving projectiles.  I want them to launch off into the distance as far as they can go.
		//Since  destination  serves as the direction I want to move..!  I'm just gonna scale it to stretch really far out right here.

		data->_targetLocked = 1;
	}

	if (data->ttl > 0) {
		data->ttl--;
		//slog("TTL decreased");
	}
}

void projectile_homing_think(Entity* self) {
	ProjectileData* data;
	data = self->data;
	if (!data->_fired) return;

	//I want this to happen every tick so that I can SET my destination, and work [in the update function] towards getting closer and closer to it every frame
	data->playerRef = player_get_the();
	data->destination = data->playerRef->position;

	if (data->ttl > 0) {
		data->ttl--;
		//slog("TTL decreased");
	}

	if(entity_collision_check(self, data->playerRef)){
		//slog("Hit the player");
		data->_targetHit = 1;
		data->ttl = 0;
	}

}

void projectile_spike_update(Entity* self) {
	ProjectileData* data;
	GFC_Vector3D destinationVector = { 0 };
	float accel;
	//GFC_Vector3D displacement = {0};
	float speed = 0;
	data = self->data;

	if (!data->_fired) return;

	//slog("PROJECTILE UPDATING");

	if (data->ttl <= 0) {
		set_projectile_active(self, 0);
		//slog("Projectile (straight) TTL exceeded. Projectile reset");
		return;
	}


	//Because my destination is set in stone, this direction should never change
	if (data->_targetLocked) {
		gfc_vector3d_sub(destinationVector, data->destination, self->position);
		gfc_vector3d_normalize(&destinationVector);
		//gfc_vector3d_copy(displacement, destinationVector); //copy it here so that I preserve a unit direction vector

		gfc_vector3d_scale(self->velocity, self->velocity, self->accelerationFactor);
		speed = gfc_vector3d_magnitude(self->velocity);
		if (speed > self->maxSpeed) {
			speed = self->maxSpeed;
			//slog("Max speed hit");
		}

		//My speed (distance over time) will determine my displacement.  destinationVector is my displacement from here on out
		gfc_vector3d_scale(destinationVector, destinationVector, speed);
		gfc_vector3d_add(self->position, self->position, destinationVector);


	}
	// Otherwise, dont' move anywhere

}

void projectile_straight_update(Entity* self) {
	ProjectileData* data;
	GFC_Vector3D destinationVector = { 0 };
	float accel;
	//GFC_Vector3D displacement = {0};
	float speed = 0;
	data = self->data;

	if (!data->_fired) return;

	//slog("PROJECTILE UPDATING");

	if (data->ttl <= 0) {
		set_projectile_active(self, 0);
		//slog("Projectile (straight) TTL exceeded. Projectile reset");
		return;
	}

	//Because my destination is set in stone, this direction should never change
	/*
	//whoopsiees.  I do still need to do that subtraction between  destination & MY position :P.   The fix for "infinite" (untill TTL < 0) movement was just scalling destination to be much bigger
	if (data->_targetLocked) {
		gfc_vector3d_copy(displacement, data->destination); //For straight-moving projectiles,  data->destination  serves as the direction I wanna move. and I want to move there  ALLLL THE TIME
		//gfc_vector3d_normalize(&displacement);

		accel = self->acceleration*(1/self->accelerationFactor);
		gfc_vector3d_scale(self->velocity, self->velocity, accel);
		speed = gfc_vector3d_magnitude_squared(self->velocity);
		if (speed > (self->maxSpeed*self->maxSpeed)) speed = self->maxSpeed;

		//My speed (distance over time) will determine my displacement.  direction is my displacement from here on out
		gfc_vector3d_scale(displacement, displacement, speed);
		gfc_vector3d_add(self->position, self->position, displacement);
	
	
	}*/

	//Because my destination is set in stone, this direction should never change
	if (data->_targetLocked) {
		gfc_vector3d_sub(destinationVector, data->destination, self->position);
		gfc_vector3d_normalize(&destinationVector);
		//gfc_vector3d_copy(displacement, destinationVector); //copy it here so that I preserve a unit direction vector

		gfc_vector3d_scale(self->velocity, self->velocity, self->accelerationFactor);
		speed = gfc_vector3d_magnitude(self->velocity);
		if (speed > self->maxSpeed) {
			speed = self->maxSpeed;
			//slog("Max speed hit");
		}

		//My speed (distance over time) will determine my displacement.  destinationVector is my displacement from here on out
		gfc_vector3d_scale(destinationVector, destinationVector, speed);
		gfc_vector3d_add(self->position, self->position, destinationVector);


	}
	// Otherwise, dont' move anywhere

}

void projectile_homing_update(Entity* self) {
	ProjectileData* data;
	GFC_Vector3D displacementVector = { 0 };
	GFC_Vector3D accelScaleUp = {0};
	float angel;
	float accel;
	float speed;
	data = self->data;

	if (!data->_fired) return;

	if (data->ttl <= 0) {
		//Remember, entity_free calls the ent's data free function for us.
		//entity_free(self);

		set_projectile_active(self, 0);
		//slog("Projectile (Homing) TTL exceeded. Projectile reset");
		return;
	}

	//My  data->destination updates to be the player's location in real time. EVERY tick.
	gfc_vector3d_sub(displacementVector, data->destination, self->position);
	//gfc_vector3d_angles();
	//So when I take this displacementVector -- both the DIRECTION I want to move.  AND the stepsize
	
	gfc_vector3d_sub(displacementVector, data->destination, self->position);
	gfc_vector3d_normalize(&displacementVector);

	gfc_vector3d_scale(accelScaleUp, self->acceleration_vector, self->accelerationFactor);
	gfc_vector3d_add(self->velocity, self->velocity, accelScaleUp);
	speed = gfc_vector3d_magnitude(self->velocity);  // :(((  in order to scale my movement up, I have no choice but to use square root with this magnitude function :(( fuck
	if (speed > self->maxSpeed) {
		speed = self->maxSpeed;
		//slog("Max speed hit");
	}

	//My speed (distance over time) will determine my displacement.  displacementVector is my displacement from here on out
	gfc_vector3d_scale(displacementVector, displacementVector, speed);
	gfc_vector3d_add(self->position, self->position, displacementVector);

}

//And then, ofc when a projectile collides,  it should destroy itself - ent-Free-ing it


