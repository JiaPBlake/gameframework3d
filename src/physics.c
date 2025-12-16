#include <stdlib.h>
#include <math.h>

#include "simple_logger.h"

#include "physics.h"


/*
Notes


A quaternian,  as it exists in (EITHER) the form:
	cos(angle) + sin(angle)*n^hat	"Angle form"
		OR
	w + xi +yj + zk					"Multiplied-out 4D vector"

  IS!!! A ROTATION  it just is.    *And note that both forms are mathematically exactly equivalent. I'm just storing them differently


To

*/



 //So these guys will bs used to rotate. While the 4D vectors will be used to multiply.. ig
Quaternion jb_quaternion(GFC_Vector3D axis, float angle) {
	Quaternion newQ = { 0 };
	gfc_vector3d_copy(newQ.normalVector, axis);
	newQ.angle = angle;

	newQ.quaternion = jb_quaternion_vector(axis, angle);
	return newQ;
}

void quaternion_set_axis_from_angles(Quaternion *quat, float alpha, float beta) {
	quat->normalVector.x = cosf(beta) * cosf(alpha);
	quat->normalVector.y = cosf(beta) * sinf(alpha);
	quat->normalVector.z = sinf(beta);
	gfc_vector3d_normalize(&quat->normalVector);

	quat->quaternion = jb_quaternion_vector(quat->normalVector, quat->angle);
}


// I've looked over this formula 50 fucking times I know that it's right .  What I DON'T FUCKING KNOW  is why this shit is different from quat multiplication..

// like.. I think we just have to have some fundamental mfing misunderstandings here. Because YOU TOLD ME that to "convert a point to a quat" I don't have to do the half angle shit
GFC_Vector4D hamilton_product(GFC_Vector4D quat1, GFC_Vector4D quat2) {
	GFC_Vector4D result = { 0 };

	result.w = quat1.w*quat2.w - quat1.x*quat2.x - quat1.y*quat2.y - quat1.z*quat2.z;
	result.x = quat1.w*quat2.x + quat1.x*quat2.w + quat1.y*quat2.z - quat1.z*quat2.y;
	result.y = quat1.w*quat2.y - quat1.x*quat2.z + quat1.y*quat2.w + quat1.z*quat2.x;
	result.z = quat1.w*quat2.z + quat1.x*quat2.y - quat1.y*quat2.x + quat1.z*quat2.w;
	return result;
}

void jb_quaternion_rotate_point(GFC_Vector4D quatVec, GFC_Vector3D point, GFC_Vector3D* out) {
	if (!out) {
		slog("The provided out vector points to NULL");
		return;
	}
	quaternion_normalize(&quatVec);
	//GFC_Vector4D quatVec = jb_quaternion_vector(quat.normalVector, quat.angle);  //Back when the first parameter was a Quaternion struct..
	GFC_Vector4D quatConj = { 0 };
	quatConj.w = quatVec.w;
	quatConj.x = -quatVec.x;
	quatConj.y = -quatVec.y;
	quatConj.z = -quatVec.z;

	GFC_Vector4D newPoint = { 0 };
	newPoint.w = 0;
	newPoint.x = point.x;
	newPoint.y = point.y;
	newPoint.z = point.z;
	
	GFC_Vector4D result = { 0 };
	result = hamilton_product(quatVec, newPoint);
	result = hamilton_product(result, quatConj);
	// By this point,  multipying by the conjugate should have canceled out result's .w component

	out->x = result.x;
	out->y = result.y;
	out->z = result.z;
}

//Note: The angle should be in Radians
// Note: This SHOULD, in fact, be a Unit Quaternion.   See https://liorsinai.github.io/mathematics/2021/12/03/quaternion-3#:~:text=powers%20with%20quaternions.-,Rotations%20with%20quaternions,-Finally%2C%20we%20have
GFC_Vector4D jb_quaternion_vector(GFC_Vector3D axis, float angle) {
	GFC_Vector4D q = { 0 };
	//gfc_vector3d_normalize(&axis); //normalize it, just in case it isn't already

	float sinOfAngle = sinf((angle)*0.5); //Remember, it has to be the angle divided in half
	q.w = cosf((angle) * 0.5);
	q.x = sinOfAngle * axis.x;
	q.y = sinOfAngle * axis.y;
	q.z = sinOfAngle * axis.z;
	quaternion_normalize(&q);

	return q;
}


void quaternion_normalize(GFC_Vector4D* quatToNorm) {
	float M;
	if (!quatToNorm) return;
	M = gfc_vector4d_magnitude(*quatToNorm);
	if (M == 0.0f) return;

	M = 1 / M;
	quatToNorm->x *= M;
	quatToNorm->y *= M;
	quatToNorm->z *= M;
	quatToNorm->w *= M;
}


