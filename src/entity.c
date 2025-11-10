#include "simple_logger.h"

#include "gfc_config.h"

#include "entity.h"
#include "world.h"

extern int __DEBUG;

typedef struct {
	Entity* entity_list;
	Uint32 entity_max;

}EntitySystem;

static EntitySystem entity_system = { 0 };
static World* theWorld;

static int damageCooldown = 100;

// Forward declaration of clean-up related functions
void entity_system_close();
void entity_think(Entity* ent);
void entity_configure(Entity* self, SJson* json);

void entity_stay_in_world_bounds(Entity* ent);

Entity* entity_new() {
	int i;

	if (entity_system.entity_list) {
		for (i = 0; i < entity_system.entity_max; i++) {
			if ( !entity_system.entity_list[i]._inuse ) {
				//Set all the defaults   (We will generate the Matrix on a per-usage basis)
				entity_system.entity_list[i]._inuse = 1;
				// NEED some color
				entity_system.entity_list[i].color = GFC_COLOR_WHITE;  //otherwise it's transparent I think
				entity_system.entity_list[i].scale = gfc_vector3d(1, 1, 1); //scale MUST be 1 obvi, 'cause.. 0 scale doesn't show

				//Newly added Week 6 - Oct 9
				entity_system.entity_list[i].doGenericThink = 0; //The Think I added myself
				entity_system.entity_list[i].doGenericUpdate = 0;
				//Draw function that is not yet implemented as of Week 8 -- Oct 23, but.. might as well assign it now
				entity_system.entity_list[i].draw = entity_draw;
				entity_system.entity_list[i].drawBounds = 0;

				return &entity_system.entity_list[i];
			}
		}
	}
	return NULL;
}


void entity_free(Entity* ent) {
	if (!ent) return;

	//PLEASE be sure to comment out these slog statements once I start making a bunch of projectiles,, LOL
	if (ent->name) slog("Entity with name: '%s' is about to be freed", ent->name); 
	if (ent->data_free) ent->data_free(ent);  //IF I have a free function (for my internal data).

	//Free the MESH
	if (ent->mesh) {
		gf3d_mesh_free(ent->mesh);
	}
	//Free the Texture
	if (ent->texture) {
		gf3d_texture_free(ent->texture);
	}

	//free the ent itself
	memset(ent, 0, sizeof(Entity));
	slog("Entity freed");
}

void entity_system_close() {
	slog("Cleaning up the entity system");
	int i;
	//free all entities
	if (entity_system.entity_list) {
		for (i = 0; i < entity_system.entity_max; i++) {
			if ( entity_system.entity_list[i]._inuse ) {
				entity_free( &entity_system.entity_list[i] );
			}
		}
	}
	slog("Freed all entities");

	//free the entity list we allocated
	if (entity_system.entity_list)
	{
		free(entity_system.entity_list);
	}

	memset(&entity_system, 0, sizeof(EntitySystem));
	//if (__DEBUG) slog("entity system closed");

	slog("Entity system closed");
}

void entity_system_init(Uint32 max_ents) {
	if (!max_ents) {
		slog("Cannot initialize an entity system with zero entities");
	}

	entity_system.entity_list = gfc_allocate_array(sizeof(Entity), max_ents);

	if (!entity_system.entity_list) {
		slog("Failed to allocate %i entities for the system", max_ents);
		return;
	}
	entity_system.entity_max = max_ents;
	atexit(entity_system_close);

}

// ----------------------
//		CONFIGURATION

void entity_set_collision_mask(Entity* self, const char* collFilterMask) {
	if (gfc_strlcmp(collFilterMask, "Player") == 0) {
		//slog("Entity with name: %s, has mask Player", self->name);
		self->mask |= CFM_Player;
		//Consider configuring  i.e. Declaring the  pathToPlayer list of coordinates here

	}
	if (gfc_strlcmp(collFilterMask, "World") == 0) {
		//slog("Entity with name: %s, has mask World", self->name);
		self->mask |= CFM_World;

	}
	if (gfc_strlcmp(collFilterMask, "Monster") == 0) {
		//slog("Entity with name: %s, has mask Monster", self->name);
		self->mask |= CFM_Monster;
	}
	if (gfc_strlcmp(collFilterMask, "Projectile") == 0) {
		//slog("Entity with name: %s, has mask Projectile", self->name);
		self->mask |= CFM_Projectile;
	}

}

