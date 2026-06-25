#ifndef GAMEWORLD_HPP__
#define GAMEWORLD_HPP__

#include <list>
#include <memory>
#include <array>
#include <utility>
#include <unordered_map>
#include <vector>

#include "pvz/Framework/WorldBase.hpp"

#include "pvz/GameObject/Zombie.hpp"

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

  struct SlotInfo {
    int row;
    int col;
    ObjectBase* sprite = nullptr;
  };

  enum class ZombieCardKind {
    Regular,
    Conehead,
    Pole,
    Bucket,
    Bungee,
  };

  struct CardInfo {
    ZombieCardKind kind;
    ImageID image;
    ImageID spawnImage;
    ZombieKind spawnKind;
    int cost;
    int cooldownTicks;
    int cooldownRemaining;
    int spawnHP;
    int spawnSpeed;
    ObjectBase* sprite = nullptr;
    ObjectBase* cooldownMask = nullptr;
  };

  static constexpr int REGULAR_ZOMBIE_COST = 50;
  static constexpr int CONEHEAD_ZOMBIE_COST = 75;
  static constexpr int POLE_ZOMBIE_COST = 75;
  static constexpr int BUCKET_ZOMBIE_COST = 125;
  static constexpr int BUNGEE_ZOMBIE_COST = 125;
  static constexpr int ZOMBIE_CARD_COOLDOWN_TICKS = 120;
  static constexpr int REGULAR_ZOMBIE_HP = 260;
  static constexpr int CONEHEAD_ZOMBIE_HP = 560;
  static constexpr int POLE_ZOMBIE_HP = 420;
  static constexpr int BUCKET_ZOMBIE_HP = 1450;
  static constexpr int DEFAULT_ZOMBIE_SPEED = 1;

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
struct RegularZombieTraits { static constexpr ZombieCardKind kind = ZombieCardKind::Regular; static constexpr ImageID image = ImageID::ZOMBIE_CARD_REGULAR; static constexpr ImageID spawnImage = ImageID::REGULAR_ZOMBIE; static constexpr ZombieKind spawnKind = ZombieKind::Regular; static constexpr int cost = REGULAR_ZOMBIE_COST; static constexpr int cooldown = ZOMBIE_CARD_COOLDOWN_TICKS; static constexpr int hp = REGULAR_ZOMBIE_HP; static constexpr int speed = DEFAULT_ZOMBIE_SPEED; };
struct ConeheadZombieTraits { static constexpr ZombieCardKind kind = ZombieCardKind::Conehead; static constexpr ImageID image = ImageID::ZOMBIE_CARD_CONEHEAD; static constexpr ImageID spawnImage = ImageID::CONEHEAD_ZOMBIE; static constexpr ZombieKind spawnKind = ZombieKind::Conehead; static constexpr int cost = CONEHEAD_ZOMBIE_COST; static constexpr int cooldown = ZOMBIE_CARD_COOLDOWN_TICKS; static constexpr int hp = CONEHEAD_ZOMBIE_HP; static constexpr int speed = DEFAULT_ZOMBIE_SPEED; };
struct PoleZombieTraits { static constexpr ZombieCardKind kind = ZombieCardKind::Pole; static constexpr ImageID image = ImageID::ZOMBIE_CARD_POLE; static constexpr ImageID spawnImage = ImageID::POLE_VAULTING_ZOMBIE; static constexpr ZombieKind spawnKind = ZombieKind::Pole; static constexpr int cost = POLE_ZOMBIE_COST; static constexpr int cooldown = ZOMBIE_CARD_COOLDOWN_TICKS; static constexpr int hp = POLE_ZOMBIE_HP; static constexpr int speed = DEFAULT_ZOMBIE_SPEED; };
struct BucketZombieTraits { static constexpr ZombieCardKind kind = ZombieCardKind::Bucket; static constexpr ImageID image = ImageID::ZOMBIE_CARD_BUCKET; static constexpr ImageID spawnImage = ImageID::BUCKET_HEAD_ZOMBIE; static constexpr ZombieKind spawnKind = ZombieKind::Bucket; static constexpr int cost = BUCKET_ZOMBIE_COST; static constexpr int cooldown = ZOMBIE_CARD_COOLDOWN_TICKS; static constexpr int hp = BUCKET_ZOMBIE_HP; static constexpr int speed = DEFAULT_ZOMBIE_SPEED; };
struct BungeeZombieTraits { static constexpr ZombieCardKind kind = ZombieCardKind::Bungee; static constexpr ImageID image = ImageID::ZOMBIE_CARD_BUNGEE; static constexpr ImageID spawnImage = ImageID::BUNGEE_ZOMBIE; static constexpr ZombieKind spawnKind = ZombieKind::Regular; static constexpr int cost = BUNGEE_ZOMBIE_COST; static constexpr int cooldown = ZOMBIE_CARD_COOLDOWN_TICKS; static constexpr int hp = BungeeZombie::DEFAULT_HP; static constexpr int speed = DEFAULT_ZOMBIE_SPEED; };

template<typename Traits>
inline CardInfo MakeCardInfo() {
  CardInfo c;
  c.kind = Traits::kind;
  c.image = Traits::image;
  c.spawnImage = Traits::spawnImage;
  c.spawnKind = Traits::spawnKind;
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
