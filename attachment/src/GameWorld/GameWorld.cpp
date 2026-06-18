#include "pvz/GameWorld/GameWorld.hpp"
#include "pvz/GameObject/Plant.hpp"
#include "pvz/GameObject/Projectile.hpp"
#include "pvz/GameObject/Sun.hpp"
#include "pvz/GameObject/Zombie.hpp"

#include <algorithm>
#include <cmath>
#include <memory>


class Background : public ObjectBase {
public:
  Background()
    : ObjectBase(ImageID::BACKGROUND, WINDOW_WIDTH / 2, WINDOW_HEIGHT / 2, LayerID::BACKGROUND, WINDOW_WIDTH, WINDOW_HEIGHT, AnimID::NO_ANIMATION) {}

  void Update() override {}
  void OnClick() override {}
};

class HudSprite : public ObjectBase {
public:
  HudSprite(ImageID imageID, int x, int y, int width, int height, LayerID layer = LayerID::UI)
    : ObjectBase(imageID, x, y, layer, width, height, AnimID::NO_ANIMATION) {}

  void Update() override {}
  void OnClick() override {}
};

class CardSprite : public HudSprite {
public:
  CardSprite(GameWorld* world, int index, ImageID imageID, int x, int y, int width, int height)
    : HudSprite(imageID, x, y, width, height, LayerID::UI), m_world(world), m_index(index) {}

  void OnClick() override;

private:
  GameWorld* m_world = nullptr;
  int m_index = -1;
};

class SlotSprite : public HudSprite {
public:
  SlotSprite(GameWorld* world, int row, int col, int x, int y, int width, int height)
    : HudSprite(ImageID::NONE, x, y, width, height, LayerID::UI), m_world(world), m_row(row), m_col(col) {}

  void OnClick() override;

private:
  GameWorld* m_world = nullptr;
  int m_row = 0;
  int m_col = 0;
};

static int RowToCenterY(int row) {
  return FIRST_ROW_CENTER + row * LAWN_GRID_HEIGHT;
}

static int ColToCenterX(int col) {
  return FIRST_COL_CENTER + col * LAWN_GRID_WIDTH;
}

static int ColToLeftEdgeX(int col) {
  return LAWN_GRID_LEFT + col * LAWN_GRID_WIDTH;
}

static bool RectsOverlap(const ObjectBase* lhs, const ObjectBase* rhs) {
  if (lhs == nullptr || rhs == nullptr) {
    return false;
  }
  const int dx = std::abs(lhs->GetX() - rhs->GetX());
  const int dy = std::abs(lhs->GetY() - rhs->GetY());
  return dx <= (lhs->GetWidth() + rhs->GetWidth()) / 2 &&
         dy <= (lhs->GetHeight() + rhs->GetHeight()) / 2;
}

static bool IsPlantType(GameObjectType type) {
  return type == GameObjectType::PLANT || type == GameObjectType::SUNFLOWER;
}

static bool IsZombieType(GameObjectType type) {
  return type == GameObjectType::ZOMBIE || type == GameObjectType::BUNGEE;
}

static ImageID ProgressStageImage(int stage) {
  switch (stage) {
  case 1: return ImageID::PROGRESS_METER_STAGE_1;
  case 2: return ImageID::PROGRESS_METER_STAGE_2;
  case 3: return ImageID::PROGRESS_METER_STAGE_3;
  case 4: return ImageID::PROGRESS_METER_STAGE_4;
  case 5: return ImageID::PROGRESS_METER_STAGE_5;
  case 6: return ImageID::PROGRESS_METER_STAGE_6;
  case 7: return ImageID::PROGRESS_METER_STAGE_7;
  case 8: return ImageID::PROGRESS_METER_STAGE_8;
  default: return ImageID::PROGRESS_METER_FULL;
  }
}

void CardSprite::OnClick() {
  if (m_world != nullptr) {
    m_world->SelectZombieCard(m_index);
  }
}

void SlotSprite::OnClick() {
  if (m_world != nullptr) {
    m_world->TryDeployZombieCardAt(m_row, m_col);
  }
}

