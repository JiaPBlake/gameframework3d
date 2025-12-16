#include "simple_logger.h"

#include "gfc_input.h"

#include "gf2d_mouse.h"


#include "camera_entity.h"

Uint8 _moving;

void camera_entity_free(Entity* self);

void camera_entity_think_fly(Entity* self);
void camera_entity_update_fly(Entity* self);

typedef struct {
	Entity* target;

	// Possibly ?:
	float followHeight;
	float followDistance;
	float angle;
	float vangle; //for content editor
	float speed;  //for content editor

	float turn;  // For a data-driven turn value
	//let's fucking go baby. realistic flying camera:
	GFC_Vector3D direction; //To store when I set it in the think function from the mouse state..?
	GFC_Vector3D forward;
	GFC_Vector3D up;		// R x F   -- Right-hand rule, baby :)   Thumb cross Pointer gives you Middle
	GFC_Vector3D right;		// F x U

	// Up generally is going to update less than Right.   Really, we only *HAVE* to update Up when Forward BECOMES my Up vector.
	// Meanwhile,  it's best if we keep Right updated every single frame.   So, what I'm trying to say is:
	// The order of operations here will be:  1) NewForward.  2) Use Up:  F x U = new_Right.  3) Get new Up using new Right: F X R = U  (I.. actually don't know the order of ops here, but.. FUCK IT!

	GFC_Vector3D angle_vector;
	// Where MY ANGLE_VECTOR  will store the angle (in radians) to rotate as such:
	//  angle_vec.x = rotation about my RIGHT	( ; Up & Down arrow keyes)
	//  angle_vec.y = rotation about my FORWARD  (Roll; Q & E)
	//  angle_vec.z = rotation about my UP		( ; Left & Right arrow keys)

	float alpha; // To rotate my Quaternion's Normal across the +z axis.  +alpha goes CounterClockwise
	float beta;	// To rotate my Quaternion's Normal across the +x axis
	Quaternion myQuat; //uhh  Normally I'm just gonna wanna rotate my BY right axis soo. Make data->myQuat.normalVector = data->right



}CameraEntityData;

void camera_ent_add_on_flying(Entity* self, CameraEntityData* data);

void camera_entity_free(Entity* self) {
	CameraEntityData* data;
	if ((!self) || (!self->data) ) {
		return;
	}

	data = self->data;

	//Clean up the data here.

	free(data);  //free the pointer itself bc we malloc'ed it
	self->data = NULL; //Set it to null incase we try to use it again. We don't want to accidentally access garbage data
}


void camera_set_speed(Entity* self, float speed) {
	CameraEntityData* data;
	if ((!self) || (!self->data)) return;
	data = self->data;

	data->speed = speed;
}

/*

gfc_vector3d_angles(data->direction, &angle);

angles will report my angle -- IN RADIANS from only the X and Z axes.  bc Y is.. just hte same as X really
   where an angle of 0 is along the positive axist consistent with his coordinate plane
   so it goes from 0 to 6.28 (idk why X is negative tho lol)

*/

