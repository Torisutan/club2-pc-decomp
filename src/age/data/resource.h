#ifndef DATA_RESOURCE_H
#define DATA_RESOURCE_H

#define MAKE_MAGIC(a, b, c, d) ((a) | (b) << 8 | (c) << 16 | (d) << 24)

// The resource of this name and type, if a resource file holds one.
void *FUN_00614ef0(const char *name, int magic);

#endif