void GameWorld::Init() {
  // 初始化基本游戏状态与 UI 元素
  m_progressStage = 1;

  // 初始化 5x9 草坪占用表：false 表示该格当前没有植物
  for (int row = 0; row < GAME_ROWS; ++row) {
    for (int col = 0; col < GAME_COLS; ++col) {
      m_hasPlant[row][col] = false;
    }
  }

  // 创建阳光计数器文本（左上）
  m_sun = 150;
  m_randomSunCountdown = randInt(120, 240);
  m_sunCounter = std::make_unique<TextBase>(SUN_COUNTER_X, SUN_COUNTER_Y, std::to_string(m_sun), 0.0, 0.0, 0.0, true);
  

  // 创建脑子图标与剩余脑子数量
  m_brainCount = GAME_ROWS;
  AddObject<HudSprite>(ImageID::BRAIN_ICON, WINDOW_WIDTH - 56, WINDOW_HEIGHT - 28, 32, 31);
  m_brainCountText = std::make_unique<TextBase>(WINDOW_WIDTH - 26, WINDOW_HEIGHT - 31, std::to_string(m_brainCount), 1.0, 1.0, 1.0, true);
  for (int row = 0; row < GAME_ROWS; ++row) {
    m_brainAlive[row] = true;
    m_brainIcons[row] = AddObject<HudSprite>(ImageID::BRAIN_ICON, 35, RowToCenterY(row), 32, 31);
  }

  // 创建关卡进度条背景与当前阶段
  AddObject<HudSprite>(ImageID::PROGRESS_METER_EMPTY, WINDOW_WIDTH - 95, 20, 158, 24);
  m_progressStageSprite = AddObject<HudSprite>(ImageID::PROGRESS_METER_STAGE_1, WINDOW_WIDTH - 95, 20, 158, 24);
  m_progressFillSprite = AddObject<HudSprite>(ImageID::PROGRESS_METER_FILL, WINDOW_WIDTH - 110, 23, 86, 11);

  // 创建红线：位置由推进阶段 + 1 列缓冲区共同决定
  m_progressStage = 1;
  m_redLineCol = std::min(INITIAL_ZOMBIE_DEPLOYMENT_START_COL + (m_progressStage - 1) + ZOMBIE_DEPLOYMENT_BUFFER_COLS,
                          GAME_COLS - 1);
  m_redLineSprite = AddObject<HudSprite>(ImageID::RED_LINE, ColToLeftEdgeX(m_redLineCol), LAWN_GRID_CENTER_Y, 22, 502);

  // 创建顶端僵尸卡牌按钮（普通首位，其他四位顺序为：路障、撑杆跳、铁桶、蹦极）
  // 使用 Traits 模板统一创建卡牌并关联贴图
  ObjectBase* regularCardSprite = AddObject<CardSprite>(this, 0, ImageID::ZOMBIE_CARD_REGULAR, ZOMBIE_CARD_FIRST_X, ZOMBIE_CARD_Y, 50, 70);
  auto regCard = MakeCardInfo<RegularZombieTraits>();
  regCard.sprite = regularCardSprite;
  regCard.cooldownMask = AddObject<HudSprite>(ImageID::NONE, -1000, -1000, 50, 70, LayerID::COOLDOWN_MASK);
  m_zombieCards.push_back(regCard);

  // 其余卡牌按顺序创建，并使用 Traits 定义属性
  ObjectBase* coneSprite = AddObject<CardSprite>(this, 1, ImageID::ZOMBIE_CARD_CONEHEAD, ZOMBIE_CARD_FIRST_X + 1 * ZOMBIE_CARD_SPACING, ZOMBIE_CARD_Y, SEED_WIDTH, SEED_HEIGHT);
  auto coneCard = MakeCardInfo<ConeheadZombieTraits>(); coneCard.sprite = coneSprite;
  coneCard.cooldownMask = AddObject<HudSprite>(ImageID::NONE, -1000, -1000, SEED_WIDTH, SEED_HEIGHT, LayerID::COOLDOWN_MASK);
  m_zombieCards.push_back(coneCard);

  ObjectBase* poleSprite = AddObject<CardSprite>(this, 2, ImageID::ZOMBIE_CARD_POLE, ZOMBIE_CARD_FIRST_X + 2 * ZOMBIE_CARD_SPACING, ZOMBIE_CARD_Y, SEED_WIDTH, SEED_HEIGHT);
  auto poleCard = MakeCardInfo<PoleZombieTraits>(); poleCard.sprite = poleSprite;
  poleCard.cooldownMask = AddObject<HudSprite>(ImageID::NONE, -1000, -1000, SEED_WIDTH, SEED_HEIGHT, LayerID::COOLDOWN_MASK);
  m_zombieCards.push_back(poleCard);

  ObjectBase* bucketSprite = AddObject<CardSprite>(this, 3, ImageID::ZOMBIE_CARD_BUCKET, ZOMBIE_CARD_FIRST_X + 3 * ZOMBIE_CARD_SPACING, ZOMBIE_CARD_Y, SEED_WIDTH, SEED_HEIGHT);
  auto bucketCard = MakeCardInfo<BucketZombieTraits>(); bucketCard.sprite = bucketSprite;
  bucketCard.cooldownMask = AddObject<HudSprite>(ImageID::NONE, -1000, -1000, SEED_WIDTH, SEED_HEIGHT, LayerID::COOLDOWN_MASK);
  m_zombieCards.push_back(bucketCard);

  ObjectBase* bungeeSprite = AddObject<CardSprite>(this, 4, ImageID::ZOMBIE_CARD_BUNGEE, ZOMBIE_CARD_FIRST_X + 4 * ZOMBIE_CARD_SPACING, ZOMBIE_CARD_Y, SEED_WIDTH, SEED_HEIGHT);
  auto bungeeCard = MakeCardInfo<BungeeZombieTraits>(); bungeeCard.sprite = bungeeSprite;
  bungeeCard.cooldownMask = AddObject<HudSprite>(ImageID::NONE, -1000, -1000, SEED_WIDTH, SEED_HEIGHT, LayerID::COOLDOWN_MASK);
  m_zombieCards.push_back(bungeeCard);

  // 创建僵尸投放位（5x9），每个为 ImageID::NONE，位于 UI 层
  for (int row = 0; row < GAME_ROWS; ++row) {
    for (int col = 0; col < GAME_COLS; ++col) {
      int cx = ColToCenterX(col);
      int cy = RowToCenterY(row);
      ObjectBase* slotSprite = AddObject<SlotSprite>(this, row, col, cx, cy, LAWN_GRID_WIDTH, LAWN_GRID_HEIGHT - 10);
      SlotInfo si{};
      si.row = row;
      si.col = col;
      si.sprite = slotSprite;
      m_slots.push_back(si);
    }
  }

  GeneratePlantDefense();
  UpdateProgressUI();

  // 创建关卡/回合显示文本（右上）
  m_roundText = std::make_unique<TextBase>(WINDOW_WIDTH - 120, WINDOW_HEIGHT - 30, "Stage 1/5", 1.0, 1.0, 1.0, true);

  // 创建背景对象（注册到 ObjectBase 管理）
  AddObject<Background>();
}

