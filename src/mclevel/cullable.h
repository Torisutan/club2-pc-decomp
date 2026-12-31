// The file name is cullable.cpp; the names are ours. Only what other files use is declared.
#ifndef MCLEVEL_CULLABLE_H
#define MCLEVEL_CULLABLE_H

// The distances at which things are no longer drawn. They depend on the city, the time of day and the weather.
void CreateCullDistances();
void LoadCullDistances();
void FreeCullDistances();
void DestroyCullDistances();                             // 0x00516EA0

#endif
