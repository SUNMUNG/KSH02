#include "GameManager.h"
#include <iostream>
#include <limits>
#include <stdio.h>
#include <stdlib.h>
#include <windows.h>
#include <gdiplus.h>
#include <wchar.h> // For swprintf_s

using namespace Gdiplus;

void GameManager::Clear()
{
	for (Bomb* bomb : bombs)
	{
		delete bomb;
	}
	bombs.clear();
	delete enemy2;
	enemy2 = nullptr;
	delete enemy;
	enemy = nullptr;
	delete player;
	player = nullptr;
}

void GameManager::ResetGame(bool fullReset)
{
	// 폭탄 및 스테이지 관련 상태 클리어
	for (Bomb* bomb : bombs) {
		delete bomb;
	}
	bombs.clear();

	isStageClear = false;
	isStageFail = false;
	CurrentStageNum = 0;

	// 전체 리셋 (메인 메뉴로 돌아갈 때 플레이어 스탯 포함 초기화)
	if (fullReset) {
		player->setDefault(1, 1); // HP, UpgradeChance, MaxBombs 등 초기화
	}
}

void GameManager::StartStage(int StageNum)
{
	ResetGame(false); // 스테이지 시작 전 필드 정리

	CurrentStageNum = StageNum;
	CurrentState = GameState::Playing;

	// 1. 맵 및 적 초기화
	if (StageNum == 1) {
		mapManager.InitializeMap1(player, enemy, enemy2);
		mapManager.RemainEnemy = mapManager.Stage1RemainEnemy;
	}
	else if (StageNum == 2) {
		mapManager.InitializeMap2(player, enemy, enemy2);
		mapManager.RemainEnemy = mapManager.Stage2RemainEnemy;
	}
}

void GameManager::Update(double deltaTime)
{
	// 게임 플레이 상태가 아니면, 움직임/폭탄 로직 실행하지 않음
	if (CurrentState != GameState::Playing) return;

	// 1. 폭탄 상태 업데이트 시간 제어 (0.3초마다 갱신)
	bombTickTimer += deltaTime;
	if (bombTickTimer >= BOMB_TICK_INTERVAL)
	{
		BombStateCheck();
		bombTickTimer = 0.0;
	}

	// 2. 플레이어 움직임 확정 (HandleInput에서 설정된 예상 위치로 이동)
	// (이동 로직 생략, 이전 단계 수정 내용 유지)
	if (player->ExpectedGetPosX() > player->GetPosX()) {
		PlayerMoveXPlus();
	}
	else if (player->ExpectedGetPosX() < player->GetPosX()) {
		PlayerMoveXMinus();
	}
	else if (player->ExpectedGetPosY() < player->GetPosY()) {
		PlayerMoveYPlus();
	}
	else if (player->ExpectedGetPosY() > player->GetPosY()) {
		PlayerMoveYMinus();
	}
	player->SetExpectedPos(player->GetPosX(), player->GetPosY());

	// 3. 적 움직임 시간 제어 (0.5초마다 갱신)
	enemyMoveTimer += deltaTime;
	if (enemyMoveTimer >= ENEMY_MOVE_INTERVAL)
	{
		// 4. 적 움직임 실행
		if (CurrentStageNum == 1) {
			EnemyYMove(enemy);
			EnemyYMove(enemy2);
		}
		else if (CurrentStageNum == 2) {
			EnemyXMove(enemy);
			EnemyXMove(enemy2);
		}
		enemyMoveTimer = 0.0;
	}

	// 게임 종료 조건 확인 후 상태 전환
	if (isStageClear) {
		CurrentState = GameState::Cleared;
	}
	else if (isStageFail) {
		CurrentState = GameState::Failed;
	}
}

