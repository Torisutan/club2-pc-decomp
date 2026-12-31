// The rest of src/age/atl/binheap.h.
// MoveDown (0x005E5E80): same steps, other registers (over 100 lines differ).
// 0x005E5E80
template <class Key, class T> void atBinHeap<Key, T>::MoveDown(unsigned int start)
{
	Key priority = Nodes[start].Priority;
	T data = Nodes[start].Data;
	Node **owner = Nodes[start].Owner;
	unsigned int index = start;
	unsigned int smallest = index;
	if (index * 2 <= Count && Nodes[index * 2].Priority < Nodes[index].Priority)
		smallest = index * 2;
	if (index * 2 + 1 <= Count && Nodes[index * 2 + 1].Priority < Nodes[smallest].Priority)
		smallest = index * 2 + 1;
	while (smallest != index) {
		Nodes[index].Priority = Nodes[smallest].Priority;
		Nodes[index].Data = Nodes[smallest].Data;
		Nodes[index].Owner = Nodes[smallest].Owner;
		*Nodes[index].Owner = &Nodes[index];
		Nodes[smallest].Priority = priority;
		index = smallest;
		if (index * 2 <= Count && Nodes[index * 2].Priority < Nodes[index].Priority)
			smallest = index * 2;
		if (index * 2 + 1 <= Count && Nodes[index * 2 + 1].Priority < Nodes[smallest].Priority)
			smallest = index * 2 + 1;
	}
	if (index != start) {
		Nodes[index].Data = data;
		Nodes[index].Owner = owner;
		*Nodes[index].Owner = &Nodes[index];
	}
}
