#include "simple_logger.h"
#include "simple_json.h"
#include "gfc_config.h" //for the helper json functions just as get_color_from_object

#include "gfc_primitives.h" // for collission,, not sure if this is already included in smth else but oh well

#include "gf3d_obj_load.h" //for the Object Data

#include "gf3d_mesh.h"
#include "entity.h" //for entitiy draw
#include "spawn.h" //Also includes entity
#include "world.h"

// please I swear to GOD do not create some weird circular dependency :((
#include "projectile.h" // Both to spawn the player's projectile, and ALSO! To configure the projectiles before any other entity needs the
#include "obstacles.h"




extern int __DEBUG;
static World* theWorld;


extern UI_Element* radar;
static float radar_range = 0;

static UI_Element* blip_element;
static int radar_blip_frame = 1;



typedef struct {
	World* world_list;
	Uint32 world_max;

}WorldSystem;

static WorldSystem world_system = { 0 };

void world_system_close();
// ==========

void world_free(World* world) {
	if (!world) return;
	gf3d_mesh_free(world->terrain);

	if (world->texture)	gf3d_texture_free(world->texture);

	//Hm  come to think of it, I probably don't neeeed to clean the World's list entity by entity, because I only have 1 world, and no level transitions :0
	/*//clean up the entity list.  But if we remove the Player from the World's list,  then we don't have to worry about them being cleaned up
	if (world->entity_list) {

		c = gfc_list_count(world->entity_list);
		//slog("The number of entities in the World about to be freed is: %i",c);	//Jlog
		for (i = 0; i < c; i++) {
			ent = gfc_list_nth(world->entity_list, i);
			//if(ent->name) slog("ent grabbed: %s",ent->name); //Jlog
			if (!ent) continue;

			entity_free(ent);
		}
		gfc_list_delete(world->entity_list); //delete the GFC_List itself
	}*/


	if (world->entity_list) {
		slog("Freeing the world's entity list");
		gfc_list_delete(world->entity_list);
	}

	if (world->obstacle_list) {
		slog("Freeing the world's obstacle list");
		gfc_list_delete(world->obstacle_list);
	}

	// *** radar_list  is NOT a GFC List anymore.  it's just an array. And arrays ONLY have to be freed if they were malloc'd. Mine wasn't

	//BY the gods. PLEASE.    ok. Entities will try to clean up their bodies. So clean ENTS FIRST  so that space doesn't fuck with ent
	// well-- I don't even free entities in THIS function but uhhh. Yeah. Just to be safe
	if (world->space) {
		slog("Freeing the world's Space");
		space_free(world->space);
		slog("World's Space freed");
	}

	//free(world);  //since I'm no longer using gfc_allocate_array  for my world_new(), don't call this
	memset(world, 0, sizeof(World));  // I forgot to do this..
	//so since I called world_free() on my main world pointer in game.c, the manager got confused  half of its data wasn't cleaned (ESPECIALLY the _inuse flag)
	world = NULL;
}

World* world_new() {
	
	/* // Resource manager moment
	World* world;
	world = gfc_allocate_array(sizeof(World), 1);
	if (!world) {
		slog("World could not be allocated");
		return NULL;
	}
	
	//Do all the initialization stuff
	return world;
	*/
	int i;

	if (world_system.world_list) {
		for (i = 0; i < world_system.world_max; i++) {
			if (!world_system.world_list[i]._inuse) {
				//Clean it
				memset(&world_system.world_list[i], 0, sizeof(World));

				// Set defaults, if any  (things like Scale, for example, HAVE to be 1, 1, 1, or else they won't show
				world_system.world_list[i]._inuse = 1;

				return &world_system.world_list[i];
			}
		}
	}

	return NULL;
}


void world_system_close() {
	slog("Cleaning up all the worlds");
	int i;
	//free all worlds
	if (world_system.world_list) {


		for (i = 0; i < world_system.world_max; i++) {
			if (world_system.world_list[i]._inuse) {
				world_free(&world_system.world_list[i]);
			}
		}
	}
	//free the world list we allocated
	if (world_system.world_list)
	{
		free(world_system.world_list);
	}

	memset(&world_system, 0, sizeof(WorldSystem));
	//if (__DEBUG) slog("world system closed");

	slog("World system closed");
}