void GameManager::Render(HDC hdc, int clientWidth, int clientHeight)
{
	Graphics graphics(hdc);
	Font font(L"Arial", 18, FontStyleBold, UnitPixel);
	SolidBrush blackBrush(Color(255, 0, 0, 0));
	SolidBrush redBrush(Color(255, 255, 0, 0));

	// 게임 상태별 렌더링
	switch (CurrentState)
	{
	case GameState::Menu:
	{
		wchar_t menuText[512];
		swprintf_s(menuText, 512,
			L"==================================================\n"
			L"##                 BOMBER MAN                 ##\n"
			L"--------------------------------------------------\n"
			L"   [1] 스테이지 1 시작\n"
			L"   [2] 스테이지 2 시작\n"
			L"   [3] 업그레이드 (남은 횟수: %d)\n"
			L"   [E] 게임 종료\n"
			L"--------------------------------------------------\n"
			L" > 키를 눌러 선택하세요", player->UpgradeChance);

		graphics.DrawString(menuText, -1, &font, PointF(50.0f, 50.0f), &blackBrush);
	}
	break;

	case GameState::Upgrading:
	{
		wchar_t upgradeText[512];
		swprintf_s(upgradeText, 512,
			L"==================================================\n"
			L"       현재 업그레이드 가능 횟수: %d\n"
			L"--------------------------------------------------\n"
			L"   [1] 폭탄 범위 증가 (현재: %d)\n"
			L"   [2] 최대 폭탄 개수 증가 (현재: %d)\n"
			L"   [3] 취소\n"
			L"--------------------------------------------------\n"
			L" > 키를 눌러 선택하세요",
			player->UpgradeChance, player->bombRange, player->maxBombs);

		graphics.DrawString(upgradeText, -1, &font, PointF(50.0f, 50.0f), &blackBrush);
	}
	break;

	case GameState::Playing:
		// MapManager에서 맵 및 UI 렌더링을 처리
		mapManager.DrawMap(hdc, clientWidth, clientHeight,
			player, enemy, enemy2, mapManager.RemainEnemy,
			player->maxBombs, player->currentBombs,
			isStageClear, isStageFail);
		break;

	case GameState::Cleared:
	case GameState::Failed:
		// 클리어/실패 시 맵을 보여준 후 메시지를 추가 출력
		mapManager.DrawMap(hdc, clientWidth, clientHeight,
			player, enemy, enemy2, mapManager.RemainEnemy,
			player->maxBombs, player->currentBombs,
			isStageClear, isStageFail);

		if (CurrentState == GameState::Cleared) {
			wchar_t msg[128];
			swprintf_s(msg, 128, L"스테이지 클리어! 업그레이드 횟수: %d\n[ENTER] 메인 메뉴로", player->UpgradeChance);
			graphics.DrawString(msg, -1, &font, PointF(50.0f, (float)clientHeight - 50.0f), &redBrush);
		}
		else { // Failed
			wchar_t msg[128] = L"스테이지 클리어 실패!\n[ENTER] 메인 메뉴로";
			graphics.DrawString(msg, -1, &font, PointF(50.0f, (float)clientHeight - 50.0f), &redBrush);
		}
		break;

	case GameState::Exit:
		break;
	}
}

void GameManager::HandleInput(int virtualKeyCode)
{
	// A. 게임 플레이 중 입력
	if (CurrentState == GameState::Playing) {
		switch (virtualKeyCode)
		{
		case 'W': player->ExpectedPosYMove(-1); break;
		case 'S': player->ExpectedPosYMove(+1); break;
		case 'A': player->ExpectedPosXMove(-1); break;
		case 'D': player->ExpectedPosXMove(+1); break;
		case 'B': PlaceBomb(); break;
		case VK_ESCAPE: isStageFail = true; break; // 스테이지 포기
		default: break;
		}
	}

	// B. 메뉴, 클리어, 실패 상태에서 입력 (상태 전환)
	else {
		switch (CurrentState) {
		case GameState::Menu:
			switch (virtualKeyCode) {
			case '1': StartStage(1); break;
			case '2': StartStage(2); break;
			case '3': CurrentState = GameState::Upgrading; break;
			case 'E':
			case VK_ESCAPE:
				CurrentState = GameState::Exit;
				break;
			default: break;
			}
			break;

		case GameState::Upgrading:
			switch (virtualKeyCode) {
			case '1': // 폭탄 범위 증가
				if (player->UpgradeChance > 0) {
					player->bombRange++;
					player->UpgradeChance--;
				}
				CurrentState = GameState::Menu;
				break;
			case '2': // 최대 폭탄 개수 증가
				if (player->UpgradeChance > 0) {
					player->maxBombs++;
					player->UpgradeChance--;
				}
				CurrentState = GameState::Menu;
				break;
			case '3':
			case VK_ESCAPE:
				CurrentState = GameState::Menu; // 취소
				break;
			default: break;
			}
			break;

		case GameState::Cleared:
		case GameState::Failed:
			if (virtualKeyCode == VK_RETURN) { // Enter 키
				ResetGame(true); // 전체 스탯 리셋 후
				CurrentState = GameState::Menu;
			}
			break;

		case GameState::Exit:
			break;
		}
	}
}