//This one was when data->target was just a vector
/*void camera_entity_think(Entity* self) {
	float move = 5;
	float turn = 0.01;		//The rate at which I turn
	float pitch = 0;		//Pan up and down will be my Pitch
	float yaw = 0;			//Pan left and right will be my Yaw

	GFC_Vector3D movement = { 0 };
	GFC_Vector3D dir = { 0 };

	CameraEntityData *data;
	if ((!self) || (!self->data)) return;
	data = self->data;

	//Movies:
	if (gfc_input_command_down("walkforward")) {
		slog("FORWARD PRESSED");
		movement.y -= move;
	}
	if (gfc_input_command_down("walkbackward")) { //wait no this checks out actually. I just happen to be LOOKING in the negative y direction.
		//slog("BACK PRESSED");
		movement.y += move;
	}
	if (gfc_input_command_down("walkright")) {
		//slog("RIGHT PRESSED");
		movement.x -= move;
	}
	if (gfc_input_command_down("walkleft")) {
		//slog("LEFT PRESSED");
		movement.x += move;
	}

	if (gfc_input_command_down("jump")) {
		//slog("FORWARD PRESSED");
		movement.z += move;
	}
	if (gfc_input_command_down("crouch")) {
		//slog("FORWARD PRESSED");
		movement.z -= move;
	}

	/*
	//yeee SCALING was the problem.  Because we initialize direction to 0 !!  And so I'm scaling 0 :/
	gfc_vector3d_scale(dir, dir, movement.y); //because we wanna move in that direction teehee
	gfc_vector3d_add(self->position, self->position, dir);
	gfc_vector3d_add(data->target, data->target, dir);

	
	//This block made me LOOK in the direction I moved.  which wasn't quite what I needed
	//gfc_vector3d_add(self->position, self->position, movement);
	//gfc_vector3d_add(data->target, self->position, movement);

	gfc_vector3d_add(dir, dir, movement);
	gfc_vector3d_normalize(&dir);
		//gfc_vector3d_rotate_about_z(&dir, GFC_HALF_PI); //This rotates the XY axes by 90.  I don't want this :thonk: 
	//Update movement:  (AND the direction I'm looking: target)
	gfc_vector3d_add(self->position, self->position, dir);
	gfc_vector3d_add(data->target, data->target, dir);
	//Where my data->target is THE DIRECTION I'M LOOKING.essentially.   Hence why it's a unit vetor!

	//Lookies:
	if (gfc_input_command_down("panleft")) {
		yaw -= turn;
	}

	if (gfc_input_command_down("panright")) {
		yaw = turn;
	}
	if (gfc_input_command_down("panup")) {
		pitch += turn;
	}
	if (gfc_input_command_down("pandown")) {
		pitch -= turn;
	}

	if (pitch) {
		//I want my direction to go up
		data->target.z += pitch;
	}

	if (yaw)
	{
		gfc_vector3d_sub(dir, data->target, self->position);
		slog("dir pre: %f,%f,%f", data->target.x, data->target.y, data->target.z);
		gfc_vector3d_rotate_about_z(&dir, yaw);  //I think it's becaues this function rotates about an angle starting from +x axis... and my yaw isn't guaranteed to be that
		gfc_vector3d_add(data->target, self->position, dir);
		slog("dir pos: %f,%f,%f", data->target.x, data->target.y, data->target.z);
	}

	//if( /gfc_vector3d_compare(data->target, data->target)/ movement.y != 0 || movement.x != 0)
	gf3d_camera_look_at(data->target, &self->position);

	//data->position.z = data->target->position.z

}

Entity* camera_entity_spawn(GFC_Vector3D position, GFC_Vector3D target) {
	GFC_Vector3D dir = { 0 };
	CameraEntityData* data;
	Entity* self;
	self = entity_new();
	if (!self) return NULL;

	data = gfc_allocate_array(sizeof(CameraEntityData), 1);
	if (!data) {
		entity_free(self);
		slog("Cannot allocate Camera Entity Data. Not spawning");
		return NULL;
	}
	self->think = camera_entity_think;
	self->free = camera_entity_free;
	self->position = position;
	slog("My Camera Entity' Y position is: %f",position.y);

	gfc_vector3d_sub(dir, target, position);
	gfc_vector3d_normalize(&dir);
	gfc_vector3d_add(target, position, dir);
	//Look in that direction:
	gf3d_camera_look_at(target, &self->position);

	//self->position = position;
	data->target = target;
	data->angle = GFC_PI;
	data->followDistance = 10;
	data->followHeight = 5;
	self->data = data;

	return self;
}
*/

