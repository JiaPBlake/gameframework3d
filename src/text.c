#include "simple_logger.h"

#include "gfc_config.h"
#include "gfc_list.h"
//#include "camera.h"   //I shouldn't need camera  because Text is Screen-based  (just like an actual User Interface)

#include "text.h"


typedef struct {
	GFC_List *fontSizes;

	//MOVING THIS OUT OF THE FONT MANAGER
	//GFC_List* recents;		//For caching fonts

}FontManager;

typedef struct {
	Text		*text_list;
	Uint32		maxText;
}TextManager;

/*

	*FontImages have:
	*	Sprite
	*	text  (TextBlock)
	*	color
	*	Font --- includes the TTF_Font struct pointer,  the filename,  and the Pointsize  (and some weird fucking memory thing that I'ma just trust is right)
	*	and last_used  SDL time ticks

	FontImages are what he uses in his Caching system,  and font_update is called every frame to check the cache
*/

static FontManager font_manager = { 0 };
static TextManager text_manager = { 0 };


void text_free_all();
void text_system_close();

//Let's create a text system, shall we?  :D


void text_free(Text* self) { //  font_cache_free()'s all cache'd objects.
	if (!self || !self->_inuse) return;

	// The only thing my Text structure has,  is a pointer to the font. I don't wanna clean up the font itself

	memset(self, 0, sizeof(Text));
	self->_inuse = 0; //Set its inuse flag to 0
}

void text_free_all() {
	int i;
	for (i = 0; i < text_manager.maxText; i++) {
		if (text_manager.text_list[i]._inuse) {
			text_free(&text_manager.text_list[i]); //free it so long as it's NOT the ignore pionter, && if it's _inuse
		}
	}
}

 //This does in fact successfully close in the right order (with respect to Font)
void text_system_close() {
//FREE ALL TEXT
	if (text_manager.text_list != NULL) {
		text_free_all();
		free(text_manager.text_list);
		slog("List of Text freed");
	}
	text_manager.text_list = NULL;
	memset(&text_manager, 0, sizeof(TextManager));
	slog("Text System Closed");
}

//Done I think
void text_init(Uint32 maxText) {
	//Checking for duplicate system
	if (text_manager.text_list) {
		slog("Cannot initialize more than one Text System/List. One is already active");
		return;
	}
	if (!maxText) {
		slog("Cannot initialize text system for a text limit of 0");
		return;
	}
	

	//Create Text list
	text_manager.text_list = gfc_allocate_array(sizeof(Text), maxText);	//highkey double check the video for this honestly  just 'cause I wanna be sure I'm giving it 
	if (!text_manager.text_list) {
		slog("Failed to allocate text list");
	}
	text_manager.maxText = maxText;


	atexit(text_system_close);
	slog("Text System Initialized");
}

//======================
//Creating a Text object

Text* text_new() {
	int i;
	for (i = 0; i < text_manager.maxText; i++) {
		if (text_manager.text_list[i]._inuse) {
			continue;
		}
		memset(&text_manager.text_list[i], 0, sizeof(Text)); //Clean up the space before I return it to you

		text_manager.text_list[i]._inuse = 1;  //set the inuse flag
		text_manager.text_list[i]._drawn = 0;  //set the drawn flag  [even though I don't have this implemented.. ANYWHERE]
		text_manager.text_list[i].gfc_font = NULL; //set the surface and texture (pointers) to NULL explicitly. Just in case.
		return &text_manager.text_list[i];
	}
	slog("failed to allocate new text object: list full");
	return NULL; //return NULL outside the for loop
}

int text_obj_set_tag(Text* self, const char* tag) {

	if (gfc_strlcmp(tag, "always") == 0) {
		//slog("Item giving npc found: %s", self->name);
		return TT_Always;
	}
	else if (gfc_strlcmp(tag, "inventory") == 0) {
		//slog("Lore dumping npc found: %s", self->name);
		return TT_Inven;
	}
	else if (gfc_strlcmp(tag, "status") == 0) {
		//slog("Lore dumping npc found: %s", self->name);
		return TT_Stats;
	}
	else if (gfc_strlcmp(tag, "dialogue") == 0) {
		//slog("Npc both gives and item AND lore dumps: %s", self->name);
		return TT_Dialogue;
	}
	else {
		return 0;
	}
}

	//Got rid of TextType tag, because I never implement it anywhere