void world_system_init(Uint32 max_worlds) {
	if (!max_worlds) {
		slog("Cannot initialize an world system with 0 allowed worlds");
	}

	world_system.world_list = gfc_allocate_array(sizeof(World), max_worlds);

	if (!world_system.world_list) {
		slog("Failed to allocate %i worlds for the system", max_worlds);
		return;
	}
	world_system.world_max = max_worlds;

	atexit(world_system_close);
}



//From point A to point B,  I wanna find out if this line interesects the world.  AND at what point it does.
 //This works :D  yay
Uint8 world_edge_test(World* world, GFC_Vector3D start, GFC_Vector3D end, GFC_Vector3D *contact) {
	if (!world) return NULL;
	int i, j, c, d;		//d = face count
	int result = -1;
	GFC_Edge3D e;
	GFC_Triangle3D t;
	MeshPrimitive* prim;
	GFC_Matrix4 identity_offset;
	gfc_matrix4_identity(identity_offset);

	//algorithm is pretty simple.. it's gonna be Brute force and nasty

	//Basically.  I want to see if this edge makes contact with ANY VERTEX.  on my terrain,,,,,
	e = gfc_edge3d_from_vectors(start, end);

	c = gfc_list_count(world->terrain->primitives);
	//for every primitive:
	for (i = 0; i < c; i++) {

		// SO .  When I call gfc_triangle_edge_test(Edge e, Triangle t)..  The TRIANGLE I am testing against is going to be my Face -- made of my 3 Verteces.
		//which means I literally have to grab the primitive
		prim = gfc_list_get_nth(world->terrain->primitives, i);
		if ((!prim) || (!prim->objData) ) continue;
		
		result = gf3d_obj_edge_test(prim->objData, identity_offset, e, contact);
		if (result == 1) {
			//slog("My edge is\n1st vector: x: %f,  y: %f,  z: %f\n2nd vector: x: %f,  y: %f,  z: %f", e.a.x, e.a.y, e.a.z, e.b.x, e.b.y, e.b.z);
			//slog("Colliding. At a contact point with x: %f,  y: %f,  z: %f", contact->x, contact->y, contact->z);  //JLog
			return result;
		}
		
		/*
		//and CONSTRUCT a triangle  for each and every individual "pixel" -- Face made of 3 verticies (vertices = points in space).
		//set t
		d = prim->objData->face_count;
		//for every Face
		for (j = 0; j < d; j++) {

			//Where faceVertices[i]  I believe is the i'th Face.   and .verts[i] ...

			//Armen and Franklin explained it to me. one of them is a list of INDEXES that are used to index into the array (stored elsewhere) where the Verteces are found.
			t.a = prim->objData->faceVertices[j].vertex;


			if ( gfc_triangle_edge_test(e, t, contact) ) {
				slog("Colliding");
			}
		}*/
		
		// see gf3d_obj_edge_test()   in gf3d_obj_load.c;

		//holy..
	

	}

	return 0; //this is just so that the compiler doesn't yell at me while I test my skybox
}


void world_setup_radar() {
	radar = entity_get_radar(&radar_range);
	if (!radar) {
		slog("Entity system didn't have a radar, world can't set it up either");
		return;
	}
	slog("Radar is set in the World too. It's range is: %f", radar_range);
	blip_element = window_retrieve_element_by_name("Blip", NULL, "Flight UI");
	if(blip_element) slog("Blip png found. Sprite size is: x: %f", blip_element->ui.image.sprite_size.x);
	else { slog("fuck."); }
}


