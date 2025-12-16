#include "simple_logger.h"

#include "simple_json.h"

#include "gf3d_vgraphics.h" // graphics  and one more that I'm missing
#include "gf3d_swapchain.h"
#include "gf3d_obj_load.h"
#include "gf3d_buffers.h" // not sure if this is the ^ one I was missing,  but I need this for the buffer creationg/copy functions
#include "gf3d_mesh.h"
#include "gf3d_camera.h"


#define MESH_ATTRIBUTE_COUNT 3

extern int __DEBUG;

typedef struct
{
    Mesh                   *mesh_list;        /**<pre-allocated space for sprites*/
    Uint32                  mesh_count;      /**<maximum concurrent sprites supported*/
    Uint32                  chain_length;     /**<length of swap chain*/
    VkDevice                device;           /**<logical vulkan device*/
    Pipeline               *pipe;             /**<the pipeline associated with sprite rendering*/
    
    //J add:  Oct 14 (SKY PIPELINE!
    Pipeline               *sky_pipe;
    
    
    VkVertexInputAttributeDescription   attributeDescriptions[MESH_ATTRIBUTE_COUNT];  //The attributes of the Vertext:  Position, UV, and Normal
    VkVertexInputBindingDescription     bindingDescription;

    //J new: Thursday 9/25  He already has a default.png  which we can use as his default texture
    Texture        *defaultTexture;
}MeshManager;

static MeshManager mesh_manager = { 0 };

//Forward declaration of local (mainly the cleanup-related) functions:

void gf3d_mesh_manager_close();
void gf3d_mesh_delete(Mesh* mesh);
void gf3d_mesh_primitive_free(MeshPrimitive* prim);
void gf3d_mesh_primitive_create_vertex_buffers(MeshPrimitive* prim);
void gf3d_mesh_primitive_setup_face_buffers(MeshPrimitive* prim);


// Delete it (and all it's subdata.  So, the all its Primitives  and perhaps any obj's)
// Detele is more permenent than free.  When I free, I free a spot on the list to let another mesh be made in that spot
void gf3d_mesh_delete(Mesh* mesh) {
    if (!mesh) return;

    // buffer deletion here once we do that
    if (mesh)
        memset(mesh, 0, sizeof(Mesh));
}


void gf3d_mesh_manager_close()
{
    int i;
    //Delete all meshes
    for (i = 0; i < mesh_manager.mesh_count; i++)
    {
        gf3d_mesh_delete(&mesh_manager.mesh_list[i]);
    }
    // Free the Mesh List we allocated
    if (mesh_manager.mesh_list)
    {
        free(mesh_manager.mesh_list);
    }
    // Free the pipeline
    if (mesh_manager.pipe)
    {
        gf3d_pipeline_free(mesh_manager.pipe);
    }

    if (mesh_manager.sky_pipe)
    {
        gf3d_pipeline_free(mesh_manager.sky_pipe);
    }


    // Texture
    // Just free() it. Don't delete() it.   The texture manager takes care of deleting_all textures on exit
    if (mesh_manager.defaultTexture) {
        gf3d_texture_free(mesh_manager.defaultTexture);
    }

    // Also !  please double-check and/or ask  if that surface needs to be freed... I see that the Texture class has a DATA MEMBER of its own called surface,,,,
            // but I still don't know if that intermediatey SDL_surface created in the texture_load() function needs to get freed :(

    memset(&mesh_manager, 0, sizeof(MeshManager));
    if (__DEBUG) slog("mesh manager closed");
}

