
PROGRAM = nubnub
OBJECTS = util.o geom.o text.o menu.o sound.o game.o draw.o main.o
CC = g++

# If you hate warnings under Cygwin use these flags instead
# MY_CFLAGS = -I/usr/local/include/SDL -Dmain=SDL_main -DWIN32 -Uunix -mno-cygwin
MY_CFLAGS = `sdl-config --cflags` -Wall -pedantic -DPANDORA -D__LINUX__ -pipe -mcpu=cortex-a8 -mfpu=neon -ftree-vectorize -mfloat-abi=softfp -fno-rtti -O3 -ggdb -mthumb
#-Os -mthumb

%.o:	%.cpp util.h obj_defs.h
	$(CC) -c $(MY_CFLAGS) $< -o $@

all:	$(PROGRAM)

$(PROGRAM):	$(OBJECTS)
	$(CC) -o$(PROGRAM) $(OBJECTS)  -lSDL -lSDL_image -lSDL_ttf -lSDL_mixer -L./ -L/usr/lib/ -L/lib/ -lmySDL_gfx
#	$(CC) `sdl-config --libs` -o$(PROGRAM) $(OBJECTS)  -lSDL_image -lSDL_ttf -lSDL_mixer -L./ -lmySDL_gfx
#	strip $(PROGRAM)

clean:
	$(RM) *.o
	$(RM) $(PROGRAM)