World* world_load(const char* filename) {
	World* world;
	//Space* space;			//abandoning spaces for now
	//MeshPrimitive* prim;  //p sure I used this when I was testing out changing the position of the mesh.. which :/ didn't work bc smth smth object primitive data
	GFC_Vector3D vec = { 0 };
	SJson* json, *config, *box;
	//For config:
	const char* str;

	//For entity list:
	int i, c, entCount;
	SJson* entList, * enty;
	const char* ent_name = NULL;
	Entity* ent = NULL;
	Entity* player = NULL;
	GFC_Vector4D temp;
	GFC_Vector4D default_pos = { 0 };

	slog_sync();
	json = sj_load(filename); //name of the def file :) ofc

	if (!json) {
		slog("JSon was no able to be loaded");
		return NULL;
	}
	world = world_new();
	if (!world) {
		slog("Could not create new world. Not loading");
		sj_free(json);	//BE SURE TO FREE THE JSON !  
		
		return NULL;
	}

	const char* world_name = sj_object_get_string(json, "name");
	if (world_name) {
		gfc_line_cpy(world->name, world_name);  //Copy A into B  and make sure it's not longer than the length of a Line.
		//slog("Name copied: World '%s'",world_name); //Jlog
	}
	config = sj_object_get_value(json, "world");  //to ensure that the Json file I'm parsing IS the world object,, as I titled it in the terrain.def file
	if (!config) {
		slog("Failed to find 'world' object in the given def file. Not parsing");
		sj_free(json);
		world_free(world);
		return NULL;
	}

	//Now parse it :)
	str = sj_object_get_string(config, "terrainMesh");

	slog("Loading the world terrain mesh");
	world->terrain = gf3d_mesh_load_obj(str);
	if (!world->terrain) {
		slog("World terrain was NOT PROPERLY LOADED");
	}
	//prim = gfc_list_get_nth(world->terrain->primitives, 0);
	//slog("The object data's face_vert count is: %i", prim->objData->face_vert_count);

	world->texture = NULL;
	world->texture = gf3d_texture_load( sj_object_get_string(config, "terrainTexture"));

	sj_object_get_vector3d(config, "worldPosition", &vec);
	world->position = vec;
	if (__DEBUG) slog("World position:\t x: %f, y: %f, z: %f", vec.x, vec.y, vec.z);


	box = sj_object_get_value(config, "boundingBox");  //to ensure that the Json file I'm parsing IS the world object,, as I titled it in the terrain.def file
	if (!box) {
		slog("Failed to find the World's 'box' object in the given def file. World %s will have no bounds", world->name);
	}
	world->worldBounds = gfc_box_from_config(box);
	if (__DEBUG) slog("The world `%s` has bounds x: %f, y: %f, z: %f, and width: %f, height: %f, depth: %f", world->name, world->worldBounds.x, world->worldBounds.y, world->worldBounds.z, world->worldBounds.w, world->worldBounds.h, world->worldBounds.d);
	

	world->lightColor = GFC_COLOR_WHITE;
	
	sj_object_get_color_value( config, "lightColor", &world->lightColor);
	//if(__DEBUG) slog("The alpha of my lightColor should be: %f", world->lightColor.a);

	sj_object_get_vector3d(config, "lightPos", &vec);
	world->lightPos = vec;

	if (__DEBUG) slog("World with obj file name: %s should have been loaded", str);
	
	// =============
	// Configuring Obstacles and whatnot

	slog("Initializing my Obstacles");
	obstacles_initialize();
	
	//For obstacle list:
	int obstCount;
	SJson* obstList, * obsty;
	const char* obst_name = NULL;
	Entity* obst = NULL;
	GFC_Vector4D tempobst = {0};
	GFC_Vector4D tempobstrotation = { 0 };
	GFC_Vector4D default_pos_obst = { 0 };

	world->obstacle_list = gfc_list_new();
	if (!world->obstacle_list) {
		slog("Object List could not be allocated for the World");
	}
	else {
		obstList = sj_object_get_value(config, "obstacle_List"); //This is now a list/array of N objects
		obstCount = sj_array_get_count(obstList);
		slog("The number of obstacles that belong to this World's list is: %i", obstCount);	//Jlog

		for (i = 0; i < obstCount; i++) {	//Use this list to Spawn the obstacles as they are read.
			obsty = sj_array_get_nth(obstList, i); //obsty is now the JSon object that contains all the info about the onstacle.
			//	That being said !!  The only info my WORLD needs to know about it   is it's name/type
//SO THAT:  I can call  spawn_entity("player", default_pos_obst); :   meaning I want a type and its position OVERRIDE  if there is one..
			if (obsty) {
				obst_name = sj_object_get_string(obsty, "type");    //Get the type of the obstacle/JSon object
				sj_object_get_vector4d(obsty, "position", &tempobst); //if the position argument does not exist, it doesn't change the values of default_pos at all
				default_pos_obst.x = tempobst.x;
				default_pos_obst.y = tempobst.y;
				default_pos_obst.z = tempobst.z;
				default_pos_obst.w = tempobst.w;
				//Spawn the obstacle using its name in the Spawn list & its position in the World def file


				//hmmmm  maybe I SHOULD make a list.  bit a List of 3D vectors.  so that I can also save the value AT that tile.  So I can make
					//5 = Dragon spawn points.   6  = item spawn points.    7 =  Cave spawn points.  8 = NPCs. Saving those values as the 3d vector's .z value

				//Spawn in the entity.  THIS adds them into the Entity Manager
				obst = spawn_entity(obst_name, default_pos_obst);
				if (obst) {
					sj_object_get_vector4d(obsty, "rotation", &tempobstrotation);
					if (tempobstrotation.w > 0.2) {
						slog("Rotation override for the obstacle");
						gfc_vector3d_copy(obst->rotation, tempobstrotation);
					}
					//slog("Spawning and appending entity %s to the list. With position x at: %f", ent->name,default_pos_obst.x); //Jlog
					gfc_list_append(world->obstacle_list, obst); //yeah,  I nearly appended just the names, but I suppose it's easier to appent the Entity object itself
				}
				else { slog("ohhhh we didn't spawn the obstacle... Name retrieved by the SJon object is: %s", obst_name); }
			}

			//else { slog("Enty index #%i not found. Not spawning", i); }
		}
		slog("World's obstacle list should be: %i long", gfc_list_get_count(world->obstacle_list));
	}
	

	/*
	space = space_new();
	
	// Because of the way I do this,,,  The projectile's bodies - which are added IN the Projectile_new_entity() function - will be added before the normal entities' bodies.
			// I COULD change it so that new normal entities do the same thing (stick it in their configure) but... hrm. idk !
	if (space) {
		space_set_iterations(space, 5);
		slog("Space iterations set");
		gfc_list_append(space->StaticMeshes, world->terrain);

		// Like..  I COULD consider moving this. and not iteration through the final list here,  and instead add bodies along the way as I configure each. But we'll see

		/*  // I am gonna move it, actually.  To make sure the indicies in the Body manager, usually match with their place in Space's gfc_list
		c = gfc_list_get_count(world->entity_list);
		slog("C is equal to: %i", c);
		//For all the entities:
		for (i = 0; i<c; i++) {
			ent = (Entity *)gfc_list_get_nth(world->entity_list, i);
			space_add_body(space, ent->body);
		}
		slog("The Space should have %i (normal entity) bodies", gfc_list_get_count(space->bodies));
		/
		
		//For any static entities:
	
		
		world->space = space;
		theWorld = world;
		entity_system_set_world();
	}
	else {
		slog("Space was not made for the world");
		world->space = NULL;
	}
	*/
	// ==================   ENTITY LIST
	slog("Initializing my Projectiles");
	projectiles_initialize();

	world->entity_list = gfc_list_new();
	if (!world->entity_list) {
		slog("Entity List could not be allocated for the World");
	}
	else{
		entList = sj_object_get_value(config, "entity_List"); //This is now a list/array of N objects
		entCount = sj_array_get_count(entList);
		slog("The number of entities that belong to this World's list is: %i",entCount);	//Jlog

		for (i = 0; i < entCount; i++) {	//Use this list to Spawn the entities as they are read.
			enty = sj_array_get_nth(entList, i); //enty is now the JSon object that contains all the info about the ent.
											//	That being said !!  The only info my WORLD needs to know about it   is it's name
			//SO THAT:  I can call  spawn_entity("player", default_pos); :   meaning I want a name and its position OVERRIDE  if there is one..
			if (enty) {
				ent_name = sj_object_get_string(enty, "name");    //Get the name of the entity/JSon object
				sj_object_get_vector4d(enty, "position", &temp); //if the position argument does not exist, it doesn't change the values of default_pos at all
				default_pos.x = temp.x;
				default_pos.y = temp.y;
				default_pos.z = temp.z;
				default_pos.w = temp.w;
				//Spawn the entity using its name in the Spawn list & its position in the World def file


				//hmmmm  maybe I SHOULD make a list.  bit a List of 3D vectors.  so that I can also save the value AT that tile.  So I can make
					//5 = Dragon spawn points.   6  = item spawn points.    7 =  Cave spawn points.  8 = NPCs. Saving those values as the 3d vector's .z value

				//Spawn in the entity.  THIS adds them into the Entity Manager
				ent = spawn_entity(ent_name, default_pos);
				if (ent) {
					//slog("Spawning and appending entity %s to the list. With position x at: %f", ent->name,default_pos.x); //Jlog
					gfc_list_append(world->entity_list, ent); //yeah,  I nearly appended just the names, but I suppose it's easier to appent the Entity object itself
				}
				else { slog("ohhhh we didn't spawn the entity... Name retrieved by the SJon object is: %s", ent_name); } 
			}

			//else { slog("Enty index #%i not found. Not spawning", i); }
		}
		
		projectile_entity_add_to_world(world);
		slog("World's entity list should be: %i long", gfc_list_get_count(world->entity_list));
	}
	
	// creating the list here. Entity will be the one to append things to it tho
	//world->radar_list = gfc_list_new();
	world->radar_list_count = 0; //initialize the count to be 0
	
	slog("World done..");
	theWorld = world;
	sj_free(json);  //Free the json once everything's loaded
	return world;
}

