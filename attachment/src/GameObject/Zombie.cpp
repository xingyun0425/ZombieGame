#include "pvz/GameObject/Zombie.hpp"
#include "pvz/GameWorld/GameWorld.hpp"

#include <algorithm>

//普通僵尸
GameObjectType Zombie::GetType() const {
	return GameObjectType::ZOMBIE;
}

void Zombie::TakeDamage(int damage) {
	m_hp -= damage;
	if (m_hp <= 0) {
		MarkDead();
	}
}

int Zombie::GetHP() const {
	return m_hp;
}

void Zombie::SetEating(bool eating) {
	m_isEating = eating;
}

bool Zombie::CanEatPlant() const {
	return !m_isPoleRunning && !m_isJumping;
}

int Zombie::GetPlantBiteDamage() const {
	return PLANT_BITE_DAMAGE;
}

//构造函数
Zombie::Zombie(int x, int y, int hp, GameWorld* world)
	: Zombie(ZombieKind::Regular, ImageID::REGULAR_ZOMBIE, x, y, hp, DEFAULT_SPEED, world) {
}

Zombie::Zombie(ZombieKind kind, ImageID imageID, int x, int y, int hp, int speed, GameWorld* world)
	: GameObject(imageID, x, y, LayerID::ZOMBIES, WIDTH, HEIGHT, kind == ZombieKind::Pole ? AnimID::RUN : AnimID::WALK),
	  m_world(world), m_kind(kind), m_hp(hp), m_speed(speed), m_isPoleRunning(kind == ZombieKind::Pole) {
}

void Zombie::Update() {
	if (IsDead()) {
		return;
	}
	//如果是路障僵尸或铁桶僵尸，并且血量低于 200，就换成普通僵尸图片
	if ((m_kind == ZombieKind::Conehead || m_kind == ZombieKind::Bucket) && m_hp <= ARMOR_BREAK_HP) {
		ChangeImage(ImageID::REGULAR_ZOMBIE);
		m_kind = ZombieKind::Regular;
	}

	if (m_isJumping) {
		if (GetCurrentAnimation() != AnimID::JUMP) {
			PlayAnimation(AnimID::JUMP);
		}
		--m_jumpTicks;
		if (m_jumpTicks <= 0) {
			m_isJumping = false;
			m_isPoleRunning = false;
			const int landingX = GetX() - POLE_JUMP_DISTANCE;
			MoveTo(landingX, GetY());
			PlayAnimation(AnimID::WALK);
		}
		return;
	}
//原地吃
	if (m_isEating) {
		if (GetCurrentAnimation() != AnimID::EAT) {
			PlayAnimation(AnimID::EAT);
		}
		return;
	}
//撑杆跳僵尸
	if (m_isPoleRunning) {
		if (m_world != nullptr && m_world->HasPlantAt(GetX() - POLE_PLANT_CHECK_OFFSET_X, GetY(), GetWidth(), GetHeight())) {
			m_isJumping = true;
			m_jumpTicks = POLE_JUMP_TICKS;
			PlayAnimation(AnimID::JUMP);
			return;
		}

		const int nx = GetX() - POLE_RUN_SPEED;
		MoveTo(nx, GetY());
		if (GetCurrentAnimation() != AnimID::RUN) {
			PlayAnimation(AnimID::RUN);
		}
		if (nx < OFFSCREEN_LEFT_X) {
			MarkDead();
		}
		return;
	}

	const int nx = GetX() - m_speed;
	MoveTo(nx, GetY());
	if (GetCurrentAnimation() != AnimID::WALK) {
		PlayAnimation(AnimID::WALK);
	}

	if (nx < OFFSCREEN_LEFT_X) {
		MarkDead();
	}
}

void Zombie::OnClick() {
}
//蹦极僵尸
BungeeZombie::BungeeZombie(GameWorld* world, int x, int targetY, int row, int col)
	: GameObject(ImageID::BUNGEE_ZOMBIE, x, targetY + START_OFFSET_Y, LayerID::ZOMBIES, WIDTH, HEIGHT, AnimID::NO_ANIMATION),
	  m_world(world), m_targetY(targetY), m_row(row), m_col(col) {
}

GameObjectType BungeeZombie::GetType() const {
	return GameObjectType::BUNGEE;
}

void BungeeZombie::TakeDamage(int damage) {
	m_hp -= damage;
	if (m_hp <= 0) {
		MarkDead();
	}
}

int BungeeZombie::GetHP() const {
	return m_hp;
}

void BungeeZombie::Update() {
	if (IsDead()) {
		return;
	}
//下降
	if (m_state == State::DESCENDING) {
		const int nextY = GetY() - MOVE_SPEED;
		if (nextY <= m_targetY) {
			MoveTo(GetX(), m_targetY);
			ChangeImage(ImageID::BUNGEE_ZOMBIE_GRAB);
			m_state = State::GRABBING;
		} else {
			MoveTo(GetX(), nextY);
		}
		return;
	}
//抓植物
	if (m_state == State::GRABBING) {
		--m_grabTicks;
		if (m_grabTicks <= 0) {
			if (m_world != nullptr) {
				m_world->StealPlantAt(m_row, m_col);
			}
			ChangeImage(ImageID::BUNGEE_ZOMBIE);
			m_state = State::RETREATING;
		}
		return;
	}
//向上移动
	const int nextY = GetY() + MOVE_SPEED;
	MoveTo(GetX(), nextY);
	if (nextY >= WINDOW_HEIGHT + OFFSCREEN_BOTTOM_OFFSET) {
		MarkDead();
	}
}

void BungeeZombie::OnClick() {
}
