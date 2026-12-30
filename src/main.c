/*
	Renegade  Copyright (C) 2026  Temperlius
	This program comes with ABSOLUTELY NO WARRANTY; for details type `show w'.
	This is free software, and you are welcome to redistribute it
	under certain conditions; type `show c' for details.
*/

#include <pthread.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>
#include <SDL3_image/SDL_image.h>
#include <SDL3_mixer/SDL_mixer.h>
#include <lua.h>
#include <lauxlib.h>
#include <lualib.h>

#include "world.h"
#include "physics.h"
#include "animation.h"
#include "input.h"
#include "map.h"
#include "save.h"
#include "functions.h"

SDL_Window* window = NULL;
SDL_Renderer* renderer = NULL;
SDL_Texture* background1 = NULL;
SDL_Texture* background2 = NULL;
SDL_Texture* background3 = NULL;
SDL_Texture* hp = NULL;
SDL_Texture* hp_bar = NULL;

MIX_Mixer* mixer = NULL;
MIX_Track* bkgroundMusic = NULL;
MIX_Track* soundfx = NULL;

MIX_Audio* music;

pthread_t input;
pthread_t physics;
pthread_t scripts;

Box camera;
Box deadZone;
Box scrollStop;

world World;
float mouseX, mouseY;
uint8_t worldIndex = 1;
int camW, camH;

bool leftClick;
bool rightClick;

bool pause = true;
bool quit = false;

lua_State* L;

bool gameInit() {
	if (!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO)) {
		printf("error initializing sdl: %s\n", SDL_GetError());
		return false;
	}

	if (!MIX_Init()) {
		printf("error initializing audio mixer: %s\n", SDL_GetError());
		return false;
	}

	mixer = MIX_CreateMixerDevice(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, NULL);
	if (!mixer) {
		printf("error creating audio mixer: %s\n", SDL_GetError());
		return false;
	}

	window = SDL_CreateWindow("Renegade", camera.scale.x, camera.scale.y, 0);
	if (!window) {
		printf("error creating window: %s\n", SDL_GetError());
		return false;
	}

	renderer = SDL_CreateRenderer(window, NULL);
	if (!renderer) {
		printf("error creating renderer: %s\n", SDL_GetError());
		return false;
	}

	SDL_Surface* temp = IMG_Load("../assets/spritesheets/hp.png");
	if (!temp) {
		printf("error loading health bar: %s\n", SDL_GetError());
		return false;
	}
	hp = SDL_CreateTextureFromSurface(renderer, temp);

	temp = IMG_Load("../assets/spritesheets/hp_bar.png");
	if (!temp) {
		printf("error loading health bar: %s\n", SDL_GetError());
		return false;
	}
	hp_bar = SDL_CreateTextureFromSurface(renderer, temp);

	if (!SDL_SetRenderVSync(renderer, 1)) {
		printf("error enabling VSync: %s\n", SDL_GetError());
	}

	for (uint8_t i = 0; i < 64; i++) {
		World.entities[i] = (entity) {.transform = NULL, .animations = NULL, .hp = NULL, .power = NULL, .defense = NULL, .mass = NULL, .speed = NULL, .cooldown = NULL, .wallCling = NULL, .animationPlaying = NULL, .flags = NULL, .anchored = NULL, .grounded = NULL, .canCollide = NULL, .active = false};
	}

	SDL_SetDefaultTextureScaleMode(renderer, SDL_SCALEMODE_LINEAR);
	SDL_SetWindowFullscreen(window, true);

	SDL_GetWindowSize(window, &camW, &camH);
	camera.scale = (Vec) {camW, camH};
	camera.position = (Vec) {camera.scale.x/2.0f, camera.scale.y/2.0f};

	deadZone.scale = (Vec) {116.0f, 224.0f};
	deadZone.position = (Vec) {camera.position.x - (deadZone.scale.x/2.0f), camera.position.y - (deadZone.scale.y/2.0f)};

	scrollStop.position = (Vec) {0.0f, 0.0f};
	scrollStop.scale = (Vec) {10240.0f, 768.0f};

	L = luaL_newstate();
	luaL_openlibs(L);

	registerFunctions();

	return true;
}

void killWindow() {
	lua_close(L);
	cleanData();

	MIX_DestroyTrack(bkgroundMusic);
	MIX_DestroyTrack(soundfx);

	music = NULL;
	soundfx = NULL;

	MIX_DestroyMixer(mixer);
	mixer = NULL;

	SDL_DestroyTexture(background1);
	SDL_DestroyTexture(background2);
	SDL_DestroyTexture(background3);

	background1 = NULL;
	background2 = NULL;
	background3 = NULL;

	SDL_DestroyRenderer(renderer);
	SDL_DestroyWindow(window);
	window = NULL;
	renderer = NULL;

	MIX_Quit();
	SDL_Quit();
}