void camera_entity_think(Entity* self) {
	GFC_Vector3D dir = { 0 };

	CameraEntityData* data;
	if ((!self) || (!self->data)) return;
	data = self->data;

	self->acceleration_vector = gfc_vector3d(0, 0, 0);
	_moving = 0;
	if (gfc_input_command_down("walkforward")) {  //World Forward = +Y  Camera Forward is facing -Y
		self->acceleration_vector.y = -self->acceleration;
		_moving = 1;
		//slog("Camera's acceleration vector now has values:\nx: %f, y: %f, z: %f", self->acceleration_vector.x, self->acceleration_vector.y, self->acceleration_vector.z);
	}
	else if (gfc_input_command_down("walkbackward")) { //wait no this checks out actually. I just happen to be LOOKING in the negative y direction.

		self->acceleration_vector.y = self->acceleration;
		_moving = 1;
	}
	else {
		self->acceleration_vector.y = 0;
	}
	if (gfc_input_command_down("walkright")) {
		self->acceleration_vector.x = -self->acceleration;
		_moving = 1;
	}
	else if (gfc_input_command_down("walkleft")) {
		self->acceleration_vector.x = self->acceleration;
		_moving = 1;
	}
	else {
		self->acceleration_vector.x = 0;
	}

	// This block, primarily, is the one that's going to change once I implement gravity  (WHICH IS DIFFERENT FOR FLYING VS NOT FLYING LMFAO)
	if (gfc_input_command_down("jump")) {
		self->acceleration_vector.z = self->acceleration;
		_moving = 1;
	}
	else if (gfc_input_command_down("crouch")) {
		self->acceleration_vector.z = -self->acceleration;
		_moving = 1;
	}
	else {
		self->acceleration_vector.z = 0;
	}




	//Lookies:
	if (gfc_input_command_down("panleft")) {
		data->angle += data->turn;
	}
	else if (gfc_input_command_down("panright")) {
		data->angle -= data->turn;
	}
	gfc_angle_clamp_radians(&data->angle);

	if (gfc_input_command_down("panup")) {
		data->vangle -= data->turn;
	}
	else if (gfc_input_command_down("pandown")) {
		data->vangle += data->turn;
	}

	gfc_angle_clamp_radians(&data->vangle);

}

// Being repurposed for the content editor
void camera_entity_update(Entity* self) {
	CameraEntityData* data;
	if ((!self) || (!self->data)) return;
	data = self->data;
	
	float speed = 0;
	gfc_vector3d_add(self->velocity, self->velocity, self->acceleration_vector);
	if(_moving)
	//slog("Velocity is has values:\nx: %f, y: %f, z: %f", gfc_vector3d_to_slog(self->velocity));
	speed = gfc_vector3d_magnitude(self->velocity); //.. fuck. Yeah there's no way to avoid doing square root here
	if (speed > data->speed) {
		speed = data->speed;
	}
	//if I'm not moving I want my velocity to slow down
	if (!_moving) {
		speed -= data->speed; // Change my speed so that eventually I get down to 0!! :D
		if (speed < 0) speed = 0;
	}

	gfc_vector3d_normalize(&self->velocity);
	gfc_vector3d_scale(self->velocity, self->velocity, speed);

	gfc_vector3d_add(self->position, self->position, self->velocity);

	//	==================== DIRECTION  =============
	data->direction = gfc_vector3d(0, -1, 0);
	gfc_vector3d_normalize(&data->direction);
	gfc_vector3d_rotate_about_z(&data->direction, data->angle);
	gfc_vector3d_rotate_about_x(&data->direction, data->vangle);

	gfc_vector3d_add(data->direction, data->direction, self->position);
	gf3d_camera_look_at(data->direction, &self->position);

	/*  Very first funciton -- for player
	GFC_Vector3D offset_Behind = {0};
	CameraEntityData* data;
	if ((!self) || (!self->data)) return;
	data = self->data;

	offset_Behind = gfc_vector3d(0, 1, 0); //initialize to be in the +y direction (will not matter. Because we're rotating it all about the xy plane anyway)

	gfc_vector3d_rotate_about_z(&offset_Behind, data->angle);
	gfc_vector3d_scale(offset_Behind, offset_Behind, data->followDistance); //Scale the offset_Behind so it's followDistance AWAY from my entity
	offset_Behind.z = data->followHeight;
	gfc_vector3d_add(self->position, offset_Behind, data->target->position);
	gf3d_camera_look_at(data->target->position, &self->position); //nearly forgot this line when I moved the offset_Behind code from Think into Update lol
	*/
}


