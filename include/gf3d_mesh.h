#ifndef __GF3D_MESH_H__
#define __GF3D_MESH_H__

#include <stdalign.h>
#include <vulkan/vulkan.h>

#include "gfc_vector.h"
#include "gfc_list.h"
#include "gfc_text.h"
#include "gfc_matrix.h"
#include "gfc_primitives.h"

#include "gf3d_pipeline.h"


//forward declaration:
typedef struct ObjData_S ObjData;

//SKY UBO !   Alignment shoud be could  since we have 4
typedef struct
{
    GFC_Matrix4     model;
    GFC_Matrix4     view;
    GFC_Matrix4     proj;
    GFC_Vector4D    color;

}SkyUBO;

//absolute basics of the mesh information sent to the graphics card
typedef struct
{
    GFC_Matrix4     model;
    GFC_Matrix4     view;
    GFC_Matrix4     proj;
    GFC_Vector4D    color;
    GFC_Vector4D    camera;
    //WHAAAT the fuck we're adding types to MeshUBO  :(((
    GFC_Vector4D    lightPos;
    GFC_Vector4D    lightColor;

}MeshUBO;

// helloo Bloom-related light UBO
typedef struct
{
    GFC_Matrix4     model;
    GFC_Matrix4     view;
    GFC_Matrix4     proj;
    GFC_Vector4D    color;
    GFC_Vector4D    camera;
    //WHAAAT the fuck we're adding types to MeshUBO  :(((
    GFC_Vector4D    lightPos;
    GFC_Vector4D    lightColor;

}FancyMeshUBO;

typedef struct
{
    GFC_Vector3D vertex;
    GFC_Vector3D normal;
    GFC_Vector2D texel;
}Vertex;

typedef struct //J note: A COLLECTION OF 3 INDEX OFFSETS.  verts[] is an array of OFFSETS.  Offsets that I will use to index into.. wherever my Vertex structes are stored
{
    Uint16  verts[3]; // J note: He's talking about how he eventually hit this limit. For now we're going to keep it 16 bc a lot of the data we're going to be dealing with will be in 16 bit
}Face;

typedef struct
{
    Uint32          vertexCount;
    VkBuffer        vertexBuffer;
    VkDeviceMemory  vertexBufferMemory;
    Uint32          faceCount;
    VkBuffer        faceBuffer;
    VkDeviceMemory  faceBufferMemory;
    ObjData        *objData;
}MeshPrimitive;

typedef struct
{
    GFC_TextLine        filename;
    Uint32              _refCount;
    GFC_List           *primitives;
    GFC_Box             bounds; // I.. shouldn't need this here, actually.. buuut whatevs :)
}Mesh;

/**
 * @brief initializes the mesh system / configures internal data about mesh based rendering
 * @param mesh_max the maximum allowed simultaneous meshes supported at once.  Must be > 0
 * @note keep in mind that many models will be comprised of multiple sub meshes.  So this number may need to be very large
 */
void gf3d_mesh_init(Uint32 mesh_max);

/**
 * @brief get a new empty model
 * @return NULL on error, or an empty model
 */
Mesh *gf3d_mesh_new();

/**
 * @brief load mesh data from an obj filename.
 * @note: currently only supporting obj files
 * @note: this free's the intermediate data loaded from the obj file, no longer needed for most applications
 * @param filename - the name of the file to load
 * @return NULL on error or Mesh data
 */
Mesh *gf3d_mesh_load_obj(const char *filename);

/**
 * @brief Get the mesh by its file name if it exists in the mesh manager.
 * @note: increases the reference count if the mesh already exists
 * @param filename - the name of the mesh file that was loaded
 * @return NULL on error or Mesh data
 */
Mesh* gf3d_mesh_get_by_filename(const char* filename);

/**
 * @brief draw a mesh given the parameters
 * @param mesh - pointer to the mesh to draw
 * @param modelMat - the Model Matrix to use
 * @param mod - color mod (optional -- use GFC_COLOR_WHITE for no change)
 * @param texture - Optional. If not provided, will use the default texture
 * @param lightPos - position for a single light
 * @param lightPos - what color the light projects
 */
void gf3d_mesh_draw(Mesh* mesh, GFC_Matrix4 modelMat, GFC_Color mod, Texture* texture, GFC_Vector3D lightPos, GFC_Color lightColor);


/**
 * @brief draw a mesh - sky box specifically - given the parameters
 * @param mesh - pointer to the mesh to draw
 * @param modelMat - the Model Matrix to use
 * @param mod - color mod (optional -- use GFC_COLOR_WHITE for no change)
 * @param texture - Optional. If not provided, will use the default texture
 */
void gf3d_mesh_sky_draw(Mesh* mesh, GFC_Matrix4 modelMat, GFC_Color mod, Texture* texture);

/**
 * @brief allocate a zero initialized mesh primitive
 * @return NULL on error or the primitive
 */
MeshPrimitive *gf3d_mesh_primitive_new();


/**
 * @brief get the input attribute descriptions for mesh based rendering
 * @param count (optional, output) the number of attributes
 * @return a pointer to a vertex input attribute description array
 */
VkVertexInputAttributeDescription * gf3d_mesh_get_attribute_descriptions(Uint32 *count);

/**
 * @brief get the binding description for mesh based rendering
 * @return vertex input binding descriptions compatible with mesh data
 */
VkVertexInputBindingDescription * gf3d_mesh_get_bind_description();

/**
 * @brief free a mesh that has been loaded from memory
 */
void gf3d_mesh_free(Mesh *mesh);

/**
 * @brief queue up a render for the current draw frame
 * @param mesh the mesh to render
 * @param pipe the pipeline to use
 * @param uboData the data to use to draw the mesh
 * @param texture texture data to use
 */
void gf3d_mesh_queue_render(Mesh *mesh,Pipeline *pipe,void *uboData,Texture *texture);

/**
 * @brief create a mesh's internal buffers based on vertices
 * @param primitive the mesh primitive to populate
 * @note the primitive must have the objData set and it must have be organizes in buffer order
 */
void gf3d_mesh_create_vertex_buffer_from_vertices(MeshPrimitive *primitive);

/**
 * @brief get the pipeline that is used to render basic 3d meshes
 * @return NULL on error or the pipeline in question
 */
Pipeline *gf3d_mesh_get_pipeline();

/**
 * @brief given a model matrix and basic color, build the meshUBO needed to render a model
 * @param modelMat the model Matrix
 * @param colorMod the color for the UBO
 */
MeshUBO gf3d_mesh_get_ubo(
    GFC_Matrix4 modelMat,
    GFC_Color colorMod);


#endif