LevelStatus GameWorld::Update() {
  if (m_sunCounter != nullptr) {
    m_sunCounter->SetText(std::to_string(m_sun));
  }

  if (m_randomSunCountdown <= 0) {
    SpawnRandomSun();
    m_randomSunCountdown = randInt(150, 240);
  } else {
    --m_randomSunCountdown;
  }

  // First pass: update all active gameplay objects. During Update(),
  // objects may call GameWorld::QueueAddObject() to schedule new objects.
  for (auto& owned : m_gameObjects) {
    GameObject* object = owned.get();
    if (object != nullptr) {
      object->Update();
    }
  }

  // Tick zombie card cooldowns once per frame. Cooldown only advances after
  // a successful deployment has already started it.
  for (auto& card : m_zombieCards) {
    if (card.cooldownRemaining > 0) {
      --card.cooldownRemaining;
    }
    if (card.cooldownMask != nullptr) {
      if (card.cooldownRemaining > 0) {
        card.cooldownMask->ChangeImage(ImageID::COOLDOWN_MASK);
      } else {
        card.cooldownMask->ChangeImage(ImageID::NONE);
        card.cooldownMask->MoveTo(-1000, -1000);
      }
    }
  }

  for (auto& owned : m_gameObjects) {
    GameObject* object = owned.get();
    if (object != nullptr && !object->IsDead() && object->GetType() == GameObjectType::ZOMBIE) {
      static_cast<Zombie*>(object)->SetEating(false);
    }
  }

  // Collision pass: each pair is checked once per frame to avoid duplicate
  // triggering from symmetric iteration order.
  for (std::size_t i = 0; i < m_gameObjects.size(); ++i) {
    GameObject* lhs = m_gameObjects[i].get();
    if (lhs == nullptr || lhs->IsDead()) {
      continue;
    }
    for (std::size_t j = i + 1; j < m_gameObjects.size(); ++j) {
      GameObject* rhs = m_gameObjects[j].get();
      if (rhs == nullptr || rhs->IsDead()) {
        continue;
      }
      if (!RectsOverlap(lhs, rhs)) {
        continue;
      }

      const GameObjectType lhsType = lhs->GetType();
      const GameObjectType rhsType = rhs->GetType();
      if (lhsType == GameObjectType::PROJECTILE && IsZombieType(rhsType)) {
        lhs->MarkDead();
        rhs->TakeDamage(24);
        break;
      } else if (IsZombieType(lhsType) && rhsType == GameObjectType::PROJECTILE) {
        rhs->MarkDead();
        lhs->TakeDamage(24);
      } else if (IsPlantType(lhsType) && rhsType == GameObjectType::ZOMBIE) {
        auto* zombie = static_cast<Zombie*>(rhs);
        if (zombie->CanEatPlant()) {
          zombie->SetEating(true);
          lhs->TakeDamage(zombie->GetPlantBiteDamage());
        }
      } else if (lhsType == GameObjectType::ZOMBIE && IsPlantType(rhsType)) {
        auto* zombie = static_cast<Zombie*>(lhs);
        if (zombie->CanEatPlant()) {
          zombie->SetEating(true);
          rhs->TakeDamage(zombie->GetPlantBiteDamage());
        }
      }
    }
  }

  // Zombie-to-brain collision is handled against the static brain icons.
  // A brain can only be consumed once because we track per-row alive state.
  for (auto& owned : m_gameObjects) {
    GameObject* object = owned.get();
    if (object == nullptr || object->IsDead() || object->GetType() != GameObjectType::ZOMBIE) {
      continue;
    }
    for (int row = 0; row < GAME_ROWS; ++row) {
      if (!m_brainAlive[row]) {
        continue;
      }
      ObjectBase* brain = m_brainIcons[row];
      if (brain != nullptr && RectsOverlap(object, brain)) {
        object->MarkDead();
        m_brainAlive[row] = false;
        brain->ChangeImage(ImageID::NONE);
        if (m_brainCount > 0) {
          --m_brainCount;
        }
        if (m_brainCountText != nullptr) {
          m_brainCountText->SetText(std::to_string(m_brainCount));
        }
        UpdateProgressUI();
        break;
      }
    }
  }

  // After updating existing objects, append any objects that were queued
  // during the update pass. We append to the end so newly created objects
  // are not updated until the next frame, avoiding iterator invalidation
  // and keeping deterministic behavior.
  if (!m_pendingAdds.empty()) {
    for (auto& object : m_pendingAdds) {
      m_gameObjects.push_back(std::move(object));
    }
    m_pendingAdds.clear();
  }

  // Second pass: remove dead gameplay objects from storage.
  auto aliveEnd = std::remove_if(m_gameObjects.begin(), m_gameObjects.end(),
    [this](const std::unique_ptr<GameObject>& owned) {
      GameObject* object = owned.get();
      if (object == nullptr) {
        return true;
      }
      if (!object->IsDead()) {
        return false;
      }

      if (object->GetType() == GameObjectType::SUNFLOWER && m_noSunBurstPlants.find(object) == m_noSunBurstPlants.end()) {
        SpawnSunBurst(object->GetX(), object->GetY());
      }
      m_noSunBurstPlants.erase(object);
      ClearPlantCell(object);
      return true;
    });
  m_gameObjects.erase(aliveEnd, m_gameObjects.end());

  if (m_brainCount <= 0) {
    if (m_progressStage >= TOTAL_ROUNDS) {
      return LevelStatus::WINNING;
    }

    StartNextStage();
  }

  const int cheapestCost = CheapestZombieCost();
  if (m_brainCount > 0 &&
      cheapestCost > 0 &&
      m_sun < cheapestCost &&
      !HasCollectibleSun() &&
      !HasActiveZombie()) {
    return LevelStatus::LOSING;
  }

  return LevelStatus::ONGOING;
}

