// The file name is cullable.cpp; the names are ours. Only what other files use is declared.
#ifndef MCLEVEL_CULLABLE_H
#define MCLEVEL_CULLABLE_H

#include "core/new.h"
#include "vector/vector3.h"

// The distances at which things are no longer drawn. They depend on the city, the time of day and the weather.
class mcCullDistances;
extern mcCullDistances *CullDistances;                  // 0x006C261C

void CreateCullDistances();
void LoadCullDistances();
void FreeCullDistances();
void DestroyCullDistances();                             // 0x00516EA0

class mcCullable;
class mcCullableManager;

// What all cullables with the same model have in common.
class mcCullableType {
public:
	mcCullableType();                                    // 0x005173D0
	virtual ~mcCullableType();                           // 0x00517810
	virtual void Load(const char *folder, const char *name, const char *extension);

	void AddRef() { RefCount++; }
	int Release();                                       // 0x00517400

	int RefCount;                                        // +0x04
	int Unknown08[3];
	const char *Name;                                    // +0x14
	mcCullableType *Next;                                // +0x18
	mcCullableManager *Manager;                          // +0x1C
};

// Has the list of everything of one kind that is shown. The managers are in a list too, by their priority.
class mcCullableManager {
public:
	mcCullableManager();                                 // 0x00516F30
	virtual mcCullableType *Get(const char *folder, const char *name, const char *extension) = 0;
	virtual ~mcCullableManager();                        // 0x00517600
	virtual void Begin(int pass);
	virtual void End(int pass);
	virtual void Draw(int pass);                         // 0x005170B0

	mcCullableType *Find(const char *name);              // 0x00516FD0, and adds a reference
	void Load(mcCullableType *type, const char *folder, const char *name, const char *extension);	// 0x00517A30, and adds it to the types

	static void Add(mcCullableManager *manager);         // 0x005170E0

	mcCullableManager *Next;                             // +0x04
	int Unknown08[2];
	mcCullable *First;                                   // +0x10
	int Unknown14;
	int Priority;                                        // +0x18
	int Passes;                                          // +0x1C, a guess
	float Unknown20;
};

// There is one of each class, as long as someone needs it.
template <class T> class mcCullableManagerOf : public mcCullableManager {
public:
	mcCullableManagerOf(int passes, int priority, float distance)
	{
		NumUsers = 1;
		Passes = passes;
		Priority = priority;
		Unknown20 = distance;
	}

	static T *Acquire()
	{
		if (!Instance) {
#line 121 "..\\mclevel/cullable.h"
			Instance = NEW T;
			Add(Instance);
		} else {
			NumUsers++;
		}
		return Instance;
	}

	static T *GetInstance() { return Instance; }

	static void Free()
	{
		if (--NumUsers == 0) {
			delete Instance;
			Instance = 0;
		}
	}

private:
	static int NumUsers;
	static T *Instance;
};

// Something that is drawn where it can be seen. The type has a list of all that are shown.
class mcCullable {
public:
	mcCullable();
	virtual ~mcCullable();
	virtual void Draw(int pass);                         // passes are single bits
	virtual const Vector3 &GetPosition();                // 0x00517200, a guess: the same code as GetCenter
	virtual const Vector3 &GetCenter();                  // 0x00517200, that of the type
	virtual float GetRadius();                           // 0x00517210, that of the type
	virtual void Virtual14();                            // 0x005178F0
	virtual void Virtual18();                            // 0x00517220, chooses Lod

	bool IsInView();                                     // 0x005172C0
	void Unlink();                                       // 0x004BA580, the linker merged it with others. Our name.
	void Show();                                         // 0x005178D0
	void Hide();                                         // 0x005178E0
	void SetVisible(bool visible);                       // 0x00517A70

	bool Unknown04;                                      // +0x04
	char Lod;                                            // +0x05, 0 is the best one
	mcCullableType *Type;                                // +0x08
	mcCullable *Previous;                                // +0x0C
	mcCullable *Next;                                    // +0x10
};

#endif