void entity_configure(Entity* self, SJson* json) {
	if ((!self) || (!json)) return;
	GFC_Vector3D vec = { 0 };
	int health;
	SJson* config = {0};
	const char* collFilterMask = {0};

	//Let's get started .
	const char* ent_name = sj_object_get_string(json, "name");
	if (ent_name) {
		gfc_line_cpy(self->name, ent_name);  //Copy A into B  and make sure it's not longer than the length of a Line.
		//slog("Name copied: %s",ent_name);
	}

	sj_object_get_int(json, "health", &health);
	self->health = health;
	/*if (self->team & ETT_monsters && self->health <= 0) {
		slog("We have a monster with no health.. that's a nono.");
	}*/

	const char* filename = NULL;
	filename = sj_object_get_string(json, "mesh");
	if (filename) { //if it has a mesh
		self->mesh = gf3d_mesh_load_obj(filename);
		if (!self->mesh) { slog("Mesh did not load for Entity %s from obj file: %s", self->name, filename); }
	
		// Learn Blender more before you attempt to set the center... Which.. isn't even defined in the Header file yet - precisely because I don't know how to handle it
		//self->center = gfc_vector2d(sp_sz.x * 0.5, sp_sz.y * 0.5);
		// oh .  Well, that's why I made the "origin" key, buttt still. double check
		sj_object_get_vector3d(json, "origin", &vec);
		self->drawOffset = vec;		//Where the origin is like..   .. :|  honestly, I'm not sure yet. Because I haven't worked with Blender much at all.
		if (__DEBUG) slog("Origin:\t x: %f, y: %f, z: %f", vec.x, vec.y, vec.z);

		//By god, there's a gfc_box_from_config function.
		config = sj_object_get_value(json, "boundingBox");  //to ensure that the Json file I'm parsing IS the world object,, as I titled it in the terrain.def file
		if (!config) {
			slog("Failed to find 'box' object in the given def file. Entity %s will have no bounds", self->name);
		}
		//  DO NOT !! Free 'config'.  Freeing this causes the overall json to be un-freeable, because a portion of the json is gone once you free `config`.

		self->bounds = gfc_box_from_config(config);
		if (__DEBUG) slog("The Entity `%s`'s bounds have x: %f, y: %f, z: %f, and width: %f, height: %f, depth: %f", self->name, self->bounds.x, self->bounds.y, self->bounds.z, self->bounds.w, self->bounds.h, self->bounds.d);
		self->body = body_new();
		// holy fuck. Body
		body_set_volume(self->body, &self->bounds);
		slog("Entity with name '%s' HAS SET ITS BODY!\nx: %f"/*, y: % f, z : % f, w : % f, h : % f, d : % f"*/, self->name, self->body->volume->s.b.x);


	}
	filename = NULL; //reset it highkey. Just in case
	filename = sj_object_get_string(json, "texture");
	if (filename) { //if it has a texture
		self->texture = gf3d_texture_load(filename);
		if (!self->texture) { slog("Texture did not load for Entity %s from png file: %s", self->name, filename); }
	
		self->color = sj_object_get_color(json, "color");
		if (__DEBUG) slog("Entity '%s' configured with Red: %f", self->name, self->color.r);

	}

	//  !!! I am keeping this line here (copied from my 2D code) because it could be a good idea..
	// Since eventually we're going to want to work with MODELS..
//self->sprite = gf2d_sprite_load_all(filename, (Uint32)sp_sz.x, (Uint32)sp_sz.y, framesPerLine,0);
	// Then, perhaps I would like to load the Model here, after getting the Mesh and Texture data..?


	/*GFC_Vector3D boundStart; //Save the 3D vector that represents the Box's  x,y,z.
	GFC_Vector3D boundLWH; //Save the 3D vector that represents the Box's  x,y,z.
	sj_object_get_vector4d(json, "boundBoxCorner", &boundStart);
	sj_object_get_vector4d(json, "boundBoxCorner", &boundStart);*/
	
	//I have to make the key 'mask'  an ARRAY in my def file :/  so I can iterate through more than 1 mask.. IF I go through with using masks
		// :(( Just get ent-on-ent collision working first
	collFilterMask = sj_object_get_string(json, "mask");
	entity_set_collision_mask(self, collFilterMask);
	
	sj_object_get_vector3d(json, "spawn_position", &vec);
	self->position = vec;
	if (__DEBUG) slog("Position:\t x: %f, y: %f, z: %f", vec.x, vec.y, vec.z);

	sj_object_get_vector3d(json, "spawn_rotation", &vec);
	self->rotation = gfc_vector3d(vec.x*GFC_DEGTORAD, vec.y * GFC_DEGTORAD, vec.z * GFC_DEGTORAD);
	if (__DEBUG) slog("Spawn rotation:\t x: %f, y: %f, z: %f", self->rotation.x, self->rotation.y, self->rotation.z);

	sj_object_get_vector3d(json, "spawn_scale", &vec);
	self->scale = vec;
	if (__DEBUG) slog("Spawn Scale:\t x: %f, y: %f, z: %f", vec.x, vec.y, vec.z);

	sj_object_get_float(json, "max_speed", &self->maxSpeed);
	sj_object_get_float(json, "min_speed", &self->minSpeed);
	sj_object_get_float(json, "max_downward_acceleration", &self->maxDownwardAccel);
	sj_object_get_float(json, "acceleration factor", &self->accelerationFactor);
	sj_object_get_float(json, "acceleration", &self->acceleration);
	
	sj_object_get_vector3d(json, "velocity", &vec);
	self->velocity = vec;
	gfc_vector3d_normalize(&self->velocity);

	sj_object_get_vector3d(json, "acceleration_vector", &vec);
	self->velocity = vec;
	gfc_vector3d_normalize(&self->acceleration_vector);

	/*
	GFC_Vector2D accel = { 0 };
	sj_object_get_vector2d(json, "acceleration", &accel);
	if (accel.y != 0) {
		//gfc_vector2d_copy(self->acceleration, (*accel));
		self->acceleration = accel;
		//slog("Acceleration in the y direction for this entity: %s is: %f",self->name, accel.y);
		//gfc_vector2d_normalize(&self->acceleration);
	}*/
	/*float accel;  //highkey dk why this was here. probably an artifact of old thinking
	sj_object_get_float(json, "acceleration", &accel);
	if (accel) {
		self->acceleration.y = accel;
		slog("Acceleration in the y direction for this entity: %s is: %f", self->name, self->acceleration.y);
	}*/

	/*
	int health;
	sj_object_get_int(json, "health", &health);
	self->health = health;
	if (self->team & ETT_monsters && self->health <= 0) {
		slog("We have a monster with no health.. that's a nono.");
	}
	self->firstCombat = 0;
	*/
	self->drawShadow = 0;
	self->drawBounds = 0;
	//GenericUpdate is set to 0 upon entity creation.
}