World* get_world() {
	return theWorld;
}


void set_world(World *worldToSet) {
	theWorld = worldToSet;
}


// Done, save for objects

// return the filename for feedback to the player
// wait I just peeped I highkey don't know how to hanlde that,, nvm then, scew that
void world_save(World* world, const char* filename) {
	if ((!world) || (!filename)) return;

	SJson* json;
	json = sj_object_new();		//create a new JSon object.  This is where I will save all my thingies
	if (!json) { slog("Failed to make new json object for World saving"); return; }

	// and so it seems all insertion is done with sj_OBJECT_insert(). Hence why we made a new sj_object and didn't just use sj_new();
	

	//Then fill out all the parameters that would NEED TO GO in a Def file for a Level/World
	sj_object_insert(json, "name", sj_new_str(world->name));  //Make sure it aligns with your convention

	SJson *config, *box;
	config = sj_object_new();
	if (!config) { slog("Failed to make new 'config' json object for World saving... Only wrote the name"); return; }


	sj_object_insert(config, "terrainMesh", sj_new_str(world->terrain->filename));
	sj_object_insert(config, "terrainTexture", sj_new_str(world->texture->filename));

	// hm.  end of the day I want to insert a SJson *  pointer,  so simply making a sj_array_new() should do the trick.
	//  The sj_new_<literal data type>  functions have those 3 layers bc they go through the process of
		// creating a SJString first.  Array's  don't (or at least, not that I've seen; didn't dig too far into it)

	SJson* arrayForThings = { 0 };
	arrayForThings = sj_array_new(); //now, this array's  ->sjtype  is the Array enum value

	// hrm.  I imagine this is x -> y -> z order
	sj_array_append(arrayForThings, sj_new_float(world->position.x));
	sj_array_append(arrayForThings, sj_new_float(world->position.y));
	sj_array_append(arrayForThings, sj_new_float(world->position.z));

	sj_object_insert(config, "worldPosition", arrayForThings);
	// RAAGGHHHHH LET'S GOOOOOOOO

	//bounds time
	arrayForThings = sj_array_new();
	

	box = sj_object_new();
	if (!box) {
		slog("ERROR : Failed to make new 'box' json object for the World's bounds.");
	}
	else{
		sj_array_append(arrayForThings, sj_new_float(world->worldBounds.x));
		sj_array_append(arrayForThings, sj_new_float(world->worldBounds.y));
		sj_array_append(arrayForThings, sj_new_float(world->worldBounds.z));
		// put m into my box
		sj_object_insert(box, "m", arrayForThings);

		arrayForThings = sj_array_new();	//reset the array
		sj_array_append(arrayForThings, sj_new_float(world->worldBounds.w));
		sj_array_append(arrayForThings, sj_new_float(world->worldBounds.h));
		sj_array_append(arrayForThings, sj_new_float(world->worldBounds.d));
		// then put s into my box
		sj_object_insert(box, "s", arrayForThings);

			// and thennnn we put the boxx innn the config
		sj_object_insert(config, "boundingBox", box);
	}

	// =========	LIGHT

	arrayForThings = sj_array_new();	//reset the array
	sj_array_append(arrayForThings, sj_new_float(world->lightColor.r));
	sj_array_append(arrayForThings, sj_new_float(world->lightColor.g));
	sj_array_append(arrayForThings, sj_new_float(world->lightColor.b));
	sj_array_append(arrayForThings, sj_new_float(world->lightColor.a));

	sj_object_insert(config, "lightColor", arrayForThings);


	arrayForThings = sj_array_new();	//reset the array
	sj_array_append(arrayForThings, sj_new_float(world->lightPos.x));
	sj_array_append(arrayForThings, sj_new_float(world->lightPos.y));
	sj_array_append(arrayForThings, sj_new_float(world->lightPos.z));

	sj_object_insert(config, "lightPos", arrayForThings);

	// oh bujeebus...   entity list
	SJson* entList;	// entList  is the ARRAY.   and the array contains SJson  OBJECTS
	entList = sj_array_new();
	if (!entList) {
		slog("ERROR (Entity List): Failed to make new 'entList' json array");
	}
	else {
		// the things I want to insert into the array are ENTIRE OBJECTS  (thankfully, I'm just defaulting to the player)
		SJson* enty = sj_object_new(); // object comprised of name, and default spawn position (4D!!)
		sj_object_insert(enty, "name", sj_new_str("player"));
		
		
		arrayForThings = sj_array_new(); // for position
		sj_array_append(arrayForThings, sj_new_int(0));
		sj_array_append(arrayForThings, sj_new_int(0));
		sj_array_append(arrayForThings, sj_new_int(0));
		sj_array_append(arrayForThings, sj_new_int(1));	// Ent_List position's .w coord is a flag for whether their pos should be overwritten

		sj_object_insert(enty, "position", arrayForThings);

		sj_array_append(entList, enty); // add the entity (just Player) into my entity_list arrray

		// insert the final array
		sj_object_insert(config, "entity_List", entList);
	}

	

	// and then oh my fudge me I have to handle Obstacle
	if(world->obstacle_list) {
		slog("World being saved HAS an obstacle list");
		SJson* obstList;	// obstList  is the ARRAY.   and the array contains SJson  OBJECTS
		obstList = sj_array_new();
		if (!obstList) {
			slog("ERROR (Obstacle List): Failed to make new 'obstList' json array");
		}
		else {
			// the things I want to insert into the array are ENTIRE OBJECTS  (thankfully, I'm just defaulting to the player)
			SJson* obsty = {0}; // object comprised of name, and default spawn position (4D!!)
			GFC_TextLine obstType = {0};
			Entity* obstacle = {0};

			int i, c;
			c = gfc_list_count(world->obstacle_list);
			//for each one in my list:
			for(i = 0; i<c; i++){
				obsty = sj_object_new();

				obstacle = gfc_list_get_nth(world->obstacle_list, i);

				//insert the type of the obstacle as the first key
				obstacle_get_type_string(obstacle, &obstType);
				sj_object_insert(obsty, "type", sj_new_str(obstType));

				//then, position
				arrayForThings = sj_array_new(); // for position
				sj_array_append(arrayForThings, sj_new_float(obstacle->position.x));
				sj_array_append(arrayForThings, sj_new_float(obstacle->position.y));
				sj_array_append(arrayForThings, sj_new_float(obstacle->position.z));
				sj_array_append(arrayForThings, sj_new_int(1));	// obst_list position's .w coord is a flag for whether their pos should be overwritten

				sj_object_insert(obsty, "position", arrayForThings);

				// rotation:
				arrayForThings = sj_array_new(); // reset the array
				sj_array_append(arrayForThings, sj_new_float(obstacle->rotation.x));
				sj_array_append(arrayForThings, sj_new_float(obstacle->rotation.y));
				sj_array_append(arrayForThings, sj_new_float(obstacle->rotation.z));
				sj_array_append(arrayForThings, sj_new_int(1));	// obst_list position's .w coord is a flag for whether their pos should be overwritten

				sj_object_insert(obsty, "rotation", arrayForThings);

				//and then default scale of 1,1,1
				arrayForThings = sj_array_new(); // reset the array
				sj_array_append(arrayForThings, sj_new_int(1));
				sj_array_append(arrayForThings, sj_new_int(1));
				sj_array_append(arrayForThings, sj_new_int(1));

				sj_object_insert(obsty, "scale", arrayForThings);


				sj_array_append(obstList, obsty); // add the entity (just Player) into my entity_list arrray
			}

			// insert the final array
			sj_object_insert(config, "obstacle_List", obstList);
		}

	}
	else {
		slog("\n\n World being saved did NOT have an obstacle list \n");
	}

	//correct:
	sj_object_insert(json, "world", config); //well I did it at the end when I first tested it, and it worked beautifully. so we're keeping it like this

	slog("World Info Recorded");
	
	sj_save(json, filename);
	slog("World Saved");
	sj_free(json);  //once it's saved as a def file.   Free the JSon object.  I don't need the json object	
}




