#include "pvz/GameObject/Plant.hpp"
#include "pvz/GameWorld/GameWorld.hpp"

Sunflower::Sunflower(GameWorld* world, int x, int y, int row, int col)
	: GameObject(ImageID::SUNFLOWER, x, y, LayerID::PLANTS, 60, 80, AnimID::IDLE),
	  m_world(world), m_row(row), m_col(col) {
}

GameObjectType Sunflower::GetType() const {
	return GameObjectType::SUNFLOWER;
}

void Sunflower::TakeDamage(int damage) {
	m_hp -= damage;
	if (m_hp <= 0) {
		MarkDead();
	}
}

int Sunflower::GetHP() const {
	return m_hp;
}

void Sunflower::Update() {
	if (IsDead()) {
		return;
	}
	if (GetCurrentAnimation() != AnimID::IDLE) {
		PlayAnimation(AnimID::IDLE);
	}
}

void Sunflower::OnClick() {
	if (m_world != nullptr) {
		m_world->TryDeployBungeeZombieAt(m_row, m_col);
	}
}

Wallnut::Wallnut(GameWorld* world, int x, int y, int row, int col)
	: GameObject(ImageID::WALLNUT, x, y, LayerID::PLANTS, 60, 80, AnimID::IDLE),
	  m_world(world), m_row(row), m_col(col) {
}

GameObjectType Wallnut::GetType() const {
	return GameObjectType::PLANT;
}

void Wallnut::TakeDamage(int damage) {
	m_hp -= damage;
	if (m_hp <= 0) {
		MarkDead();
	}
}

int Wallnut::GetHP() const {
	return m_hp;
}

void Wallnut::Update() {
	if (IsDead()) {
		return;
	}

	if (!m_isCracked && m_hp < TOTAL_HP / 3) {
		ChangeImage(ImageID::WALLNUT_CRACKED);
		m_isCracked = true;
	}
	if (GetCurrentAnimation() != AnimID::IDLE) {
		PlayAnimation(AnimID::IDLE);
	}
}

void Wallnut::OnClick() {
	if (m_world != nullptr) {
		m_world->TryDeployBungeeZombieAt(m_row, m_col);
	}
}

Peashooter::Peashooter(GameWorld* world, int x, int y, int row, int col)
	: GameObject(ImageID::PEASHOOTER, x, y, LayerID::PLANTS, 60, 80, AnimID::IDLE),
	  m_world(world), m_row(row), m_col(col) {
}

GameObjectType Peashooter::GetType() const {
	return GameObjectType::PLANT;
}

void Peashooter::TakeDamage(int damage) {
	m_hp -= damage;
	if (m_hp <= 0) {
		MarkDead();
	}
}

int Peashooter::GetHP() const {
	return m_hp;
}

void Peashooter::Update() {
	if (IsDead()) {
		return;
	}

	if (GetCurrentAnimation() != AnimID::IDLE) {
		PlayAnimation(AnimID::IDLE);
	}
	if (m_attackCooldown > 0) {
		--m_attackCooldown;
		return;
	}

	if (m_world != nullptr && m_world->HasZombieOnRight(m_row, GetX())) {
		m_world->SpawnPea(GetX() + 30, GetY() + 20);
		m_attackCooldown = 32;
	}
}

void Peashooter::OnClick() {
	if (m_world != nullptr) {
		m_world->TryDeployBungeeZombieAt(m_row, m_col);
	}
}

Repeater::Repeater(GameWorld* world, int x, int y, int row, int col)
	: GameObject(ImageID::REPEATER, x, y, LayerID::PLANTS, 60, 80, AnimID::IDLE),
	  m_world(world), m_row(row), m_col(col) {
}

GameObjectType Repeater::GetType() const {
	return GameObjectType::PLANT;
}

void Repeater::TakeDamage(int damage) {
	m_hp -= damage;
	if (m_hp <= 0) {
		MarkDead();
	}
}

int Repeater::GetHP() const {
	return m_hp;
}

void Repeater::Update() {
	if (IsDead()) {
		return;
	}

	if (GetCurrentAnimation() != AnimID::IDLE) {
		PlayAnimation(AnimID::IDLE);
	}

	if (m_secondShotWait > 0) {
		--m_secondShotWait;
		if (m_secondShotWait == 0 && m_world != nullptr) {
			m_world->SpawnPea(GetX() + 30, GetY() + 20);
		}
		return;
	}

	if (m_attackCooldown > 0) {
		--m_attackCooldown;
		return;
	}

	if (m_world != nullptr && m_world->HasZombieOnRight(m_row, GetX())) {
		m_world->SpawnPea(GetX() + 30, GetY() + 20);
		m_secondShotWait = 5;
		m_attackCooldown = 32;
	}
}

void Repeater::OnClick() {
	if (m_world != nullptr) {
		m_world->TryDeployBungeeZombieAt(m_row, m_col);
	}
}