void entity_configure_from_file(Entity* self, const char* filename) {
	SJson* json;
	if (!self) return;
	json = sj_load(filename);
	if (!json) return;
	entity_configure(self, json);
	// ... :|  why is sj_free breaking my code
	sj_free(json);
}


// I... copied this from my 2D file by accident, and so I think it's very much.. NOT all here.
//This might highkey be useful, depending on how I implement collision.  If I implement ALL collisions to prevent clipping, a.k.a I can stand on my enemies. This might come in handy for my skeleton
/*
int entity_layer_check(Entity* self, EntityCollisionLayers layer) {
	if (!self) return;

	return self->layer & layer; //will return True  IF and only IF the layer is true
}

void entity_set_collision_layer(Entity* self, EntityCollisionLayers layer) {
	if (!self) return;

	self->layer |= layer; //turn the Layer on.
}

void entity_remove_collision_layer(Entity* self, EntityCollisionLayers layer) {
	if (!self) return;

	self->layer &= ~layer; //turn the Layer['s SPECIFIC BIT] off.
*/



void entity_system_set_world() {
	theWorld = get_world();
}

// -------------------

//You only shadow cast from ONE light, given a region.
/*void entity_draw_shadow(Entity* ent) {
	GFC_Vector3D drawPosition;
	GFC_Matrix4 modelMat = { 0 };
	
	if ((!ent) || (!ent->drawShadow)) return;

	gfc_vector3d_copy(drawPosition, ent->position); // squishing down to damn near zero,  but not zero exactly
	drawPosition.z += 0.1;  //Just pull the shadow up a fragment.

	gfc_matrix4_from_vectors(
		modelMat,//drawPosition is going to be slightly different.
		drawPosition,
		ent->rotation,
		gfc_vector3d(ent->scale.x, ent->scale.x, 0.01) //scale is taking the agumon and SQUISHING him flat
	); //same as below

	gf3d_Mesh_draw( //same as before BUT


		gfc_color(0, 0, 0, 180), // color will be all black,  and somewhat transparent
		//texture doesn't mayyer. it's 
		gfc_vector3d(0,0,0),
	gfc_color( 0, 0,0 0 ) //light color doesn't matter
	); 

}
*/


