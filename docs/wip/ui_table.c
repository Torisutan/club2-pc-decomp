// Two functions of src/age/ui/table.c. PlaceCell is byte-equal with CheckReferences and SetXY (an inline Set of uiPositionEventData).
// In the exe the code of CheckReferences in PlaceCell is the
// calls at 0x00564795/0x0056479C and 0x00564814/0x0056481B.
// PlaceCells, about 15 variants: frame right, 26 lines masked. The first Call of retail makes the datRef before the uiRef of the sender, as with a
// named datRef in a block, but then the frame is 4 bytes too small (the two other calls share their slots and are merged). Left besides: the order of the loads of the two sums.
#include "ui/table.h"
#include "ui/base.h"

// Our name and our guess: the exe takes and drops a reference to the event data before it uses it and again after the call. An
// inline function with the datRef by value and an empty body gives exactly these instructions; what it was for is not known
// (a check that no receiver kept the data, which is used again for the next event?). With it SetInteger 0x0055EEA0, SetString
// 0x0055EF10, SetPosition 0x00562C30, SetBlendColor 0x00562DA0, SetShadowColor 0x00563720 and uiTable::PlaceCell 0x005646E0 are
// byte-equal at their places. It is a statement without effect, so these functions wait for the decision of the user.
template <class T> inline void CheckReferences(datRef<T> data) {}
inline void SetXY(uiPositionEventData *data, int x, int y) { data->X = x; data->Y = y; }

// 0x005646E0
void uiTable::PlaceCell(int column, int row)
{
	uiRef<uiWidget> widget;
	int x = Columns[column].Position + GetCell(column, row).OffsetX + ScrollX + X;
	int y = Rows[row].Position + GetCell(column, row).OffsetY + ScrollY + Y;
	SetXY(&*CellPosition, x, y);
	if (uiBase::Get()->Find(GetCell(column, row).Id, widget, 0)) {
		CheckReferences(CellPosition);
		{
			datRef<uiEventData> data(CellPosition);
			Call(widget, GetCell(column, row).Method, this, uiVisualSetPosition, data);
		}
		CheckReferences(CellPosition);
	}
}

// 0x00564840
void uiTable::PlaceCells()
{
	uiRef<uiWidget> widget;
	uiRef<uiBase> base = uiBase::Get();
	for (int column = 0; column < ColumnCount; column++) {
		for (int row = 0; row < RowCount; row++) {
			int x = Columns[column].Position + ScrollX + X;
			int y = Rows[row].Position + ScrollY + Y;
			Cell &cell = GetCell(column, row);
			CellsPosition->Y = cell.OffsetY + y;
			CellsPosition->X = cell.OffsetX + x;
			if (base->Find(GetCell(column, row).Id, widget, 0)) {
				CheckReferences(CellsPosition);
				Call(widget, GetCell(column, row).Method, this, uiVisualSetPosition, datRef<uiEventData>(CellsPosition));
				CheckReferences(CellsPosition);
				if (x >= X - MarginLeft && y >= Y - MarginTop && x + Columns[column].Size <= X + Width + MarginRight &&
					y + Rows[row].Size <= Y + Height + MarginBottom)
					Call(widget, GetCell(column, row).Method, this, uiTableCellShown, 0);
				else
					Call(widget, GetCell(column, row).Method, this, uiTableCellHidden, 0);
			}
		}
	}
	SendEvent(uiTableDrawn, 0);
}