void GameWorld::CleanUp() {
  // unique_ptr containers own all allocated objects.
  m_objects.clear();
  m_gameObjects.clear();

  m_sunCounter.reset();
  m_brainCountText.reset();
  m_roundText.reset();
  m_redLineSprite = nullptr;
  m_progressStageSprite = nullptr;
  m_progressFillSprite = nullptr;
  m_brainCount = 0;
  m_sun = 0;
  m_randomSunCountdown = 0;
  for (auto& brain : m_brainIcons) {
    brain = nullptr;
  }
  m_brainAlive.fill(false);

  // 清理槽位与卡牌记录（sprite 已由 m_objects 删除）
  m_slots.clear();
  m_zombieCards.clear();
  m_selectedCardIndex = -1;

  // 重置进度与红线
  m_progressStage = 1;
  m_redLineCol = 0;

  // 重置草坪占用记录
  for (int row = 0; row < GAME_ROWS; ++row) {
    for (int col = 0; col < GAME_COLS; ++col) {
      m_hasPlant[row][col] = false;
    }
  }

  m_plantCells.clear();
  m_noSunBurstPlants.clear();

  // 清理任何在 Update 中排队但未加入的对象
  m_pendingAdds.clear();
}

void GameWorld::AddSun(int amount) {
  if (amount <= 0) {
    return;
  }
  m_sun += amount;
  if (m_sunCounter != nullptr) {
    m_sunCounter->SetText(std::to_string(m_sun));
  }
}