// consider adding a filename here to data drive the values for turning the camera  (which means I have to add such a thing to my Data struct)
Entity* camera_entity_spawn(Entity *target, const char* defFile) {
	CameraEntityData* data;
	Entity* self;
	self = entity_new();
	if (!self) return NULL;

	data = gfc_allocate_array(sizeof(CameraEntityData), 1);
	if (!data) {
		entity_free(self);
		slog("Cannot allocate Camera Entity Data. Not spawning");
		return NULL;
	}
	if(target){
		gfc_line_cpy(self->name, "Camera_Entity");
	}
	else {
		gfc_line_cpy(self->name, "Content_Editor_Camera_Entity");
	}
	self->think = camera_entity_think_fly;
	self->update = camera_entity_update_fly;
	self->data_free = camera_entity_free;
	self->position = gfc_vector3d(0,50,50);	

	//Set all the data values
	data->target = target;
	data->angle = 0;
	data->turn = 0;	//Clean this up later.  turn IS just angle... but right now I want to separate the janky working code I had for the midterm  frommy new Flying camera code
	SJson* json;
	json = sj_load(defFile);
	if (json) {
		sj_object_get_float(json, "turn", &data->turn);
		sj_object_get_float(json, "followDistance", &data->followDistance);
		sj_object_get_float(json, "followHeight", &data->followHeight);
		sj_object_get_float(json, "acceleration", &self->acceleration);
	}
	else { //default values
		data->followDistance = 40;
		data->followHeight = 15;
	}
	sj_free(json);
	
	if (data->target) {
		self->position.y = data->target->position.y + data->followDistance;
		self->position.z = data->followHeight;
		//slog("My Camera Entity's Y position is: %f\nWhile my target, %s, Y position is: %f", self->position.y, target->name, data->target->position.y);

		//Look in that direction:
	
		gf3d_camera_look_at(target->position, &self->position);

		camera_ent_add_on_flying(self, data);
	}
	//set MY data  to be the CameraEntityData pointer
	self->data = data;
	return self;
}

// =========================================================================================================================================================

// Because I don't wanna FUCK UP my current spawn function or anything
void camera_ent_add_on_flying(Entity *self, CameraEntityData* data) {
	// Resets
	data->angle_vector = gfc_vector3d(0, 0, 0); // No rotation
	
	// Reset my position to immediately be behind the player
	GFC_Vector3D offset_Behind = { 0 };
	offset_Behind = gfc_vector3d(0, 1, 0); //Positive y so I'm out of the screen
	gfc_vector3d_scale(offset_Behind, offset_Behind, data->followDistance);
	gfc_vector3d_add(self->position, offset_Behind, data->target->position);

	// Initialization
	gfc_vector3d_sub(data->direction, data->target->position, self->position);
	gfc_vector3d_normalize(&data->direction); // at this point,  upon spawn, this is essentially my Forward
	data->forward = data->direction; // Really, this should automatically be (0, -1, 0)
	//slog("My camera's forward vector has values:  x:%f, y:%f, z:%f", gfc_vector3d_to_slog(data->forward)); //Jlog
	data->up = gfc_vector3d(0, 0, 1);
	// Right vector we can always re-calculate. Because forward is going to be moving a LOTT.
	//data->right = gfc_vector3d(1, 0, 0); //Just hardcode initialize this
	gfc_vector3d_cross_product(&data->right, data->forward, data->up);	

	gfc_vector3d_copy(data->myQuat.normalVector, data->right);
	//slog("My camera's right vector is:  x:%f, y:%f, z:%f", gfc_vector3d_to_slog(data->right));  //Jlog
	//slog("My Quat's normal axis is thus: x:%f, y:%f, z:%f", gfc_vector3d_to_slog(data->myQuat.normalVector));  //Jlog
	self->quatVec = jb_quaternion_vector(data->myQuat.normalVector, data->myQuat.angle);
}

GFC_Vector3D get_camera_forward(Entity* camera) {
	CameraEntityData* data;
	if ((!camera) || (!camera->data)) return;
	data = camera->data;
	return data->forward;
}

Quaternion get_camera_quaternion_struct(Entity* camera) {
	CameraEntityData* data;
	if ((!camera) || (!camera->data)) return;
	data = camera->data;
	return data->myQuat;
}

// Ok.  Please note that:   the logic used to pan around using the arrow keys
// is different from the logic I have to come up with for the camera to simply mimic the player's front-facing rotation.
	//Matter of fact,, I'm gonna be doing Mouse-based looking movement,  so focus on the camera first, and then figure out how to rotate the dang agumon later