// Done.
VkVertexInputAttributeDescription* gf3d_mesh_get_attribute_descriptions(Uint32* count)
{
    //vertex
    mesh_manager.attributeDescriptions[0].binding = 0; //vertex description
    mesh_manager.attributeDescriptions[0].location = 0; //offset on said memory address ^
    mesh_manager.attributeDescriptions[0].format = VK_FORMAT_R32G32B32_SFLOAT; //by THIS size Where  R G B indicates 3 dimensions
    mesh_manager.attributeDescriptions[0].offset = offsetof(Vertex, vertex);

    //normal
    mesh_manager.attributeDescriptions[1].binding = 0;
    mesh_manager.attributeDescriptions[1].location = 1;
    mesh_manager.attributeDescriptions[1].format = VK_FORMAT_R32G32B32_SFLOAT; //Normal is 3D as well, so R B B
    mesh_manager.attributeDescriptions[1].offset = offsetof(Vertex, normal);

    //texel
    mesh_manager.attributeDescriptions[2].binding = 0;
    mesh_manager.attributeDescriptions[2].location = 2;
    mesh_manager.attributeDescriptions[2].format = VK_FORMAT_R32G32_SFLOAT;  //Texel is still 2D,  so only R & G
    mesh_manager.attributeDescriptions[2].offset = offsetof(Vertex, texel);

    if (count) *count = MESH_ATTRIBUTE_COUNT;
    return mesh_manager.attributeDescriptions;
}

// Done.
VkVertexInputBindingDescription* gf3d_mesh_get_bind_description() {
    mesh_manager.bindingDescription.binding = 0;
    mesh_manager.bindingDescription.stride = sizeof(Vertex);
    mesh_manager.bindingDescription.inputRate = VK_VERTEX_INPUT_RATE_VERTEX;

    return &mesh_manager.bindingDescription;
}

// Done.
// picture 
void gf3d_mesh_init(Uint32 mesh_max)
{
    Uint32 count;
    if (mesh_max == 0)
    {
        slog("cannot intialize sprite manager for 0 meshes");
        return;
    }

    mesh_manager.chain_length = gf3d_swapchain_get_chain_length();
    mesh_manager.mesh_list = (Mesh*)gfc_allocate_array(sizeof(Mesh), mesh_max); // <- TO BE FREED
    mesh_manager.mesh_count = mesh_max;
    mesh_manager.device = gf3d_vgraphics_get_default_logical_device();

    if(__DEBUG) slog("We have just passed the Logical device get_default() function");

    gf3d_mesh_get_attribute_descriptions(&count);
    
    
    //Creating Pipelines.  (ORDER MATTERS).   My sky goes first
    mesh_manager.sky_pipe = gf3d_pipeline_create_from_config(
        gf3d_vgraphics_get_default_logical_device(),
        "config/sky_pipeline.cfg",  // AHH  aha! is this model_pipeline ??
        gf3d_vgraphics_get_view_extent(),
        mesh_max,   //highkey we could change this to 1.
        gf3d_mesh_get_bind_description(),           //these two are pretty much the same.  Wanna use the same mesh data to render it (we just so happen to NOT be using the Normals)
        gf3d_mesh_get_attribute_descriptions(NULL),
        count,
        sizeof(SkyUBO),  //Size of my UBO
        VK_INDEX_TYPE_UINT16  // This needs to match the size of our Face (structure) -- as declared in mesh.h  hence why it's UINT16.  IF we have very larg emodels we might need Uint32
    );
    
    
    // TO BE FREED:
    mesh_manager.pipe = gf3d_pipeline_create_from_config(
        gf3d_vgraphics_get_default_logical_device(),
        "config/model_pipeline.cfg",  // AHH  aha! is this model_pipeline ??
        gf3d_vgraphics_get_view_extent(),
        mesh_max,
        &mesh_manager.bindingDescription,
        mesh_manager.attributeDescriptions,
        count,
        sizeof(MeshUBO),  //MeshUBO
        VK_INDEX_TYPE_UINT16  // This needs to match the size of our Face (structure) -- as declared in mesh.h  hence why it's UINT16.  IF we have very larg emodels we might need Uint32
    );

    // TO BE FREED:
    mesh_manager.defaultTexture = gf3d_texture_load("images/default.png");

    if (__DEBUG)slog("mesh manager initiliazed");
    atexit(gf3d_mesh_manager_close);
}