int main(int argc, char* argv[]) {
	if (argc > 1) {
		if (!strcmp(argv[1], "show")) {
			if (!strcmp(argv[2], "w")) {
				printf("Copyright (C) 2026  Temperlius\n\n");
				printf("This program is distributed in the hope that it will be useful,\n");
				printf("but WITHOUT ANY WARRANTY; without even the implied warranty of\n");
				printf("MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the\n");
				printf("GNU General Public License for more details.\n\n");
				printf("You should have received a copy of the GNU General Public License\n");
			}
			if (!strcmp(argv[2], "c")) {
				printf("Copyright (C) 2026  Temperlius\n\n");
				printf("This program is free software: you can redistribute it and/or modify\n");
				printf("it under the terms of the GNU General Public License as published by\n");
				printf("the Free Software Foundation, either version 3 of the License, or\n");
				printf("(at your option) any later version.\n\n");
				printf("You should have received a copy of the GNU General Public License\n");
			}
		}
	}
	if (!gameInit()) {
		fprintf(stderr, "Game couldn't initalize\n");
		return 1;
	}

	SDL_SetRenderDrawColor(renderer, 0xFF, 0xFF, 0xFF, 0xFF);

	SDL_Event eventHandler;

	loadMap("../data/maps/titlescreen.json");

	pthread_create(&input, NULL, processInput, &eventHandler);
	pthread_create(&physics, NULL, physicsUpdate, NULL);
	pthread_create(&scripts, NULL, runFunctions, NULL);

	int now = 0;
	int last = 0;

	float dt = 0.0f;

	while (!quit) {
		now = SDL_GetPerformanceCounter();

		dt = (float)(now - last)/(float)SDL_GetPerformanceFrequency();
		last = now;

		if (dt * 1000.0f < 1000.0f/60.0f) {
			SDL_Delay((1000.0f/60.0f) - (1000.0f * dt));
		}

		if (animation_call_wrapper.called) {
			SDL_DestroyTexture(World.entities[animation_call_wrapper.parent].spritesheet);
			World.entities[animation_call_wrapper.parent].spritesheet = NULL;

			World.entities[animation_call_wrapper.parent].spritesheet = loadAnimation(
				renderer,
				animation_call_wrapper.sprite,
				animation_call_wrapper.animation,
				animation_call_wrapper.spritePath,
				animation_call_wrapper.dataPath
			);
			animation_call_wrapper.called = false;
		}
		if (element_call_wrapper.called) {
			newElement(
				element_call_wrapper.spritePath,
				element_call_wrapper.animationPath,
				element_call_wrapper.x,
				element_call_wrapper.y,
				element_call_wrapper.width,
				element_call_wrapper.height,
				element_call_wrapper.mass,
				element_call_wrapper.canCollide,
				element_call_wrapper.anchored,
				element_call_wrapper.tiled,
				element_call_wrapper.script
			);
			element_call_wrapper.called = false;
		}
		if (enemy_call_wrapper.called) {
			newEnemy(
				enemy_call_wrapper.spritePath,
				enemy_call_wrapper.animationPath,
				enemy_call_wrapper.x,
				enemy_call_wrapper.y,
				enemy_call_wrapper.width,
				enemy_call_wrapper.height,
				enemy_call_wrapper.power,
				enemy_call_wrapper.defense,
				enemy_call_wrapper.mass,
				enemy_call_wrapper.speed,
				enemy_call_wrapper.script
			);
			enemy_call_wrapper.called = false;
		}
		if (map_call_wrapper.called) {
			loadMap(map_call_wrapper.dataPath);
			map_call_wrapper.called = false;
		}
		if (save_call_wrapper.called) {
			loadSave(save_call_wrapper.save);
			save_call_wrapper.called = false;
		}

		SDL_RenderClear(renderer);

		SDL_GetWindowSize(window, &camW, &camH);
		camera.scale = (Vec) {camW, camH};

		SDL_RenderTexture(renderer, background1, NULL, NULL);
		SDL_RenderTexture(renderer, background2, NULL, NULL);
		SDL_RenderTexture(renderer, background3, NULL, NULL);

		playAnimations(renderer);

		SDL_RenderPresent(renderer);

		cleanData();
		while (SDL_PollEvent(&eventHandler)) {
			if (eventHandler.type == SDL_EVENT_QUIT) {
				quit = true;
				break;
			}
		}
		SDL_MouseButtonFlags Buttons = SDL_GetMouseState(&mouseX, &mouseY);

		if (Buttons & SDL_BUTTON_MASK(SDL_BUTTON_LEFT)) {
			leftClick = true;
		} else {
			leftClick = false;
		}
		if (Buttons & SDL_BUTTON_MASK(SDL_BUTTON_RIGHT)) {
			rightClick = true;
		} else {
			rightClick = false;
		}
	}
	killWindow();

	return 0;
}