void GameWorld::SpawnSunBurst(int x, int y) {
  static const int offsets[6][2] = {
    { -18, -12 }, { 18, -12 }, { -24, 8 }, { 24, 8 }, { -8, 24 }, { 8, 24 }
  };
  for (const auto& offset : offsets) {
    const int sunX = x + offset[0];
    const int sunY = y + offset[1];
    QueueAddObject(std::make_unique<SunObject>(this, sunX, sunY, sunY, 25));
  }
}

void GameWorld::SpawnRandomSun() {
  const int x = randInt(120, WINDOW_WIDTH - 120);
  const int targetY = randInt(240, WINDOW_HEIGHT - 120);
  QueueAddObject(std::make_unique<SunObject>(this, x, targetY, 25));
}

void GameWorld::SpawnSunflower(int row, int col) {
  if (row < 0 || row >= GAME_ROWS || col < 0 || col >= GAME_COLS) {
    return;
  }
  if (m_hasPlant[row][col]) {
    return;
  }
  const int x = ColToCenterX(col);
  const int y = RowToCenterY(row);
  auto* sunflower = AddGameObject<Sunflower>(this, x, y, row, col);
  RegisterPlantCell(sunflower, row, col);
}

void GameWorld::SpawnWallnut(int row, int col) {
  if (row < 0 || row >= GAME_ROWS || col < 0 || col >= GAME_COLS) {
    return;
  }
  if (m_hasPlant[row][col]) {
    return;
  }
  const int x = ColToCenterX(col);
  const int y = RowToCenterY(row);
  auto* wallnut = AddGameObject<Wallnut>(this, x, y, row, col);
  RegisterPlantCell(wallnut, row, col);
}