void camera_entity_think_fly(Entity* self) {
	//GFC_Vector2D mouseDiff = {0};
	CameraEntityData* data;
	if ((!self) || (!self->data)) return;
	data = self->data;

	/* // I instead sync with the player now.  Although, this works fine.  I would just have to make sure I update the turn value in BOTH def files
	//Lookies:
	if (gfc_input_command_down("panleft")) {
		//data->alpha += data->turn;

		//When I pan left,  my ->right vector is going to rotate about my up.
		data->angle_vector.z += data->turn;
	}

	else if (gfc_input_command_down("panright")) {
		//data->alpha -= data->turn;
		data->angle_vector.z -= data->turn;
	}
	
	if (gfc_input_command_down("rollLeft")) {
		data->angle_vector.y -= data->turn;
	}

	else if (gfc_input_command_down("rollRight")) {
		data->angle_vector.y += data->turn;
	}

	//Up and down is changing the angle
	if (gfc_input_command_down("panup")) {
		data->angle_vector.x += data->turn;
		//data->myQuat.angle += data->turn;
	}
	else if (gfc_input_command_down("pandown")) {
		data->angle_vector.x -= data->turn;
	}

	//quaternion_set_axis_from_angles(&data->myQuat, data->alpha, data->beta);	
	// this :|  fucking shit doesn't wanna work so. guess I'll explode myself.
	/*
	I - actually. No, this makes some sense..ofc this doesn't work. Go to the website right now and look at what happens when you change Alpha.
		It doesn't achieve what I want to achieve..   I can't  LOOK TO THE RIGHT  by changing my axis !!! that's not how that works.

		So yeah. instead of alpha beta,  I'm gonna just use Quaternion multiplication (with Euler angles or.. whatever.)
	*/



	if (gfc_input_command_down("log")) {
		//slog("The angle associated w/ dir is\n  x: %f, y: %f, z: %f", angle.x, angle.y, angle.z);
		//slog("The angle associated w/ dir is\n  x: %f, y: %f, z: %f", gfc_vector3d_to_slog(angle));
		//slog("\nMy Right vector OLD is = x: %f, y: %f, z: %f", gfc_vector3d_to_slog(data->right));
		//slog("\nMy angle_vector is = x: %f, y: %f, z: %f", gfc_vector3d_to_slog(data->angle_vector));
		//slog("\nAngles alpha: %f, beta: %f", data->alpha, data->beta);
		//slog("\nMy Quaternion's normal (OLD) is = x: %f, y: %f, z: %f", gfc_vector3d_to_slog(data->myQuat.normalVector));
	}

}


// Remember. All  camera_look_at() does is:  gf3d_camera_set_rotation(angles);   so just get the angle of the Delta FROM my position:  Delta =   target - MY (camera's) Position

