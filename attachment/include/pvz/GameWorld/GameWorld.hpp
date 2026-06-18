#ifndef GAMEWORLD_HPP__
#define GAMEWORLD_HPP__

#include <list>
#include <memory>
#include <array>
#include <utility>
#include <unordered_map>
#include <unordered_set>
#include <vector>

#include "pvz/Framework/WorldBase.hpp"

#include "pvz/GameObject/GameObject.hpp"

#include "pvz/Framework/TextBase.hpp"
#include "pvz/utils.hpp"

class GameWorld : public WorldBase {
public:
  GameWorld() = default;
  ~GameWorld() = default;

  void Init() override;

  LevelStatus Update() override;

  void CleanUp() override;

  void AddSun(int amount);
  void SpawnSunBurst(int x, int y);
  void SpawnRandomSun();
  void SpawnSunflower(int row, int col);
  void SpawnWallnut(int row, int col);
  void SpawnPeashooter(int row, int col);
  void SpawnRepeater(int row, int col);
  void SpawnPea(int x, int y);
  bool HasZombieOnRight(int row, int x) const;
  bool HasPlantAt(int x, int y, int width, int height) const;
  bool StealPlantAt(int row, int col);

  // Click-entry helpers used by the card and slot sprites.
  bool SelectZombieCard(int index);
  bool TryDeployZombieCardAt(int row, int col);
  bool TryDeployBungeeZombieAt(int row, int col);

private:
  std::vector<std::unique_ptr<ObjectBase>> m_objects;//静态物体
  std::vector<std::unique_ptr<GameObject>> m_gameObjects; //动态物体 会update
  std::array<std::array<bool, GAME_COLS>, GAME_ROWS> m_hasPlant{};
  std::array<ObjectBase*, GAME_ROWS> m_brainIcons{};
  std::array<bool, GAME_ROWS> m_brainAlive{};
  std::unique_ptr<TextBase> m_brainCountText;
  std::unique_ptr<TextBase> m_sunCounter;
  std::unique_ptr<TextBase> m_roundText;
  ObjectBase* m_redLineSprite = nullptr;
  ObjectBase* m_progressStageSprite = nullptr;
  ObjectBase* m_progressFillSprite = nullptr;
  int m_progressStage = 1;
  int m_brainCount = 0;
  int m_sun = 0;
  int m_randomSunCountdown = 0;

  struct SlotInfo {
    int row;
    int col;
    ObjectBase* sprite = nullptr;
  };

  struct CardInfo {
    ImageID image;
    ImageID spawnImage;
    int cost;
    int cooldownTicks;
    int cooldownRemaining;
    int spawnHP;
    int spawnSpeed;
    ObjectBase* sprite = nullptr;
    ObjectBase* cooldownMask = nullptr;
  };

  std::vector<SlotInfo> m_slots;
  std::vector<CardInfo> m_zombieCards;
  int m_selectedCardIndex = -1;
  int m_redLineCol = 0;

  // Objects created during Update should be queued here and appended
  // to `m_gameObjects` only after the main update loop completes.
  std::vector<std::unique_ptr<GameObject>> m_pendingAdds;

  // Future plants can register their occupied grid so GameWorld can clear it
  // automatically when the plant object is removed.
  std::unordered_map<GameObject*, std::pair<int, int>> m_plantCells;
  std::unordered_set<GameObject*> m_noSunBurstPlants;

  // Queue a new gameplay object to be added after the current Update
  // iteration finishes. Safe to call from inside GameObject::Update().
  void QueueAddObject(std::unique_ptr<GameObject> obj) { m_pendingAdds.push_back(std::move(obj)); }

  template<typename T, typename... Args>
  T* AddObject(Args&&... args) {
    auto object = std::make_unique<T>(std::forward<Args>(args)...);
    T* raw = object.get();
    m_objects.push_back(std::move(object));
    return raw;
  }

  template<typename T, typename... Args>
  T* AddGameObject(Args&&... args) {
    auto object = std::make_unique<T>(std::forward<Args>(args)...);
    T* raw = object.get();
    m_gameObjects.push_back(std::move(object));
    return raw;
  }
  void RegisterPlantCell(GameObject* plant, int row, int col);
  void ClearPlantCell(GameObject* plant);

  bool CanDeployRegularZombie(int row, int col) const;
  bool CanDeployBungeeZombie(int row, int col) const;
  bool HasCollectibleSun() const;
  bool HasActiveZombie() const;
  bool IsZombieSpawnBlocked(int row, int col) const;
  int CheapestZombieCost() const;
  void GeneratePlantDefense();
  void ClearStageObjects();
  void StartNextStage();
  void UpdateProgressUI();
  void UpdateRedLinePosition();

// Traits for different zombie cards. These encapsulate image, cost and cooldown.
struct RegularZombieTraits { static constexpr ImageID image = ImageID::ZOMBIE_CARD_REGULAR; static constexpr ImageID spawnImage = ImageID::REGULAR_ZOMBIE; static constexpr int cost = 50; static constexpr int cooldown = 120; static constexpr int hp = 260; static constexpr int speed = 1; };
struct ConeheadZombieTraits { static constexpr ImageID image = ImageID::ZOMBIE_CARD_CONEHEAD; static constexpr ImageID spawnImage = ImageID::CONEHEAD_ZOMBIE; static constexpr int cost = 75; static constexpr int cooldown = 120; static constexpr int hp = 560; static constexpr int speed = 1; };
struct PoleZombieTraits { static constexpr ImageID image = ImageID::ZOMBIE_CARD_POLE; static constexpr ImageID spawnImage = ImageID::POLE_VAULTING_ZOMBIE; static constexpr int cost = 75; static constexpr int cooldown = 120; static constexpr int hp = 420; static constexpr int speed = 1; };
struct BucketZombieTraits { static constexpr ImageID image = ImageID::ZOMBIE_CARD_BUCKET; static constexpr ImageID spawnImage = ImageID::BUCKET_HEAD_ZOMBIE; static constexpr int cost = 125; static constexpr int cooldown = 120; static constexpr int hp = 1450; static constexpr int speed = 1; };
struct BungeeZombieTraits { static constexpr ImageID image = ImageID::ZOMBIE_CARD_BUNGEE; static constexpr ImageID spawnImage = ImageID::BUNGEE_ZOMBIE; static constexpr int cost = 125; static constexpr int cooldown = 120; static constexpr int hp = 450; static constexpr int speed = 1; };

template<typename Traits>
inline CardInfo MakeCardInfo() {
  CardInfo c;
  c.image = Traits::image;
  c.spawnImage = Traits::spawnImage;
  c.cost = Traits::cost;
  c.cooldownTicks = Traits::cooldown;
  c.cooldownRemaining = 0;
  c.spawnHP = Traits::hp;
  c.spawnSpeed = Traits::speed;
  c.sprite = nullptr;
  c.cooldownMask = nullptr;
  return c;
}

};

#endif // !GAMEWORLD_HPP__