void GameWorld::SpawnPeashooter(int row, int col) {
  if (row < 0 || row >= GAME_ROWS || col < 0 || col >= GAME_COLS) {
    return;
  }
  if (m_hasPlant[row][col]) {
    return;
  }
  const int x = ColToCenterX(col);
  const int y = RowToCenterY(row);
  auto* peashooter = AddGameObject<Peashooter>(this, x, y, row, col);
  RegisterPlantCell(peashooter, row, col);
}

void GameWorld::SpawnRepeater(int row, int col) {
  if (row < 0 || row >= GAME_ROWS || col < 0 || col >= GAME_COLS) {
    return;
  }
  if (m_hasPlant[row][col]) {
    return;
  }
  const int x = ColToCenterX(col);
  const int y = RowToCenterY(row);
  auto* repeater = AddGameObject<Repeater>(this, x, y, row, col);
  RegisterPlantCell(repeater, row, col);
}

void GameWorld::SpawnPea(int x, int y) {
  QueueAddObject(std::make_unique<PeaObject>(x, y));
}

bool GameWorld::HasZombieOnRight(int row, int x) const {
  const int rowY = RowToCenterY(row);
  for (const auto& owned : m_gameObjects) {
    const GameObject* object = owned.get();
    if (object == nullptr || object->IsDead() || object->GetType() != GameObjectType::ZOMBIE) {
      continue;
    }
    if (std::abs(object->GetY() - rowY) <= LAWN_GRID_HEIGHT / 2 && object->GetX() > x) {
      return true;
    }
  }
  return false;
}

bool GameWorld::HasPlantAt(int x, int y, int width, int height) const {
  for (const auto& owned : m_gameObjects) {
    const GameObject* object = owned.get();
    if (object == nullptr || object->IsDead() || !IsPlantType(object->GetType())) {
      continue;
    }

    const int dx = std::abs(x - object->GetX());
    const int dy = std::abs(y - object->GetY());
    if (dx <= (width + object->GetWidth()) / 2 &&
        dy <= (height + object->GetHeight()) / 2) {
      return true;
    }
  }
  return false;
}

bool GameWorld::StealPlantAt(int row, int col) {
  for (auto& owned : m_gameObjects) {
    GameObject* object = owned.get();
    if (object == nullptr || object->IsDead() || !IsPlantType(object->GetType())) {
      continue;
    }

    auto it = m_plantCells.find(object);
    if (it == m_plantCells.end()) {
      continue;
    }
    if (it->second.first == row && it->second.second == col) {
      m_noSunBurstPlants.insert(object);
      object->MarkDead();
      return true;
    }
  }
  return false;
}

void GameWorld::GeneratePlantDefense() {
  std::vector<std::pair<int, int>> cells;
  std::vector<bool> forceSunflower;
  const int maxPlantCol = std::max(0, m_redLineCol - 1);
  for (int row = 0; row < GAME_ROWS; ++row) {
    for (int col = 0; col <= maxPlantCol; ++col) {
      cells.push_back({ row, col });
    }
  }

  forceSunflower.assign(cells.size(), false);
  std::vector<int> availableIndices;
  for (std::size_t i = 0; i < cells.size(); ++i) {
    availableIndices.push_back(static_cast<int>(i));
  }

  const int guaranteedSunflowers = static_cast<int>(cells.size()) / 5;
  for (int count = 0; count < guaranteedSunflowers && !availableIndices.empty(); ++count) {
    const int pick = randInt(0, static_cast<int>(availableIndices.size()) - 1);
    forceSunflower[availableIndices[pick]] = true;
    availableIndices.erase(availableIndices.begin() + pick);
  }

  for (std::size_t i = 0; i < cells.size(); ++i) {
    const int row = cells[i].first;
    const int col = cells[i].second;
    if (forceSunflower[i]) {
      SpawnSunflower(row, col);
      continue;
    }

    const int plantRoll = randInt(1, 4);
    if (plantRoll == 1) {
      SpawnPeashooter(row, col);
    } else if (plantRoll == 2) {
      SpawnRepeater(row, col);
    } else if (plantRoll == 3) {
      SpawnWallnut(row, col);
    } else {
      SpawnSunflower(row, col);
    }
  }
}