void world_add_obstacle(World* world, void* obst) {
	Entity* obstacle = { 0 };
	obstacle = obst; //type cast it
	
	if ((!world) || (!obstacle)) {
		slog("Either no valid world, or no valid obstacle. Not adding");
		return;
	}
	if(world->obstacle_list){
		if (obstacle->name) {
			slog("The name of the obstacle I'm adding to the list is: '%s'", obstacle->name);
		}
		gfc_list_append(world->obstacle_list, obstacle);
	}
}



// ============================= DRAW =================================


void world_draw(World* world, GFC_Vector3D lightPos, GFC_Color lightColor) {
	GFC_Matrix4 modelMat;
	//GFC_Vector3D translation = gfc_vector3d(0,0,-5);
	if (!world) return;
	gfc_matrix4_identity(modelMat);

	/*gfc_matrix4_make_translation(translation, gfc_vector3d(0,0,0)); //I was trying to make translation another MATRIX lol,,, idk how that works
	gfc_matrix4_multiply(modelMat, modelMat, translation);*/  //oh.  wait. Nono, this works !  I just multiplied the matrices wrong :)  whoopsies!
	//gfc_matrix4_translate(modelMat, modelMat, world->position);

	//I don't WANT to change the position I draw it :| because the Obj data does not match up for the sake of collissions

	// .. wait.  I AM DRAWING IT  at a different position !  This line above me works!  BUT THE OBJECT DATA of the mesh itself is not yet updated
			//  :|  no that makes no sense.  I use modelMat as a parameter to COPY it INTO the ubo's data?? what the FUCK


	// hrm .  Need the MESH to be drawn somewhere else .  which means I need to translate the MODEL matrix
	gf3d_mesh_draw(world->terrain, modelMat, GFC_COLOR_WHITE, world->texture, world->lightPos, world->lightColor);

	//Draw all entities here
	int i, c;
	Entity* ent = { 0 };
	if (world->entity_list) {
		c = gfc_list_count(world->entity_list);
		for (i = 0; i < c; i++) {
			ent = gfc_list_get_nth(world->entity_list, i);
			if (ent->_inuse) {
				ent->draw(ent, lightPos, lightColor);
			}
		}
	}

	if (world->obstacle_list) {
		c = gfc_list_count(world->obstacle_list);
		for (i = 0; i < c; i++) {
			ent = gfc_list_get_nth(world->obstacle_list, i);
			if (!ent->_inuse) continue;
			if (ent->_inuse) {
				ent->draw(ent, lightPos, lightColor);
			}
		}
	}

}


