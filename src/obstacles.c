#include "simple_logger.h"

#include "gfc_audio.h"

#include "obstacles.h"

#include "player.h" // should be fine to plop this here into the c function.. I need to do a whole bunch'a things with player anyway

typedef struct {
	Entity*				playerRef;
	ObstacleType		obstType;
	GFC_TextLine			obstTypeString;

	GFC_Vector3D		originalScale;
	GFC_Vector3D		originalVelocity;


	Uint8				_targetHit;		//repurposed.	/**< Flag to determine whether I got close to the target entity (so that if I miss, I can blow up earlier than my TTL)*/
	int					ttl; /**< The Time To Live of my projectile. Will be ent_free'd when this value is 0 or less*/
	int					time; //to store the tll cap for when I reset it lol

}ObstacleData;


GFC_Sound* ring_sound;

Entity* ring_obstacle = NULL;
Entity* tunnel_obstacle = NULL;
Entity* air_mine_obstacle = NULL;
Entity* pillar_obstacle = NULL;
Entity* end_point_obstacle = NULL;

Uint8	_obstInitialized = 0;
int _collisionCooldown = 20; //20 frames

// ======== Forward Declaration of functions

void obstacle_data_free(Entity* self);
void obstacles_clean();

void ring_collide(Entity* self);
void mine_collide(Entity* self);

// ==============

void obstacle_data_free(Entity* self) {
	//slog("Made it to the obstacle_data_free function even though it's a void pointer");
	if ((!self) || (!self->data)) return;

	ObstacleData* data;
	data = (ObstacleData*)self->data; //cast the Void pointer specifically to a ProjectileData* pointer

	//other cleanup goes here

	// * The reference to the projectile's parent entity need not be cleaned, on account of the fact that it's OWNED by the Entity Mangaer. The Entity Manager is primarily responsible for all entities' cleanup


	//free the data once we're done with it
	free(data);	//BECAUSEE   my Entity, self.  ONLY knows "data"  as a void pointer.  It does not know that it's a PlayerEntityData
	memset(data, 0, sizeof(ObstacleData));
	self->data = NULL; //could have just done   free(self->data),  but!  if we have other things to be cleaned up,  like a Sprite !!  making a PlayerEntityData pointer is (the only...?) best way to access it

}

void obstacles_clean() {
	if( _obstInitialized ){
		entity_free(ring_obstacle);
		entity_free(tunnel_obstacle);
		entity_free(air_mine_obstacle);
		entity_free(pillar_obstacle);
		entity_free(end_point_obstacle);
	}

	if (ring_sound) {
		gfc_sound_free(ring_sound);
	}

	_obstInitialized = 0;
}

// ==============  BEHAVIOR FUNCTIONS  (COLLISION)


void ring_collide(Entity* self) {
	if (!self) return;

	gfc_sound_play(ring_sound, 0, 100, -1);//play the sound and then disappear
	
	player_increase_EXP(self->damage); // lol damage value

	obstacle_copy_free(self);
}

void mine_collide(Entity* self) {
	if (!self) return;

	Entity* player = player_get_the();
	if (!player) return;

	// literally gonna kms I have no idea why this funciton breaks when called from here
	int shield = player_get_shield_status();
	if(!shield){
		player_take_damage(player, self->damage);
		obstacle_copy_free(self);
	}

}

// since collide funcitons are called in think,  this SHOULD catch the timer..
void pillar_collide(Entity* self) {
	if (!self) return;

	Entity* player = player_get_the;
	if (!player) return;
	int collission_cooldown = player_get_collission_timer();
	
	if(collission_cooldown <= 0) {
		slog("PLAYER COLLIDED WITH PILLAR. STOP RIGHT THERE!!");
		player_take_damage(player, self->damage);
	}
	else {

	}
}

// ==============  CONFIGURE 

