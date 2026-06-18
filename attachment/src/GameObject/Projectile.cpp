#include "pvz/GameObject/Projectile.hpp"

PeaObject::PeaObject(int x, int y)
	: GameObject(ImageID::PEA, x, y, LayerID::PROJECTILES, 28, 28, AnimID::NO_ANIMATION) {
}

GameObjectType PeaObject::GetType() const {
	return GameObjectType::PROJECTILE;
}

void PeaObject::Update() {
	if (IsDead()) {
		return;
	}

	const int nextX = GetX() + m_speed;
	MoveTo(nextX, GetY());
	if (nextX >= WINDOW_WIDTH) {
		MarkDead();
	}
}

void PeaObject::OnClick() {
}
