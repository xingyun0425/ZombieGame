#ifndef GAMEOBJECT_HPP__
#define GAMEOBJECT_HPP__

#include "pvz/Framework/ObjectBase.hpp"

enum class GameObjectType {
	GENERIC = 0,
	SUN,
	ZOMBIE,
	BUNGEE,
	PLANT,
	SUNFLOWER,
	PROJECTILE,
};

// Declares the class name GameWorld so that its pointers can be used.
class GameWorld;

class GameObject : public ObjectBase {
public:
	explicit GameObject(ImageID imageID, int x, int y, LayerID layer, int width, int height, AnimID animID)
		: ObjectBase(imageID, x, y, layer, width, height, animID) {}

	bool IsDead() const override;
	void MarkDead();
	virtual GameObjectType GetType() const { return GameObjectType::GENERIC; }
	virtual void TakeDamage(int) {}
	virtual int GetHP() const { return 0; }

protected:
	bool m_dead = false;

private:

};

#endif // !GAMEOBJECT_HPP__
