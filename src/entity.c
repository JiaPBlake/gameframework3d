#include "simple_logger.h"

#include "gfc_config.h"

#include "entity.h"
//#include "world.h"
#include "player.h" // this SHOULD be fine... :grimmace:

extern int __DEBUG;

typedef struct {
	Entity* entity_list;
	Uint32 entity_max;

}EntitySystem;

static EntitySystem entity_system = { 0 };
static World* theWorld;

static int damageCooldown = 100;
UI_Element* radar = { 0 };
static float radar_range = 0;

// Forward declaration of clean-up related functions
void entity_system_close();
void entity_think(Entity* ent);
void entity_configure(Entity* self, SJson* json);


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
	slog("Entity '%s's position: x:%f, y:%f, z:%f", ent->name, ent->position.x, ent->position.y, ent->position.z);
	//PLEASE be sure to comment out these slog statements once I start making a bunch of projectiles,, LOL
	if (ent->name) slog("Entity with name: '%s' is about to be freed", ent->name); 
	if (ent->data_free) ent->data_free(ent);  //IF I have a free function (for my internal data).
	//Free the MESH
	if (ent->mesh) {
		//if (gfc_line_cmp(ent->name, "player") == 0) slog("Pointer address of mesh with filename: '%s' is: %p",ent->mesh->filename, ent->mesh);
		gf3d_mesh_free(ent->mesh);
	}
	else {
		slog("Entity %s DID NOT HAVE a mesh to free", ent->name);
	}
	//Free the Texture
	if (ent->texture) {
		gf3d_texture_free(ent->texture);
	}

	//free the ent itself
	memset(ent, 0, sizeof(Entity));
	slog("Entity freed");
}

