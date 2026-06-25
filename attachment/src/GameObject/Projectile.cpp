#include "pvz/GameObject/Projectile.hpp"

PeaObject::PeaObject(int x, int y)
	: GameObject(ImageID::PEA, x, y, LayerID::PROJECTILES, WIDTH, HEIGHT, AnimID::NO_ANIMATION) {
}

GameObjectType PeaObject::GetType() const {
	return GameObjectType::PROJECTILE;
}

void PeaObject::Update() {
	if (IsDead()) {
		return;
	}
//计算豌豆下一帧的 x 坐标
	const int nextX = GetX() + m_speed;
	MoveTo(nextX, GetY());
	if (nextX >= WINDOW_WIDTH) {
		MarkDead();
	}
}

void PeaObject::OnClick() {
}
