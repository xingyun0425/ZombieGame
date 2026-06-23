#ifndef SUN_HPP__
#define SUN_HPP__

#include "pvz/GameObject/GameObject.hpp"

class SunObject : public GameObject {
public:
	SunObject(GameWorld* world, int x, int targetY, int value = 25);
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
	int m_value = 25;
	int m_fallSpeed = 4;
};

#endif