void GameWorld::ClearStageObjects() {
  m_gameObjects.clear();
  m_pendingAdds.clear();

  m_plantCells.clear();
  m_noSunBurstPlants.clear();
  for (int row = 0; row < GAME_ROWS; ++row) {
    for (int col = 0; col < GAME_COLS; ++col) {
      m_hasPlant[row][col] = false;
    }
  }
}

void GameWorld::StartNextStage() {
  ClearStageObjects();

  ++m_progressStage;
  UpdateRedLinePosition();

  m_sun = 150;
  if (m_sunCounter != nullptr) {
    m_sunCounter->SetText(std::to_string(m_sun));
  }
  m_randomSunCountdown = randInt(120, 240);

  m_brainCount = GAME_ROWS;
  if (m_brainCountText != nullptr) {
    m_brainCountText->SetText(std::to_string(m_brainCount));
  }
  for (int row = 0; row < GAME_ROWS; ++row) {
    m_brainAlive[row] = true;
    if (m_brainIcons[row] != nullptr) {
      m_brainIcons[row]->ChangeImage(ImageID::BRAIN_ICON);
    }
  }

  if (m_redLineSprite != nullptr) {
    m_redLineSprite->MoveTo(ColToLeftEdgeX(m_redLineCol), LAWN_GRID_CENTER_Y);
  }
  if (m_roundText != nullptr) {
    m_roundText->SetText("Stage " + std::to_string(m_progressStage) + "/5");
  }

  GeneratePlantDefense();
  UpdateProgressUI();
}

void GameWorld::UpdateProgressUI() {
  const int totalBrains = TOTAL_ROUNDS * GAME_ROWS;
  const int eatenBrains = (m_progressStage - 1) * GAME_ROWS + (GAME_ROWS - m_brainCount);
  const int clampedEaten = std::clamp(eatenBrains, 0, totalBrains);
  const int stageImage = std::clamp(1 + clampedEaten * 7 / totalBrains, 1, 8);

  if (m_progressStageSprite != nullptr) {
    m_progressStageSprite->ChangeImage(clampedEaten >= totalBrains
                                           ? ImageID::PROGRESS_METER_FULL
                                           : ProgressStageImage(stageImage));
  }

  if (m_progressFillSprite != nullptr) {
    m_progressFillSprite->MoveTo(WINDOW_WIDTH - 110, 23);
  }
}
//判断哪里可以放置僵尸
//普通僵尸 红线右侧
bool GameWorld::CanDeployRegularZombie(int row, int col) const {
  if (row < 0 || row >= GAME_ROWS || col < 0 || col >= GAME_COLS) {
    return false;
  }
  return col >= m_redLineCol;
}
//蹦极僵尸 植物所在格子
bool GameWorld::CanDeployBungeeZombie(int row, int col) const {
  if (row < 0 || row >= GAME_ROWS || col < 0 || col >= GAME_COLS) {
    return false;
  }
  return m_hasPlant[row][col];
}

bool GameWorld::HasCollectibleSun() const {
  for (const auto& owned : m_gameObjects) {
    const GameObject* object = owned.get();
    if (object != nullptr && !object->IsDead() && object->GetType() == GameObjectType::SUN) {
      return true;
    }
  }
  return false;
}

bool GameWorld::HasActiveZombie() const {
  for (const auto& owned : m_gameObjects) {
    const GameObject* object = owned.get();
    if (object != nullptr && !object->IsDead() && IsZombieType(object->GetType())) {
      return true;
    }
  }
  return false;
}

bool GameWorld::IsZombieSpawnBlocked(int row, int col) const {
  const int spawnX = ColToCenterX(col);
  const int spawnY = RowToCenterY(row);
  for (const auto& owned : m_gameObjects) {
    const GameObject* object = owned.get();
    if (object == nullptr || object->IsDead() || !IsZombieType(object->GetType())) {
      continue;
    }
    if (std::abs(object->GetX() - spawnX) <= ZOMBIE_DEPLOYMENT_WIDTH / 2 &&
        std::abs(object->GetY() - spawnY) <= LAWN_GRID_HEIGHT / 2) {
      return true;
    }
  }
  return false;
}

