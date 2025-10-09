#include "Player.h"

Player::~Player()
{
}

void Player::setDefault(int x, int y)
{
	PosX = x;
	PosY = y;
	HP = defaultHp;
	ExpectedPosX = x; // ExpectedPos 초기화 추가
	ExpectedPosY = y; // ExpectedPos 초기화 추가
}

int Player::TakeDamage(int indamage)
{
	HP -= indamage;
	if (HP <= 0) {
		isDead = true;
	}

	return HP;
}

void Player::SetExpectedPos(int x, int y)
{
	ExpectedPosX = x;
	ExpectedPosY = y;
}

void Player::PosXMove()
{
	PosX = ExpectedPosX;
}

void Player::PosYMove()
{
	PosY  = ExpectedPosY;
}

void Player::ExpectedPosXMove(int inPosX)
{
	ExpectedPosX = inPosX+ PosX;
}

void Player::ExpectedPosYMove(int inPosY)
{
	ExpectedPosY = inPosY+ PosY;
}


