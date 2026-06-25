#include "pvz/GameObject/Sun.hpp"
#include "pvz/GameWorld/GameWorld.hpp"

namespace {
int StepToward(int current, int target, int speed) {
	if (current < target) {
		const int next = current + speed;
		return next > target ? target : next;
	}
	if (current > target) {
		const int next = current - speed;
		return next < target ? target : next;
	}
	return current;
}
}

GameObjectType SunObject::GetType() const {
	return GameObjectType::SUN;
}

SunObject::SunObject(GameWorld* world, int x, int y, int value)
	: GameObject(ImageID::SUN, x, WINDOW_HEIGHT + HEIGHT / 2, LayerID::SUN, WIDTH, HEIGHT, AnimID::IDLE),
	  m_world(world), m_targetX(x), m_targetY(y), m_value(value) {
}

SunObject::SunObject(GameWorld* world, int x, int y, int targetY, int value)
	: GameObject(ImageID::SUN, x, y, LayerID::SUN, WIDTH, HEIGHT, AnimID::IDLE),
	  m_world(world), m_targetX(x), m_targetY(targetY), m_value(value) {
}

SunObject::SunObject(GameWorld* world, int x, int y, int targetX, int targetY, int value)
	: GameObject(ImageID::SUN, x, y, LayerID::SUN, WIDTH, HEIGHT, AnimID::IDLE),
	  m_world(world), m_targetX(targetX), m_targetY(targetY), m_value(value) {
}
//向日葵死亡时散落多个阳光，就可以从同一个位置飞向不同目标点
void SunObject::Update() {
	if (GetX() != m_targetX || GetY() != m_targetY) {
		MoveTo(StepToward(GetX(), m_targetX, m_fallSpeed),
			   StepToward(GetY(), m_targetY, m_fallSpeed));
	}
	if (GetCurrentAnimation() != AnimID::IDLE) {
		PlayAnimation(AnimID::IDLE);
	}
}

void SunObject::OnClick() {
	if (m_world != nullptr) {
		m_world->AddSun(m_value);
	}
	MarkDead();
}
