#ifndef PLANT_HPP__
#define PLANT_HPP__

#include "pvz/GameObject/GameObject.hpp"

class Sunflower : public GameObject {
public:
	Sunflower(GameWorld* world, int x, int y, int row, int col);
	~Sunflower() override = default;

	GameObjectType GetType() const override;
	void TakeDamage(int damage) override;
	int GetHP() const override;

	void Update() override;
	void OnClick() override;

private:
	GameWorld* m_world = nullptr;
	int m_row = 0;
	int m_col = 0;
	int m_hp = 340;
};

class Wallnut : public GameObject {
public:
	Wallnut(GameWorld* world, int x, int y, int row, int col);
	~Wallnut() override = default;

	GameObjectType GetType() const override;
	void TakeDamage(int damage) override;
	int GetHP() const override;

	void Update() override;
	void OnClick() override;

private:
	static constexpr int TOTAL_HP = 3600;
	GameWorld* m_world = nullptr;
	int m_row = 0;
	int m_col = 0;
	int m_hp = TOTAL_HP;
	bool m_isCracked = false;
};

class Peashooter : public GameObject {
public:
	Peashooter(GameWorld* world, int x, int y, int row, int col);
	~Peashooter() override = default;

	GameObjectType GetType() const override;
	void TakeDamage(int damage) override;
	int GetHP() const override;

	void Update() override;
	void OnClick() override;

private:
	GameWorld* m_world = nullptr;
	int m_row = 0;
	int m_col = 0;
	int m_hp = 340;
	int m_attackCooldown = 0;
};

class Repeater : public GameObject {
public:
	Repeater(GameWorld* world, int x, int y, int row, int col);
	~Repeater() override = default;

	GameObjectType GetType() const override;
	void TakeDamage(int damage) override;
	int GetHP() const override;

	void Update() override;
	void OnClick() override;

private:
	GameWorld* m_world = nullptr;
	int m_row = 0;
	int m_col = 0;
	int m_hp = 340;
	int m_attackCooldown = 0;
	int m_secondShotWait = 0;
};

#endif
