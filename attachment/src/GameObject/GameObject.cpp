#include "pvz/GameObject/GameObject.hpp"

// Your everything begins from here.

bool GameObject::IsDead() const {
	return m_dead;
}

void GameObject::MarkDead() {
	m_dead = true;
}
