// Not exact: the two functions of src/age/ui/table.c that place the widgets of the cells. Both have what the other functions with
// this note in docs/wip/ui_*.c have: the exe adds and drops a reference to the position before it makes the datRef for the call, and
// does it again after it has destroyed that. The source of these two pairs is not known. An inline that takes a datRef by value and
// does nothing would give them, but nothing shows that there was one. The sums of the positions also have another order.
#include "ui/table.h"
#include "ui/base.h"

// 0x005646E0
void uiTable::PlaceCell(int column, int row)
{
	uiRef<uiWidget> widget;
	Cell &cell = GetCell(column, row);
	int x = Columns[column].Position + cell.OffsetX + ScrollX + X;
	int y = Rows[row].Position + cell.OffsetY + ScrollY + Y;
	CellPosition->X = x;
	CellPosition->Y = y;
	if (uiBase::Get()->Find(GetCell(column, row).Id, widget, 0)) {
		datRef<uiEventData> data(CellPosition);
		Call(widget, GetCell(column, row).Method, this, uiVisualSetPosition, data);
	}
}

// 0x00564840
void uiTable::PlaceCells()
{
	uiRef<uiWidget> widget;
	uiRef<uiBase> base = uiBase::Get();
	for (int column = 0; column < ColumnCount; column++) {
		for (int row = 0; row < RowCount; row++) {
			int x = X + ScrollX + Columns[column].Position;
			int y = Y + ScrollY + Rows[row].Position;
			Cell &cell = GetCell(column, row);
			CellsPosition->Y = cell.OffsetY + y;
			CellsPosition->X = cell.OffsetX + x;
			if (base->Find(GetCell(column, row).Id, widget, 0)) {
				{
					datRef<uiEventData> data(CellsPosition);
					Call(widget, GetCell(column, row).Method, this, uiVisualSetPosition, data);
				}
				if (x < X - MarginLeft || y < Y - MarginTop || x + Columns[column].Size > MarginRight + Width + X ||
					y + Rows[row].Size > MarginBottom + Height + Y)
					Call(widget, GetCell(column, row).Method, this, uiTableCellHidden, 0);
				else
					Call(widget, GetCell(column, row).Method, this, uiTableCellShown, 0);
			}
		}
	}
	SendEvent(uiTableDrawn, 0);
}
