#include "simple_logger.h"

#include "entity.h"

typedef struct {
	Entity* entity_list;
	Uint32 entity_max;

}EntitySystem;

static EntitySystem entity_system = { 0 };


// Forward declaration of clean-up related functions
void entity_system_close();


Entity* entitynew() {
	int i;

	if (entity_system.entity_list) {
		for (i = 0; i = entity_system.entity_max; i++) {
			if ( !entity_system.entity_list[i]._inuse ) {
				//Set all the defaults   (We will generate the Matrix on a per-usage basis)
				entity_system.entity_list[i]._inuse = 1;
				// NEED some color
				entity_system.entity_list[i].color = GFC_COLOR_WHITE;
				entity_system.entity_list[i].scale = gfc_vector3d(1, 1, 1); //scale MUST be 1 obvi, 'cause.. 0 scale doesn't show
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
	int i;
	if (entity_system.entity_list) {
		for (i = 0; i = entity_system.entity_max; i++) {
			if ( entity_system.entity_list[i]._inuse ) {
				entity_free( &entity_system.entity_list[i] );
			}
		}
	}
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


void entity_draw(Entity* ent) {


}

/**
 * @brief: Draw all the entities in the system  (J note:  I want to have a _toBeDrawn flag, I think.. perhaps that would be nice?)
*/
void entity_system_draw_all() {
	int i;
	if (entity_system.entity_list) {
		for (i = 0; i = entity_system.entity_max; i++) {
			if ( entity_system.entity_list[i]._inuse ) {
				entity_draw(&entity_system.entity_list[i]);
			}
		}
	}
}

/**
 * @brief: Draw all the entities in the system  (J note:  I want to have a _toBeDrawn flag, I think.. perhaps that would be nice?)
*/
void entity_system_think_all();

/**
 * @brief: Draw all the entities in the system  (J note:  I want to have a _toBeDrawn flag, I think.. perhaps that would be nice?)
*/
void entity_system_update_all();




/* e o f*/
