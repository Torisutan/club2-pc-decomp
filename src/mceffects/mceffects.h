// What the particle and light effects load for a race. The functions are in several files (handofgod.cpp, explosion.cpp, mcspotlight.cpp,
// mcshadow.cpp and others whose name is unknown); the names are ours, after the textures they load.
#ifndef MCEFFECTS_MCEFFECTS_H
#define MCEFFECTS_MCEFFECTS_H

void LoadHandOfGod();
void FreeHandOfGod();

void LoadSparks();
void FreeSparks();
void UpdateSparks();
void ResetSparks();
void DrawSparks();                                       // 0x00508250
void StopSparks();

void LoadLightning();
void FreeLightning();

void LoadWaterSpray();
void FreeWaterSpray();

void LoadCarShadows();
void FreeCarShadows();

void FreeCoronas();

void LoadPickups();
void FreePickups();

void LoadHeadlights();
void FreeHeadlights();
void DrawHeadlights();                                   // 0x0050B920

void LoadExplosions();
void FreeExplosions();
void InitExplosions();
void UpdateExplosions();
void ResetExplosions();
void DrawExplosions();                                   // 0x00509820

#endif
