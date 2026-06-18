#include "pvz/GameObject/Sun.hpp"
#include "pvz/GameWorld/GameWorld.hpp"

GameObjectType SunObject::GetType() const {
	return GameObjectType::SUN;
}

SunObject::SunObject(GameWorld* world, int x, int y, int value)
	: GameObject(ImageID::SUN, x, WINDOW_HEIGHT + 40, LayerID::SUN, 80, 80, AnimID::IDLE),
	  m_world(world), m_targetY(y), m_value(value) {
}

SunObject::SunObject(GameWorld* world, int x, int y, int targetY, int value)
	: GameObject(ImageID::SUN, x, y, LayerID::SUN, 80, 80, AnimID::IDLE),
	  m_world(world), m_targetY(targetY), m_value(value) {
}

void SunObject::Update() {
	if (GetY() > m_targetY) {
		int nextY = GetY() - m_fallSpeed;
		if (nextY < m_targetY) {
			nextY = m_targetY;
		}
		MoveTo(GetX(), nextY);
	}
	PlayAnimation(AnimID::IDLE);
	++m_age;
	if (m_age >= m_lifetime) {
		MarkDead();
	}
}

void SunObject::OnClick() {
	if (m_world != nullptr) {
		m_world->AddSun(m_value);
	}
	MarkDead();
}