// ============ THINK & UPDATE (Collision included) ==============

int entity_basic_world_bounds_check(Entity* ent) {
	if (!ent || !ent->_inuse) return;
	//GFC_Vector3D negate;
	//GFC_Vector3D normal;  //I was thinking about doing something with the normals but.. meh
	World* world = get_world();
	if (!world) return;

	if ((ent->position.x > -world->worldBounds.x || ent->position.x < world->worldBounds.x) || (ent->position.y > -world->worldBounds.y || ent->position.y < -world->worldBounds.y) || (ent->position.z > -world->worldBounds.z || ent->position.z < world->worldBounds.z)) {
		return 1;
	}
	else {
		return 0;
	}
}

void entity_stay_in_world_bounds(Entity* ent) {
	if (!ent || !ent->_inuse) return;
	World* world = get_world();
	if (!world) return;

	if (ent->position.x > -world->worldBounds.x) {
		ent->position.x = -world->worldBounds.x + ent->bounds.x;
		slog("STOP RIGHT THERE CRIMINAL SCUM");
	}
	if (ent->position.x < world->worldBounds.x) {
		ent->position.x = world->worldBounds.x - ent->bounds.x;
		slog("STOP RIGHT THERE CRIMINAL SCUM!");
	}
	if (ent->position.y > -world->worldBounds.y) {
		ent->position.y = -world->worldBounds.y + ent->bounds.y;
	}
	if (ent->position.y < world->worldBounds.y) {
		ent->position.y = world->worldBounds.y - ent->bounds.y;
	}
	if (ent->position.z > -world->worldBounds.z) {
		ent->position.y = -world->worldBounds.z + ent->bounds.z;
	}
	if (ent->position.z < world->worldBounds.z) {
		ent->position.y = world->worldBounds.z - ent->bounds.z;
	}
	
}

void entity_think(Entity* ent) {
	if (!ent) return;

	// Wait.  Should this be an update thi-  yes. yes it should
	/*if (ent->doGenericThink) {
		if(entity_basic_world_bounds_check(ent)) gfc_vector3d_negate(ent->velocity, ent->velocity);
	}*/

	if (ent->think) ent->think(ent); //CALL it's specific think function
}

void entity_system_think_all() {
	
	int i;
	if (entity_system.entity_list) {
		
		for (i = 0; i < entity_system.entity_max; i++) {
			
			//Negate this so that we can exit out of the loop as fast as possible
			if (!entity_system.entity_list[i]._inuse) continue; 

			entity_think(&entity_system.entity_list[i]);
			
		}
	}
}

GFC_Vector3D entity_get_floor_position() {
	World* world = get_world();
	
	return (gfc_vector3d(0,0,0.05));
}

//WORLD COLLLISION:
	//which means entity now needs to know what World is.
