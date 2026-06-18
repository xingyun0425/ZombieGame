#ifndef ZOMBIE_HPP__
#define ZOMBIE_HPP__

#include "pvz/GameObject/GameObject.hpp"

class Zombie : public GameObject {
public:
	Zombie(int x, int y, int hp = 100, GameWorld* world = nullptr);
	Zombie(ImageID imageID, int x, int y, int hp, int speed, GameWorld* world = nullptr);
	~Zombie() override = default;

	GameObjectType GetType() const override;
	void TakeDamage(int damage) override;
	int GetHP() const override;
	void SetEating(bool eating);
	bool CanEatPlant() const;
	int GetPlantBiteDamage() const;

	void Update() override;
	void OnClick() override;

private:
	GameWorld* m_world = nullptr;
	ImageID m_imageID;
	int m_hp;
	int m_speed;
	bool m_isEating = false;
	bool m_isPoleRunning = false;
	bool m_isJumping = false;
	int m_jumpTicks = 0;
};

class BungeeZombie : public GameObject {
public:
	BungeeZombie(GameWorld* world, int x, int targetY, int row, int col);
	~BungeeZombie() override = default;

	GameObjectType GetType() const override;
	void TakeDamage(int damage) override;
	int GetHP() const override;

	void Update() override;
	void OnClick() override;

private:
	enum class State {
		DESCENDING,
		GRABBING,
		RETREATING,
	};

	GameWorld* m_world = nullptr;
	int m_targetY = 0;
	int m_row = 0;
	int m_col = 0;
	int m_hp = 450;
	int m_grabTicks = 20;
	State m_state = State::DESCENDING;
};

#endif
