/*
	Renegade  Copyright (C) 2026  Temperlius
	This program comes with ABSOLUTELY NO WARRANTY; for details type `show w'.
	This is free software, and you are welcome to redistribute it
	under certain conditions; type `show c' for details.
*/

#include <stdio.h>
#include <cjson/cJSON.h>
#include <SDL3/SDL.h>
#include <SDL3_image/SDL_image.h>
#include "world.h"

void loadMap(const char* dataPath) {
	SDL_DestroyTexture(background1);
	background1 = NULL;
	SDL_DestroyTexture(background2);
	background2 = NULL;
	SDL_DestroyTexture(background3);
	background3 = NULL;

	for (uint8_t i = 1; i < 64; i++) {
		World.entities[i].active = false;
	}
	cleanData();

	FILE* data = fopen(dataPath, "rb");
	if (data == NULL) {
		printf("Failed to load animation data");
		return;
	}

	char buffer[1024];
	size_t len = fread(buffer, 1, sizeof(buffer) - 1, data);
	buffer[len] = '\0';
	fclose(data);

	cJSON* json = cJSON_Parse(buffer);
	if (json == NULL) {
		const char* error_ptr = cJSON_GetErrorPtr();
		if (error_ptr != NULL) {
			printf("Error: %s\n", error_ptr);
		}
		cJSON_Delete(json);
		return;
	}
	cJSON* enemyData = cJSON_GetObjectItemCaseSensitive(json, "Enemies");
	cJSON* elementData = cJSON_GetObjectItemCaseSensitive(json, "Elements");
	cJSON* backgroundData = cJSON_GetObjectItemCaseSensitive(json, "Backgrounds");

	if (enemyData == NULL) {
		cJSON_Delete(json);
		return;
	}
	if (elementData == NULL) {
		cJSON_Delete(json);
		return;
	}
	if (backgroundData == NULL) {
		cJSON_Delete(json);
		return;
	}
	for (uint8_t i = 1; i < 64; i++) {
		World.entities[i].active = false;
	}
	for (uint8_t i = 0; i < cJSON_GetArraySize(elementData); i += 11) {
		newElement(
			cJSON_GetArrayItem(elementData, i)->valuestring,
			cJSON_GetArrayItem(elementData, i + 1)->valuestring,
			cJSON_GetArrayItem(elementData, i + 2)->valuedouble,
			cJSON_GetArrayItem(elementData, i + 3)->valuedouble,
			cJSON_GetArrayItem(elementData, i + 4)->valuedouble,
			cJSON_GetArrayItem(elementData, i + 5)->valuedouble,
			cJSON_GetArrayItem(elementData, i + 6)->valueint,
			cJSON_GetArrayItem(elementData, i + 7)->valueint,
			cJSON_GetArrayItem(elementData, i + 8)->valueint,
			cJSON_GetArrayItem(elementData, i + 9)->valueint,
			cJSON_GetArrayItem(elementData, i + 10)->valuestring
		);
	}
	for (uint8_t i = 0; i < cJSON_GetArraySize(enemyData); i += 13) {
		newEnemy(
			cJSON_GetArrayItem(enemyData, i)->valuestring,
			cJSON_GetArrayItem(enemyData, i + 1)->valuestring,
			cJSON_GetArrayItem(enemyData, i + 2)->valuedouble,
			cJSON_GetArrayItem(enemyData, i + 3)->valuedouble,
			cJSON_GetArrayItem(enemyData, i + 4)->valuedouble,
			cJSON_GetArrayItem(enemyData, i + 5)->valuedouble,
			cJSON_GetArrayItem(enemyData, i + 6)->valueint,
			cJSON_GetArrayItem(enemyData, i + 7)->valueint,
			cJSON_GetArrayItem(enemyData, i + 8)->valueint,
			cJSON_GetArrayItem(enemyData, i + 9)->valueint,
			cJSON_GetArrayItem(enemyData, i + 10)->valuestring
		);
	}

	SDL_Surface* temp = SDL_LoadBMP(cJSON_GetArrayItem(backgroundData, 0)->valuestring);
	if (!temp) {
		printf("error loading background: %s\n", SDL_GetError());
		return;
	}
	background1 = SDL_CreateTextureFromSurface(renderer, temp);
	if (!background1) {
		printf("error loading background: %s\n", SDL_GetError());
		return;
	}

	SDL_DestroySurface(temp);
	temp = NULL;

	temp = IMG_Load(cJSON_GetArrayItem(backgroundData, 1)->valuestring);
	if (!temp) {
		printf("error loading background: %s\n", SDL_GetError());
		return;
	}
	background2 = SDL_CreateTextureFromSurface(renderer, temp);
	if (!background2) {
		printf("error loading background: %s\n", SDL_GetError());
		return;
	}

	SDL_DestroySurface(temp);
	temp = NULL;

	temp = IMG_Load(cJSON_GetArrayItem(backgroundData, 2)->valuestring);
	if (!temp) {
		printf("error loading background: %s\n", SDL_GetError());
		return;
	}
	background3 = SDL_CreateTextureFromSurface(renderer, temp);
	if (!background3) {
		printf("error loading background: %s\n", SDL_GetError());
		return;
	}

	SDL_DestroySurface(temp);
	temp = NULL;

	cJSON_Delete(json);
}
