#include <SDL.h>            

#include "simple_json.h"
#include "simple_logger.h"

#include "gfc_input.h"
#include "gfc_config_def.h"
#include "gfc_vector.h"
#include "gfc_matrix.h"
#include "gfc_audio.h"
#include "gfc_string.h"
#include "gfc_actions.h"

#include "gf2d_sprite.h"  //JNote: He just used the gf2d naming convention. But these are not the same files we worked with.
#include "gf2d_font.h"
#include "gf2d_actor.h"
#include "gf2d_mouse.h"

#include "gf3d_vgraphics.h"
#include "gf3d_pipeline.h"
#include "gf3d_swapchain.h"
//J add:
#include "gf3d_camera.h"
#include "gf3d_mesh.h"
//J add:  Week 6 -- Oct 9
#include "entity.h"
#include "monster.h"

//J add: Week 7 - Oct 16
//#include "world.h"

extern int __DEBUG;

static int _done = 0;
static Uint32 frame_delay = 33;
static float fps = 0;

void parse_arguments(int argc,char *argv[]);
void game_frame_delay();

void exitGame()
{
    _done = 1;
}


int main(int argc,char *argv[])
{
    //local variables
    //Sprite *bg;
    //J add:
    Mesh* mesh;
    Texture* texture;
    GFC_Vector3D cam = { 0, 50, 0 };
    GFC_Matrix4 id, dinoM;
    float theta = 0;
    // I literally have no intrinsic hold on these directions other than z.... +Z is FROM below me
    GFC_Vector3D lightPos = { 50, 50, 0 };  //what the.. bomboclatt. The light is FIXED ONTO the model !!!!???/ >:((

    //Monster Spawn:
    int i;
    //Entity* testMonster;

    //World:
    //World* world;



    //initializtion    
    parse_arguments(argc,argv);
    init_logger("gf3d.log",0);  //JNote: if you change that 0 -> 1, that means it will not delete the Log file anytime you run it new!
    slog("gf3d begin");
    //gfc init
    gfc_input_init("config/input.cfg");
    gfc_config_def_init();
    //gf3d init         here's where we get to Vulkan
    gf3d_vgraphics_init("config/setup.cfg");
    gf2d_font_init("config/font.cfg");
    gfc_action_init(1024);
    gf2d_actor_init(1000);

    //J add init:
    entity_system_init(8);
    
    //game init
    srand(SDL_GetTicks());
    slog_sync();
    //bg = gf2d_sprite_load_image("images/bg_flat.png");
    gf2d_mouse_load("actors/mouse.actor");
    //J add:
    //mesh = gf3d_mesh_load_obj("models/dino/dino.obj");
    // Entity (Monster) spawn test:   works!! and it is indeed blue :o
    //testMonster = monster_spawn(gfc_vector3d(0,0,0), GFC_COLOR_BLUE);
    //slog("Dino mesh loaded");
    //texture = gf3d_texture_load("models/dino/dino.png");
    gfc_matrix4_identity(id);

    gf3d_camera_look_at(gfc_vector3d(0, 0, 0), &cam);
    //he has a camera_entity_spawn(cam, gf3d_camera_get_rotation()) function here

    //monster_spawn() here.  Just spawn a bunch of agumon with random colors
    for(i = 0; i < 2; i++) {        
        monster_spawn(gfc_vector3d(gfc_crandom() * 50, gfc_crandom() * 50, gfc_crandom() * 50), gfc_color(gfc_random(), gfc_random(), gfc_random(), 1));
    }


    // To try and get the sky pipeline on the screen:
    //actually we don't need this fancy big matrix,  the ID should work
    /*gfc_matrix4_from_vectors(
        modelMat,
        gfc_vector3d(0, 0, 0),
        gfc_vector3d(0, 0, 0),
        gfc_vector3d(1000, 1000, 1000)
    );*/

    // More Skybox variable initialization:
    mesh = gf3d_mesh_load_obj("models/sky/sky.obj");
    texture = gf3d_texture_load("models/sky/sky.png");



    //world = world_load(filenameHere);

    slog("Beginning game loop");
    // main game loop    
    while(!_done)
    {
        gfc_input_update();
        gf2d_mouse_update();
        gf2d_font_update();
        //world updates
        theta += 0.01;
        gfc_matrix4_rotate_z(dinoM, id, theta);
        //put ent think and ent update in here
        entity_system_think_all();
        entity_system_update_all();

        //camera updaes
        gf3d_camera_update_view();

        // do NOT do ANYYY updates between render_start()  and render_end().
        gf3d_vgraphics_render_start();
                //3D draws
            gf3d_mesh_sky_draw(mesh, id, GFC_COLOR_WHITE, texture);
            //world after the sky, before the entities.  But it doesn't really matter because the pipelines are submitted in the correct order
            
            //gf3d_mesh_draw(mesh, dinoM, GFC_COLOR_BLUE, texture, lightPos, GFC_COLOR_RED);


                entity_system_draw_all(lightPos, GFC_COLOR_WHITE);

                //2D draws
                //gf2d_sprite_draw_image(bg, gfc_vector2d(0, 0));
                
                gf2d_font_draw_line_tag("ALT+F4 to exit",FT_H1,GFC_COLOR_WHITE, gfc_vector2d(10,10));
                gf2d_mouse_draw();
                // J note: consider getting rid of all the 2D draws in case the agumon doesn't render
                
        gf3d_vgraphics_render_end();
        if (gfc_input_command_down("exit"))_done = 1; // exit condition
        game_frame_delay();
    }    
    vkDeviceWaitIdle(gf3d_vgraphics_get_default_logical_device());    
    //cleanup
    slog("gf3d program end");
    gf3d_mesh_free(mesh);
    gf3d_texture_free(texture);
    //entity_free(testMonster);

    //world_free(world);

    exit(0);
    slog_sync();
    return 0;
}

void parse_arguments(int argc,char *argv[]) //JNote: you can do any kind of parsing through command-line arguments
{
    int a;

    for (a = 1; a < argc;a++)
    {
        if (strcmp(argv[a],"--debug") == 0)
        {
            __DEBUG = 1;
        }
    }    
}

void game_frame_delay()
{
    Uint32 diff;
    static Uint32 now;
    static Uint32 then;
    then = now;
    slog_sync();// make sure logs get written when we have time to write it
    now = SDL_GetTicks();
    diff = (now - then);
    if (diff < frame_delay)
    {
        SDL_Delay(frame_delay - diff);
    }
    fps = 1000.0/MAX(SDL_GetTicks() - then,0.001);
//     slog("fps: %f",fps);
}
/*eol@eof*/
