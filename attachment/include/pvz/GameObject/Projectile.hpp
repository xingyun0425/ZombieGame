#ifndef PROJECTILE_HPP__
#define PROJECTILE_HPP__

#include "pvz/GameObject/GameObject.hpp"

class PeaObject : public GameObject {
public:
	static constexpr int WIDTH = 28;
	static constexpr int HEIGHT = 28;
	static constexpr int SPEED = 8;

	PeaObject(int x, int y);
	~PeaObject() override = default;

	GameObjectType GetType() const override;
	void Update() override;
	void OnClick() override;

private:
	int m_speed = SPEED;
};

#endif
