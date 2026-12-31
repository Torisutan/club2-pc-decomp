// The file name is cullable.cpp; the names are ours. Only what other files use is declared.
#ifndef MCLEVEL_CULLABLE_H
#define MCLEVEL_CULLABLE_H

// The distances at which things are no longer drawn. They depend on the city, the time of day and the weather.
class mcCullDistances;
extern mcCullDistances *CullDistances;                  // 0x006C261C

void CreateCullDistances();
void LoadCullDistances();
void FreeCullDistances();
void DestroyCullDistances();                             // 0x00516EA0

class mcCullableType;

// Something that is drawn where it can be seen. The type has a list of all that are shown.
class mcCullable {
public:
	mcCullable();
	virtual ~mcCullable();
	virtual void Draw(int pass);                         // passes are single bits

	void Show();                                         // 0x005178D0
	void Hide();                                         // 0x005178E0
	void SetVisible(bool visible);                       // 0x00517A70

	bool Unknown04;                                      // +0x04
	bool Unknown05;                                      // +0x05
	mcCullableType *Type;                                // +0x08
	mcCullable *Previous;                                // +0x0C
	mcCullable *Next;                                    // +0x10
};

#endif