void obstacle_configure_behavior_functions(Entity* self) {
	ObstacleData* data;
	if ((!self) || (!self->data)) return;
	data = self->data;
	slog("About to configure the obstacle's behavior functions");
	//Else if because it can only have one think funciton..  I doubt I'm going to have any monsters with type 'all', but even if I do I shouldn't try to assign more than 1 think function
	if (data->obstType & OBT_Ring) {
		gfc_line_cpy(data->obstTypeString, "ring");
		slog("Ring obstacle found: %s. Setting Collide function", self->name); //Jlog
		//self->think = obstacle_ring_think;
		//self->update = obstacle_ring_update;
		self->collide_callback = ring_collide;
	}
	else if (data->obstType & OBT_Tunnel) {
		gfc_line_cpy(data->obstTypeString, "tunnel");
		//slog("Tunnel obstacle found: %s. Setting Think and Update", self->name); //Jlog

		//self->think = obstacle_tunnel_thinkg;
		//self->update = obstacle_tunnel_update;

		//slog("Entity %s's type is: %i", self->name, data->obstType);
	}
	else if (data->obstType & OBT_Air_Mine) {
		gfc_line_cpy(data->obstTypeString, "air_mine");
		slog("Air Mine obstacle found: %s. Setting Collide function", self->name); //Jlog

		//self->think = obstacle_ring_thinkg;
		//self->update = obstacle_straight_update;
		self->collide_callback = mine_collide;

	}
	else if (data->obstType & OBT_Pillar) {
		gfc_line_cpy(data->obstTypeString, "pillar");
		//slog("Pillar obstacle found: %s.Setting Think and Update", self->name); //Jlog

		//self->think = projectile_homing_think;
		//self->update = projectile_homing_update;

		//slog("Entity %s's type is: %i", self->name, data->obstType);
		//if (data->obstType & MT_Projectile) slog("Docile's y position is: %f. Center is: %f", self->position.y,self->center.y);
	}
	else if (data->obstType & OBT_EndPoint) {
		gfc_line_cpy(data->obstTypeString, "end_point");
		//slog("End point obstacle found: %s.Setting Think and Update", self->name); //Jlog

		//self->think = projectile_homing_think;
		//self->update = projectile_homing_update;

		//slog("Entity %s's type is: %i", self->name, data->obstType);
		//if (data->obstType & MT_Projectile) slog("Docile's y position is: %f. Center is: %f", self->position.y,self->center.y);
	}
	self->data = data;
}