//Create AND configure a new() textObj [takes care of the making/allocating into the list through use of the text_new() function]
Text* create_text_raw(const char *text_name, const char* text, int font_type, GFC_Color color, GFC_Vector2D position) {
	Text* self = text_new();
	
	gfc_line_cpy(self->name, text_name);

	gfc_block_cpy(self->text, text); //copy text into the Text object's text field
	//if (self->text) {
	//	slog("The text I copied into my text object is: %s",self->text);
	//}

	self->font_type = font_type;
	//Create the font member FOR the Text object.  (just selecting font_size, really).
	self->gfc_font = gf2d_font_get_by_tag(self->font_type);
	if (!self->gfc_font) {
		slog("Failed to render text '%s', missing font font_type %i", text, font_type);
		return NULL;
	}

	//Set the color
	self->color = color;
	self->position = position;

	return self;
}

//create text from JSon object
void text_configure(Text* self, SJson* json) {
	const char* string = NULL;
	SDL_Surface* surface;	//so that I can split the two into distinct steps
	//size_t length;
	string = sj_object_get_string(json, "name");
	if (string) {
		gfc_line_cpy(self->name, string);
		//slog("name of this Text instance is: %s", self->name);  //Jlog
	}

	string = sj_object_get_string(json, "text");
	if (string) {
		//length = strlen(string) + 1;
		gfc_block_cpy(self->text, string);		//RAAAAHH  STR COPY DOESN'T WORK  because a  const char * is a POINTERRR  IT CANNOT HOLD DATA !!! you cannot COPY characters INTO it!!!
		//strncpy(self->text, string, length);
		//slog("The text to print from this Text instance is: %s", self->text);  //Jlog
	}

	//save Colors as 4D vectors
	self->color = sj_object_get_color(json, "color");
	//slog("Color is: %f, %f, %f, %f", self->color.x, self->color.y, self->color.z, self->color.w);

	sj_object_get_vector2d(json, "position", &self->position);

	sj_object_get_int(json, "font_size", &self->font_type);

	//Extract the font_size  (which is just a number)  from the JSon object  to create the font for the Textobj
	self->gfc_font = gf2d_font_get_by_tag(self->font_type);
	if (!self->gfc_font) {
		slog("Failed to render text '%s', missing font font_size %i", self->text, self->font_type);
		return;
	}
	//  I had LITERALLY created the entire surface and texture  and saved it in my struct,  by this point.
	// But I don't need to anymore. I'm not saving that data. GFC_Font is taking care of that for me

}

void text_configure_from_file(Text* self, const char* filename) {
	SJson* json;
	if (!self) { slog("No Text pointer provided. Cannot configure"); return; }
	json = sj_load(filename);
	if ( !json ) { slog("Json object could not be loaded from filename. Cannot configure");  return; }
	slog("Calling Text configure with filename %s",filename);
	text_configure(self, json);
	//close it
	sj_free(json);
}

//==========================================
//	DRAWING

//Yeah there is.  LITERALLY no point in trying to cache stats. 
	//So, I pretty much just draw them raw the whole time,,, OH FUCK THAT MEANS I PROBABLY SHOULND'T-- USE HIS CACHE !! LOL
void stats_draw(const char* text, int font_type, GFC_Color color, GFC_Vector2D position, int value) {
	//See  the thing about this is that we will NOT be using the cache
	const char* buffer[GFCTEXTLEN];
	gfc_block_sprintf(buffer, "%s %i", text, value);
	//if (buffer) slog("Buffer is equal to: %s", buffer);		//me testing how snprintf works bc I fully did not remember


	gf2d_font_draw_line_tag(buffer, font_type, color, position);

}

void text_draw(Text* self, GFC_Vector2D position) {
	//I have a position local to the text object already soo forget the parameter
	if (!self) { slog("No self provided NOT DRAWING."); return; }
	
	// Gf2D already HAS a cache system built into its actual  Fonts. 
	gf2d_font_draw_line(self->text, self->gfc_font, self->color, self->position);
		// The font_manager's .font_images   IS the cache.  all images will pass through that.  Caching is taken care of, trust me


	// copy pasted from what used to be my text_get_recent() funciton:   (just so I know how to compare strings such that substrings are accepted)

	//I !!!  AM GOING  to try and change this  to NOT be a str l cmp  and instead just a cmp  so that substrings (for printing out stats) works.
				//the LONGER word must be second to match.  and Text will always be changing its number
	//if (gfc_block_cmp(cache->words, self->text) != 0) continue; //continue as in, we didn't match... for reference

}


/*  EOF  */