// Where a primitive is pretty much like a sub-mesh !  :D  If your mesh has multiple parts you can think of it like each part may be considered a primitive
// Allocates,  as in MALLOCS !! so [the MeshPrimitive pointer that's returned ITSELF] MUST be freed.
MeshPrimitive* gf3d_mesh_primitive_new() {
    MeshPrimitive *out = NULL;
    out = gfc_allocate_array(sizeof(MeshPrimitive), 1);
    return out;
}


// Done.
void gf3d_mesh_primitive_free(MeshPrimitive* prim) {
    if (!prim) return;

    //clean the objData
    gf3d_obj_free(prim->objData);
    // Clean the Vulkan data:
    // 
    // vertexBuffer
    if (prim->vertexBuffer != VK_NULL_HANDLE)
    {
        vkDestroyBuffer(mesh_manager.device, prim->vertexBuffer, NULL);
        prim->vertexBuffer = VK_NULL_HANDLE;
    }
    //vertexBufferMemory
    if (prim->vertexBufferMemory != VK_NULL_HANDLE)
    {
        vkFreeMemory(mesh_manager.device, prim->vertexBufferMemory, NULL);
        prim->vertexBufferMemory = VK_NULL_HANDLE;
    }
    
    // And same for: 
    //faceBuffer
    if (prim->faceBuffer != VK_NULL_HANDLE)
    {
        vkDestroyBuffer(mesh_manager.device, prim->faceBuffer, NULL);
        prim->faceBuffer = VK_NULL_HANDLE;
    }
    //faceBufferMemory
    if (prim->faceBufferMemory != VK_NULL_HANDLE)
    {
        vkFreeMemory(mesh_manager.device, prim->faceBufferMemory, NULL);
        prim->faceBufferMemory = VK_NULL_HANDLE;
    }
    
    if(prim) {
        free(prim);  // NINETY PERCENT 90% SURE I have to free() the prim itself because I allocated it!! Just up there ^^
    }
}

//here
//MeshPrimitive* get_mesh_primitive() {
//  I'm actually not sure what this function is used for... Maybe he thought about typing it up but then didn't
//}

// HEAVILY copied from the picture, but I promise I will soon make sense of it all
void gf3d_mesh_primitive_create_vertex_buffers(MeshPrimitive* prim) {
    void* data = NULL;
    VkDevice device = gf3d_vgraphics_get_default_logical_device();
    Vertex* vertices;
    Uint32 vcount;
    size_t bufferSize;
    VkBuffer stagingBuffer = VK_NULL_HANDLE;
    VkDeviceMemory stagingBufferMemory = VK_NULL_HANDLE;
    //doesn't use faces  or FaceCount.  He used it for  mesh_setup_face_buffers.  Which I think does the same thin as this function (except it didn't sanity check for the pointers)

    if (!prim) {
        slog("No mesh primitive provided. Not creating vertex buffer");
        return;
    }
    // Making shorthand variables just so we don't have to keep digging down into the 'mesh' variable
    vertices = prim->objData->faceVertices;
    vcount = prim->objData->face_vert_count;
    bufferSize = sizeof(Vertex) * vcount;

    // J explanation:    (lmao I just be tagging these comments as ANYTHING nowadays)
    // Create a staging buffer of a certain size, Used as a SOURCE, and with certain properties.
    gf3d_buffer_create(bufferSize, VK_BUFFER_USAGE_TRANSFER_SRC_BIT, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT |
        VK_MEMORY_PROPERTY_HOST_COHERENT_BIT, &stagingBuffer, &stagingBufferMemory);

    // "Mapping" the memory address OF staging buffer TO our pointer, so we can access ("point to") it.
    // Essentially: Ask Vulkan to initialize our void pointer - `data` - a spot where we can write to.
    vkMapMemory(device, stagingBufferMemory, 0, bufferSize, 0, &data);
    //memcpy is CPU to GPU side:   TO: GPU,   SRC: SPU
    memcpy(data, vertices, (size_t)bufferSize);
    vkUnmapMemory(device, stagingBufferMemory);

                                                                            //this was INDEX...
    gf3d_buffer_create(bufferSize, VK_BUFFER_USAGE_TRANSFER_DST_BIT | VK_BUFFER_USAGE_VERTEX_BUFFER_BIT,
        VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT, &prim->vertexBuffer, &prim->vertexBufferMemory);
                                                // "View into it",  "Memory address into it"

    //GPU side
    gf3d_buffer_copy(stagingBuffer, prim->vertexBuffer, bufferSize);

    vkDestroyBuffer(device, stagingBuffer, NULL);
    vkFreeMemory(device, stagingBufferMemory, NULL);

    prim->vertexCount = vcount;


}