/**
 * @brief: Configure the static refences for the 4 different types of obstacles in the game
 * @note: should definitely be called in world. Since the world will be responsible for placing ("spawning") them.
*/
void obstacles_initialize() {
	SJson* json;
	const char* obst_type = { 0 };
	Uint16 ttl = 0;
	ObstacleData* data;
	if (_obstInitialized) return; // if we've already initialized them -- from the main world, the content editor.. what have you. return

	//========= Ring =========
	json = sj_load("defs/obstacle_ring.def");
	if (!json) {
		slog("Ring Def file could not be loaded");
	}

	else {
		slog("\nRing Obstacle Configuring\n"); //JLog
		ring_obstacle = entity_new();
		if (!ring_obstacle) {
			slog("Ring obstacle could not be allocated in the entity list");
		}
		else {
			entity_configure(ring_obstacle, json);
			//slog("Ring Entity configured. Back in obstacle"); //Jlog

			//scale my bounds
			if (ring_obstacle->scale.x > 1 || ring_obstacle->scale.y > 1 || ring_obstacle->scale.z > 1) {
				ring_obstacle->bounds.w = ring_obstacle->bounds.w * ring_obstacle->scale.x;
				ring_obstacle->bounds.x = ring_obstacle->bounds.w * 0.5 * -1;

				ring_obstacle->bounds.h = ring_obstacle->bounds.h * ring_obstacle->scale.y;
				ring_obstacle->bounds.y = ring_obstacle->bounds.h * 0.5 * -1;

				ring_obstacle->bounds.d = ring_obstacle->bounds.d * ring_obstacle->scale.z;
				ring_obstacle->bounds.z = ring_obstacle->bounds.d * 0.5 * -1;
				slog("My bounds new corner coords are: x:%f, y:%f, z:%f", gfc_vector3d_to_slog(ring_obstacle->bounds));
				slog("My bounds new corner coords are: w:%f, h:%f, d:%f", ring_obstacle->bounds.w, ring_obstacle->bounds.h, ring_obstacle->bounds.d);
			}

			ring_obstacle->data_free = obstacle_data_free;
			data = gfc_allocate_array(sizeof(ObstacleData), 1);
			if (!data) {
				slog("Ring Obstacle entity could not allocate any data");
			}
			else {
				gfc_vector3d_copy(data->originalScale, ring_obstacle->scale);
				gfc_vector3d_copy(data->originalVelocity, ring_obstacle->velocity);

				slog("Configuring Ring Obstacle's data"); //J Log
				gfc_line_cpy(data->obstTypeString, "ring");
				sj_object_get_int(json, "TTL", &ttl);
				data->ttl = ttl;
				data->time = data->ttl;
				//if (data->ttl) slog("The projectile's TTL is: %i",data->ttl); //J Log

				//Determine entity's type
				data->obstType = OBT_None;
				//slog("Entity %s Configured to have type none",ring_obstacle->name);
				obst_type = sj_object_get_string(json, "type");
				if (gfc_strlcmp(obst_type, "ring") == 0) {
					slog("Ring obstacle found: %s. Assigning OBSTACLE Type RING", ring_obstacle->name);
					data->obstType = OBT_Ring;
					//Consider configuring  i.e. Declaring the  pathToPlayer list of coordinates here
					ring_obstacle->data = data; //(just in case)
					obstacle_configure_behavior_functions(ring_obstacle);
				}
				else { slog("DID NOT MATCH THE 'TYPE' KEY FOR THE [Spike] PROJECTILE"); }
				ring_obstacle->data = data; //(just in case)
				ring_sound = gfc_sound_load("audio/dink.wav", 0.5, 2);
			}
		}
		//slog("After initialization: Ring Obst has a position at:  x: %f, y: %f, z: %f", ring_obstacle->position.x, ring_obstacle->position.y, ring_obstacle->position.z); //Jlog
	}
	obst_type = NULL;
	ttl = 0;

	data = NULL;	//I'm reusing the same pointer,  but allocating new space
	json = NULL;

	//========= Tunnel =========
	json = sj_load("defs/obstacle_tunnel.def");
	if (!json) {
		slog("Tunnel Def File couldn't be loaded");
	}
	else {
		slog("\nTunnel Obstacle Configuring\n"); //JLog
		tunnel_obstacle = entity_new();
		if (!tunnel_obstacle) {
			slog("Tunnel obstacle could not be allocated in the entity list");
		}
		else {
			entity_configure(tunnel_obstacle, json);
			//slog("Tunnel Entity configured. Back in obstacle");

			tunnel_obstacle->data_free = obstacle_data_free;
			data = gfc_allocate_array(sizeof(ObstacleData), 1);
			if (!data) {
				slog("Tunnel Obstacle entity could not allocate any data");
			}
			else {
				gfc_vector3d_copy(data->originalScale, tunnel_obstacle->scale);
				gfc_vector3d_copy(data->originalVelocity, tunnel_obstacle->velocity);

				slog("Configuring Tunnel Obstacle's data"); //J Log
				sj_object_get_int(json, "TTL", &ttl);
				data->ttl = ttl;
				data->time = data->ttl;
				//if (data->ttl) slog("The obstacles's TTL is: %i",data->ttl); //J Log

				//Determine entity's type
				data->obstType = OBT_None;
				//slog("Entity %s Configured to have type none",tunnel_obstacle->name);
				obst_type = sj_object_get_string(json, "type");
				if (gfc_strlcmp(obst_type, "tunnel") == 0) {
					slog("Tunnel obstacle found: %s. Assigning OBSTACLE Type TUNNEL", tunnel_obstacle->name);
					data->obstType = OBT_Tunnel;
					//Consider configuring  i.e. Declaring the  pathToPlayer list of coordinates here
					tunnel_obstacle->data = data; //(just in case)
					obstacle_configure_behavior_functions(tunnel_obstacle);
				}
				else { slog("DID NOT MATCH THE 'TYPE' KEY FOR THE [Tunnel] OBSTACLE"); }
				tunnel_obstacle->data = data; //(just in case)
			}
		}
	}
	obst_type = NULL;
	ttl = 0;

	data = NULL;
	json = NULL;


	//========= Air Mine =========
	json = sj_load("defs/obstacle_air_mine.def");
	if (!json) {
		slog("Air Mine Def File couldn't be loaded");
	}
	else {
		slog("\nAir Mine Obstacle Configuring\n"); //JLog
		air_mine_obstacle = entity_new();
		if (!air_mine_obstacle) {
			//slog("Air Mine obstacle could not be allocated in the entity list");
		}
		else {
			entity_configure(air_mine_obstacle, json);
			//slog("Air Mine Entity configured. Back in obstacle");

			//scale my bounds
			if (air_mine_obstacle->scale.x > 1 || air_mine_obstacle->scale.y > 1 || air_mine_obstacle->scale.z > 1) {
				air_mine_obstacle->bounds.w = air_mine_obstacle->bounds.w * air_mine_obstacle->scale.x;
				air_mine_obstacle->bounds.x = air_mine_obstacle->bounds.w * 0.5 * -1;

				air_mine_obstacle->bounds.h = air_mine_obstacle->bounds.h * air_mine_obstacle->scale.y;
				air_mine_obstacle->bounds.y = air_mine_obstacle->bounds.h * 0.5 * -1;

				air_mine_obstacle->bounds.d = air_mine_obstacle->bounds.d * air_mine_obstacle->scale.z;
				air_mine_obstacle->bounds.z = air_mine_obstacle->bounds.d * 0.5 * -1;
				slog("My bounds new corner coords are: x:%f, y:%f, z:%f", gfc_vector3d_to_slog(air_mine_obstacle->bounds));
				slog("My bounds new corner coords are: w:%f, h:%f, d:%f", air_mine_obstacle->bounds.w, air_mine_obstacle->bounds.h, air_mine_obstacle->bounds.d);
			}

			air_mine_obstacle->data_free = obstacle_data_free;
			data = gfc_allocate_array(sizeof(ObstacleData), 1);
			if (!data) {
				slog("Air Mine Obstacle entity could not allocate any data");
			}
			else {
				gfc_vector3d_copy(data->originalScale, air_mine_obstacle->scale);
				gfc_vector3d_copy(data->originalVelocity, air_mine_obstacle->velocity);

				slog("Configuring Air Mine Obstacle's data"); //J Log
				gfc_line_cpy(data->obstTypeString, "air_mine");
				sj_object_get_int(json, "TTL", &ttl);
				data->ttl = ttl;
				data->time = data->ttl;
				//if (data->ttl) slog("The obstacles's TTL is: %i",data->ttl); //J Log

				//Determine entity's type
				data->obstType = OBT_None;
				//slog("Entity %s Configured to have type none",air_mine_obstacle->name);
				obst_type = sj_object_get_string(json, "type");
				if (gfc_strlcmp(obst_type, "air_mine") == 0) {
					slog("Air Mine obstacle found: %s. Assigning OBSTACLE Type AIR_MINE", air_mine_obstacle->name);
					data->obstType = OBT_Air_Mine;
					//Consider configuring  i.e. Declaring the  pathToPlayer list of coordinates here
					air_mine_obstacle->data = data; //(just in case)
					obstacle_configure_behavior_functions(air_mine_obstacle);
				}
				else { slog("DID NOT MATCH THE 'TYPE' KEY FOR THE [Air Mine] OBSTACLE"); }
				air_mine_obstacle->data = data; //(just in case)
			}
		}
	}
	obst_type = NULL;
	ttl = 0;

	data = NULL;
	json = NULL;

	//========= Pillar =========
	json = sj_load("defs/obstacle_pillar.def");
	if (!json) {
		slog("Pillar Def File couldn't be loaded");
	}
	else {
		slog("\nPillar Obstacle Configuring\n"); //JLog
		pillar_obstacle = entity_new();
		if (!pillar_obstacle) {
			slog("Pillar obstacle could not be allocated in the entity list");
		}
		else {
			entity_configure(pillar_obstacle, json);
			//slog("Pillar Entity configured. Back in obstacle");

			pillar_obstacle->data_free = obstacle_data_free;
			data = gfc_allocate_array(sizeof(ObstacleData), 1);
			if (!data) {
				slog("Pillar Obstacle entity could not allocate any data");
			}
			else {
				gfc_vector3d_copy(data->originalScale, pillar_obstacle->scale);
				gfc_vector3d_copy(data->originalVelocity, pillar_obstacle->velocity);

				slog("Configuring Pillar Obstacle's data"); //J Log
				gfc_line_cpy(data->obstTypeString, "pillar");
				sj_object_get_int(json, "TTL", &ttl);
				data->ttl = ttl;
				data->time = data->ttl;
				//if (data->ttl) slog("The obstacles's TTL is: %i",data->ttl); //J Log

				//Determine entity's type
				data->obstType = OBT_None;
				//slog("Entity %s Configured to have type none",pillar_obstacle->name);
				obst_type = sj_object_get_string(json, "type");
				if (gfc_strlcmp(obst_type, "pillar") == 0) {
					slog("Pillar obstacle found: %s. Assigning OBSTACLE Type PILLAR", pillar_obstacle->name);
					data->obstType = OBT_Pillar;
					//Consider configuring  i.e. Declaring the  pathToPlayer list of coordinates here
					pillar_obstacle->data = data; // needs to be set before configuring these functions
					obstacle_configure_behavior_functions(pillar_obstacle);
				}
				else { slog("DID NOT MATCH THE 'TYPE' KEY FOR THE [Pillar] OBSTACLE"); }
				pillar_obstacle->data = data; //(just in case)
			}
		}
	}
	obst_type = NULL;
	ttl = 0;

	data = NULL;
	json = NULL;

	//========= End Point =========
	json = sj_load("defs/obstacle_end_point.def");
	if (!json) {
		slog("End Point Def File couldn't be loaded");
	}
	else {
		slog("\nEnd Point Obstacle Configuring\n"); //JLog
		end_point_obstacle = entity_new();
		if (!end_point_obstacle) {
			slog("End Point obstacle could not be allocated in the entity list");
		}
		else {
			entity_configure(end_point_obstacle, json);
			slog("End Point Entity configured. Back in obstacle");

			end_point_obstacle->data_free = obstacle_data_free;
			data = gfc_allocate_array(sizeof(ObstacleData), 1);
			if (!data) {
				slog("End Point Obstacle entity could not allocate any data");
			}
			else {
				gfc_vector3d_copy(data->originalScale, end_point_obstacle->scale);
				gfc_vector3d_copy(data->originalVelocity, end_point_obstacle->velocity);

				slog("Configuring End Point Obstacle's data"); //J Log
				sj_object_get_int(json, "TTL", &ttl);
				data->ttl = ttl;
				data->time = data->ttl;
				//if (data->ttl) slog("The obstacles's TTL is: %i",data->ttl); //J Log

				//Determine entity's type
				data->obstType = OBT_None;
				//slog("Entity %s Configured to have type none", end_point_obstacle->name);
				obst_type = sj_object_get_string(json, "type");
				if (gfc_strlcmp(obst_type, "end_point") == 0) {
					slog("End Point obstacle found: %s. Assigning OBSTACLE Type ENDPOINT", end_point_obstacle->name);
					data->obstType = OBT_EndPoint;
					//Consider configuring  i.e. Declaring the  pathToPlayer list of coordinates here
					end_point_obstacle->data = data; //(just in case)
					obstacle_configure_behavior_functions(end_point_obstacle);
				}
				else { slog("DID NOT MATCH THE 'TYPE' KEY FOR THE [End Point] OBSTACLE"); }
				end_point_obstacle->data = data; //(just in case)
			}
		}
	}
	obst_type = NULL;
	ttl = 0;

	data = NULL;
	json = NULL;
	_obstInitialized = 1;
	atexit(obstacles_clean);
}