void camera_entity_update_fly(Entity *self) {
	CameraEntityData* data;
	if ((!self) || (!self->data)) return;
	data = self->data;
	// I am no longer relying on rotating a point around some arbitrary axis
	/*
	GFC_Vector3D newForward = { 0 };
	// if I press Up, I always want to rotate about MY RIGHT

	//gfc_vector3d_rotate_about_vector(&newForward, data->right, data->forward, data->angle_vector.x);
	// I don't understand why this thing never works
	
	//jb_quaternion_rotate_point(data->myQuat, data->forward, &newForward);
	
	//so, right now:  P =  data->forward.  I want to rotate P about the angle .x ABOUT my axis (which is my data->right), so I can get the location of the new P
	if(data->angle_vector.x!=0) {
		slog("\nMy angle_vector is = x: %f, y: %f, z: %f", gfc_vector3d_to_slog(data->angle_vector));
		//if (gfc_input_command_down("log")) {
			slog("\nForward is OLD = x: %f, y: %f, z: %f", gfc_vector3d_to_slog(data->forward));
		//}
		
		jb_quaternion_rotate_point(data->myQuat, data->forward, &newForward);
		gfc_vector3d_copy(data->forward, newForward);
		//if (gfc_input_command_down("log")) {
			slog("\nForward is NOW = x: %f, y: %f, z: %f", gfc_vector3d_to_slog(data->forward));
		//}
	}
	//Forward is the angle I want to rotate by.  Found out  new_point = q*old_point*q^-1
	
	// ================================
	//GFC_Vector3D rightInFrontOfMe = { 0 };
	//gfc_vector3d_add(rightInFrontOfMe, self->position, gfc_vector3d(0, -1, 0));
	//gfc_vector3d_add(rightInFrontOfMe, self->position, data->forward);
	// The rightInFrontOfMe approach works ! The scale of the vector does not matter, so long as the direction is proper!!
	//gf3d_camera_look_at(rightInFrontOfMe, &self->position); // it mainly works because I update the camera's position to be right behind the player every frame anyway
	
	*/

	// if it's 0 it resets .  that doesn't make any fucking sense.   //fuck this function
	/////////////////if(data->angle_vector.z)gfc_vector3d_rotate_about_vector(&data->right, data->up, data->right, (data->angle_vector.z)*GFC_RADTODEG);
	
	
	
	// I'm reseting it to, what is essentially,  the basic Euler coordinate plane every frame.
	/*self->quatVec = jb_quaternion_vector(data->myQuat.normalVector, data->myQuat.angle);

	GFC_Vector4D delta;
	GFC_Vector3D axis;

	// Z
	axis = gfc_vector3d(0, 0, 1);
	delta = jb_quaternion_vector(axis, data->angle_vector.z);
	jb_quaternion_multiply(&self->quatVec, self->quatVec, delta); // Rotate it on LOCAL z axis
	quaternion_normalize(&self->quatVec);

	// Y
	axis = gfc_vector3d(0, 1, 0);
	delta = jb_quaternion_vector(axis, data->angle_vector.y);
	jb_quaternion_multiply(&self->quatVec, self->quatVec, delta); // Rotate it on LOCAL y axis

	// X
	axis = gfc_vector3d(1, 0, 0);
	delta = jb_quaternion_vector(axis, data->angle_vector.x);
	jb_quaternion_multiply(&self->quatVec, self->quatVec, delta); // Rotate it on LOCAL x axis -- the locality I owe simple to the nature of quaternions
	//  I HAVE to multiply my current rotation, which was reset.  Using an EVER GROWING angle  that is NOT reset. I think.. that'sss why.  Right? 'cause think about it:
			//  My angle never gets reset...

	gfc_vector3d_copy(data->myQuat.normalVector, data->right);
	
	*/

	self->quatVec = data->target->quatVec;
	quaternion_rotate(&self->quatVec, gfc_vector3d(0, 0, 1), 180 * GFC_DEGTORAD);
	gf3d_camera_set_rotation_q(self->quatVec);

	if (gfc_input_command_down("log")) {
		//slog("\nMy Right Vector is NOW = x: %f, y: %f, z: %f", gfc_vector3d_to_slog(data->right));
		//slog("\nMy Quaternion's (NEW) normal is = x: %f, y: %f, z: %f", gfc_vector3d_to_slog(data->myQuat.normalVector));
	}

	// ================================		offset_Behind	
	GFC_Vector3D newPosition = { 0 };
	GFC_Vector3D offset_Behind = { 0 };
	GFC_Vector3D offset_Above = { 0 };
	//offset_Behind = gfc_vector3d(0, -1, 0); //Negative y so I'm into the screen
	offset_Behind = data->target->forward_direction;
	//gfc_vector3d_negate(offset_Behind, offset_Behind);
	gfc_vector3d_scale(offset_Behind, offset_Behind, data->followDistance);
	//offset_Above = gfc_vector3d(0, 0, 1); //go a little bit up
	offset_Above = data->target->up_direction;
	gfc_vector3d_scale(offset_Above, offset_Above, data->followHeight);

	
	gfc_vector3d_add(offset_Behind, offset_Behind, offset_Above);
	// fuck.  nvm. offset_Behind needs to be from the player's forward vector anyay
	gfc_vector3d_add(self->position, offset_Behind, data->target->position);
	gf3d_camera_set_position(self->position);

	if (gfc_input_command_down("log")) {
		slog("offsets's position is: \OFF x: %f, y: %f, z: %f", gfc_vector3d_to_slog(offset_Behind));
		slog("Player's position is: \nPLY x: %f, y: %f, z: %f", gfc_vector3d_to_slog(data->target->position));
		slog("Camera's position is: \nCAM x: %f, y: %f, z: %f", gfc_vector3d_to_slog(self->position));
	}

	
}