int GameWorld::CheapestZombieCost() const {
  int cheapest = 0;
  for (const auto& card : m_zombieCards) {
    if (cheapest == 0 || card.cost < cheapest) {
      cheapest = card.cost;
    }
  }
  return cheapest;
}
//红线位置更新
void GameWorld::UpdateRedLinePosition() {
  m_redLineCol = std::min(INITIAL_ZOMBIE_DEPLOYMENT_START_COL + (m_progressStage - 1) + ZOMBIE_DEPLOYMENT_BUFFER_COLS,
                          GAME_COLS - 1);
}

bool GameWorld::SelectZombieCard(int index) {
  if (index < 0 || index >= static_cast<int>(m_zombieCards.size())) {
    return false;
  }
  if (m_zombieCards[index].cooldownRemaining > 0) {
    return false;
  }

  m_selectedCardIndex = index;
  return true;
}

bool GameWorld::TryDeployZombieCardAt(int row, int col) {
  if (m_selectedCardIndex < 0 || m_selectedCardIndex >= static_cast<int>(m_zombieCards.size())) {
    return false;
  }

  CardInfo& card = m_zombieCards[m_selectedCardIndex];
  if (card.cooldownRemaining > 0) {
    return false;
  }

  const bool isBungee = card.image == ImageID::ZOMBIE_CARD_BUNGEE;
  const bool canDeploy = isBungee ? CanDeployBungeeZombie(row, col) : CanDeployRegularZombie(row, col);
  if (!canDeploy || m_sun < card.cost) {
    return false;
  }
  if (!isBungee && IsZombieSpawnBlocked(row, col)) {
    return false;
  }

  const int spawnX = ColToCenterX(col);
  const int spawnY = RowToCenterY(row);
  if (isBungee) {
    QueueAddObject(std::make_unique<BungeeZombie>(this, spawnX, spawnY, row, col));
  } else {
    QueueAddObject(std::make_unique<Zombie>(card.spawnImage, spawnX, spawnY, card.spawnHP, card.spawnSpeed, this));
  }
  m_sun -= card.cost;
  if (m_sunCounter != nullptr) {
    m_sunCounter->SetText(std::to_string(m_sun));
  }

  card.cooldownRemaining = card.cooldownTicks;
  if (card.cooldownMask != nullptr && card.sprite != nullptr) {
    card.cooldownMask->ChangeImage(ImageID::COOLDOWN_MASK);
    card.cooldownMask->MoveTo(card.sprite->GetX(), card.sprite->GetY());
  }
  m_selectedCardIndex = -1;
  return true;
}

bool GameWorld::TryDeployBungeeZombieAt(int row, int col) {
  if (m_selectedCardIndex < 0 || m_selectedCardIndex >= static_cast<int>(m_zombieCards.size())) {
    return false;
  }
  if (m_zombieCards[m_selectedCardIndex].image != ImageID::ZOMBIE_CARD_BUNGEE) {
    return false;
  }
  return TryDeployZombieCardAt(row, col);
}

void GameWorld::RegisterPlantCell(GameObject* plant, int row, int col) {
  if (plant == nullptr) {
    return;
  }
  m_plantCells[plant] = { row, col };
  if (row >= 0 && row < GAME_ROWS && col >= 0 && col < GAME_COLS) {
    m_hasPlant[row][col] = true;
  }
}

void GameWorld::ClearPlantCell(GameObject* plant) {
  if (plant == nullptr) {
    return;
  }
  auto it = m_plantCells.find(plant);
  if (it == m_plantCells.end()) {
    return;
  }
  const int row = it->second.first;
  const int col = it->second.second;
  if (row >= 0 && row < GAME_ROWS && col >= 0 && col < GAME_COLS) {
    m_hasPlant[row][col] = false;
  }
  m_plantCells.erase(it);
}