/**
 * @brief: Free the obstacle copy (NOT the singleton references that hold the config data)
 * @param: self - pointer to the you want to copy.
 * @note: The type of the obstacle is handled internally (within this function)
*/
void obstacle_copy_free(Entity* self) {
	// ONLY pass the inumerable copies of obstacles into this function.  The Global 3 will be deleted elsewhere
	if (!self) return;
	//slog("Freeing obstacle copy"); //Jlog
	//if (self->name) slog("Obstacle, '%s', is about to be freed", self->name); //Jlog
	if (self->data_free) self->data_free(self);  //IF I have a free function (for my internal data).

	/*

	I am NOT freeing the mesh, nor the texture

	*/

	//free the ent itself
	memset(self, 0, sizeof(Entity)); // really, THIS should set the inuse fla to 0.. but we'll see
	self = NULL;
	//slog("Obstacle copy was freed"); //Jlog
}


void obstacle_copy(Entity* self, Entity* obstcToCopy) {
	if (!self) {
		slog("Entity pointer not provided. Cannot copy obstacle.");
		return;
	}
	if (obstcToCopy->name) {
		gfc_line_cpy(self->name, obstcToCopy->name);  //Copy A into B  and make sure it's not longer than the length of a Line.
	}
	else {
		slog("FUCK me we don't have a name >:(");
	}
	self->health = obstcToCopy->health;
	self->mesh = obstcToCopy->mesh; // This mesh should NOT be freed.  We're just referencing it to use it to render THIS distinct, individual Entity
	if (!self->mesh) { slog("Mesh could not be copied for obstacle '%s'", self->name); return; }

	self->center = obstcToCopy->center;
	self->bounds = obstcToCopy->bounds;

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

	self->texture = obstcToCopy->texture;
	if (!self->texture) { slog("Texture did not load for obstacle %s", self->name); }

	self->color = obstcToCopy->color;

	self->mask = obstcToCopy->mask;


	self->health = obstcToCopy->health;
	self->damage = obstcToCopy->damage;

	self->position = obstcToCopy->position;
	self->rotation = obstcToCopy->rotation;
	self->scale = obstcToCopy->scale;

	// I don't feel like making ANY obstacle move :// but. we'll see
	self->maxSpeed = obstcToCopy->maxSpeed;
	self->minSpeed = obstcToCopy->minSpeed;
	self->maxDownwardAccel = obstcToCopy->maxDownwardAccel;
	self->accelerationFactor = obstcToCopy->accelerationFactor;
	self->acceleration = obstcToCopy->acceleration;
	//slog("Entity with name '%s', has acceleration: %f", self->name, self->acceleration); //Jlog

	//self->velocity = obstcToCopy->velocity;

	//self->acceleration_vector = obstcToCopy->acceleration_vector;
	//gfc_vector3d_normalize(&self->acceleration_vector);
	//slog("Entity with name '%s', has acceleration vector: x: %f, y: %f, z: %f", self->name, vec.x, vec.y, vec.z); //Jlog

	self->drawShadow = 0;
	self->drawBounds = 0;

	self->think = obstcToCopy->think;
	self->update = obstcToCopy->update;
	self->collide_callback = obstcToCopy->collide_callback;

	// ==================================================================
	ObstacleData* data;
	ObstacleData* originalData;
	data = self->data;
	originalData = obstcToCopy->data;
	if (!data) return;
	gfc_vector3d_copy(data->originalScale, self->scale);
	gfc_vector3d_copy(data->originalVelocity, self->velocity);


	data->ttl = originalData->ttl;
	data->time = data->ttl;
	//data->accel_seconds = self->accelerationFactor;
	//if (data->ttl) slog("The projectile's TTL is: %i",data->ttl); //J Log

	//slog("Entity %s Configured to have type none",self->name);
	self->data = data; //(just in case)
	slog("Obstacle with name %s fully copied", self->name);
}