// using a list of positions:			 :|  ohhhhh fudge offff bruh.  I KNEW this would be an issue :|||  gfc lists take pointers to things,  but I'm not storing those damn vectors anywhere... once that entity_rader_update function is done, MY ENTIRE LIST becomes garbage data
void sprite_draw_enemies_on_radar() {
	int i, c;
	GFC_Vector3D position = { 0 }; // It's 3D because the 3rd value will be used as the frame
	GFC_Vector2D screenPos;
	int frame = 0;
	if (!blip_element) return;

	World* world = get_world();
	c = world->radar_list_count;
	if (c > 0) {
		//slog("The number of positions in the Radar list is: %i",c);
		for (i = 0; i < c; i++) {
			position = world->radar_list[i];
			screenPos = gfc_vector3dxy(position);
			UI_Image* image = &(blip_element->ui.image);

			// Cycle through the frames. There are 3 of them, so I can only ever take the values of 0, 1, and 2
			image->frame = image->frame + radar_blip_frame;

			if (image->frame < 0) {  //if my frame is -1,  increment it
				radar_blip_frame = 1;
				image->frame = 0;
			}
			else if (image->frame > 2) { //otherwise,  if I've gotten up to 3, decrement me.
				radar_blip_frame = -1;
				image->frame = 2;
			}

			//slog("Screen Position to use is:\n x:%f, y:%f.  FRAME: %i. BLIP_FRAME: %i",screenPos.x, screenPos.y, image->frame, radar_blip_frame);
			//idk why the fuck center isn't working :|
			gf2d_sprite_draw(
				image->sprite,
				screenPos,
				NULL,			//scale
				NULL,		//center which is a 2D vector
				NULL,	//rotation
				NULL,		//flip
				NULL,		//colorShift
				NULL,		//clip -- if you want to crop the image
				image->frame);
			
			
		}
	}

}


/*  EOF  */