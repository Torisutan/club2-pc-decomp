// aiScanner::Update, 10 variants. 5 lines of 86 differ: retail stores x and y of the transformed place after z. Position.Dot(matrix) stores
// them so, but then the products of y and z come in another order.
// 0x004BA590
void aiScanner::Update(const Matrix34 &matrix, const Vector3 &position)
{
	Angle += TurnSpeed * datTimeManager::GetSeconds();
	if (Angle > 2.0f * PI)
		Angle -= 2.0f * PI;
	Count++;
	// Now and then right behind the car.
	if ((Count & 0x7f) == 0)
		Position.Set(0.0f, 0.0f, Offset);
	else
		Position.Set(sinf(Angle) * Offset, 0.0f, -(fabsf(cosf(Angle)) * Offset));
	Position.Dot(Position, matrix);
	Position.Add(position);
	Position.Subtract(matrix.d);
}