// First featured in the Thurs Sept 25th picture @ 10:19AM   ohh and he just pasted this block ABOVE mesh_primitive_create_vertex
void gf3d_mesh_primitive_setup_face_buffers(MeshPrimitive* prim) {
    void* data = NULL;
    Face* faces = NULL;
    Uint32 fcount = 0;

    VkDevice device = gf3d_vgraphics_get_default_logical_device();
    VkDeviceSize bufferSize;

    VkBuffer stagingBuffer;
    VkDeviceMemory stagingBufferMemory;

    if ((!prim) || (!prim->objData)) return;
    faces = prim->objData->outFace;  //obj is an incomplete type,,??
    // I think it's because it knows I haven't set up any primitive's  objData.. ?
    // outFace is set upon calling  gf3d_obj_load_reorg(ObjData *obj)  btw  [and yeah, *just* that function]


    //  ahh yeah because in the documentation (for making vertext buffers) it says:
    //   * @note the primitive must have the objData set and it must have be organizes in buffer order
    // nope... wait.  The errors went away once I included gf3d_obj_load.h  hehe.  I suppose that makes sense. Still tho!!
            // my mesh_primitive create function in this file is . DEFINITELY not done

    fcount = prim->objData->face_count;
    if ((!faces) || (!fcount)) return;

    bufferSize = sizeof(Face) * fcount;
    // This block is actually done in gf3d_sprite.c's gf2d_sprite_manager_init() function.
    gf3d_buffer_create(bufferSize, VK_BUFFER_USAGE_TRANSFER_SRC_BIT, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT |
        VK_MEMORY_PROPERTY_HOST_COHERENT_BIT, &stagingBuffer, &stagingBufferMemory);

    vkMapMemory(device, stagingBufferMemory, 0, bufferSize, 0, &data);
    memcpy(data, faces, (size_t)bufferSize);
    vkUnmapMemory(device, stagingBufferMemory);

    gf3d_buffer_create(bufferSize, VK_BUFFER_USAGE_TRANSFER_DST_BIT | VK_BUFFER_USAGE_INDEX_BUFFER_BIT,
        VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT, &prim->faceBuffer, &prim->faceBufferMemory);

    gf3d_buffer_copy(stagingBuffer, prim->faceBuffer, bufferSize);

    prim->faceCount = fcount;
    vkDestroyBuffer(device, stagingBuffer, NULL);
    vkFreeMemory(device, stagingBufferMemory, NULL);

}


// Retrieve an empty spot on the list
Mesh* gf3d_mesh_new() {
    int i;
    for (i = 0; i < mesh_manager.mesh_count; i++) {
        if (mesh_manager.mesh_list[i]._refCount) continue; // if someone is already using this memory address
        // Set that space to 0
        memset(&mesh_manager.mesh_list[i], 0, sizeof(Mesh));
        mesh_manager.mesh_list[i]._refCount = 1;

        mesh_manager.mesh_list[i].primitives = gfc_list_new();  // <- TO BE FREED
        return &mesh_manager.mesh_list[i];
    }
    return NULL;
}

//  When I new()  I free()
void gf3d_mesh_free(Mesh* mesh) {
    if (!mesh) return;

    int i, c;
    MeshPrimitive *prim;

    mesh->_refCount--;
    //slog("The refcount has been drecreased. it is now: %i", mesh->_refCount); //Jlog
    //if (mesh->filename) {
        //slog("That ^ was mesh filename '%s' btw", mesh->filename);
    //}
    if (mesh->_refCount > 0) {
        return; // don't free it yet if I still have references to it
    }

    //Clean the Mesh's  primitive
    if (mesh->primitives) {
        c = gfc_list_count(mesh->primitives);
        for (i = 0; i < c; i++) {
            prim = gfc_list_get_nth(mesh->primitives, i);
            gf3d_mesh_primitive_free(prim);
            //^ Also responsible for freeing 'prim' itself, since it was initially Malloc'd upon creation in the first place
        }
        gfc_list_delete(mesh->primitives);
    }

    if (mesh->_refCount <= 0) gf3d_mesh_delete(mesh);
}

