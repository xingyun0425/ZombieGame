#include "pvz/GameWorld/GameWorld.hpp"
#include "pvz/GameObject/Plant.hpp"
#include "pvz/GameObject/Projectile.hpp"
#include "pvz/GameObject/Sun.hpp"
#include "pvz/GameObject/Zombie.hpp"

#include <algorithm>
#include <cmath>
#include <memory>

namespace {
constexpr int INITIAL_STAGE_SUN = 150;
constexpr int PEA_DAMAGE = 24;
constexpr int SUNFLOWER_GUARANTEE_DIVISOR = 5;
constexpr int PLANT_DEFENSE_REDLINE_GAP_COLS = 2;
constexpr int PLANT_ROLL_MIN = 1;
constexpr int PLANT_ROLL_MAX = 4;
constexpr int PROGRESS_STAGE_IMAGE_COUNT = 8;
constexpr int PROGRESS_STAGE_IMAGE_STEPS = PROGRESS_STAGE_IMAGE_COUNT - 1;
}

class Background : public ObjectBase { //背景图
public:
  Background()
    : ObjectBase(ImageID::BACKGROUND, WINDOW_WIDTH / 2, WINDOW_HEIGHT / 2, LayerID::BACKGROUND, WINDOW_WIDTH, WINDOW_HEIGHT, AnimID::NO_ANIMATION) {}

  void Update() override {}
  void OnClick() override {}
};

class HudSprite : public ObjectBase { //UI图片，脑子红线进度条
public:
  HudSprite(ImageID imageID, int x, int y, int width, int height, LayerID layer = LayerID::UI)
    : ObjectBase(imageID, x, y, layer, width, height, AnimID::NO_ANIMATION) {}

  void Update() override {}
  void OnClick() override {}
};

class CardSprite : public HudSprite { //僵尸卡牌
public:
  CardSprite(GameWorld* world, int index, ImageID imageID, int x, int y, int width, int height)
    : HudSprite(imageID, x, y, width, height, LayerID::UI), m_world(world), m_index(index) {}

  void OnClick() override;

private:
  GameWorld* m_world = nullptr;
  int m_index = -1;
};

class SlotSprite : public HudSprite { //草坪投放精灵
public:
  SlotSprite(GameWorld* world, int row, int col, int x, int y, int width, int height)
    : HudSprite(ImageID::NONE, x, y, width, height, LayerID::UI), m_world(world), m_row(row), m_col(col) {}

  void OnClick() override;

private:
  GameWorld* m_world = nullptr;
  int m_row = 0;
  int m_col = 0;
};

//把行列转换成屏幕坐标
static int RowToCenterY(int row) {
  return FIRST_ROW_CENTER + row * LAWN_GRID_HEIGHT;
}

static int ColToCenterX(int col) {
  return FIRST_COL_CENTER + col * LAWN_GRID_WIDTH;
}

static int ColToLeftEdgeX(int col) {
  return LAWN_GRID_LEFT + col * LAWN_GRID_WIDTH;
}

//判断两个以中心点为坐标的矩形是否重叠
static bool RectsOverlap(int lhsX, int lhsY, int lhsWidth, int lhsHeight,
                         int rhsX, int rhsY, int rhsWidth, int rhsHeight) {
  const int dx = std::abs(lhsX - rhsX);
  const int dy = std::abs(lhsY - rhsY);
  return dx <= (lhsWidth + rhsWidth) / 2 &&
         dy <= (lhsHeight + rhsHeight) / 2;
}

//判断两个对象矩形是否重叠
static bool RectsOverlap(const ObjectBase* lhs, const ObjectBase* rhs) {
  if (lhs == nullptr || rhs == nullptr) {
    return false;
  }
  return RectsOverlap(lhs->GetX(), lhs->GetY(), lhs->GetWidth(), lhs->GetHeight(),
                      rhs->GetX(), rhs->GetY(), rhs->GetWidth(), rhs->GetHeight());
}

//判断是否为植物类型 
static bool IsPlantType(GameObjectType type) {
  return type == GameObjectType::PLANT || type == GameObjectType::SUNFLOWER;
}
//判断是否为僵尸类型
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

void CardSprite::OnClick() { //点卡牌
  if (m_world != nullptr) {
    m_world->SelectZombieCard(m_index);
  }
}

