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

//J add:
#include "camera_entity.h"
#include "player.h"
//J add: Week 7 - Oct 16
#include "world.h"
//J add: Nov 9 (early morning Nov 10)  oh boy here we go.
//#include "body.h"   body is in -> space -> in world

// Dec 12:  Ohhh yeah.. UI system.....
#include "window.h" // includes ui  -> includes [my] text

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

// Positive Axis are  x: Left, y: OUT of the screen,  z: Up
//   and angles are:  x: Yaw,    y: Roll,     z: Pitch   (about each letter) respectively
int main(int argc,char *argv[])
{
    //local variables
    //Sprite *bg;
    //J add:
    Mesh* mesh;
    Texture* texture;
    GFC_Vector3D cam = { 0, 100, 15 };
    GFC_Matrix4 id, dinoM;
    float theta = 0;
    // I literally have no intrinsic hold on these directions other than z.... +Z is FROM below me
    GFC_Vector3D lightPos = { 50, 50, 0 };  //what the.. bomboclatt. The light is FIXED ONTO the model !!!!???/ >:((

    //Monster Spawn:
    int i;
    Entity* testMonster;
    //no longer need testMonster2
    GFC_Vector4D testMonster2SpawnLoc = gfc_vector4d(10, 10, 10, 0);

    //World:
    World* world;
    GFC_Vector3D contact;

    //Player:   I wanna test player
    //Entity *player;

    // Radar Sprite
    //Sprite* radarbg;
    UI_Window* testWindow;

    //Sound ??
    GFC_Sound* test_sound;
    Mix_Music* music;

    //initializtion    
    parse_arguments(argc,argv);
    init_logger("gf3d.log",0);  //JNote: if you change that 0 -> 1, that means it will not delete the Log file anytime you run it new!
    slog("gf3d begin");
    //gfc init
    gfc_input_init("config/my_input.cfg");
    slog("Config initialized");
    gfc_config_def_init();
    //gf3d init         here's where we get to Vulkan
    gf3d_vgraphics_init("config/setup.cfg");
    gf2d_font_init("config/font.cfg");
    //J add 3 lines:
    text_init(500);
    ui_system_init(100);
    window_system_init(15);

    gfc_action_init(1024); //default: 1025
    gf2d_actor_init(1000);  //default: 1000

    //J add init:
    
    //Note,  just like our entity manager,  there is a close() function only within the .c file which is called atExit() so dw about cleaning it up here in game.c
    // Also calls SDL's Mix_Quit for you :D

    // Check for:  # of channels,  # channelGroups, # maxMusic.
    gfc_sound_init_config("config/audio.cfg");

    // **  When I start to work with Body's,  add body init BEFORE entity methinks..?  or-  hm. wait. YEAH! no, yes this is correct. Add Body before Ents
            // I mean--  really this depends on which structure tries to be configured first,, Ent's will be configured,  and in ent_configure, the pre-xistinbody will be set up with
        //yeahh and then when I clean it up too,  Ent's will go first, which will Free the ent's Body.  So if body_system_close() was incorrectly called BEFORE ent tries to do that, things will go wrong

    //body_system_init(200);  // oh shit.  I mean Space. lol same difference

    entity_system_init(200);
    
    //game init
    srand(SDL_GetTicks());
    slog_sync();
    //bg = gf2d_sprite_load_image("images/bg_flat.png");
    //radarbg = gf2d_sprite_load("images/ui/radar_bg.png", 250, 250,1);

    testWindow = window_new();
    window_configure_from_file(testWindow, "defs/ui/window_flight_ui.def");

    gf2d_mouse_load("actors/mouse.actor");
    //J add:
    //mesh = gf3d_mesh_load_obj("models/dino/dino.obj");
    // Entity (Monster) spawn test:   works!! and it is indeed blue :o
    testMonster = monster_spawn_test(gfc_vector3d(0,0,0), GFC_COLOR_BLUE);
    //slog("Dino mesh loaded");
    //texture = gf3d_texture_load("models/dino/dino.png");
    gfc_matrix4_identity(id);

    //gf3d_camera_look_at(gfc_vector3d(0, 0, 0), &cam);
    //camera_entity_spawn(cam, testMonster);
    slog("Test Monster's position is x: %f, x: %f, z: %f", testMonster->position.x, testMonster->position.y, testMonster->position.z);

    //monster_spawn() here.  Just spawn a bunch of agumon with random colors
    /*for (i = 0; i < 2; i++) {
        monster_spawn_test(gfc_vector3d(gfc_crandom() * 50, gfc_crandom() * 50, gfc_crandom() * 50), gfc_color(gfc_random(), gfc_random(), gfc_random(), 1));
    }*/


    // More Skybox variable initialization:
    mesh = gf3d_mesh_load_obj("models/sky/sky.obj");
    texture = gf3d_texture_load("models/sky/sky.png");
    slog("Skybox Mesh & Texture loaded");

    world = world_load("defs/obstacleLevel.def");
    //monster_spawn(testMonster2SpawnLoc, "defs/enemy_mover.def");

    entity_set_radar_range();
    world_setup_radar();

    // Audio..?  mainly the BGM     wait lmao make this a Honkai Part 2 track
    music = gfc_sound_load_music("audio/Mountkid_Dino.mp3");
    Mix_PlayMusic(music, -1);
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
        //space_update();
        entity_system_update_all();
        entity_update_radar();      //updates the screen positions of all entities in range of me


        //world_edge_test(world, player->position, gfc_vector3d(0, 0, -10), &contact); //This works. Now place it in entity think or update
        //slog("Contact at a y value of: %f",contact.y);
        //camera updaes
        //gf3d_camera_update_view();
        gf3d_camera_update_view_q(); //good lord PLEASE don't break

        // do NOT do ANYYY updates between render_start()  and render_end().
        gf3d_vgraphics_render_start();
                //3D draws
            gf3d_mesh_sky_draw(mesh, id, GFC_COLOR_WHITE, texture);
            //world after the sky, before the entities.  But it doesn't really matter because the pipelines are submitted in the correct order
            world_draw(world, lightPos, GFC_COLOR_RED);

            gf3d_mesh_draw(mesh, dinoM, GFC_COLOR_BLUE, texture, lightPos, GFC_COLOR_RED);


                //entity_system_draw_all(lightPos, GFC_COLOR_WHITE);  // no longer drawing ALL entities in the list, because of the way I've done obstacles. Now, I draw the world's entities when I draw the world

                //2D draws
                //gf2d_sprite_draw_image(bg, gfc_vector2d(0, 0));
                window_draw(testWindow);
                //gf2d_sprite_draw_simple(radarbg, gfc_vector2d(50,150),0); //no longer need this now that it's part of the Flight UI window
                sprite_draw_enemies_on_radar();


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
    Mix_FreeMusic(music);
    gf3d_mesh_free(mesh);
    gf3d_texture_free(texture);
    window_free(testWindow);
    entity_free(testMonster);

    world_free(world);
    //entity_free(player);  //commenting this out while I test spawn function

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
