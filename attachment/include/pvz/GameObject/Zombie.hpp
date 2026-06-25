#ifndef ZOMBIE_HPP__
#define ZOMBIE_HPP__

#include "pvz/GameObject/GameObject.hpp"

enum class ZombieKind {
	Regular,
	Conehead,
	Bucket,
	Pole,
};

class Zombie : public GameObject {
public:
	static constexpr int WIDTH = 20;
	static constexpr int HEIGHT = 80;
	static constexpr int DEFAULT_SPEED = 1;

	Zombie(int x, int y, int hp = 100, GameWorld* world = nullptr);
	Zombie(ZombieKind kind, ImageID imageID, int x, int y, int hp, int speed, GameWorld* world = nullptr);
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
	static constexpr int PLANT_BITE_DAMAGE = 4;
	static constexpr int ARMOR_BREAK_HP = 200;
	static constexpr int POLE_PLANT_CHECK_OFFSET_X = 60;
	static constexpr int POLE_JUMP_DISTANCE = 150;
	static constexpr int POLE_JUMP_TICKS = 42;
	static constexpr int POLE_RUN_SPEED = 2;
	static constexpr int OFFSCREEN_LEFT_X = -50;

	GameWorld* m_world = nullptr;
	ZombieKind m_kind;
	int m_hp;
	int m_speed;
	bool m_isEating = false;
	bool m_isPoleRunning = false;
	bool m_isJumping = false;
	int m_jumpTicks = 0;
};

class BungeeZombie : public GameObject {
public:
	static constexpr int WIDTH = 20;
	static constexpr int HEIGHT = 80;
	static constexpr int DEFAULT_HP = 450;
	static constexpr int GRAB_TICKS = 20;

	BungeeZombie(GameWorld* world, int x, int targetY, int row, int col);
	~BungeeZombie() override = default;

	GameObjectType GetType() const override;
	void TakeDamage(int damage) override;
	int GetHP() const override;

	void Update() override;
	void OnClick() override;

private:
	static constexpr int START_OFFSET_Y = 180;
	static constexpr int MOVE_SPEED = 8;
	static constexpr int OFFSCREEN_BOTTOM_OFFSET = 80;

	enum class State {
		DESCENDING,
		GRABBING,
		RETREATING,
	};

	GameWorld* m_world = nullptr;
	int m_targetY = 0;
	int m_row = 0;
	int m_col = 0;
	int m_hp = DEFAULT_HP;
	int m_grabTicks = GRAB_TICKS;
	State m_state = State::DESCENDING;
};

#endif