/**
 * @brief: Create a new object which will be configured by copying
 * @param: obstacle - the flag corresponding to the ObstacleType flag: 1 = Ring; 2 = Air_Mine; 4 = Pillar;  8 = EndPoint;
 * @return: a pointer to the obstacle that was just configured.
 *
*/
Entity* obstacle_new_entity(int obstacle) {
	Entity* self;
	ObstacleData* data;
	self = entity_new();  //create the new entity [spot in our total Entity List]. Where-in its _inuse flag will be set.
	//now, we have an empty section of memory to work with, to fill in all the data members of our Entity class
	if (!self) {
		slog("Failed to spawn a new obstacle entity'");
		return NULL;
	}
	//slog("Made it into obstacle_new_entity().  Entity_new() has been called"); //JLog

	self->data_free = obstacle_data_free;
	data = gfc_allocate_array(sizeof(ObstacleData), 1);
	if (!data) {
		slog("Object entity could not allocate any data");
	}
	//now initialize all the data I need to.
	//data->playerRef = player_get_the();
	data->_targetHit = 0; //Instead of risking things breaking by turning _inuse on and off,  I'm just gonna use this flag to enable or disable the think functions

	self->data = data;   //"data" is the type-associated version.
	self->team = ETT_obstacles;

	if (obstacle) {
		//The player will fire projectiles (spikes)
		if (obstacle & OBT_Ring) {
			slog("Copying Ring obstacle");
			//("Ring Obst has a position at:  x: %f, y: %f, z: %f", ring_obstacle->position.x, ring_obstacle->position.y, ring_obstacle->position.z);
			obstacle_copy(self, ring_obstacle);
			data->obstType = OBT_Ring;
		}
		else if (obstacle & OBT_Tunnel) {
			slog("Copying Tunnel obstacle");
			obstacle_copy(self, tunnel_obstacle);
			data->obstType = OBT_Tunnel;
		}
		else if (obstacle & OBT_Air_Mine) {
			slog("Copying Air Mine obstacle");
			obstacle_copy(self, air_mine_obstacle);
			data->obstType = OBT_Air_Mine;
		}
		else if (obstacle & OBT_Pillar) {
			slog("Copying Pillar obstacle");
			obstacle_copy(self, pillar_obstacle);
			data->obstType = OBT_Pillar;
		}
		else if (obstacle & OBT_EndPoint) {
			slog("Copying End Point obstacle");
			obstacle_copy(self, end_point_obstacle);
			data->obstType = OBT_EndPoint;
		}
	}
	else {
		slog("\N WE ARE ABSOLUTELY FUCKED");
	}
	
	//Space & Bodies:  (COLLISION)
	//space_add_body(get_the_space(), self->body);

	//which means I need to assign the callback function
	//body_set_collision(self->body, body_collide_func * collide);

	return self;
}

