#include "pvz/GameObject/Plant.hpp"
#include "pvz/GameWorld/GameWorld.hpp"

Plant::Plant(GameWorld* world, ImageID imageID, int x, int y, int row, int col, int hp)
	: GameObject(imageID, x, y, LayerID::PLANTS, WIDTH, HEIGHT, AnimID::IDLE),
	  m_world(world), m_row(row), m_col(col), m_hp(hp) {
}

GameObjectType Plant::GetType() const {
	return GameObjectType::PLANT;
}

void Plant::TakeDamage(int damage) {
	m_hp -= damage;
	if (m_hp <= 0) {
		MarkDead();
	}
}

int Plant::GetHP() const {
	return m_hp;
}

void Plant::OnClick() {
	if (m_world != nullptr) {
		m_world->TryDeployBungeeZombieAt(m_row, m_col);
	}
}

void Plant::PlayIdleAnimation() {
	if (GetCurrentAnimation() != AnimID::IDLE) {
		PlayAnimation(AnimID::IDLE);
	}
}

//向日葵
Sunflower::Sunflower(GameWorld* world, int x, int y, int row, int col)
	: Plant(world, ImageID::SUNFLOWER, x, y, row, col, NORMAL_HP) {
}

GameObjectType Sunflower::GetType() const {
	return GameObjectType::SUNFLOWER;
}

void Sunflower::Update() {
	if (IsDead()) {
		return;
	}
	PlayIdleAnimation();
}

//坚果墙
Wallnut::Wallnut(GameWorld* world, int x, int y, int row, int col)
	: Plant(world, ImageID::WALLNUT, x, y, row, col, TOTAL_HP) {
}

void Wallnut::Update() {
	if (IsDead()) {
		return;
	}
//坚果血量低于总血量三分之一，图片换成裂开的坚果
	if (!m_isCracked && m_hp < TOTAL_HP / CRACKED_HP_DIVISOR) {
		ChangeImage(ImageID::WALLNUT_CRACKED);
		m_isCracked = true;
	}
	PlayIdleAnimation();
}

//豌豆射手
Peashooter::Peashooter(GameWorld* world, int x, int y, int row, int col)
	: Plant(world, ImageID::PEASHOOTER, x, y, row, col, NORMAL_HP) {
}

void Peashooter::Update() {
	if (IsDead()) {
		return;
	}

	PlayIdleAnimation();
	if (m_attackCooldown > 0) {
		--m_attackCooldown;
		return;
	}

	if (m_world != nullptr && m_world->HasZombieOnRight(m_row, GetX())) {
		m_world->SpawnPea(GetX() + PEA_OFFSET_X, GetY() + PEA_OFFSET_Y);
		m_attackCooldown = ATTACK_COOLDOWN_TICKS;//冷却时间
	}
}

Repeater::Repeater(GameWorld* world, int x, int y, int row, int col)
	: Plant(world, ImageID::REPEATER, x, y, row, col, NORMAL_HP) {
}

void Repeater::Update() {
	if (IsDead()) {
		return;
	}

	PlayIdleAnimation();
//第二发豌豆
	if (m_secondShotWait > 0) {
		--m_secondShotWait;
		if (m_secondShotWait == 0 && m_world != nullptr) {
			m_world->SpawnPea(GetX() + PEA_OFFSET_X, GetY() + PEA_OFFSET_Y);
		}
		return;
	}

	if (m_attackCooldown > 0) {
		--m_attackCooldown;
		return;
	}

	if (m_world != nullptr && m_world->HasZombieOnRight(m_row, GetX())) {
		m_world->SpawnPea(GetX() + PEA_OFFSET_X, GetY() + PEA_OFFSET_Y);
		m_secondShotWait = SECOND_SHOT_DELAY_TICKS;
		m_attackCooldown = ATTACK_COOLDOWN_TICKS;
	}
}