void GameManager::EnemyYMove(Enemy* enemy)
{
	if (enemy->isDead) return;
	//false 는 -y방향 true는 +y방향
	if (enemy->MoveDir) {
		if (mapManager.CanMove(enemy->GetPosX(), enemy->GetPosY() - 1)) {
			mapManager.Map[enemy->GetPosY()][enemy->GetPosX()] = static_cast<int>(MTileState::Road);
			enemy->PosYMove(-1);
			mapManager.Map[enemy->GetPosY()][enemy->GetPosX()] = static_cast<int>(MTileState::Enemy);
		}
		else {
			enemy->MoveDir = false;
		}
	}
	else {
		if (mapManager.CanMove(enemy->GetPosX(), enemy->GetPosY() + 1)) {
			mapManager.Map[enemy->GetPosY()][enemy->GetPosX()] = static_cast<int>(MTileState::Road);
			enemy->PosYMove(+1);
			mapManager.Map[enemy->GetPosY()][enemy->GetPosX()] = static_cast<int>(MTileState::Enemy);
		}
		else {
			enemy->MoveDir = true;
		}
	}
}
void GameManager::EnemyXMove(Enemy* enemy)
{
	if (enemy->isDead) return;
	//false 는 -x방향 true는 +x방향
	if (enemy->MoveDir) {
		if (mapManager.CanMove(enemy->GetPosX() - 1, enemy->GetPosY())) {
			mapManager.Map[enemy->GetPosY()][enemy->GetPosX()] = static_cast<int>(MTileState::Road);
			enemy->PosXMove(-1);
			mapManager.Map[enemy->GetPosY()][enemy->GetPosX()] = static_cast<int>(MTileState::Enemy);
		}
		else {
			enemy->MoveDir = false;
		}
	}
	else {
		if (mapManager.CanMove(enemy->GetPosX() + 1, enemy->GetPosY())) {
			mapManager.Map[enemy->GetPosY()][enemy->GetPosX()] = static_cast<int>(MTileState::Road);
			enemy->PosXMove(+1);
			mapManager.Map[enemy->GetPosY()][enemy->GetPosX()] = static_cast<int>(MTileState::Enemy);
		}
		else {
			enemy->MoveDir = true;
		}
	}
}

void GameManager::PlayerMoveXPlus()
{
	if (mapManager.CanMove(player->GetPosX() + 1, player->GetPosY())) {
		if (mapManager.Map[player->GetPosY()][player->GetPosX()] != static_cast<int>(MTileState::Bomb)) {
			mapManager.Map[player->GetPosY()][player->GetPosX()] = static_cast<int>(MTileState::Road);
		}
		player->PosXMove();
		mapManager.Map[player->GetPosY()][player->GetPosX()] = static_cast<int>(MTileState::Player);
	}
}

void GameManager::PlayerMoveXMinus()
{
	if (mapManager.CanMove(player->GetPosX() - 1, player->GetPosY())) {
		if (mapManager.Map[player->GetPosY()][player->GetPosX()] != static_cast<int>(MTileState::Bomb)) {
			mapManager.Map[player->GetPosY()][player->GetPosX()] = static_cast<int>(MTileState::Road);
		}
		player->PosXMove();
		mapManager.Map[player->GetPosY()][player->GetPosX()] = static_cast<int>(MTileState::Player);
	}
}

void GameManager::PlayerMoveYMinus()
{
	// Y+1 (아래) 이동
	if (mapManager.CanMove(player->GetPosX(), player->GetPosY() + 1)) {
		if (mapManager.Map[player->GetPosY()][player->GetPosX()] != static_cast<int>(MTileState::Bomb)) {
			mapManager.Map[player->GetPosY()][player->GetPosX()] = static_cast<int>(MTileState::Road);
		}
		player->PosYMove();
		mapManager.Map[player->GetPosY()][player->GetPosX()] = static_cast<int>(MTileState::Player);
	}
}

