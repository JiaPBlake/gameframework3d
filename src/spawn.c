//spawn.c
#include "simple_logger.h"
#include "gfc_list.h"
#include "player.h"
#include "monster.h"
#include "obstacles.h"
//#include "items.h"
//
//#include "npc.h"

typedef struct {
	const char		*name;
	const char		*defFile;

	Entity*			(*spawn)(GFC_Vector4D position, const char* defFile);
}SpawnPair;


// STRAIGHT UP COPIED  from this point downwards


//Every 'name' provided to the spawn function should match the 'name' in this list, WHICH SHOULD ALSO match the name (of the entity) in each's deffile
static SpawnPair spawn_list[] =
{

	{
		"player", //name
		"defs/player.def", //name of the def file
		player_new_entity //assign the spawn function
	},
	{
		"enemy_mover", //name
		"defs/enemy_mover.def", //name of the def file
		monster_spawn //assign the spawn function
	},
	{
		"enemy_floor_bound", //name
		"defs/enemy_floor_bound.def", //name of the def file
		monster_spawn //assign the spawn function
	},
	{
		"enemy_projectile", //name
		"defs/enemy_projectile.def", //name of the def file
		monster_spawn //assign the spawn function
	},
	{
		"enemy_tracker", //name
		"defs/enemy_tracker.def", //name of the def file
		monster_spawn //assign the spawn function
	},
	{
		"enemy_tower", //name
		"defs/enemy_tower.def", //name of the def file
		monster_spawn //assign the spawn function
	},
	{
		"test_monster", //name
		"defs/testMonster.def", //name of the def file
		monster_spawn //assign the spawn function
	},
	{
		"projectile_straight_test", //name
		"defs/projectile_straight.def", //name of the def file
		monster_spawn //assign the spawn function
	},
	{
		"ring", //type
		"defs/obstacle_ring.def", //name of the def file
		obstacle_spawn //assign the spawn function
	},
	{
		"tunnel", //type
		"defs/obstacle_tunnel.def", //name of the def file
		obstacle_spawn //assign the spawn function
	},
	{
		"air_mine", //type
		"defs/obstacle_air_mine.def", //name of the def file
		obstacle_spawn //assign the spawn function
	},
	{
		"pillar", //type
		"defs/obstacle_pillar.def", //name of the def file
		obstacle_spawn //assign the spawn function
	},
	{
		"end_point", //type
		"defs/obstacle_end_point.def", //name of the def file
		obstacle_spawn //assign the spawn function
	},
	/*
	{
		"cave_f", //name
		"defs/cave_f.def", //name of the def file
		object_new_entity //assign the spawn function
	},
	{
		"cave_d", //name
		"defs/cave_d.def", //name of the def file
		object_new_entity //assign the spawn function
	},
	{
		"item_resounding_artifact", //name  (Name as listed in the .Level file for the World.  Since the WORLD is the one spawning us
		"item_resounding_artifact", //name of the item again. To be used in the item search function
		item_new_entity //assign the spawn function	
	},
	{
		"item_drumstick", //name  (Name as listed in the .Level file for the World.  Since the WORLD is the one spawning us
		"item_drumstick", //name of the item again. To be used in the item search function
		item_new_entity //assign the spawn function	
	},
	{
		"cave_test", //name
		"defs/cave_test.def", //name of the def file
		object_new_entity //assign the spawn function
	},
	{
		"npc_skeleton_1", //name
		"defs/npc_skeleton1.def", //name of the def file
		npc_new_entity //assign the spawn function
	},
	{
		"npc_wall_2", //name
		"defs/npc_wall2.def", //name of the def file
		npc_new_entity //assign the spawn function
	},*/
	{0}
};

/*Entity* spawn_entity_from_json(SJson* item) {
	const char* name;
	GFC_Vector2D position = { 0 };
	
	if (!item) return NULL;
	name = sj_object_Get_string(item, "name");
	if (!name) return NULL;
	sj_object_get_vector2d(item, "spawn_Position", &position);
	return spawn_entity(name, position);
	//SOMEONE ELSE IT GOING TO HAVE TO FREE  !!! ?
}*/

//WAIT WAIT OHH NO  hold on.  THIS JSon file is NOT my def file.  It's ANOTHER JSON file that's essentially a LIST of things to spawn!!!!!! ohhh
/*GFC_List* spawn_entity_list(SJson* entityList) {
	int i, c;
	SJson* item;
	GFC_List* list;
	if (!entityList) return NULL;
	list = gfc_list_new();
	if (!list) return NULL;
	/*c = arraucount;
		for (i = 0; i, c) {
			item = sj_array_nth()
				if (!item) continue;
			ent = spawn_entity_from_json(item);

			if (ent)  gfc_list_append(list, ent);

		}

}*/

