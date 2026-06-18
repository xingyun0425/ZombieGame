#include "pvz/GameObject/Zombie.hpp"
#include "pvz/GameWorld/GameWorld.hpp"

#include <algorithm>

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
	return 4;
}

Zombie::Zombie(int x, int y, int hp, GameWorld* world)
	: Zombie(ImageID::REGULAR_ZOMBIE, x, y, hp, 1, world) {
}

Zombie::Zombie(ImageID imageID, int x, int y, int hp, int speed, GameWorld* world)
	: GameObject(imageID, x, y, LayerID::ZOMBIES, 20, 80, imageID == ImageID::POLE_VAULTING_ZOMBIE ? AnimID::RUN : AnimID::WALK),
	  m_world(world), m_imageID(imageID), m_hp(hp), m_speed(speed), m_isPoleRunning(imageID == ImageID::POLE_VAULTING_ZOMBIE) {
}

void Zombie::Update() {
	if (IsDead()) {
		return;
	}

	if ((m_imageID == ImageID::CONEHEAD_ZOMBIE || m_imageID == ImageID::BUCKET_HEAD_ZOMBIE) && m_hp <= 200) {
		ChangeImage(ImageID::REGULAR_ZOMBIE);
		m_imageID = ImageID::REGULAR_ZOMBIE;
	}

	if (m_isJumping) {
		if (GetCurrentAnimation() != AnimID::JUMP) {
			PlayAnimation(AnimID::JUMP);
		}
		--m_jumpTicks;
		if (m_jumpTicks <= 0) {
			m_isJumping = false;
			m_isPoleRunning = false;
			const int landingX = std::max(35, GetX() - 150);
			MoveTo(landingX, GetY());
			PlayAnimation(AnimID::WALK);
		}
		return;
	}

	if (m_isEating) {
		if (GetCurrentAnimation() != AnimID::EAT) {
			PlayAnimation(AnimID::EAT);
		}
		return;
	}

	if (m_isPoleRunning) {
		if (m_world != nullptr && m_world->HasPlantAt(GetX() - 40, GetY(), GetWidth(), GetHeight())) {
			m_isJumping = true;
			m_jumpTicks = 42;
			PlayAnimation(AnimID::JUMP);
			return;
		}

		const int nx = GetX() - 2;
		MoveTo(nx, GetY());
		if (GetCurrentAnimation() != AnimID::RUN) {
			PlayAnimation(AnimID::RUN);
		}
		if (nx < -50) {
			MarkDead();
		}
		return;
	}

	const int nx = GetX() - m_speed;
	MoveTo(nx, GetY());
	if (GetCurrentAnimation() != AnimID::WALK) {
		PlayAnimation(AnimID::WALK);
	}

	if (nx < -50) {
		MarkDead();
	}
}

void Zombie::OnClick() {
}

BungeeZombie::BungeeZombie(GameWorld* world, int x, int targetY, int row, int col)
	: GameObject(ImageID::BUNGEE_ZOMBIE, x, targetY + 180, LayerID::ZOMBIES, 20, 80, AnimID::NO_ANIMATION),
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

	if (m_state == State::DESCENDING) {
		const int nextY = GetY() - 8;
		if (nextY <= m_targetY) {
			MoveTo(GetX(), m_targetY);
			ChangeImage(ImageID::BUNGEE_ZOMBIE_GRAB);
			m_state = State::GRABBING;
		} else {
			MoveTo(GetX(), nextY);
		}
		return;
	}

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

	const int nextY = GetY() + 8;
	MoveTo(GetX(), nextY);
	if (nextY >= WINDOW_HEIGHT + 80) {
		MarkDead();
	}
}

void BungeeZombie::OnClick() {
}