void GameManager::PlayerMoveYPlus()
{
	// Y-1 (위) 이동
	if (mapManager.CanMove(player->GetPosX(), player->GetPosY() - 1)) {
		if (mapManager.Map[player->GetPosY()][player->GetPosX()] != static_cast<int>(MTileState::Bomb)) {
			mapManager.Map[player->GetPosY()][player->GetPosX()] = static_cast<int>(MTileState::Road);
		}
		player->PosYMove();
		mapManager.Map[player->GetPosY()][player->GetPosX()] = static_cast<int>(MTileState::Player);
	}
}

void GameManager::BombStateCheck()
{
	// 로직은 동일
	for (auto it = bombs.begin(); it != bombs.end(); ) {
		Bomb* bomb = *it;

		if (bomb->state == Bomb::BombState::Ticking) {
			bomb->ExplosiveTime--;
			if (bomb->isExplosive()) {
				ExplosiveTileChange(bomb);
				bomb->state = Bomb::BombState::Exploding;
			}
			it++;
		}
		else if (bomb->state == Bomb::BombState::Exploding) {
			bomb->ExplosiveRemoveTime--;
			if (bomb->ExplosiveRemoveTime <= 0) {
				ExplosiveTileRemove(bomb);
				delete bomb;
				it = bombs.erase(it);
				player->currentBombs--;
			}
			else {
				it++;
			}
		}
		else {
			it++;
		}
	}
}
void GameManager::PlaceBomb()
{
	if (player->currentBombs < player->maxBombs) {
		Bomb* newBomb = new Bomb(player->bombRange);
		newBomb->PosX = player->GetPosX();
		newBomb->PosY = player->GetPosY();
		bombs.push_back(newBomb);
		player->currentBombs++;
		mapManager.Map[newBomb->PosY][newBomb->PosX] = static_cast<int>(MTileState::Bomb);
	}
}

void GameManager::ExplosiveTileChange(Bomb* bomb)
{
	// 로직은 동일
	int inPosX = bomb->PosX;
	int inPosY = bomb->PosY;

	if (mapManager.CanBreak(inPosX, inPosY)) {
		isHit(inPosX, inPosY);
		mapManager.Map[inPosY][inPosX] = static_cast<int>(MTileState::HitBombEffect);
		bomb->changedTiles.push_back({ inPosX, inPosY });//바꿨던 타일  페어 x,y쌍으로 저장
	}
	// ... (이하 로직 동일)

	for (int i = 1; i <= bomb->ExplosiveRange; i++) {
		if (mapManager.CanBreak(inPosX + i, inPosY)) {
			if (isHit(inPosX + i, inPosY)) {
				mapManager.Map[inPosY][inPosX + i] = static_cast<int>(MTileState::HitBombEffect);
				bomb->changedTiles.push_back({ inPosX + i, inPosY });
				break;
			}
			mapManager.Map[inPosY][inPosX + i] = static_cast<int>(MTileState::HitBombEffect);
			bomb->changedTiles.push_back({ inPosX + i, inPosY });
		}
		else {
			break;
		}
	}
	// ... (나머지 3방향 로직 동일)
	for (int i = 1; i <= bomb->ExplosiveRange; i++) {
		if (mapManager.CanBreak(inPosX - i, inPosY)) {
			if (isHit(inPosX - i, inPosY)) {
				mapManager.Map[inPosY][inPosX - i] = static_cast<int>(MTileState::HitBombEffect);
				bomb->changedTiles.push_back({ inPosX - i, inPosY });
				break;
			}
			mapManager.Map[inPosY][inPosX - i] = static_cast<int>(MTileState::HitBombEffect);
			bomb->changedTiles.push_back({ inPosX - i, inPosY });
		}
		else {
			break;
		}
	}
	for (int i = 1; i <= bomb->ExplosiveRange; i++) {
		if (mapManager.CanBreak(inPosX, inPosY + i)) {
			if (isHit(inPosX, inPosY + i)) {
				mapManager.Map[inPosY + i][inPosX] = static_cast<int>(MTileState::HitBombEffect);
				bomb->changedTiles.push_back({ inPosX, inPosY + i });
				break;
			}
			mapManager.Map[inPosY + i][inPosX] = static_cast<int>(MTileState::HitBombEffect);
			bomb->changedTiles.push_back({ inPosX, inPosY + i });
		}
		else {
			break;
		}
	}
	for (int i = 1; i <= bomb->ExplosiveRange; i++) {
		if (mapManager.CanBreak(inPosX, inPosY - i)) {
			if (isHit(inPosX, inPosY - i)) {
				mapManager.Map[inPosY - i][inPosX] = static_cast<int>(MTileState::HitBombEffect);
				bomb->changedTiles.push_back({ inPosX, inPosY - i });
				break;
			}
			mapManager.Map[inPosY - i][inPosX] = static_cast<int>(MTileState::HitBombEffect);
			bomb->changedTiles.push_back({ inPosX, inPosY - i });
		}
		else {
			break;
		}
	}
}

