/*
	Renegade  Copyright (C) 2026  Temperlius
	This program comes with ABSOLUTELY NO WARRANTY; for details type `show w'.
	This is free software, and you are welcome to redistribute it
	under certain conditions; type `show c' for details.
*/

#pragma once

#include <stdlib.h>
#include <stdbool.h>
#include <stdint.h>
#include <SDL3/SDL.h>
#include <SDL3_mixer/SDL_mixer.h>
#include <lua.h>
#include <lualib.h>

#include "vectors.h"
#include "animation.h"

extern SDL_Renderer* renderer;

typedef struct {
	SDL_Texture* spritesheet;
	Transform* transform;
	animation* animations;
	MIX_Audio* sound;
	char* script;
	uint8_t* hp;
	uint8_t* power;
	uint8_t* defense;
	uint8_t* mass;
	uint8_t* speed;
	uint8_t* cooldown;
	uint8_t* wallCling;
	uint8_t* animationPlaying;
	bool* flags;
	bool* anchored;
	bool* grounded;
	bool* canCollide;
	bool tiled;
	bool active;
}entity;

typedef struct {
	entity entities[64];
}world;

extern MIX_Audio* music;

extern SDL_Texture* background1;
extern SDL_Texture* background2;
extern SDL_Texture* background3;
extern SDL_Texture* hp;
extern SDL_Texture* hp_bar;

extern Box camera;
extern Box deadZone;
extern Box scrollStop;

extern float mouseX, mouseY;
extern uint8_t worldIndex;
extern world World;

extern bool leftClick, rightClick;
extern bool pause, quit;

extern lua_State* L;

void initPlayer(const char* spritePath, const char* animationPath, float x, float y, float width, float height, uint8_t power, uint8_t defense, uint8_t mass, uint8_t speed, uint8_t wallCling, const char* script);
void newEnemy(const char* spritePath, const char* animationPath, float x, float y, float width, float height, uint8_t power, uint8_t defense, uint8_t mass, uint8_t speed, const char* script);
void newElement(const char* spritePath, const char* animationPath, float x, float y, float width, float height, uint8_t mass, bool canCollide, bool anchored, bool tiled, const char* script);
void cleanData();
