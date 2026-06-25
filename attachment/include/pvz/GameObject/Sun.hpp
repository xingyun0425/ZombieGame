#ifndef SUN_HPP__
#define SUN_HPP__

#include "pvz/GameObject/GameObject.hpp"

class SunObject : public GameObject {
public:
	static constexpr int WIDTH = 80;
	static constexpr int HEIGHT = 80;
	static constexpr int DEFAULT_VALUE = 25;
	static constexpr int FALL_SPEED = 4;

	SunObject(GameWorld* world, int x, int targetY, int value = DEFAULT_VALUE);
	SunObject(GameWorld* world, int x, int y, int targetY, int value);
	SunObject(GameWorld* world, int x, int y, int targetX, int targetY, int value);
	~SunObject() override = default;

	GameObjectType GetType() const override;
	void Update() override;
	void OnClick() override;

private:
	GameWorld* m_world = nullptr;
	int m_targetX = 0;
	int m_targetY = 0;
	int m_value = DEFAULT_VALUE;
	int m_fallSpeed = FALL_SPEED;
};

#endif