void SlotSprite::OnClick() { //点格子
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
  m_sun = INITIAL_STAGE_SUN;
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
  m_progressStageSprite = AddObject<HudSprite>(ImageID::PROGRESS_METER_STAGE_1, WINDOW_WIDTH - 95, 20, 158, 24);
  m_progressFillSprite = AddObject<HudSprite>(ImageID::PROGRESS_METER_FILL, WINDOW_WIDTH - 95, 6, 86, 11);

  // 创建红线：位置由推进阶段+1列缓冲区共同决定
  m_progressStage = 1;
  m_redLineCol = std::min(INITIAL_ZOMBIE_DEPLOYMENT_START_COL + (m_progressStage - 1) + ZOMBIE_DEPLOYMENT_BUFFER_COLS, GAME_COLS - 1);
  m_redLineSprite = AddObject<HudSprite>(ImageID::RED_LINE, ColToLeftEdgeX(m_redLineCol), LAWN_GRID_CENTER_Y, 22, 502);

  // 创建顶端僵尸卡牌按钮（普通首位，其他四位顺序为：路障、撑杆跳、铁桶、蹦极）
  ObjectBase* regularCardSprite = AddObject<CardSprite>(this, 0, ImageID::ZOMBIE_CARD_REGULAR, ZOMBIE_CARD_FIRST_X, ZOMBIE_CARD_Y, SEED_WIDTH, SEED_HEIGHT);
  auto regCard = MakeCardInfo<RegularZombieTraits>();  // 使用 Traits 模板统一创建卡牌并关联贴图
  regCard.sprite = regularCardSprite;
  regCard.cooldownMask = AddObject<HudSprite>(ImageID::NONE, -1000, -1000, SEED_WIDTH, SEED_HEIGHT, LayerID::COOLDOWN_MASK);
  m_zombieCards.push_back(regCard);

//路障
  ObjectBase* coneSprite = AddObject<CardSprite>(this, 1, ImageID::ZOMBIE_CARD_CONEHEAD, ZOMBIE_CARD_FIRST_X + 1 * ZOMBIE_CARD_SPACING, ZOMBIE_CARD_Y, SEED_WIDTH, SEED_HEIGHT);
  auto coneCard = MakeCardInfo<ConeheadZombieTraits>(); coneCard.sprite = coneSprite;
  coneCard.cooldownMask = AddObject<HudSprite>(ImageID::NONE, -1000, -1000, SEED_WIDTH, SEED_HEIGHT, LayerID::COOLDOWN_MASK);
  m_zombieCards.push_back(coneCard);
//撑杆跳
  ObjectBase* poleSprite = AddObject<CardSprite>(this, 2, ImageID::ZOMBIE_CARD_POLE, ZOMBIE_CARD_FIRST_X + 2 * ZOMBIE_CARD_SPACING, ZOMBIE_CARD_Y, SEED_WIDTH, SEED_HEIGHT);
  auto poleCard = MakeCardInfo<PoleZombieTraits>(); poleCard.sprite = poleSprite;
  poleCard.cooldownMask = AddObject<HudSprite>(ImageID::NONE, -1000, -1000, SEED_WIDTH, SEED_HEIGHT, LayerID::COOLDOWN_MASK);
  m_zombieCards.push_back(poleCard);
//铁桶
  ObjectBase* bucketSprite = AddObject<CardSprite>(this, 3, ImageID::ZOMBIE_CARD_BUCKET, ZOMBIE_CARD_FIRST_X + 3 * ZOMBIE_CARD_SPACING, ZOMBIE_CARD_Y, SEED_WIDTH, SEED_HEIGHT);
  auto bucketCard = MakeCardInfo<BucketZombieTraits>(); bucketCard.sprite = bucketSprite;
  bucketCard.cooldownMask = AddObject<HudSprite>(ImageID::NONE, -1000, -1000, SEED_WIDTH, SEED_HEIGHT, LayerID::COOLDOWN_MASK);
  m_zombieCards.push_back(bucketCard);
//蹦极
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
//生成初始植物防线并更新进度条
  GeneratePlantDefense();
  UpdateProgressUI();

  // 创建关卡/回合显示文本（右上）
  m_roundText = std::make_unique<TextBase>(WINDOW_WIDTH - 120, WINDOW_HEIGHT - 30, "Stage 1/5", 1.0, 1.0, 1.0, true);

  // 创建背景对象（注册到 ObjectBase 管理）
  AddObject<Background>();
}