void entity_free_all_in_world(World* world) {
	if (!world) return;
	
	int i, c;
	Entity* ent = { 0 };
	if (world->entity_list) {
		c = gfc_list_count(world->entity_list);
		for (i = 0; i < c; i++) {
			ent = gfc_list_get_nth(world->entity_list, i);
			if (ent->_inuse) {
				entity_free(ent);
			}
		}
	}

	if (world->obstacle_list) {
		c = gfc_list_count(world->obstacle_list);
		for (i = 0; i < c; i++) {
			ent = gfc_list_get_nth(world->obstacle_list, i);
			if (!ent->_inuse) continue;
			if (ent->_inuse) {
				entity_free(ent);
			}
		}
	}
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

	radar = NULL; // just in case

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

	//entity_system_set_world();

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

	sj_object_get_int(json, "damage", &self->damage);

	const char* filename = NULL;
	//slog("Trying to grab mesh for entity: %s",self->name);
	filename = sj_object_get_string(json, "mesh");
	if (filename) { //if it has a mesh
		//slog("Mesh filename is: %s", filename);
		self->mesh = gf3d_mesh_load_obj(filename);
		if (!self->mesh) { slog("Mesh did not load for Entity %s from obj file: %s", self->name, filename); }
	
		// Learn Blender more before you attempt to set the center... Which.. isn't even defined in the Header file yet - precisely because I don't know how to handle it
		//self->center = gfc_vector2d(sp_sz.x * 0.5, sp_sz.y * 0.5);
		// oh .  Well, that's why I made the "origin" key, buttt still. double check
		sj_object_get_vector3d(json, "origin", &vec);
		self->center = vec;		//Where the origin is like..   .. :|  honestly, I'm not sure yet. Because I haven't worked with Blender much at all.
		if (__DEBUG) slog("Origin:\t x: %f, y: %f, z: %f", vec.x, vec.y, vec.z);

		sj_object_get_float(json, "groundCollisionTolerance", &self->groundToleranceValue);

		//By god, there's a gfc_box_from_config function.
		config = sj_object_get_value(json, "boundingBox");  //to ensure that the Json file I'm parsing IS the world object,, as I titled it in the terrain.def file
		if (!config) {
			slog("Failed to find 'box' object in the given def file. Entity %s will have no bounds", self->name);
		}
		//  DO NOT !! Free 'config'.  Freeing this causes the overall json to be un-freeable, because a portion of the json is gone once you free `config`.

		self->bounds = gfc_box_from_config(config);
		//slog("The Entity `%s`'s bounds have x: %f, y: %f, z: %f, and width: %f, height: %f, depth: %f", self->name, self->bounds.x, self->bounds.y, self->bounds.z, self->bounds.w, self->bounds.h, self->bounds.d);
		//Jlog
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
	//slog("Entity with name '%s', has acceleration: %f", self->name, self->acceleration); //Jlog
	
	sj_object_get_vector3d(json, "velocity", &vec);
	self->velocity = vec;
	gfc_vector3d_normalize(&self->velocity);

	sj_object_get_vector3d(json, "acceleration_vector", &vec);
	self->acceleration_vector = vec;
	gfc_vector3d_normalize(&self->acceleration_vector);
	//slog("Entity with name '%s', has acceleration vector: x: %f, y: %f, z: %f", self->name, vec.x, vec.y, vec.z); //Jlog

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
	// ... :|  why is sj_free breaking my code -- Because I tried to free the BOUNDS sub-json object!!  And that remoeved data from this original json, which screwed up the free()ing process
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



World* entity_system_set_world() {
	theWorld = get_world();
	if (theWorld->name) {
		slog("Entity system has set to world to World '%s'", theWorld->name);
	}
	else {
		slog("Entity system could not set the world");
	}
	return theWorld;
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

	//really I could AND SHOULD just do this through overlapping boxes teehee wait-  :| no. nvm, because even if they do overlap, I could teeter off the edge of my world for a while

	if ((ent->position.x - ent->bounds.x )> -world->worldBounds.x) {
		ent->position.x = -world->worldBounds.x + ent->bounds.x;
		slog("STOP RIGHT THERE CRIMINAL SCUM");
	}
	if ((ent->position.x + ent->bounds.x ) < world->worldBounds.x) {
		ent->position.x = world->worldBounds.x - ent->bounds.x;
		slog("STOP RIGHT THERE CRIMINAL SCUM!");
	}
	if ((ent->position.y - ent->bounds.y) > -world->worldBounds.y) {
		ent->position.y = -world->worldBounds.y + ent->bounds.y;
	}
	if ((ent->position.y + ent->bounds.y) < world->worldBounds.y) {
		ent->position.y = world->worldBounds.y - ent->bounds.y;
	}
	if ((ent->position.z - ent->bounds.z) > (world->worldBounds.d + world->worldBounds.z)) {
		ent->position.z = (world->worldBounds.d + world->worldBounds.z) + ent->bounds.z;
	}
	if ((ent->position.z + ent->bounds.z) < world->worldBounds.z) {
		ent->position.z = world->worldBounds.z - ent->bounds.z;
	}
	if(ent->position.z > 300) slog("MUCH too high...");
	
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
	GFC_Vector3D up, down = {0};
	float pointUnderMe = 0;
	//GFC_Vector3D delta = {0};
	GFC_Vector3D contact;
	up = gfc_vector3d(ent->position.x, ent->position.y, (ent->position.z + ent->bounds.d + ent->bounds.z));
	if (contactPoint != NULL) {
		contact = *contactPoint;
	}
	pointUnderMe = ent->bounds.z - ent->groundToleranceValue;
	gfc_vector3d_add(down, ent->position, gfc_vector3d(0,0, pointUnderMe));
	//gfc_vector3d_add(down, ent->position, gfc_vector3d(0, 0, ent->bounds.z * 2));
	
	//  :|  on my life this shit is NOT tracking the world .  it's bc it's using the BLENDER Model's translation:  @z = 0.05
		// Note to self.. don't.. change the position of the world through it's MVP :/

	if (world_edge_test(world, up, down, &contact)) {
		//So, the world edge test always returns a z coordinate of 0.05  'cause that's just how my World was built.  Now I need to DO something with it :D
		ent->position.z = contact.z - ent->bounds.z; //I will just set the entity's position in this very function.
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



// ========    COLLISION CALLBACKS ==============

//Does not operate on steps but.. at this point,, dw about it.
	//I very much could do it with steps using bodies as a container for all step-important data (without Space) buut uh :upsidedown: teehee

int entity_collision_check(Entity* self, Entity* other) { //the way he's doing Entity Collision
	if ((!self) || (!other))  return 0;
	//int i, c;
	//int j, d;
	GFC_Primitive ap, bp;  //The Primitives (shapes)
	GFC_Primitive apTest, bpTest;   //The shapes translated into World space, so we can test if they overlap
	int result = 0;

//This block was copied from Body, and repurposed to work without Bodies in space because,,, idk enough about it to make it work
	//for each primitive in a,  test each primitive in b
	//c = gfc_list_count(a->volumes);
	//for (i = 0; i < c; i++) {
	//ap = a->volume; /*gfc_list_nth(a->volumes, i);*/
	ap.type = 5; //bc 5 represents boxes I think
	ap.s.b = self->bounds;
	apTest = gfc_primitive_offset(ap, self->position);  //"the offset needs to be My current Body position."
	// ah!  I getchu.  Because the primitive (my box) is defined as a Corner & W,H,D   FROM my center...  I want the coordinates of the box (THE PRIMITIVE< 'ap') to now be in worldspace instead.

	//d = gfc_list_count(b->volumes);
	//for (j = 0; j < d; j++) {
	//bp = b->volume; /*gfc_list_nth(b->volumes, j);*/
	bp.type = 5; //bc 5 represents boxes I think
	bp.s.b = other->bounds;
	bpTest = gfc_primitive_offset(bp, other->position);
	/* //holy.. SHIT I was setting  BP TO SELF'S BOUNDS THIS WHOLE TIMEEEE?????????
	if (other->team & ETT_obstacles) { //Jlog
		slog("Other's bounds are:\nx:%f, y:%f, z:%f\tw:%f, h:%f, d:%f", gfc_vector3d_to_slog(other->bounds), other->bounds.w, other->bounds.h, other->bounds.d);
	}*/


	//if (!entity_layer_check()) return 0;   //if there IS no layer, return 0.  So now we need to be sure that we set the mask to allow things to collide

	result = gfc_box_overlap(apTest.s.b, bpTest.s.b);
	//if (result) { //Jlog
	//	//slog("Boxes overlaped");
	//	slog("A's box is:\nx:%f, y:%f, z:%f\tw:%f, h:%f, d:%f", gfc_vector3d_to_slog(apTest.s.b), apTest.s.b.w, apTest.s.b.h, apTest.s.b.d);
	//	slog("B's box is:\nx:%f, y:%f, z:%f\tw:%f, h:%f, d:%f", gfc_vector3d_to_slog(bpTest.s.b), bpTest.s.b.w, bpTest.s.b.h, bpTest.s.b.d);
	//}
	return result;

}

//ohh chat what is this,,	 WE GOIN' THROUGH THE WHOLE LIST  OH YEAH
GFC_List* entity_collide_all(Entity* self) {  //Works and up to date
	if (!self) return NULL;
	//ohhhhhh we goin through the whole list-

	GFC_List* entities;
	entities = gfc_list_new();

	int i;
	for (i = 0; i < entity_system.entity_max; i++) { //iterate through the list of all our entities and see which ones we're colliding with
		if (!entity_system.entity_list[i]._inuse) continue;  //if not in use. Skip
		if (self == &entity_system.entity_list[i]) continue;  //Don't wanna collide against myself

		if (entity_collision_check(self, &entity_system.entity_list[i])) {
			gfc_list_append(entities, &entity_system.entity_list[i]);
		}

	}

	if (!gfc_list_count(entities)) { //if, by the end of my for loop, I never collided with anything:
		gfc_list_delete(entities);
		return NULL;
	}
	return entities; //return the list. Please be sure to delete it after calling this function
}


//holy SHITTTtuh.
	// I'm just gonna call this as I move in EVERY specific Update function
void entity_check_all_for_collision(Entity *self) {

}


void monster_damage_player(Entity* self, Entity* collidedEnt) {
	if (!self) {
		slog("Monster entity does not exst. Will not damage");
		return;
	}
	if (!collidedEnt) {
		slog("Collided entity does not exst. Will not damage");
		return;
	}

	slog("WE COLLIDED!!");
	//CollisionFilterMask
}

void projectile_damage(Entity *projectile, Entity* collidedEnt) {
	if (!projectile) {
		slog("Projectile entity does not exst. Will not damage");
		return;
	}
	if (!collidedEnt) {
		slog("Collided entity does not exst. Will not damage");
		return;
	}

	slog("WE COLLIDED!!");
	//CollisionFilterMask
}


void entity_set_radar_range() {
	radar = window_retrieve_element_by_name("Radar_bg", NULL, "Flight UI");
	if (!radar) { //if it didn't work, we either messed up,  or we're simply not on a screen where the Flight UI is needed
		slog("Radar element was not found for entity system to use");
		return;
	}
	slog("Radar found");
	radar_range = radar->ui.image.sprite_size.x;
	//float radar_scale = player_get_radar_scale();
	radar_range = radar_range /**radar_scale*/; //don't do this here.  try it in the if() of ent_update_radar()  ~Line 688.  see if that works
	slog("The radar's range should be: %f", radar_range);
}

// return the radar element that entity is referencing  (used in world.c)
UI_Element* entity_get_radar(float* rangeOutput) {
	*rangeOutput = radar_range;
	return radar;
}

void entity_update_radar() {
	if (!radar) {
		//slog("No radar. Can't update entities");  //Jlog
		return;
	}
	Entity* player = { 0 };
	player = player_get_the();
	if (!player) return;
	
	World* world = get_world();
	Entity* other = {0};
	GFC_Vector3D delta;
	float distance = 0;
	GFC_Vector3D radar_Pos = {0};
	GFC_Vector2D radar_center = { 0 };
	gfc_vector2d_add(radar_center, radar->ui.image.position, radar->ui.image.center);

	float radar_scale = 0;
	GFC_Vector3D player_direction = player_get_forward_vector(NULL);
	player_direction.z = 0;
	gfc_vector3d_normalize(&player_direction);
	float playerAngle = 0;
	playerAngle = gfc_vector2d_angle(gfc_vector3dxy(player_direction));
	float myAngle = 0;
	float angleToRotateBlip = 0;


	int i, c, j = 0;
	if (world->entity_list) {

		//clear the previous radar_list
		if (world->radar_list_count > 0) {
			//gfc_list_clear(world->radar_list);
			memset(world->radar_list, 0, sizeof(GFC_Vector3D)*MAX_RADAR_BLIPS);
			world->radar_list_count = j;
		}

		c = gfc_list_count(world->entity_list);
		radar_scale = player_get_radar_scale();
		for (i = 0; i < c; i++) {
			// don't continue if I have max radar blips in my array.
			if (world->radar_list_count >= MAX_RADAR_BLIPS) {
				break;
			}

			other = gfc_list_get_nth(world->entity_list, i);
			if (other->_inuse && other->team != ETT_player) {
				gfc_vector3d_sub(delta, other->position, player->position);
				// if the other entity is within my range (WORLD SPACE):
				distance = gfc_vector3d_magnitude_squared(delta);
				//slog("distance is: %f", distance);
				if ( distance < (radar_range * radar_range)*radar_scale) {
					distance = sqrt(distance);
					// I don't care what their Z axis (Up down) position is.  Just the X & Y plane
					delta.z = 0;
					gfc_vector3d_normalize(&delta);

					// Now, this serves as a directional vector.
					radar_Pos.x = delta.x;	// this one needs to be negated actually :/   bigger values go Left in 3D space. 
					radar_Pos.y = delta.y;  //which workes out great, because  bigger values go down,  
					

					// HOOOOOOOOOOOGHHH FUCK I HAVE TO ROTATE BASED OFF MY ROTATIONNNN RAAGGHH.  Ok, but. I should only have to rotate about the player's GLOBAL up..
					//slog("\nPlayer's angle in world space: %f", playerAngle*GFC_RADTODEG);
					// holy..   what the.  Angle 0  is in 3D space's negative -Y direction...

					myAngle = gfc_vector2d_angle(gfc_vector3dxy(radar_Pos));
					// and delta IS, in fact, facing toward the player,  so the angle if I stand right in front of test_monster is ~180...
					//slog("\nOthers's angle in world space: %f", myAngle * GFC_RADTODEG);
					angleToRotateBlip = gfc_angle_between_radians(playerAngle, myAngle);

					gfc_vector3d_rotate_about_z(&radar_Pos, angleToRotateBlip);
					radar_Pos.x = -radar_Pos.x;

					//When I convert from 3d World space  to screen space,  be sure to scale by whatever the player's  defined  radar scale is.  Grab it from data
					gfc_vector3d_scale(radar_Pos, radar_Pos, (distance/ radar_scale));
					//slog("\nRadar Position: x:%f, y:%f",radar_Pos.x, radar_Pos.y);

					gfc_vector2d_add(radar_Pos, radar_Pos, radar_center);
					//slog("\nScreen Position: x:%f, y:%f", radar_Pos.x, radar_Pos.y);

					//remember, the Z coord of my 2D radar position serves as the frame, and nothing more
					radar_Pos.z = 0; //initialize to frame 0
					//slog("ENT IN RANGE");
					//gfc_list_append(world->radar_list,&radar_Pos);
					world->radar_list[j] = radar_Pos;
					j++;
					world->radar_list_count = j; //when I add index 0, count will be 1
				}
				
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

void entity_draw_q(Entity* ent, GFC_Vector3D lightPos, GFC_Color lightColor) {
	GFC_Matrix4 modelMat;
	//GFC_Vector3D startingCorner;
	//GFC_Vector3D endOfEdge;
	//GFC_Edge3D xEdge;
	if (!ent) return;

	gfc_matrix4_from_vectors_q(
		modelMat,
		ent->position,
		ent->quatVec,
		ent->scale
	);
	gf3d_mesh_draw(
		ent->mesh,
		modelMat,
		ent->color,
		ent->texture,
		lightPos,
		lightColor); //The light position and light color will need to be provided in the draw_ALL call


}


void player_draw(Entity* ent, GFC_Vector3D lightPos, GFC_Color lightColor) {
	GFC_Matrix4 modelMat;
	if (!ent) return;

	// The player rotates using Quaternions
	gfc_matrix4_from_vectors_q(
		modelMat,
		ent->position,
		ent->quatVec,
		ent->scale
	);
	
	if(ent->drawBounds)	player_animation(ent); //which SETS its mesh.   Ah! and then I can also handle attack animations in this function! Like using the open-mouth frame for breath attacks

	gf3d_mesh_draw(
		ent->mesh,
		modelMat,
		ent->color,
		ent->texture,
		lightPos,
		lightColor); //The light position and light color will need to be provided in the draw_ALL call
}


/**
 * @brief: Draw all the entities in the system  (J note:  I want to have a _toBeDrawn flag, I think.. perhaps that would be nice?)
*/
void entity_system_draw_all(GFC_Vector3D lightPos, GFC_Color lightColor) {
	int i;
	if (entity_system.entity_list) {
		for (i = 0; i < entity_system.entity_max; i++) {
			if (entity_system.entity_list[i]._inuse) {
				entity_system.entity_list[i].draw(&entity_system.entity_list[i], lightPos, lightColor);
			}
		}
	}
}



/* e o f*/