// and then he makes the mesh search by filename
Mesh* gf3d_mesh_get_by_filename(const char* filename) {
    int i;
    for (i = 0; i < mesh_manager.mesh_count; i++) {
        // if it does NOT have a refCount,  a.k.a refCount == 0, skip.  It doesn't exist, so we shouldn't return it, we should create it!
        if (!mesh_manager.mesh_list[i]._refCount) continue;

        // if the filename matches this iteration, then increase the refCount and return it
        if (gfc_line_cmp(mesh_manager.mesh_list[i].filename, filename) == 0) {
            if(__DEBUG) slog("Strings match");
            mesh_manager.mesh_list[i]._refCount++;
            return &mesh_manager.mesh_list[i];
        }
        /*else {
            slog("String did not match");
        }*/
    }
    return NULL;
}

// I promise you this function is perfectly fine

// Load a mesh from a filename.  If it exists already, just increase the refCount.
    // Otherwise, create it here, and configure it (? fill it in) here
Mesh* gf3d_mesh_load_obj(const char* filename) {
    MeshPrimitive  *primitive;
    Mesh           *mesh;
    ObjData        *obj;

    if (!filename) return NULL;

    // I need to actually properly make the get_by_filename function,  idk WHY I just copied mesh_new into it,,,
    // I believe this is now properly implemented (after freaking out for 30 minutes in class over why the pointers were crashing upon being freed. it's because EVERYONE uses notAgu !
    mesh = gf3d_mesh_get_by_filename(filename);
    if (mesh) { 
        //slog("Mesh gotten by filename");
        return mesh;
    }

    //Otherwise:
    obj = gf3d_obj_load_from_file(filename);
    if (!obj) {
        //maybe check forother file formatsrn 
        slog("failed to parse obj file %s",filename);        // ADD MORE SLOG STATEMENTS
        return NULL;
    }
    mesh = gf3d_mesh_new(); // _refCount set equal to 1 here.
    if (!mesh) {

        // PLEEK !! THERE'S NO OBJECT FREE FUNCTION
        slog("failed to allcoate a mesh for file %s",filename);
        gf3d_obj_free(obj);
        return NULL;
    }
    gfc_line_cpy(mesh->filename, filename);
    primitive = gf3d_mesh_primitive_new();
    if (!primitive) {
        slog("Failed to allocate a mesh primitive for file %s",filename);
        gf3d_obj_free(obj);
        gf3d_mesh_free(mesh);
        return NULL;
    }
    primitive->objData = obj;
    // "convert the obj data into vertex and face buffers in vulkan"
    gf3d_mesh_primitive_create_vertex_buffers(primitive);
    gf3d_mesh_primitive_setup_face_buffers(primitive);

    // IMPORTANT:   He mentioned that his parse for .obj files treats the whole thing as ONE primitive.  Hence why we don't (at this beginning stage) need to split anything into multiple prim's
    gfc_list_append(mesh->primitives, primitive); //append the primitive we just made to the mesh's list of primitives
    
    //We forgot this
    gfc_line_cpy(mesh->filename, filename);

    if(__DEBUG) slog("The Mesh with the filename '%s' has been loaded", mesh->filename);

    return mesh;
}

Pipeline* gf3d_mesh_get_pipeline() {
    if (mesh_manager.pipe) {
        return mesh_manager.pipe;
    }
    slog("Mesh pipe was not loaded");
    return NULL;
}



