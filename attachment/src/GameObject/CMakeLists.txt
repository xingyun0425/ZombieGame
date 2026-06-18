cmake_minimum_required(VERSION 3.16)

add_library(
  GameObject
  STATIC
  GameObject.cpp
  Plant.cpp
  Projectile.cpp
  Sun.cpp
  Zombie.cpp
)

target_link_libraries(
  GameObject
  Framework
)
