#ifndef PLANT_HPP__
#define PLANT_HPP__

#include "pvz/GameObject/GameObject.hpp"

class Plant : public GameObject {
public:
	static constexpr int WIDTH = 60;
	static constexpr int HEIGHT = 80;
	static constexpr int NORMAL_HP = 340;

	Plant(GameWorld* world, ImageID imageID, int x, int y, int row, int col, int hp);
	~Plant() override = default;

	GameObjectType GetType() const override;
	void TakeDamage(int damage) override;
	int GetHP() const override;
	void OnClick() override;

protected:
	void PlayIdleAnimation();

	GameWorld* m_world = nullptr;
	int m_row = 0;
	int m_col = 0;
	int m_hp = 0;
};

class Sunflower : public Plant {
public:
	Sunflower(GameWorld* world, int x, int y, int row, int col);
	~Sunflower() override = default;

	GameObjectType GetType() const override;
	void Update() override;
};

class Wallnut : public Plant {
public:
	Wallnut(GameWorld* world, int x, int y, int row, int col);
	~Wallnut() override = default;

	void Update() override;

private:
	static constexpr int TOTAL_HP = 3600;
	static constexpr int CRACKED_HP_DIVISOR = 3;
	bool m_isCracked = false;
};

class Peashooter : public Plant {
public:
	Peashooter(GameWorld* world, int x, int y, int row, int col);
	~Peashooter() override = default;

	void Update() override;

private:
	static constexpr int PEA_OFFSET_X = 30;
	static constexpr int PEA_OFFSET_Y = 20;
	static constexpr int ATTACK_COOLDOWN_TICKS = 32;
	int m_attackCooldown = 0;
};

class Repeater : public Plant {
public:
	Repeater(GameWorld* world, int x, int y, int row, int col);
	~Repeater() override = default;

	void Update() override;

private:
	static constexpr int PEA_OFFSET_X = 30;
	static constexpr int PEA_OFFSET_Y = 20;
	static constexpr int ATTACK_COOLDOWN_TICKS = 32;
	static constexpr int SECOND_SHOT_DELAY_TICKS = 5;
	int m_attackCooldown = 0;
	int m_secondShotWait = 0;
};

#endif