//This function is an artifact from my 2D game.  Since it used a tile system, I made specific tiles dedicated to spawning specific types of entities. This function matches the ENT_Type to the tile's number
/*GFC_Vector2D find_entity_spawn_location(const char* name, GFC_List* spawn_coords) {
	//raaaghhghg  how do I do this
	int i, c;
	int type;
	GFC_Vector3D *coord;
	GFC_Vector2D ret_vec;
	c = gfc_list_count(spawn_coords);
	
	
	//get the type of the entity.  since we're only dealing with 1 Ent at a time
	type = get_entity_type_by_name(name);
	if (type < 0) {
		slog("Could not find the ETT Type for entity '%s'.\nReturning default spawn location",name);
		return gfc_vector2d(-1, -1);
	}
	
	//iterate through spawn_coords.
	
	//compare the   .z value of the   spawn_coord[i]  with  the ETT Type of the Entity.  So that  Monsters spawn on 5's.  Items spawn on 6's (or 7's?)
	for (i = 0; i < c; i++) {
		coord = gfc_list_get_nth(spawn_coords, i);
		if (type == ETT_monsters) {
			//slog("Monster Found.");		//Jlog
			if (coord->z == 5) { 
				//slog("Coordinate IS 5"); 
				
				//Remember to return the location as soon as  (??)   
					//ooooooorrrr  I could make :skull:  YET ANOTHER list..  because of procedural generation . ?  wait wai.  nonono Proced. is just gonna place a SINGLE 5 randomly in my map for me.
				//yeah.  I don't want to make a list of "Possible 5's to choose from"  I think I can just do that ^^ instead .
				//return  gfc_vector3dxy((*coord)) ;

				//slog("Coordinate IS 5");

				ret_vec = gfc_vector3dxy((*coord));
				slog("The length of the list is %i  before deleting. And we're on iteration %i", c, i);
				gfc_list_delete_nth(spawn_coords, i);
				i--; //DECREMENT i  since gfc list does a WONDERFUL job of shifting everything over.  _I_ must shift over on my end as well so that I'm not skipping over what I need
				c = spawn_coords->count;
				//slog("The length of the list AFTER deleting something is %i. We're now supposed to be on iteration %i", c, i );

			}
			//else { slog("What the fuck coord is NOT equal to 5... it is instead: %f",coord->z); }
			
		}
		else if (type == ETT_item) {
			//slog("Item found");		//Jlog
			if (coord->z == 6) {
				//slog("Coordinate IS 6");

				ret_vec = gfc_vector3dxy((*coord)); 
				//slog("The length of the list is %i  before deleting. And we're on iteration %i", c, i);
				gfc_list_delete_nth(spawn_coords, i);
				i--; //DECREMENT i  since gfc list does a WONDERFUL job of shifting everything over.  _I_ must shift over on my end as well so that I'm not skipping over what I need
				c = spawn_coords->count;
				//slog("The length of the list AFTER deleting something is %i. We're now supposed to be on iteration %i", c, i );

	//IT WORKED!  BY ARCEUS I AM SO GOOD AT MY JOB

				return ret_vec;		//hmmm.   play around with removing coords from the list once they've been spawned on ?

			}
			//else { slog("What the fuck coord is NOT equal to 5... it is instead: %f", coord->z); }
		}

		else if (type == ETT_cave) {
			//slog("Cave found");		//Jlog
			if (coord->z == 7) {
				//slog("Coordinate IS 7");

				ret_vec = gfc_vector3dxy((*coord)); 
				//slog("The length of the list is %i  before deleting. And we're on iteration %i", c, i);
				gfc_list_delete_nth(spawn_coords, i);
				i--; //DECREMENT i  since gfc list does a WONDERFUL job of shifting everything over.  _I_ must shift over on my end as well so that I'm not skipping over what I need
				c = spawn_coords->count;
				//slog("The length of the list AFTER deleting something is %i. We're now supposed to be on iteration %i", c, i );

		//IT WORKED!  BY ARCEUS I AM SO GOOD AT MY JOB

				return ret_vec;		//hmmm.   play around with removing coords from the list once they've been spawned on ?

			}
			//else { slog("What the fuck coord is NOT equal to 7... it is instead: %f", coord->z); }
		}

		else if (type == ETT_NPC) {
			//slog("NPC found");		//Jlog
			if (coord->z == 8) {
				//slog("Coordinate IS 8");

				ret_vec = gfc_vector3dxy((*coord));
				//slog("The length of the list is %i  before deleting. And we're on iteration %i", c, i);
				gfc_list_delete_nth(spawn_coords, i);
				i--; //DECREMENT i  since gfc list does a WONDERFUL job of shifting everything over.  _I_ must shift over on my end as well so that I'm not skipping over what I need
				c = spawn_coords->count;
				//slog("The length of the list AFTER deleting something is %i. We're now supposed to be on iteration %i", c, i );

		//IT WORKED!  BY ARCEUS I AM SO GOOD AT MY JOB

				return ret_vec;		//hmmm.   play around with removing coords from the list once they've been spawned on ?

			}
			//else { slog("What the fuck coord is NOT equal to 8... it is instead: %f", coord->z); }
		}

	}
	

	//else
	return gfc_vector2d(-1, -1);   //maintain the way defualt_position  is (-1, -1)
}*/

//iterate through the bigass list up ^ there
Entity* spawn_entity(const char* name, GFC_Vector4D position) {
	//string compare functions don't check for NULL
	if (!name) { slog("Spawn failed. No name provided"); return NULL; }
	int i;
	// For every entry in our spawn list up^^ there:
	for (i = 0; spawn_list[i].name != NULL; i++) { //the 0 @ the end of our list kinda stands for the name.  that name == NULL
		// Note: Using Length compare instead of normal strcmp bc:
		if (gfc_strlcmp(spawn_list[i].name, name) == 0) { //his stcmp funciton comes with a little side effect.  Will match the first Substring. But also matches the length, if the length of the strings are not the same, it will not return as matching
			if (spawn_list[i].spawn) { //If the entry in the list has a spawn function:
				slog("Spawning entity %s", name);   //Jlog
				return spawn_list[i].spawn(position, spawn_list[i].defFile);  //calling the function AT the memory address of our (function) pointer :D
			}
		}
		
	}
	slog("Entity '%s' not found in entity list", name);
	return NULL;  //default case.
}

//end of file