void GameManager::ExplosiveTileRemove(Bomb* bomb)
{
	// 로직은 동일
	for (const auto& tilePos : bomb->changedTiles) {
		int x = tilePos.first;
		int y = tilePos.second;
		if (mapManager.Map[y][x] == static_cast<int>(MTileState::HitBombEffect)) {
			mapManager.Map[y][x] = static_cast<int>(MTileState::Road);
		}
	}
	bomb->changedTiles.clear();
}

bool GameManager::isHit(int inPosX, int inPosY)
{
	bool isBlockingHit = false; // 폭발이 벽이나 적에 막혔는지 확인하는 변수

	// --- 1. 플레이어 피격 처리 ---
	if (mapManager.isPlayerHit(inPosX, inPosY, player)) {
		player->TakeDamage(1);
		// printf("플레이어가 맞았습니다 : %d\n", player->GetHP()); // 제거
		if (player->isDead == true) {
			player->isDead = false; // 다음 스테이지를 위해 리셋
			// printf("스테이지 클리어 실패!\n"); // 제거
			isStageFail = true;
		}
	}

	// --- 2. 적 피격 처리 ---
	// 적 1
	if (!enemy->isDead && mapManager.isEnemyHit(inPosX, inPosY, enemy)) {
		enemy->TakeDamage(1);
		isBlockingHit = true;
		// printf("[ 적1이 맞았습니다 : %d ]\n", enemy->GetHP()); // 제거
		if (enemy->isDead == true) {
			mapManager.Map[enemy->GetPosY()][enemy->GetPosX()] = static_cast<int>(MTileState::Road);
			//enemy->isDead = false;
			enemy->setDefault(20, 20); // 맵 밖으로 이동시켜 비활성화
			mapManager.RemainEnemy--;
		}
	}
	// 적 2
	if (!enemy2->isDead && mapManager.isEnemyHit(inPosX, inPosY, enemy2)) {
		enemy2->TakeDamage(1);
		isBlockingHit = true;
		// printf("[ 적2가 맞았습니다 : %d ]\n", enemy2->GetHP()); // 제거
		if (enemy2->isDead == true) {
			mapManager.Map[enemy2->GetPosY()][enemy2->GetPosX()] = static_cast<int>(MTileState::Road);
			//enemy2->isDead = false;
			enemy2->setDefault(20, 20); // 맵 밖으로 이동시켜 비활성화
			mapManager.RemainEnemy--;
		}
	}

	// --- 3. 부술 수 있는 벽 피격 처리 ---
	if (mapManager.isBreakableHit(inPosX, inPosY)) {
		if (mapManager.Map[inPosY][inPosX] == static_cast<int>(MTileState::SoftRock)) {
			mapManager.Map[inPosY][inPosX] = static_cast<int>(MTileState::Road);
			isBlockingHit = true;
		}
	}

	// --- 4. 스테이지 클리어 처리 ---
	if (mapManager.RemainEnemy <= 0 && !isStageClear) {
		isStageClear = true;
		player->UpgradeChance++;
		// 콘솔 출력 및 일시 정지 로직 제거
	}

	return isBlockingHit;
}