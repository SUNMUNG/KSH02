#pragma once
#include "MapManager.h"
#include "Player.h"
#include "Enemy.h"
#include "Bomb.h"
#include <vector>
#include <utility>
#include <windows.h> // HDC 타입을 위해 유지

enum class GameState
{
	Menu,       // 메인 메뉴
	Playing,    // 게임 플레이 중
	Upgrading,  // 업그레이드 선택 중
	Cleared,    // 스테이지 클리어
	Failed,     // 스테이지 실패
	Exit        // 프로그램 종료
};

class GameManager
{
public:

	GameManager() = default;
	~GameManager() = default;
	// --- 게임 객체들 ---
	MapManager mapManager;
	Player* player = new Player();
	Enemy* enemy = new Enemy();
	Enemy* enemy2 = new Enemy();
	std::vector<Bomb*> bombs; // 여러 개의 폭탄을 관리하는 벡터

	// --- 게임 흐름 제어 함수 ---
	void Clear(); // 게임 종료 시 동적 할당된 메모리 해제

	void ResetGame(bool fullReset = false); // 게임 상태 및 플레이어 스탯 초기화
	void StartStage(int StageNum); // 스테이지 초기화 및 시작
	void Update(double deltaTime); // 실시간 업데이트 로직
	void Render(HDC hdc, int clientWidth, int clientHeight); // GDI+ 렌더링
	void HandleInput(int virtualKeyCode); // 키 입력 처리
	bool IsRunning() const { return CurrentState != GameState::Exit; }

	// --- 객체별 행동 함수 ---
	void EnemyYMove(Enemy* enemy);
	void EnemyXMove(Enemy* enemy);
	void PlayerMoveXPlus();
	void PlayerMoveXMinus();
	void PlayerMoveYMinus();
	void PlayerMoveYPlus();
	// --- 폭탄 관련 로직 함수 ---
	void BombStateCheck();
	void PlaceBomb();
	void ExplosiveTileChange(Bomb* bomb);
	void ExplosiveTileRemove(Bomb* bomb);

	// --- 상태 확인 및 트리거 ---
	bool isHit(int inPosX, int inPosY);
	bool isStageClear = false;
	bool isStageFail = false;

	GameState GetCurrentState() const { return CurrentState; }

private:
	GameState CurrentState = GameState::Menu;
	int CurrentStageNum = 0;

	// 실시간 속도 제어 변수
	const double ENEMY_MOVE_INTERVAL = 0.5;
	double enemyMoveTimer = 0.0;

	const double BOMB_TICK_INTERVAL = 0.3;
	double bombTickTimer = 0.0;
};