// Thanks to this website https://www.thepulsar.be/article/quaternion-based-rotations/#:~:text=That%20way%2C%20the%20previous%20equation  for the simplified formula for multiplication
// This paper says the same thing: https://www.songho.ca/math/quaternion/quaternion.html
void jb_quaternion_multiply(GFC_Vector4D *output, GFC_Vector4D quat1, GFC_Vector4D quat2) {
	GFC_Vector4D resultantQuat = { 0 };
	// Since we write quaternions to be the sum of a scaler  (q.w)  + a vector (q.x + q.y + q.z):

	// w1*w2 -  THE DOT PRODUCT of v1*v2
	float dotProd = 0;

	GFC_Vector3D q1Vec = gfc_vector4dxyz(quat1);
	GFC_Vector3D q2Vec = gfc_vector4dxyz(quat2);
	GFC_Vector3D crossProd = { 0 };
	GFC_Vector3D q1Scaled = { 0 };
	GFC_Vector3D q2Scaled = { 0 };
	gfc_vector3d_scale(q1Scaled, q1Vec, quat2.w);  // each vector portion scaled by the opposite's W value
	gfc_vector3d_scale(q2Scaled, q2Vec, quat1.w);

	dotProd = gfc_vector3d_dot_product(q1Vec, q2Vec);
	resultantQuat.w = quat1.w * quat2.w - dotProd;
	
	gfc_vector3d_cross_product(&crossProd, q1Vec, q2Vec);
	resultantQuat.x = q1Scaled.x + q2Scaled.x + crossProd.x;
	resultantQuat.y = q1Scaled.y + q2Scaled.y + crossProd.y;
	resultantQuat.z = q1Scaled.z + q2Scaled.z + crossProd.z;


	// Trying to fix my weird mfing gimble-lock problem...  Putting a pin in this bc I just don't think writing out the WHOLE formula will change anything
	/* //it's the same fucking thing, I still have the problem
	resultantQuat.w = quat1.w * quat2.w - quat1.x * quat2.x - quat1.y * quat2.y - quat1.z * quat2.z;
	resultantQuat.x = quat1.w * quat2.x + quat1.x * quat2.w + quat1.y * quat2.z - quat1.z * quat2.y;
	resultantQuat.y = quat1.w * quat2.y + quat1.y * quat2.w + quat1.z * quat2.x - quat1.x * quat2.z;
	resultantQuat.z = quat1.w * quat2.z + quat1.z * quat2.w + quat1.x * quat2.y - quat1.y * quat2.x;
	*/

	//resultantQuat = hamilton_product(quat1, quat2);   // like.. .this works better than swapping hamilton for quat_multiply.. 'cause then THAT just fucks up the god damn camera

	output->x = resultantQuat.x;
	output->y = resultantQuat.y;
	output->z = resultantQuat.z;
	output->w = resultantQuat.w;	


	quaternion_normalize(output);
}


void quaternion_rotate(GFC_Vector4D* quatToRotate, GFC_Vector3D axisKeys, float degrees) {
	GFC_Vector4D delta;

	delta = jb_quaternion_vector(axisKeys, degrees);
	jb_quaternion_multiply(quatToRotate, *quatToRotate, delta);
	quaternion_normalize(quatToRotate);
}

// This shit probably DO NOT work :sob: don't bother looking at it
Quaternion jb_quaternion_from_quaternion_vector(GFC_Vector4D quatVector) {
	Quaternion newQ = { 0 };
	newQ.angle = (acosf(quatVector.w)) * 2; //Undo the cos(theta/2) to get the angle
	GFC_Vector3D normal = { 0 };
	// catch identity quaternions:   https://danceswithcode.net/engineeringnotes/quaternions/quaternions.html#:~:text=There%20is%20one%20special%20case%20in%20which
	if (newQ.angle > 0.999) {
		newQ.angle = 0;
		normal = gfc_vector3d(1,0,0);

		gfc_vector3d_copy(newQ.normalVector, normal);
		return newQ; //lowkey no idea if I did the math for this right, let's hope so
	}
	
	
	float sinOfAngle = sin(newQ.angle * 0.5);
	normal.x = (quatVector.x / sinOfAngle);
	normal.y = (quatVector.y / sinOfAngle);
	normal.z = (quatVector.z / sinOfAngle);

	gfc_vector3d_copy(newQ.normalVector, normal);
	return newQ; //lowkey no idea if I did the math for this right, let's hope so
	//pretty sure I did
}