// For use in the spawn function.    I'm going to convert the parameters given to me by the spawn function, into the way I need to use it in this file
Entity* obstacle_spawn(GFC_Vector4D position, const char* filename) {
	int obstType = OBT_None;
	//if Ring object, copy ring
	if (gfc_strlcmp(filename, "defs/obstacle_ring.def") == 0) {
		obstType = OBT_Ring;
	}

	else if (gfc_strlcmp(filename, "defs/obstacle_tunnel.def") == 0) {
		obstType = OBT_Tunnel;
	}

	else if (gfc_strlcmp(filename, "defs/obstacle_air_mine.def") == 0) {
		obstType = OBT_Air_Mine;
	}

	else if (gfc_strlcmp(filename, "defs/obstacle_pillar.def") == 0) {
		obstType = OBT_Pillar;
	}

	else if (gfc_strlcmp(filename, "defs/obstacle_end_point.def") == 0) {
		obstType = OBT_EndPoint;
	}

	Entity* obst = { 0 };

	obst = obstacle_new_entity(obstType);

	//position override from the parameters:
	if (position.w > 0) { //if position's w value is 0, don't override, just use the default one from the def file
		//slog("Position override for Obstacle %s.  Should be at position: x:%f, y:%f, z:%f", obst->name, gfc_vector3d_to_slog(position));
		gfc_vector3d_copy(obst->position, gfc_vector4dxyz(position));
	}
	return obst;
}

ObstacleType obstacle_get_type(Entity* obstacle) {
	if (!obstacle || !obstacle->data) return 0;
	ObstacleData* data;
	data = obstacle->data;
	if (!data) return 0;
	return data->obstType;
}

void obstacle_get_type_string(Entity* obstacle, GFC_TextLine* str) {
	if (!obstacle || !obstacle->data) return 0;
	ObstacleData* data;
	data = obstacle->data;
	if (!data) return 0;
	return data->obstTypeString;
}

/*  EOF  */