//每一帧的改变
LevelStatus GameWorld::Update() {
  if (m_sunCounter != nullptr) {
    m_sunCounter->SetText(std::to_string(m_sun));//更新阳光文本
  }

//更新所有游戏对象
  for (auto& owned : m_gameObjects) {
    GameObject* object = owned.get();
    if (object != nullptr) {
      object->Update();
    }
  }

//更新卡牌冷却
  for (auto& card : m_zombieCards) {
    if (card.cooldownRemaining > 0) {
      --card.cooldownRemaining;
    }
    if (card.cooldownMask != nullptr) {
      if (card.cooldownRemaining > 0) {
        card.cooldownMask->ChangeImage(ImageID::COOLDOWN_MASK);
      } 
      else {//冷却结束
        card.cooldownMask->ChangeImage(ImageID::NONE);
        card.cooldownMask->MoveTo(-1000, -1000);
      }
    }
  }
//清除所有僵尸的吃植物状态
  for (auto& owned : m_gameObjects) {
    GameObject* object = owned.get();
    if (object != nullptr && !object->IsDead() && object->GetType() == GameObjectType::ZOMBIE) {
      static_cast<Zombie*>(object)->SetEating(false);
    }
  }

//碰撞检测
  for (std::size_t i = 0; i < m_gameObjects.size(); ++i) {//僵尸植物豌豆阳光遍历
    GameObject* lhs = m_gameObjects[i].get(); //m_gameObjects 里面存的是：std::unique_ptr<GameObject>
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
      //豌豆vs僵尸
      if (lhsType == GameObjectType::PROJECTILE && IsZombieType(rhsType)) {
        lhs->MarkDead();
        rhs->TakeDamage(PEA_DAMAGE);
        break;
      } 
      //僵尸vs豌豆
      else if (IsZombieType(lhsType) && rhsType == GameObjectType::PROJECTILE) {
        rhs->MarkDead();
        lhs->TakeDamage(PEA_DAMAGE);
      } 
      //植物vs僵尸
      else if (IsPlantType(lhsType) && rhsType == GameObjectType::ZOMBIE) {
        auto* zombie = static_cast<Zombie*>(rhs);//转成僵尸特有类，调用函数
        if (zombie->CanEatPlant()) {
          zombie->SetEating(true);
          lhs->TakeDamage(zombie->GetPlantBiteDamage());
        }
      } 
      //僵尸vs植物
      else if (lhsType == GameObjectType::ZOMBIE && IsPlantType(rhsType)) {
        auto* zombie = static_cast<Zombie*>(lhs);
        if (zombie->CanEatPlant()) {
          zombie->SetEating(true);
          rhs->TakeDamage(zombie->GetPlantBiteDamage());
        }
      }
    }
  }

  //僵尸吃脑子
  for (auto& owned : m_gameObjects) {
    GameObject* object = owned.get();
    if (object == nullptr || object->IsDead() || object->GetType() != GameObjectType::ZOMBIE) {//不是普通僵尸就跳过（特指蹦极僵尸）
      continue;
    }
    for (int row = 0; row < GAME_ROWS; ++row) {
      if (!m_brainAlive[row]) {
        continue;
      }
      ObjectBase* brain = m_brainIcons[row];
      if (brain != nullptr && RectsOverlap(object, brain)) {
        object->MarkDead(); //被吃掉脑子的僵尸会立刻标记死亡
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

//把 m_pendingAdds 里的新对象加入 m_gameObjects
  if (!m_pendingAdds.empty()) {
    for (auto& object : m_pendingAdds) {
      m_gameObjects.push_back(std::move(object));
    }
    m_pendingAdds.clear();
  }

//清理死亡对象
  auto aliveEnd = std::remove_if(m_gameObjects.begin(), m_gameObjects.end(),
    [this](const std::unique_ptr<GameObject>& owned) {
      GameObject* object = owned.get();
      if (object == nullptr) {
        return true;
      }
      if (!object->IsDead()) {
        return false;
      }
      if (object->GetType() == GameObjectType::SUNFLOWER) {
        SpawnSunBurst(object->GetX(), object->GetY());
      }
      ClearPlantCell(object);
      return true;
    });
  m_gameObjects.erase(aliveEnd, m_gameObjects.end());
//判断胜利
  if (m_brainCount <= 0) {
    if (m_progressStage >= TOTAL_ROUNDS) {
      return LevelStatus::WINNING;
    }

    StartNextStage();
  }
//失败判定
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
  m_objects.clear();
  m_gameObjects.clear();
//清理文本对象reset
  m_sunCounter.reset();
  m_brainCountText.reset();
  m_roundText.reset();
  m_redLineSprite = nullptr;
  m_progressStageSprite = nullptr;
  m_progressFillSprite = nullptr;
  m_brainCount = 0;
  m_sun = 0;
  for (auto& brain : m_brainIcons) {
    brain = nullptr;
  }
  m_brainAlive.fill(false);

  // 清理槽位与卡牌记录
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
//记录植物对象在哪个格子
  m_plantCells.clear();

// 清理本帧准备加入的新对象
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
//散落阳光
void GameWorld::SpawnSunBurst(int x, int y) {
  static const int offsets[6][2] = {
    { -18, -12 }, { 18, -12 }, { -24, 8 }, { 24, 8 }, { -8, 24 }, { 8, 24 }
  };
  for (const auto& offset : offsets) {
    const int sunX = x + offset[0];
    const int sunY = y + offset[1];
    QueueAddObject(std::make_unique<SunObject>(this, x, y, sunX, sunY, SUN_VALUE));
  }
}
//生成植物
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
  RegisterPlantCell(sunflower, row, col); //记录植物占用格子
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

void GameWorld::SpawnPea(int x, int y) {//豌豆子弹
  QueueAddObject(std::make_unique<PeaObject>(x, y));//放进 m_pendingAdds 队列
}

//判断某行某列右边是否有僵尸
bool GameWorld::HasZombieOnRight(int row, int x) const {
  const int rowY = RowToCenterY(row);
  for (const auto& owned : m_gameObjects) {
    const GameObject* object = owned.get();
    if (object == nullptr || object->IsDead() || object->GetType() != GameObjectType::ZOMBIE) {
      continue;
    }
    const int zombieRightEdge = object->GetX() + object->GetWidth() / 2;
    if (std::abs(object->GetY() - rowY) <= LAWN_GRID_HEIGHT / 2 && zombieRightEdge > x) { //判断同一行且僵尸右边缘在 x 右边
      return true;
    }
  }
  return false;
}
//矩形碰撞判断是否碰到植物
bool GameWorld::HasPlantAt(int x, int y, int width, int height) const {
  for (const auto& owned : m_gameObjects) {
    const GameObject* object = owned.get();
    if (object == nullptr || object->IsDead() || !IsPlantType(object->GetType())) {
      continue;
    }

    if (RectsOverlap(x, y, width, height,
                     object->GetX(), object->GetY(),
                     object->GetWidth(), object->GetHeight())) {
      return true;
    }
  }
  return false;
}

//蹦极僵尸偷植物
bool GameWorld::StealPlantAt(int row, int col) {
  for (auto& owned : m_gameObjects) {
    GameObject* object = owned.get();
    if (object == nullptr || object->IsDead() || !IsPlantType(object->GetType())) {
      continue;
    }

    auto it = m_plantCells.find(object);//m_plantCells 记录了植物对象对应的行列
    if (it == m_plantCells.end()) {
      continue;
    }
    if (it->second.first == row && it->second.second == col) {
      object->MarkDead();
      return true;
    }
  }
  return false;
}

//生成植物防线：随机生成植物，保证每五个格子至少有一个向日葵
void GameWorld::GeneratePlantDefense() {
  std::vector<std::pair<int, int>> cells; 
  std::vector<bool> forceSunflower;//记录第 i 个格子是否强制种向日葵
  const int maxPlantCol = std::max(0, m_redLineCol - PLANT_DEFENSE_REDLINE_GAP_COLS);
  for (int row = 0; row < GAME_ROWS; ++row) {
    for (int col = 0; col <= maxPlantCol; ++col) {
      cells.push_back({ row, col });
    }
  }

  forceSunflower.assign(cells.size(), false);
  std::vector<int> availableIndices;
  for (std::size_t i = 0; i < cells.size(); ++i) {
    availableIndices.push_back(static_cast<int>(i)); //保存所有格子的下标
  }

  const int guaranteedSunflowers = static_cast<int>(cells.size()) / SUNFLOWER_GUARANTEE_DIVISOR;
  for (int count = 0; count < guaranteedSunflowers && !availableIndices.empty(); ++count) {
    const int pick = randInt(0, static_cast<int>(availableIndices.size()) - 1);
    forceSunflower[availableIndices[pick]] = true;
    availableIndices.erase(availableIndices.begin() + pick);
  }
//生成植物
  for (std::size_t i = 0; i < cells.size(); ++i) {
    const int row = cells[i].first;
    const int col = cells[i].second;
    if (forceSunflower[i]) {
      SpawnSunflower(row, col);
      continue;
    }

    const int plantRoll = randInt(PLANT_ROLL_MIN, PLANT_ROLL_MAX);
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
  for (int row = 0; row < GAME_ROWS; ++row) {
    for (int col = 0; col < GAME_COLS; ++col) {
      m_hasPlant[row][col] = false;
    }
  }
}

//进入下一关，重置关卡
void GameWorld::StartNextStage() {
  ClearStageObjects();

  ++m_progressStage;
  UpdateRedLinePosition();

  m_sun = INITIAL_STAGE_SUN;
  if (m_sunCounter != nullptr) {
    m_sunCounter->SetText(std::to_string(m_sun));
  }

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

//更新进度条 UI 图片
void GameWorld::UpdateProgressUI() {
  const int totalBrains = TOTAL_ROUNDS * GAME_ROWS;
  const int eatenBrains = (m_progressStage - 1) * GAME_ROWS + (GAME_ROWS - m_brainCount);
  const int clampedEaten = std::clamp(eatenBrains, 0, totalBrains);
 //根据吃掉的脑子数量，计算进度条应该显示第几阶段图片
  const int stageImage = std::clamp(1 + clampedEaten * PROGRESS_STAGE_IMAGE_STEPS / totalBrains,
                                    1,
                                    PROGRESS_STAGE_IMAGE_COUNT);

  if (m_progressStageSprite != nullptr) {
    m_progressStageSprite->ChangeImage(clampedEaten >= totalBrains
                                           ? ImageID::PROGRESS_METER_FULL
                                           : ProgressStageImage(stageImage));
  }

  if (m_progressFillSprite != nullptr) {
    m_progressFillSprite->MoveTo(WINDOW_WIDTH - 95, 6);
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

//一些失败结局判定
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

int GameWorld::CheapestZombieCost() const {
  int cheapest = 0;
  for (const auto& card : m_zombieCards) {
    if (cheapest == 0 || card.cost < cheapest) {
      cheapest = card.cost;
    }
  }
  return cheapest;
}

//判断某行某列是否被僵尸占用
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
//尝试在指定行列投放普通僵尸
bool GameWorld::TryDeployZombieCardAt(int row, int col) {
  if (m_selectedCardIndex < 0 || m_selectedCardIndex >= static_cast<int>(m_zombieCards.size())) {
    return false;
  }

  CardInfo& card = m_zombieCards[m_selectedCardIndex];
  if (card.cooldownRemaining > 0) {
    return false;
  }

  const bool isBungee = card.kind == ZombieCardKind::Bungee;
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
    QueueAddObject(std::make_unique<Zombie>(card.spawnKind, card.spawnImage, spawnX, spawnY, card.spawnHP, card.spawnSpeed, this));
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
//投放蹦极僵尸
bool GameWorld::TryDeployBungeeZombieAt(int row, int col) {
  if (m_selectedCardIndex < 0 || m_selectedCardIndex >= static_cast<int>(m_zombieCards.size())) {
    return false;
  }
  if (m_zombieCards[m_selectedCardIndex].kind != ZombieCardKind::Bungee) {
    return false;
  }
  return TryDeployZombieCardAt(row, col);
}

//记录植物占用格子
void GameWorld::RegisterPlantCell(GameObject* plant, int row, int col) {
  if (plant == nullptr) {
    return;
  }
  m_plantCells[plant] = { row, col };
  if (row >= 0 && row < GAME_ROWS && col >= 0 && col < GAME_COLS) {
    m_hasPlant[row][col] = true;
  }
}

//清除植物占用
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