/*
The day has come where I'm taking notes in an IDE...

Using this website: https://liorsinai.github.io/mathematics/2021/11/05/quaternion-1-intro.html (and a little bit of 3Blue1Brown's videos as a supplemental, comforting knowledge net)
	I am learning how Quaternions work :triumph:

So, the website uses the convention of:
	Psi = Yaw -- Rotation about the UP Z-axis
	Theata = Pitch -- (up-down) rotation abotu the weird y' axis
	Phi = Roll -- rolling about your forward axis ( x'')

	And so:  The first method of rotating things us:  Using those 3 angeles, and a _particular order_ that you have to applie the transformations.
		The order being:
	Yaw-Pitch-Roll  so trident, theta, phi  :  v_new = R_phi * R_theta * R_tri * v_old  if you're using Rotation matrices...

	Buttt! There is no way to determine the (cirular) PATH that using these angles makes... you literally just have to keep adjusting the 3 angles simultaneously

	AHA!  and gimbal-lock is thus:  When the Pitch (Up/Down)  IS 90 degrees..  Yaw and Roll **switch**.
		So, take your hand. Point it forward, with your palm flat facing downwards e.g. on a table.  Turn your hand up like you're waving Hi to someone - that's a Pitch of 90*.
		Yaw WAS ONCE shaking your hand (left & right) flat across the table -- rotating about the Global Up axis.
		  But now !! when you shake your hand, the up axis you must rotate about can no longer be Global Up.  The axis HAS to move..


Ok. Quaternion time.
   An Axis and an Angle.  Apparently, there are a couple ways to calculate this representation, and quaternions happen to just be one of them.

   The interactive graph they showed actually only had 3 sliders: (1) an Alpha angle (XY plane) and (2) a Beta angle (XZ plane) to position the Normal vector
																	 and (3) the angle theta to rotate AROUND that normal (at a Unit distance away, I believe)
																	   and it's the Beta angle that makes that circle's radius smaller.

   A Quaternian (mathematical definition) is a number of the form:
	s + xi + yj + zk   ;    Where  i^2 = j^2 = k^2 = ijk  =  -1  (by the gods they're imaginary...)
							AND:  ij = k,  while ji = -k    bc, yeah order still matters.   (Part 3 says: "In general, pre-multiplication results in a CounterClockwise rotation). hence why i*j (i pre-mult onto j) goes UP to +k

	The Quaternion is calculated from the Normal vector (rotated by alpha and beta),   and Theta  as follows:
	  n-hat = cos(B)cos(a)i  +  cos(B)sin(a)j  +  (sinB)k;
	  q = cos(theta/2) + sin(theta/2)*n-hat;

	And the rotation of a vector v_old  is done like this:
	  v_new = qvq^-1   Where q^-1  is the same thing but a minus instead of a plus:  q* = cos(theta/2) - sin(theta/2)*n-hat;


And now, using 3Blue1Brown's (much shorter) video: https://youtu.be/zjMuIxRvygQ
	Imagine you want to rotate some angle about.. SOME axis.
	  First, you can define the axis simply using 3 (complex) coordinates! And, from this visualization, it seems they work just like normal :)
	  *Define it with a Unit vector, having i, j, & k components  (so, be sure to normalize it)  -- In practice for me, this would be my Forward vector, for the sake of Rolling, methinks
	  THEN, you use the angle you want to rotate by,  TO CONSTRUCT THE QUATERNION:
			***Half of the angle :)
	  q = cos(angle/2) [real part]  +  sin(angle/2) * [complex part]  just like you would in 2D, but this time we have 3 complex values bc quaternions are in 4D


	Ahh ok.  And the  v_new = qvq*   is how you find the new coordinates of a particular POINT (vector) in 3D space,  once you've rotated your object by that angle!

	hrm,,, this.. isn't exactly helping me who I can use this in CODE to prevent gimble-lock from Pitching upwards.. :/  But fuck it! Let's try some things out!
*/

//eof