Uint8 entity_world_floor_collision(Entity* ent, World* world, GFC_Vector3D* contactPoint)
{
	GFC_Vector3D up, down;  //Yup, 
	up = gfc_vector3d(ent->position.x, ent->position.y, -ent->bounds.z);

	//up = gfc_vector3d( ent->bounds.x );
	gfc_vector3d_add(down, ent->position, gfc_vector3d(0,0, -5));
	//  :|  on my life this shit is NOT tracking the world .  it's bc it's using the BLENDER Model's translation:  @z = 0.05
	if (world_edge_test(world, up, down, contactPoint)) {
		//So, the world edge test always returns a z coordinate of 0.05  'cause that's just how my World was built.  Now I need to DO something with it :D

		ent->position.z = contactPoint->z - ent->bounds.z; //I will just set the entity's position in this very function.
		return 1;
	}
	return 0;
}

// -----------  UPDATING  ---------------------

void entity_update(Entity* ent) {
	if (!ent) return;
	if (!ent->update) return;
	GFC_Vector3D floorPos;
	GFC_Vector3D normal = {0};
	GFC_Vector3D negatedPos;

	ent->update(ent); //CALL it's specific think function

	//all the generic update
	if (ent->doGenericUpdate) {
		//if (entity_basic_world_bounds_check(ent)) {
		//	gfc_vector3d_negate(/*negatedPos*/ent->position, ent->position); //yeah this works well enough :D  Common Deliverable? achieved!!
		//	gfc_vector3d_negate(ent->velocity, ent->velocity);
		//}
		entity_stay_in_world_bounds(ent);
		//Test to see if my next position would work
		//gfc_vector3d_add(nextStep, ent->position, ent->velocity);
		if (entity_world_floor_collision(ent, get_world(), &floorPos)) {
			//slog("Colliding. Setting my z position"); //JLog
			//gfc_vector3d_copy(normal, ent->position);
			//gfc_vector3d_normalize(&normal);
			//gfc_vector3d_get_directions(normal);
			//now that I have the normal of the vector..  I have the x, y, and z components of the vector w/ magnitude 1 going in that same direction
			//slog("The normal is:  x: %f, y: %f, z: %f", normal.x, normal.y, normal.z);

			
			//ent->position.z = floorPos.z - ent->bounds.z;
			//HUZZAH !!!  I HAVE ACHIEVED FLOOR POSITION

		}
		//gfc_vector3d_add(ent->position, ent->position, ent->velocity);
	}
}

void entity_system_update_all() {
	int i;
	if (entity_system.entity_list) {
		for (i = 0; i < entity_system.entity_max; i++) {
			if (entity_system.entity_list[i]._inuse) {
				entity_update(&entity_system.entity_list[i]);   // lowkey cannot remember if this is how it should be written
			}
		}
	}
}



// ===== DRAWING =======

// Remember.  Passing an array data point around is ESSENTIALLY a pointer.  and since matrices are just 2d arrays,,,!!
void entity_draw(Entity* ent, GFC_Vector3D lightPos, GFC_Color lightColor) {
	GFC_Matrix4 modelMat;
	//GFC_Vector3D startingCorner;
	//GFC_Vector3D endOfEdge;
	//GFC_Edge3D xEdge;
	if (!ent) return;

	gfc_matrix4_from_vectors(
		modelMat,
		ent->position,
		ent->rotation,
		ent->scale
	);
	gf3d_mesh_draw(
		ent->mesh,
		modelMat,
		ent->color,
		ent->texture,
		lightPos,
		lightColor); //The light position and light color will need to be provided in the draw_ALL call


	//MANNN FUCK IT BRO!! I don't even want to get into DRAWING a line :|
	/*if (ent->drawBounds) {
		startingCorner = gfc_vector3d(ent->bounds.x, ent->bounds.y, ent->bounds.z);
		endOfEdge = gfc_vector3d(ent->bounds.x + ent->bounds.h, ent->bounds.y, ent->bounds.z);
		xEdge = gfc_edge3d_from_vectors(startingCorner, endOfEdge);
	}*/


}

/**
 * @brief: Draw all the entities in the system  (J note:  I want to have a _toBeDrawn flag, I think.. perhaps that would be nice?)
*/
void entity_system_draw_all(GFC_Vector3D lightPos, GFC_Color lightColor) {
	int i;
	if (entity_system.entity_list) {
		for (i = 0; i < entity_system.entity_max; i++) {
			if (entity_system.entity_list[i]._inuse) {
				entity_draw(&entity_system.entity_list[i], lightPos, lightColor);
			}
		}
	}
}



/* e o f*/