// These bottom 3 rendering / drawing functions I should have stared at enoguh times that they're good.  AND I understand the itermediate-level flow of how they work
void gf3d_mesh_primitive_queue_render(MeshPrimitive* prim, Pipeline* pipe, void* uboData, Texture* texture) {
    if ((!prim) || (!pipe) || (!uboData)) return;

    if (!texture) texture = mesh_manager.defaultTexture;
    if (texture == NULL) slog("The texture is NULL");
    gf3d_pipeline_queue_render(
        pipe,
        prim->vertexBuffer,
        prim->vertexCount,
        prim->faceBuffer,
        uboData,
        texture);
}


void gf3d_mesh_queue_render(Mesh* mesh, Pipeline* pipe, void* uboData, Texture* texture) {
    int i, c;
    MeshPrimitive* prim;
    if ((!mesh) || (!pipe) || (!uboData)) return;

    c = gfc_list_count(mesh->primitives);
    for (i = 0; i < c; i++) {
        prim = gfc_list_nth(mesh->primitives, i);
        if (!prim) continue;
        gf3d_mesh_primitive_queue_render(prim, pipe, uboData, texture);
    }
}


// Figure out if using the camera is necessary for this function... (and if it is necessary figure out HOW TO TRANSLATE,, WHICH matrix...)
void gf3d_mesh_draw(Mesh* mesh, GFC_Matrix4 modelMat, GFC_Color mod, Texture* texture, GFC_Vector3D lightPos, GFC_Color lightColor) {
    MeshUBO ubo = { 0 };

    if (!mesh) return;
    gfc_matrix4_copy(ubo.model, modelMat);
    gf3d_vgraphics_get_view(&ubo.view);     //Upon initialization,  vgraphics.c does this FOR us   oh .  wait.. wait it's just initialized as the identity matrix
    gf3d_vgraphics_get_projection_matrix(&ubo.proj);

    // Gonna try this out instead of the camera tbh lmfao
    //gfc_matrix4_make_translation(ubo.model, gfc_vector3d(-5, 0, -5));


    ubo.color = gfc_color_to_vector4f(mod);
    ubo.lightColor = gfc_color_to_vector4f(lightColor);

    ubo.lightPos = gfc_vector3dw(lightPos, 1.0);
    ubo.camera = gfc_vector3dw(gf3d_camera_get_position(), 1.0);

    gf3d_mesh_queue_render(mesh, mesh_manager.pipe, &ubo, texture);
    //slog("Rendering with ubo model: %f %f %f %f",ubo.model[0][0], ubo.model[1][1], ubo.model[2][2], ubo.model[3][3]);
}


// up to date
//Mesh sky draw  - basically the same thing, but with less stuff going on. And we call queue_render with the .SKY_pipe,  not just .pipe
void gf3d_mesh_sky_draw(Mesh* mesh, GFC_Matrix4 modelMat, GFC_Color mod, Texture* texture) {
    SkyUBO ubo = { 0 };

    if (!mesh) return;
    gfc_matrix4_copy(ubo.model, modelMat);

    gf3d_vgraphics_get_view(&ubo.view);     //Upon initialization,  vgraphics.c does this FOR us   oh .  wait.. wait it's just initialized as the identity matrix
    //bunch of matrix shit MIGHTT go here.  lol he just deleted it
    ubo.view[0][3] = 0;
    ubo.view[1][3] = 0;
    ubo.view[2][3] = 0; // The far 3rd
    ubo.view[3][0] = 0;
    ubo.view[3][1] = 0;
    ubo.view[3][2] = 0; //and the bottom 3rd

    // the CAMERA can't move.  it's not that the model can't move  
    gf3d_vgraphics_get_projection_matrix(&ubo.proj);


    ubo.color = gfc_color_to_vector4f(mod);
   
    // SINCE, thankfully the way we wrote all our draw calls:  We pass the pipeline we want to render with to this function:
    gf3d_mesh_queue_render(mesh, mesh_manager.sky_pipe, &ubo, texture);
    //slog("Rendering with ubo model: %f %f %f %f",ubo.model[0][0], ubo.model[1][1], ubo.model[2][2], ubo.model[3][3]);
}



/* eof */