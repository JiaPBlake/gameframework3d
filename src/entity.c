#include "simple_logger.h"

#include "entity.h"

typedef struct {
	Entity* entity_list;
	Uint32 entity_max;

}EntitySystem;

static EntitySystem entity_system = { 0 };


// Forward declaration of clean-up related functions
void entity_system_close();
void entity_think(Entity* ent);

Entity* entity_new() {
	int i;

	if (entity_system.entity_list) {
		for (i = 0; i < entity_system.entity_max; i++) {
			if ( !entity_system.entity_list[i]._inuse ) {
				//Set all the defaults   (We will generate the Matrix on a per-usage basis)
				entity_system.entity_list[i]._inuse = 1;
				// NEED some color
				entity_system.entity_list[i].color = GFC_COLOR_WHITE;  //therwise it's transparent I think
				entity_system.entity_list[i].scale = gfc_vector3d(1, 1, 1); //scale MUST be 1 obvi, 'cause.. 0 scale doesn't show

				//Newly added Week 6 - Oct 9
				entity_system.entity_list[i].doGenericUpdate = 0; //1 as in do NOT update

				return &entity_system.entity_list[i];
			}
		}
	}
	return NULL;
}


void entity_free(Entity* ent) {
	if (!ent) return;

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

// Remember.  Passing an array data point around is ESSENTIALLY a pointer.  and since matrices are just 2d arrays,,,!!
void entity_draw(Entity* ent, GFC_Vector3D lightPos, GFC_Color lightColor) {
	GFC_Matrix4 modelMat;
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
}


//WORLD COLLLISION:
	//which means entity now needs to know what World is.
Uint8 entity_get_floor_position(Entity* entity, World *world, GFC_Vector3D *contactPoint)
{


}



/**
 * @brief: Draw all the entities in the system  (J note:  I want to have a _toBeDrawn flag, I think.. perhaps that would be nice?)
*/
void entity_system_draw_all(GFC_Vector3D lightPos, GFC_Color lightColor) {
	int i;
	if (entity_system.entity_list) {
		for (i = 0; i < entity_system.entity_max; i++) {
			if ( entity_system.entity_list[i]._inuse ) {
				entity_draw(&entity_system.entity_list[i], lightPos, lightColor);
			}
		}
	}
}


void entity_think(Entity* ent) {
	if (!ent) return;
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


void entity_update(Entity* ent) {
	if (!ent) return;
	if (!ent->update) return;

	//all the generic update
	if (ent->doGenericUpdate) {
		gfc_vector3d_add(ent->position, ent->position, ent->velocity);
	}

	ent->update(ent); //CALL it's specific think function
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



/* e o f*/
