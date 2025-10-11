#include "simple_logger.h"
#include "gfc_text.h"

#include "monster.h"


void monster_think(Entity* self);


Entity* monster_spawn(GFC_Vector3D position, GFC_Color color) {
	Entity* self;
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


	self->think = monster_think;

	return self;
}


void monster_think(Entity* self) {
	if (!self) return;
	if (fabs(self->position.z) > 10) {
		self->position.z = 0;
	}
	self->rotation.z += 0.2;
}


// eof