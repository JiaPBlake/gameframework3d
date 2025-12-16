#ifndef __UI_H__
#define __UI_H__

#include "gfc_shape.h"
#include "gf2d_sprite.h" //has types and vector


#include "text.h" //For UI Labels

/*For example:
* Layer 1 = 1							00001
* Layer 2 = 2							00010
* Layer 3 = 4							00100
* Layer 4 = 8	which correspondes to:	01000  respectively.
*/
typedef enum {
	//UIT_Border = 1,
	UIT_Loading = 1,
	UIT_Battle = 2, 
	UIT_Inventory = 4,
	UIT_All = 8,
	UIT_MAX
}UI_Type;


typedef struct Label_S {
	Uint8				_selected;		/**< Flag for whether the button is selected (to change frame and highlight)*/
	Text				*text;		//NEEDS TO BE FREED
}UI_Label;


typedef struct Image_S {
	Uint8				_selected;		/**< Flag for whetehr the button is selected (to change frame and highlight)*/

	Sprite				*sprite;		/**< graphical representation of the UI element*/			//NEEDS TO BE FREED
	GFC_Vector2D		sprite_size;	/**< Size of the sprite. Can be divided in half for the center to pass to the Sprite draw argument*/
	float				frame;			/**< current frame of the sprite for drawing the sprite*/
	Uint32				framesPerLine;
	GFC_Rect			bounds;			//x,y  Top left corner
	GFC_Vector2D		center;
	GFC_Vector2D		position;		/**< where to draw it*/
	float				rotation;	 //deadass DO NOT know how rotation works 

	GFC_Vector4D		clip;		// For cropping.

}UI_Image;

typedef enum {
	BT_none = 0,
	BT_NewWindow = 1,
	BT_CloseWindow = 2,
	BT_SetParameter = 4,
	BT_Increment = 8,
	BT_Decrement = 16,
	BT_PickObstacle = 32,
	BT_StartGame = 64,
	BT_EditGame = 128,
	BT_PlaceObstacle = 256,
	BT_SaveMap = 512,
	BT_MAX = 1023
}ButtonType;

typedef enum {
	OP_none = 0,
	OP_Position = 1,
	OP_Rotation = 2,
	OP_Scale = 4,
	OP_MAX = 8
}ObstacleParameters;

typedef struct Button_S {
	Uint8				_selected;		/**< Flag for whetehr the button is selected (to change frame and highlight)*/
	Uint8				index;			//to perform button actions in the battle menu. 


	Sprite				*sprite;		/**< graphical representation of the UI element*/
	GFC_Vector2D		sprite_size;	/**< Size of the sprite. Can be divided in half for the center to pass to the Sprite draw argument*/
	float				frame;			/**< current frame of the sprite for drawing the sprite*/
	Uint32				framesPerLine;
	GFC_Rect			bounds;			//x,y  Top left corner
	GFC_Vector2D		center;
	GFC_Vector2D		position;		/**< where to draw it*/ 

	//MAYBE FONT?? [a.k.a Label ?]   it'll all be hand-drawn anyway


	ObstacleParameters	parameter;	// For the arrow buttons in my content editor.  signified WHICH parameter they're changing
	int					value; //are they changing x, y, or z?
	GFC_TextLine		obstacle_name; // for buttons to pick wchi obst to place

	// Implement the Collision in player.c   JUST like world [write the function here, include it].  That's an order.
	//wait .  no fuck you we're operating on Enters.   YUP YUP!!  WASD AND ENTERS			lmao - April 2nd (so, after the mideterm, whereas these 2 lines were before.  WINDOW is supposed to handle input
	ButtonType			actionType;
	void				(*action)(struct Button_S* but);
	GFC_TextLine		windowToOpen;		//because this is allocated with a specific number of characters  a.k.a not malloc'd or anything.  No need to free().

}UI_Button;

typedef enum
{
	ELEMT_NONE = 0,
	ELEMT_L = 1,
	ELEMT_I = 2,
	ELEMT_B = 4,
	ELEMT_MAX = 7
}ElemTypes;

typedef struct
{
	Uint8					_inuse;
	Uint8					_invisible; //whether it should be rendered to the screen or not.  default is invisible = 0, meaning everything will be rendered by default
	GFC_TextLine			name;		//just incase
	//  include EVERYTHING in this one thing :o
		//... actually- ok. My thing is. I can do this 2 ways (Check the Google Doc)
	ElemTypes				type;    //if we have a Rectangle,  we can ONLY ACCESS  .r  (well.. we COULD access any, but they'd be garbage values 'cause we never defined them)
	union
	{                   //Union lets us kinda like. CHOOSE which one of these members (s)  we wanna us for a given Shape.  We CHOOSE which one we want to use. Hence why we keep track of the type ^ above
		UI_Label			label;			//And Labels will just overlyyyy use my text.c functions
		UI_Image			image;
		UI_Button			button;
	}ui;

	//Free function can be assigned BASED ON  a given object's->type  data member
		//yeah no I did not do this ^   I don't PLAN on doing this.  I did all 3 possible cases in 1 Free function
	void				(*data_free)(struct Entity_S* self); /**<function to call to free any Sub-class specific Entity data (e.g. Player or Caves/Exits)*/
	void				(*elem_draw)(struct UI_Element* self/*, int selected*/);		//J note: I have since made use of the _selected flag for buttons lmao

}UI_Element;


//----------------------------------------


//I actually dk which of these I wanna use..   I think I'm going to stick with the resource maanger.  Thus: Create it with ui_element_new,  THEN configure it with this void function
void ui_element_configure(UI_Element * self, SJson * json);

//	----------	------------	---------------	---------------


/**
 * @brief free all UI Elements in the manager;
 */
void ui_system_free_all();

/**
 * @brief Free all the aspects of a given element
 * @param element - the element to clean up
 */
void ui_element_free(UI_Element *element);

/**
 * @brief initializes sub system for UI Elements
 * @param maxEnts upper limit for how many entitise ca exist at once
 */
void ui_system_init(Uint32 maxElems);
/**
 * @brief Create a ui element.
 * @return NULL if not enough space; else pointer to the ui element's position in the list
 * @note Does not initialize the data members. Just allocates the space
 */
UI_Element* ui_element_new();


//==============================================


/**
 * @brief configures a UI Element - meaning sets all of its data members/parameters according to the def (json) file
 * @param self - pointer to the UI element to configue; json - pointer to the json object. (Created through use of the  sj_load(filename) function )
 */
void ui_element_configure(UI_Element* self, SJson* json);

/**
 * @brief configures a UI Element Using the filename as a parameter. Will create the json object for you, then call ui_element_configure()
 * @param self - Pointer to the UI Element to configure; filename - the name of the file as a string
 */
void ui_element_configure_from_file(UI_Element* self, const char* filename);




//	==========================		DRAWING

//For selecting buttons.  Sets the global index value
void inc_selected();
void dec_selected();
void set_selected(int index);
Uint8 get_selected();

void reset_selected();

/**
 * @brief Check to see if a pointer in 2D space (most likely the cursor) is overlapping with the specified provided butotn
 * @param point - the point
 * @param button - pointer to the button
 * @return 1 if the point is within the Rectangle; 0 otherwise
 */
int is_point_overlapping_button(GFC_Vector2D point, UI_Button* button);



void adjust_health(Sprite* healthbar);



void label_draw(UI_Element* self);
void image_draw(UI_Element* self);
void button_draw(UI_Element* self);


void draw_health_stat(UI_Element* self, float frame);

void draw_stats();

#endif