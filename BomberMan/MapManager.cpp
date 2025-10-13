#include "MapManager.h"
#include <stdio.h>
#include <windows.h> // HDC를 위해 추가
#include <gdiplus.h> // GDI+를 위해 추가
#include <wchar.h> // swprintf_s를 위해 추가

using namespace Gdiplus;

//stage1 이니셜라이즈
void MapManager::InitializeMap1(Player* player, Enemy* enemy, Enemy* enemy2)
{
	RemainEnemy = Stage1RemainEnemy;
	player->setDefault(1, 1);
	enemy->setDefault(9, 9);
	enemy2->setDefault(5, 1);
	enemy->isDead = false;
	enemy2->isDead = false;

	for (int i = 0; i < MapSize; i++) {
		for (int j = 0; j < MapSize; j++) {
			if (i == MapSize - 1 || j == MapSize - 1 || i == 0 || j == 0) {
				Map[i][j] = static_cast<int>(MTileState::Wall);
			}
			else if (i % 2 == 0 && j % 2 == 0) {
				Map[i][j] = static_cast<int>(MTileState::Wall);
			}
			else if (i % 2 != 0 && j % 2 == 0) {
				Map[i][j] = static_cast<int>(MTileState::SoftRock);
			}
			else {
				Map[i][j] = static_cast<int>(MTileState::Road);
			}
		}
	}
	Map[player->GetPosY()][player->GetPosX()] = static_cast<int>(MTileState::Player);
	Map[enemy->GetPosY()][enemy->GetPosX()] = static_cast<int>(MTileState::Enemy);
	Map[enemy2->GetPosY()][enemy2->GetPosX()] = static_cast<int>(MTileState::Enemy);
}
//stage2 이니셜라이즈
void MapManager::InitializeMap2(Player* player, Enemy* enemy, Enemy* enemy2)
{
	RemainEnemy = Stage2RemainEnemy;
	player->setDefault(1, 1);
	enemy->setDefault(9, 9);
	enemy2->setDefault(1, 5);
	enemy->isDead = false;
	enemy2->isDead = false;
	for (int i = 0; i < MapSize; i++) {
		for (int j = 0; j < MapSize; j++) {
			if (i == MapSize - 1 || j == MapSize - 1 || i == 0 || j == 0) {
				Map[i][j] = static_cast<int>(MTileState::Wall);
			}
			else if (i % 2 == 0 && j % 2 != 0) {
				Map[i][j] = static_cast<int>(MTileState::Wall);
			}
			else if (i % 2 == 0 && j % 2 == 0) {
				Map[i][j] = static_cast<int>(MTileState::SoftRock);
			}
			else {
				Map[i][j] = static_cast<int>(MTileState::Road);
			}

		}
	}
	Map[player->GetPosY()][player->GetPosX()] = static_cast<int>(MTileState::Player);
	Map[enemy->GetPosY()][enemy->GetPosX()] = static_cast<int>(MTileState::Enemy);
	Map[enemy2->GetPosY()][enemy2->GetPosX()] = static_cast<int>(MTileState::Enemy);
}

