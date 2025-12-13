#ifndef __PHYSICS_H__
#define __PHYSICS_H__

#include "gfc_vector.h"
//#include "gfc_matrix.h"

// Just a collection of extra, quaternion-based functions.

// Structure to instead store a Quaternion as a Normal vector + an angle
typedef struct
{
	GFC_Vector3D normalVector;
	float angle;	//angle should be in radians

	GFC_Vector4D quaternion;
}Quaternion;


/**
 * @brief create a Quaternion structure that will hold the [NORMALIZED] Axis of rotation, and the angle you want to rotate with
 * @param: axis - the axis of rotation (This WILL be normalized for the sake of making the math easier.. i.e. using the Conjugate to rotate as opposed to the inverse)
 * @param: angle - the angle (RAD) to rotate by
 * @return: the Quaternion object
 * @note: angle should be in radians
 */
Quaternion jb_quaternion(GFC_Vector3D axis, float angle);

/**
 * @brief construct a Quaternion from the [NORMAL] Axis by which you want to rotate, and the angle you want to rotate by.
 * @param: axis - the axis of rotation (This WILL be normalized for the sake of making the math easier.. i.e. using the Conjugate to rotate as opposed to the inverse)
 * @param: angle - the angle (RAD) to rotate by
 * @return: the Quaternion, STORED AS a 4D vector, where the .w component is = cos of half the angle)
 * @note: angle should be in radians
 */
GFC_Vector4D jb_quaternion_vector(GFC_Vector3D axis, float angle);


/**
 * @brief Update a Quaternion (set it's normalVector axis AND it's 4D representation)
 * @param: quat - pointer to the quaternion to update
 * @param: alpha - the angle (RAD) to rotate by:  Rotate about the Global Z (Up) axis. + is Counter Clockwise
 * @param: beta - the angle (RAD) to rotate by
 */
void quaternion_set_axis_from_angles(Quaternion* quat, float alpha, float beta);

/**
 * @brief Rotate a quaternion (throguh quaternion MULTIPLICATION)
 * @note: ANGLE IN DEGREES!! this is meant to be human-readable.
 * @param: quatToRotate - pointer to the quaternion to rotate.
 * @param: axisKeys - a 3D vector to signify which Euler direction to rotate in.
 * @param: beta - the angle (RAD) to rotate by
 *	Probably best to only perform 1 dimension at a time
	This funciton will use the Unit vector you provided (X = 1   or Y = 1   or Z = 1), to MAKE a quaternion which will be multiplied against the provided one. 
 */
void quaternion_rotate(GFC_Vector4D *quatToRotate, GFC_Vector3D axisKeys, float degrees);

void quaternion_normalize(GFC_Vector4D *quatToNorm);

/**
 * @brief: compute the hamilton product of two 4D elements (according to the rules of the complex numbers i, j, and k)
 * @note: Does not HAVE to be be 2 quaternions..
	in fact, this function is used to perform rotation, so one of the arguments will be a 3D vector

 * @param: quat1 - the first vector
 * @param: quat2 - the angle (RAD) to rotate by
 * @return: the resultant 4D vector after multiplication.
 */
GFC_Vector4D hamilton_product(GFC_Vector4D quat1, GFC_Vector4D quat2);

/**
 * @brief: Using a Quaternion struct, rotate a point.
 * @param: quat - the quaternion to use to perform this rotation
 * @param: point - the point you want to rotate
 * @param: out - address of the vector that will store the output of this rotation.
 * @return *Does not return directly. "Return value" is stored in the parameter
 */
void jb_quaternion_rotate_point(GFC_Vector4D quat, GFC_Vector3D point, GFC_Vector3D* out);


/**
 * @brief: convert a 4D quaternion vector into a Quaternion struct
 * @note: Will most likely never use this,,,
 * 
 * @param: quatVector - Vector to convert back into a struct
 * @return: the corresponding Quaternion (3D normalVector & an angle)
 */
Quaternion jb_quaternion_from_quaternion_vector(GFC_Vector4D quatVector);


/**
 * @brief: Multiply 2 quaternions
 * @param: quat1 - the first quaternion
 * @param: quat2 - the second quaternion
 * @return: the resultant Quaternion
 * @note: MULTIPLICATION ORDER MATTERS!
 */
void jb_quaternion_multiply(GFC_Vector4D* output, GFC_Vector4D quat1, GFC_Vector4D quat2);


#endif