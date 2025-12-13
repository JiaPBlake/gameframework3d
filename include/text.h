#ifndef __TEXT_H__
#define __TEXT_H__
#include <SDL.h>
#include <SDL_ttf.h>


#include "gfc_vector.h"
#include "gf2d_sprite.h"

#include "gf2d_font.h"

typedef enum { //How the text would be used (when it should be drawn)
	TT_Always = 1,
	TT_Inven = 2,
	TT_Stats = 4,
	TT_Dialogue = 8
}TextType;

//Fonts  are the resources I'm managing.  Text objects will have Fonts

typedef struct Text_S {		
		//wait fuck I lied. maybe I ALSO should have an _inuse flag..?? :|     I'M THINKING TOO HIGH. I'm thinkin' too large .
	Uint8				_inuse;
	Uint8				_drawn;			/**<Equivalent of an inuse flag. But for a given piece of UI, if it's in use, it would ideally be drawn to the screen!*/
	GFC_TextLine		name;			//perhaps for the sake of searching for thing to print

	// seems like I never use my tag for anything anyway so... away with you!
	//TextType			tag;			//For things like  Inventory (The names for the items);  Stats;  Dialogue

	//What makes up Text (for cache and drawing purposes)
	// HIS Font system uses Font Images for drawing. So, every time he makes the SDL Surface & Texture data, he essentially just makes a Sprite, and saves the Sprite's information
		// basically, a much more familiar way of doing what I was trying to do:  Save the SDL data for later, and only free once the whole text object is done being used.
	Font				*gfc_font;		/**<Pointer to the GF2D Font we'll use*/

	// Thus, I'll save the raw string here, in my Text structure. So I can use this to help me make the FontImages that are created whenever I Text_draw() --> gf2d_draw_front_line().
	GFC_TextBlock		text;			/**<The actual text to draw*/

	// My FontSizes are his FontTypes.  Which he refers to as a Font's tag:  Font* gf2d_font_get_by_tag(FontTypes tag;
	int					font_type;		/**< The Font size, "FontType" from the small list of possible sizes (stored internally) in GF2D_front's enumerated list*/
	GFC_Color			color;			/**<Color of the text (Now it's GFC, because I no longer directly deal with SDL data) */
	GFC_Vector2D		position;		/**<Where the text should be drawn*/   //the position will be used to make the rectangle (and the rectangle will be used for drawing it)
	

}Text;



/*
 * @brief Initialize the sub system responsible for keeping track of struct Text objects.
 * @param maxText - the maximum number of Text instances
 * @note: auto closes atexit			; ...matter of fact I might just make this call font_init(). So I don't have to put font_init() in game.c
*/
void text_init(Uint32 maxText);

/*
 * @brief Free a previousy created Text object
 * @param self - a pointer to the Text object
*/
void text_free(Text* self);

/*
 * @brief Allocate a space on the textList
 * @returns a pointer to the space on the list where the Text object is housed
*/
Text* text_new();

/*
 * @brief Create ^  AND configure a Text object with the entered parameters.
 * @param text_name --	The name of the Text object.
 * @param text --	The content of the object.
 * @param font_type --	The font size/type - according to gf2d_font.h's enumerations
 * @param color --	The color of the text/font
 * @param position -- Where the Text should be drawn the to screen
 * @param tag --	the TextType that this Text Object should have
 * @returns a pointer to the newly created Text object (fully configured).
*/
Text* create_text_raw(const char* text_name, const char* text, int font_type, GFC_Color color, GFC_Vector2D position);

/*
 * @brief: Return a tag to a given Text object
 * @param: self - pointer to the Text object whose tag should be set
 * @param: tag - the string extracted from the json object corresponding to the enumerated tag
 * @return: the TextType (an integer)
*/
int text_obj_set_tag(Text* self, const char* tag);

/*
 * @brief: Configure a Text object using a JSon object  (Mainly to be used by UI.c's label_configure() function)
 * @param: self - pointer to the Text object that needs to be configured
 * @param: json - pointer to the Json object
*/
void text_configure(Text* self, SJson* json);

/*
 * @brief: Configure a Text object from a filename [calls text_configure()]
 * @param: self - pointer to the Text object that needs to be configured
 * @param: filename - name of the (JSON) file to configure from
*/
void text_configure_from_file(Text* self, const char* filename);


/*
 * @brief Draw dynamic text to the screen by supplying text in the function.  DOES NOT use the Text structure.
 *		for things like number-based stats (level-up system)
 * @param text - what to render
 * @param font_type - The font size/type to render with - according to gf2d_font.h's enumerations
 * @param color - the color of the text
 * @param position - where on the screen to draw to
 * @param value - the number value that you'd like to append to the end of the text.
*/
void stats_draw(const char* text, int font_type, GFC_Color color, GFC_Vector2D position, int value);


/*
 * @brief Draw a Text object (extracts the info of the Text object for you in order to call font_draw)
 * @param txtObj - pointer to the Text object to draw
 * @position - the positon on the screen to draw it
*/
void text_draw(Text* txtObj, GFC_Vector2D position);


const char* get_text_name();



#endif