// DrawMap 구현 (GDI+ 렌더링 함수)
void MapManager::DrawMap(HDC hdc, int clientWidth, int clientHeight, Player* player, Enemy* enemy1, Enemy* enemy2, int remainEnemy, int playerMaxBombs, int playerCurrentBombs, bool isStageClear, bool isStageFail)
{
	Graphics graphics(hdc);

	const int TILE_SIZE = MapManager::TileSize;
	const int MAP_SIZE = MapManager::MapSize;

	// GDI+ 브러쉬/색상 정의
	SolidBrush roadBrush(Color(255, 200, 200, 200));
	SolidBrush wallBrush(Color(255, 0, 0, 0));
	SolidBrush softRockBrush(Color(255, 128, 64, 0));
	SolidBrush bombBrush(Color(255, 255, 0, 0));
	SolidBrush hitBombBrush(Color(255, 255, 165, 0));
	SolidBrush playerBrush(Color(255, 0, 0, 255));
	SolidBrush enemyBrush(Color(255, 0, 255, 0));
	Pen blackPen(Color(255, 0, 0, 0));

	// 맵 그리기
	for (int i = 0; i < MAP_SIZE; i++) {
		for (int j = 0; j < MAP_SIZE; j++) {
			Rect rect(j * TILE_SIZE, i * TILE_SIZE, TILE_SIZE, TILE_SIZE);
			SolidBrush* currentBrush = nullptr;

			// 1. 길을 기본 배경으로 그림
			graphics.FillRectangle(&roadBrush, rect);

			// 2. 타일 상태에 따라 브러쉬 결정
			switch (Map[i][j]) { // Map 접근 수정
			case static_cast<int>(MTileState::Wall):
				currentBrush = &wallBrush;
				break;
			case static_cast<int>(MTileState::SoftRock):
				currentBrush = &softRockBrush;
				break;
			case static_cast<int>(MTileState::Bomb):
				currentBrush = &bombBrush;
				break;
			case static_cast<int>(MTileState::HitBombEffect):
				currentBrush = &hitBombBrush;
				break;
			default:
				currentBrush = nullptr;
				break;
			}

			// 3. 타일 배경 그리기
			if (currentBrush) {
				graphics.FillRectangle(currentBrush, rect);
			}

			// 4. 플레이어/적은 원으로 그림
			if (Map[i][j] == static_cast<int>(MTileState::Player)) { // Map 접근 수정
				graphics.FillEllipse(&playerBrush, rect);
			}
			else if (Map[i][j] == static_cast<int>(MTileState::Enemy)) { // Map 접근 수정
				graphics.FillEllipse(&enemyBrush, rect);
			}

			// 5. 격자선 그리기
			graphics.DrawRectangle(&blackPen, rect);
		}
	}

	// UI/상태 정보 출력 (GDI+ 텍스트)
	wchar_t statusText[256];
	// swprintf_s는 <wchar.h>에 정의되어 있습니다.
	swprintf_s(statusText, 256,
		L"[P] HP: %-2d | [E] 남은 적: %-2d | [B] 폭탄 수: %d/%d \n",
		player->GetHP(), remainEnemy, playerCurrentBombs, playerMaxBombs);

	// 폰트 및 텍스트 색상
	Font font(L"Arial", 16, FontStyleBold, UnitPixel);
	SolidBrush textBrush(Color(255, 0, 0, 0));

	// 맵 아래에 텍스트 위치 지정
	PointF origin(10.0f, MAP_SIZE * TILE_SIZE + 10.0f);
	graphics.DrawString(statusText, -1, &font, origin, &textBrush);

	// 게임 상태 메시지 출력 (클리어/실패)
	if (isStageClear) {
		swprintf_s(statusText, 256, L"※모든 적을 처치했습니다\n※스테이지 클리어!");
		graphics.DrawString(statusText, -1, &font, PointF(10.0f, origin.Y + 30.0f), &textBrush);
	}
	else if (isStageFail) {
		swprintf_s(statusText, 256, L"※스테이지 클리어 실패!");
		graphics.DrawString(statusText, -1, &font, PointF(10.0f, origin.Y + 30.0f), &textBrush);
	}
}


bool MapManager::CanMove(int posX, int posY) const
{
	bool CanMove = false;

	if (Map[posY][posX] == static_cast<int>(MTileState::Road)) { // Map 접근 수정
		CanMove = true;
	}
	else {
		CanMove = false;
	}

	return CanMove;
}
//폭탄이 부술수 없는곳 리턴
bool MapManager::CanBreak(int inPosX, int inPosY) const
{
	bool CanBreak = true;
	if (Map[inPosY][inPosX] == static_cast<int>(MTileState::Wall) || // Map 접근 수정
		(inPosY >= MapSize || inPosX >= MapSize || inPosY < 0 || inPosX < 0)) {
		CanBreak = false;
	}
	return CanBreak;
}


bool MapManager::isPlayerHit(int inPosX, int inPosY, Player* player) const
{
	bool isHit = false;


	if ((player->GetPosX() == inPosX) && (player->GetPosY() == inPosY)) {
		isHit = true;
	}

	return isHit;
}

bool MapManager::isEnemyHit(int inPosX, int inPosY, Enemy* enemy) const
{
	bool isHit = false;
	if (enemy && enemy->GetPosX() == inPosX && enemy->GetPosY() == inPosY) {
		isHit = true;
	}

	return isHit;
}

bool MapManager::isBreakableHit(int inPosX, int inPosY) const
{
	bool isHit = false;

	if (Map[inPosY][inPosX] == static_cast<int>(MTileState::SoftRock)) { // Map 접근 수정
		isHit = true;
	}

	return isHit;
}