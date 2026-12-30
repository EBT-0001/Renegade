/*
	Renegade  Copyright (C) 2026  Temperlius
	This program comes with ABSOLUTELY NO WARRANTY; for details type `show w'.
	This is free software, and you are welcome to redistribute it
	under certain conditions; type `show c' for details.
*/

#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <SDL3/SDL.h>

#include "world.h"
#include "animation.h"

int now = 0;
int last = 0;

float dt = 0.0f;
float gravity = 20.0f;
float friction = 0.95f;

Vec adjustRate = (Vec) {0.0f, 0.0f};
bool adjustRateCalculated = false;

bool scrollCamera;

void* physicsUpdate(void* arg) {
	(void)arg;
	while (!quit) {
		if (!pause) {
			now = SDL_GetPerformanceCounter();

			dt = (float)(now - last)/(float)SDL_GetPerformanceFrequency();
			last = now;
			if (1000.0f * dt < 1000.0f/60.0f) {
				SDL_Delay((1000.0f/60.0f) - (1000.0f * dt));
			}
			for (uint8_t i = 0; i < worldIndex; i++) {
				if (World.entities[i].active && !*World.entities[i].anchored) {
					World.entities[i].transform->position.x += World.entities[i].transform->velocity.x * dt;
					World.entities[i].transform->position.y += World.entities[i].transform->velocity.y * dt;
					World.entities[i].transform->velocity.x *= friction;
					World.entities[i].transform->velocity.y += gravity;
					float obj1x = World.entities[i].transform->position.x;
					float obj1y = World.entities[i].transform->position.y;
					float obj1w = World.entities[i].transform->scale.x;
					float obj1h = World.entities[i].transform->scale.y;
					float obj1halfw = obj1w/2.0f;
					float obj1halfh = obj1h/2.0f;
					float obj1centerx = obj1x + obj1halfw;
					float obj1centery = obj1y + obj1halfh;
					for (uint8_t j = 0; j < worldIndex; j++) {
						if (
							i != j &&
							World.entities[j].active &&
							*World.entities[j].canCollide &&
							(*World.entities[i].mass <= *World.entities[j].mass ||
							*World.entities[j].anchored)
						) {
							float obj2x = World.entities[j].transform->position.x;
							float obj2y = World.entities[j].transform->position.y;
							float obj2w = World.entities[j].transform->scale.x;
							float obj2h = World.entities[j].transform->scale.y;
							float obj2halfw = obj2w/2.0f;
							float obj2halfh = obj2h/2.0f;
							float obj2centerx = obj2x + obj2halfw;
							float obj2centery = obj2y + obj2halfh;
							float diffx = obj1centerx - obj2centerx;
							float diffy = obj1centery - obj2centery;
							float overlapX = (obj1halfw + obj2halfw) - fabs(diffx);
							float overlapY = (obj1halfh + obj2halfh) - fabs(diffy);
							if (overlapX > 0.0f && overlapY > 0.0f) {
								if (overlapX < overlapY) {
									World.entities[i].transform->velocity.x = 0.0f;
									if (World.entities[i].wallCling != NULL) {
										World.entities[i].transform->velocity.y -= *World.entities[i].wallCling;
									}
									if (diffx > 0.0f) {
										World.entities[i].transform->position.x += overlapX;
									} else {
										World.entities[i].transform->position.x -= overlapX;
									}
								} else {
									World.entities[i].transform->velocity.y = 0.0f;
									if (diffy < 0.0f) {
										if (World.entities[i].grounded != NULL) *World.entities[i].grounded = true;
										World.entities[i].transform->position.y -= overlapY;
									} else {
										World.entities[i].transform->position.y += overlapY;
									}
								}
							}
						}
					}
				}
			}

			scrollCamera = true;

			if (
				World.entities[0].transform->position.x < deadZone.position.x + deadZone.scale.x &&
				World.entities[0].transform->position.x + World.entities[0].transform->scale.x > deadZone.position.x &&
				World.entities[0].transform->position.y < deadZone.position.y + deadZone.scale.y &&
				World.entities[0].transform->position.y + World.entities[0].transform->scale.y > deadZone.position.y
			) {
				scrollCamera = false;
			}

			if (scrollCamera) {
				if (World.entities[0].transform->position.x > deadZone.position.x + deadZone.scale.x) {
					deadZone.position.x = World.entities[0].transform->position.x - deadZone.scale.x;
				}
				if (World.entities[0].transform->position.x + World.entities[0].transform->scale.x < deadZone.position.x) {
					deadZone.position.x = World.entities[0].transform->position.x + World.entities[0].transform->scale.x;
				}
				if (World.entities[0].transform->position.y > deadZone.position.y + deadZone.scale.y) {
					deadZone.position.y = World.entities[0].transform->position.y - deadZone.scale.y;
				}
				if (World.entities[0].transform->position.y + World.entities[0].transform->scale.y < deadZone.position.y) {
					deadZone.position.y = World.entities[0].transform->position.y + World.entities[0].transform->scale.y;
				}

					camera.position.x = (deadZone.position.x + deadZone.scale.x/2.0f) - (camera.scale.x/2.0f);
					camera.position.y = (deadZone.position.y + deadZone.scale.y/2.0f) - (camera.scale.y/2.0f);
			}

			if (camera.position.x < scrollStop.position.x) {
				camera.position.x = scrollStop.position.x;
			}
			if (camera.position.x + camera.scale.x > scrollStop.position.x + scrollStop.scale.x) {
				camera.position.x = scrollStop.position.x + scrollStop.scale.x - camera.scale.x;
			}
			if (camera.position.y < scrollStop.position.y) {
				camera.position.y = scrollStop.position.y;
			}
			if (camera.position.y + camera.scale.y > scrollStop.position.y + scrollStop.scale.y) {
				camera.position.y = scrollStop.position.y + scrollStop.scale.y - camera.scale.y;
			}
		}
	}
	return NULL;
}
