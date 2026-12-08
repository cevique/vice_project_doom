#include <iostream>
#include <fstream>
#include <cmath>
#include <cstdlib>
#include <ctime>
#include <SFML/Graphics.hpp>
#include <SFML/Audio.hpp>
#include <SFML/Window.hpp>

using namespace sf;
using namespace std;

void loadSolidColorTextures(Texture solidTextures[12])
{
	solidTextures[0].loadFromFile("Data/solid_black.png");
	solidTextures[1].loadFromFile("Data/solid_black150.png");
	solidTextures[2].loadFromFile("Data/solid_green70.png");
	solidTextures[3].loadFromFile("Data/solid_green255.png");
	solidTextures[4].loadFromFile("Data/solid_red70.png");
	solidTextures[5].loadFromFile("Data/solid_red255.png");
	solidTextures[6].loadFromFile("Data/solid_purple70.png");
	solidTextures[7].loadFromFile("Data/solid_purple255.png");
	solidTextures[8].loadFromFile("Data/solid_blue70.png");
	solidTextures[9].loadFromFile("Data/solid_blue255.png");
	solidTextures[10].loadFromFile("Data/solid_brown70.png");
	solidTextures[11].loadFromFile("Data/solid_brown255.png");
}

Texture& selectSolidColorTexture(Texture solidTextures[12], const Color& color)
{
	if (color.r == 0 && color.g == 0 && color.b == 0)
		return (color.a == 150) ? solidTextures[1] : solidTextures[0];
	if (color.r == 0 && color.g == 255 && color.b == 0)
		return (color.a == 70) ? solidTextures[2] : solidTextures[3];
	if (color.r == 255 && color.g == 0 && color.b == 0)
		return (color.a == 70) ? solidTextures[4] : solidTextures[5];
	if (color.r == 170 && color.g == 0 && color.b == 255)
		return (color.a == 70) ? solidTextures[6] : solidTextures[7];
	if (color.r == 0 && color.g == 180 && color.b == 255)
		return (color.a == 70) ? solidTextures[8] : solidTextures[9];
	if (color.r == 139 && color.g == 69 && color.b == 19)
		return (color.a == 70) ? solidTextures[10] : solidTextures[11];
	return solidTextures[0];
}

void setSpriteTextureFull(Sprite& sprite, const Texture& texture)
{
	sprite.setTexture(texture);
	sprite.setTextureRect(IntRect(0, 0,
		static_cast<int>(texture.getSize().x),
		static_cast<int>(texture.getSize().y)));
}

void drawGameSprite(RenderWindow& window, Sprite& sprite,
	float x, float y, float scaleX, float scaleY,
	float gameScale, float gameOffsetX, float gameOffsetY)
{
	sprite.setPosition(gameOffsetX + x * gameScale,
		gameOffsetY + y * gameScale);
	sprite.setScale(scaleX * gameScale, scaleY * gameScale);
	window.draw(sprite);
}

void drawGameSpritePos(RenderWindow& window, Sprite& sprite,
	float x, float y, float gameScale, float gameOffsetX, float gameOffsetY)
{
	sprite.setPosition(gameOffsetX + x * gameScale,
		gameOffsetY + y * gameScale);
	window.draw(sprite);
}

void drawGameText(RenderWindow& window, Text& text,
	float x, float y, float gameScale, float gameOffsetX, float gameOffsetY)
{
	text.setPosition(gameOffsetX + x * gameScale,
		gameOffsetY + y * gameScale);
	window.draw(text);
}

bool isSolidTile(char tile)
{
	return (tile == '#' || tile == 'B' || tile == 'S' || tile == 'U' || tile == 'D' || tile == 'R' ||
		tile == 'G' || tile == 'A' || tile == 'X');
}

bool isDestructibleTile(char tile)
{
	return (tile == 'D' || tile == 'X');
}

bool isClimbableTile(char tile)
{
	return (tile == 'L' || tile == 'V');
}

void resetRegrowingVines(bool vineBroken[][18], float vineRegrowTimer[][18], int rows, int cols)
{
	for (int r = 0; r < rows; r += 1)
	{
		for (int c = 0; c < cols; c += 1)
		{
			vineBroken[r][c] = false;
			vineRegrowTimer[r][c] = 0.f;
		}
	}
}

void findVineSpan(char** lvl, int rows, int col, int startRow, int& outTopRow, int& outBotRow)
{
	outTopRow = startRow;
	outBotRow = startRow;
	while (outTopRow > 0 && lvl[outTopRow - 1][col] == 'V')
		outTopRow -= 1;
	while (outBotRow + 1 < rows && lvl[outBotRow + 1][col] == 'V')
		outBotRow += 1;
}

bool destroyDestructibleInRect(char** lvl, int rows, int cols, int cellSize,
	float left, float top, float width, float height,
	bool vineBroken[][18], float vineRegrowTimer[][18], float vineRegrowDelay = 1.0f)
{
	int startCol = static_cast<int>(floor(left / static_cast<float>(cellSize)));
	int endCol = static_cast<int>(floor((left + width - 1.f) / static_cast<float>(cellSize)));
	int startRow = static_cast<int>(floor(top / static_cast<float>(cellSize)));
	int endRow = static_cast<int>(floor((top + height - 1.f) / static_cast<float>(cellSize)));

	if (endCol < 0 || startCol >= cols || endRow < 0 || startRow >= rows)
		return false;

	if (startCol < 0) startCol = 0;
	if (startRow < 0) startRow = 0;
	if (endCol >= cols) endCol = cols - 1;
	if (endRow >= rows) endRow = rows - 1;

	bool brokeAny = false;
	for (int r = startRow; r <= endRow; r += 1)
	{
		for (int c = startCol; c <= endCol; c += 1)
		{
			if (isDestructibleTile(lvl[r][c]))
			{
				if (lvl[r][c] == 'X')
				{
					vineBroken[r][c] = true;
					vineRegrowTimer[r][c] = vineRegrowDelay;
				}
				lvl[r][c] = '.';
				brokeAny = true;
			}
		}
	}
	return brokeAny;
}

void updateRegrowingVines(char** lvl, int rows, int cols, int cellSize,
	float player_x, float player_y, int playerWidth, int playerHeight,
	bool vineBroken[][18], float vineRegrowTimer[][18], float dt)
{
	for (int r = 0; r < rows; r += 1)
	{
		for (int c = 0; c < cols; c += 1)
		{
			if (!vineBroken[r][c])
				continue;

			vineRegrowTimer[r][c] -= dt;
			if (vineRegrowTimer[r][c] <= 0.f)
			{
				float tileLeft = static_cast<float>(c * cellSize);
				float tileTop = static_cast<float>(r * cellSize);
				float tileSize = static_cast<float>(cellSize);
				bool overlapsPlayer =
					(player_x < tileLeft + tileSize) &&
					(player_x + static_cast<float>(playerWidth) > tileLeft) &&
					(player_y < tileTop + tileSize) &&
					(player_y + static_cast<float>(playerHeight) > tileTop);

				if (!overlapsPlayer)
				{
					lvl[r][c] = 'X';
					vineBroken[r][c] = false;
					vineRegrowTimer[r][c] = 0.f;
				}
			}
		}
	}
}

void updateWaterfallAnimation(Sprite& waterfallSprite, const Texture& waterfallTexture,
	float& scrollOffset, float scrollSpeed, float dt)
{
	int texW = static_cast<int>(waterfallTexture.getSize().x);
	int texH = static_cast<int>(waterfallTexture.getSize().y);
	if (texW <= 0 || texH <= 0)
		return;

	scrollOffset += scrollSpeed * dt;
	while (scrollOffset >= static_cast<float>(texH))
		scrollOffset -= static_cast<float>(texH);

	int texTop = (texH - static_cast<int>(scrollOffset)) % texH;
	waterfallSprite.setTextureRect(IntRect(0, texTop, texW, texH));
}
bool isLadderTop(char** lvl, int row, int col)
{
	return (lvl[row][col] == 'L' && (row == 0 || lvl[row - 1][col] != 'L'));
}

bool isOneWayTile(char tile)
{
	return (tile == 'C' || tile == 'K' || tile == 'M');
}

bool hasOneWayTopAt(char** lvl, int rows, int cols, int cellSize,
	float prevBottom, float nextBottom, int checkCol, float& outTopY)
{
	if (checkCol < 0 || checkCol >= cols)
		return false;

	for (int r = 0; r < rows; r += 1)
	{
		// Both 'C' (3x3) and 'K' (3x2) span 3 columns from their top-left anchor
		bool overOneWay = false;
		for (int offset = 0; offset < 3; offset += 1)
		{
			int c = checkCol - offset;
			if (c >= 0 && isOneWayTile(lvl[r][c]))
			{
				overOneWay = true;
				break;
			}
		}

		if (!overOneWay)
			continue;

		float topY = static_cast<float>(r * cellSize);
		if (prevBottom <= topY + 2.f && nextBottom >= topY)
		{
			outTopY = topY;
			return true;
		}
	}
	return false;
}

bool loadLadderTextures(Texture climbFrames[3], Texture attackFrames[4],
	Texture shootFrames[2], Texture throwFrames[4])
{
	const char* climbPaths[3] = { "Data/ladder_climb1.png", "Data/ladder_climb2.png", "Data/ladder_climb3.png" };
	const char* attackPaths[4] = { "Data/ladder_attack1.png", "Data/ladder_attack2.png", "Data/ladder_attack3.png", "Data/ladder_attack4.png" };
	const char* shootPaths[2] = { "Data/ladder_shoot1.png", "Data/ladder_shoot2.png" };
	const char* throwPaths[4] = { "Data/ladder_throw1.png", "Data/ladder_throw2.png", "Data/ladder_throw3.png", "Data/ladder_throw4.png" };

	for (int i = 0; i < 3; i += 1)
		if (!climbFrames[i].loadFromFile(climbPaths[i])) return false;

	for (int i = 0; i < 4; i += 1)
		if (!attackFrames[i].loadFromFile(attackPaths[i]) ||
			!throwFrames[i].loadFromFile(throwPaths[i])) return false;

	for (int i = 0; i < 2; i += 1)
		if (!shootFrames[i].loadFromFile(shootPaths[i])) return false;

	return true;
}

void updateLadderClimbFrame(int& frame, float& elapsed, bool climbing, bool busy, float dt)
{
	if (!climbing || busy)
		return;

	const float frameDuration = 0.12f;
	elapsed += dt;
	if (elapsed >= frameDuration)
	{
		elapsed -= frameDuration;
		frame = (frame + 1) % 3;
	}
}

void updateLadderShoot(bool& active, int& frame, float& elapsed, float dt, float frameDuration = 0.08f)
{
	if (!active)
		return;

	elapsed += dt;
	int nextFrame = static_cast<int>(elapsed / frameDuration);
	if (nextFrame >= 2)
	{
		active = false;
		frame = 0;
		elapsed = 0.f;
		return;
	}
	frame = nextFrame;
}



//hitbox function here
void updatePlayerHitbox(float x, float y, int framewidth, int frameheight, bool iscrouching,
	float& hitleft, float& hitTop, float& hitWidth, float& hitHeight) {

	const float side_inset = 12.0f;
	const int activeHeight = iscrouching ? 36 : frameheight;

	hitleft = x + side_inset;
	hitWidth = static_cast<float>(framewidth) - (2.0f * side_inset);
	hitTop = (y + static_cast<float>(frameheight)) - static_cast<float>(activeHeight);
	hitHeight = static_cast<float>(activeHeight);
}

bool hitboxoverlap(float aleft, float atop, float awidth, float aheight, float bleft, float btop, float bwidth, float bheight) {
	return (aleft < bleft + bwidth) && (aleft + awidth > bleft) && (atop < btop + bheight) && (atop + aheight > btop);
}

void drawDebugRect(RenderWindow& window, Texture solidTextures[12],
	float left, float top, float width, float height,
	Color fillColor, Color outlineColor, bool showDebug,
	float gameScale, float gameOffsetX, float gameOffsetY)
{
	if (!showDebug)
		return;

	Sprite rectSprite;
	setSpriteTextureFull(rectSprite, selectSolidColorTexture(solidTextures, outlineColor));
	drawGameSprite(window, rectSprite, left - 2.f, top - 2.f, width + 4.f, height + 4.f,
		gameScale, gameOffsetX, gameOffsetY);

	setSpriteTextureFull(rectSprite, selectSolidColorTexture(solidTextures, fillColor));
	drawGameSprite(window, rectSprite, left, top, width, height,
		gameScale, gameOffsetX, gameOffsetY);
}

void get_screen_spawn(int levelNum, int screenNum, int cell_size, int playerHeight, float& spawnX, float& spawnY);

void checkVoidFall(float& player_x, float& player_y, int screen_y,
	int currentLevel, int currentScreen, int cell_size, int playerHeight,
	int& playerLives, float& playerHP, bool& playerAlive,
	float& velocityY, bool& playerKnockbackActive, bool cheatGodMode)
{
	if (player_y >= static_cast<float>(screen_y))
	{
		if (cheatGodMode)
		{
			get_screen_spawn(currentLevel, currentScreen, cell_size, playerHeight, player_x, player_y);
			velocityY = 0.f;
			playerKnockbackActive = false;
			return;
		}
		playerLives = 0;
		playerHP = 0.f;
		playerAlive = false;
		velocityY = 0.f;
		playerKnockbackActive = false;
	}
}

bool loadPowerupTextures(Texture& ammoTex, Sprite& ammoSprite,
	Texture& meatTex, Sprite& meatSprite,
	Texture& clockTex, Sprite& clockSprite,
	Texture& doubleJumpTex, Sprite& doubleJumpSprite, int cellSize, float gameScale)
{
	if (!ammoTex.loadFromFile("Data/hud_weapon_icon.png") ||
		!meatTex.loadFromFile("Data/meat.png") ||
		!clockTex.loadFromFile("Data/clock.png") ||
		!doubleJumpTex.loadFromFile("Data/up_arrow.png"))
	{
		return false;
	}

	Sprite* sprites[4] = { &ammoSprite, &meatSprite, &clockSprite, &doubleJumpSprite };
	Texture* textures[4] = { &ammoTex, &meatTex, &clockTex, &doubleJumpTex };
	for (int i = 0; i < 4; i += 1)
	{
		(*sprites[i]).setTexture(*textures[i]);
		if ((*textures[i]).getSize().x > 0 && (*textures[i]).getSize().y > 0)
		{
			(*sprites[i]).setScale(
				(static_cast<float>(cellSize) / static_cast<float>((*textures[i]).getSize().x)) * gameScale,
				(static_cast<float>(cellSize) / static_cast<float>((*textures[i]).getSize().y)) * gameScale
			);
		}
	}
	return true;
}

bool findRandomPowerupSpawn(char** lvl, int rows, int cols, int cellSize, float& outX, float& outY)
{
	int candRow[256];
	int candCol[256];
	int count = 0;

	for (int r = 2; r < rows; r += 1)
	{
		for (int c = 0; c < cols; c += 1)
		{
			bool hasSurface = isSolidTile(lvl[r][c]);
			if (!hasSurface)
			{
				for (int offset = 0; offset < 3; offset += 1)
				{
					int anchorC = c - offset;
					if (anchorC >= 0 && isOneWayTile(lvl[r][anchorC]))
					{
						hasSurface = true;
						break;
					}
				}
			}

			if (hasSurface && !isSolidTile(lvl[r - 1][c]) && count < 256)
			{
				candRow[count] = r - 1;
				candCol[count] = c;
				count += 1;
			}
		}
	}

	if (count <= 0)
		return false;

	int pick = rand() % count;
	outX = static_cast<float>(candCol[pick] * cellSize);
	outY = static_cast<float>(candRow[pick] * cellSize);
	return true;
}

void clearActivePowerupPickups(bool& ammoActive, float& ammoTimer,
	bool& meatActive, float& meatTimer,
	bool& clockActive, float& clockTimer,
	bool& djActive, float& djTimer)
{
	ammoActive = false;
	ammoTimer = 0.f;
	meatActive = false;
	meatTimer = 0.f;
	clockActive = false;
	clockTimer = 0.f;
	djActive = false;
	djTimer = 0.f;
}

void trySpawnCrawlerAmmoDrop(int enemyKind, int crawlerKind, bool enemyAlive,
	float enemyX, float enemyY,
	bool& ammoDropActive, float& ammoDropX, float& ammoDropY,
	float& ammoDropLifeTimer, Sprite& ammoSprite, float dropDuration = 10.f)
{
	if (enemyKind != crawlerKind || enemyAlive)
		return;

	if ((rand() % 100) < 60)
	{
		ammoDropActive = true;
		ammoDropX = enemyX;
		ammoDropY = enemyY;
		ammoDropLifeTimer = dropDuration;
		ammoSprite.setPosition(ammoDropX, ammoDropY);
	}
}

void applyAmmoDropPickup(int& magnumAmmo, float& magnumDamageBoostTimer)
{
	if ((rand() % 2) == 0)
		magnumAmmo += 5;
	else
		magnumDamageBoostTimer = 8.0f;
}

void applyHealthRegenPickup(float& playerHP, float maxHP, float& carryOverHP,
	float& damageReductionTimer, int& playerLives, float enemyHitDamage)
{
	if (playerHP >= maxHP)
	{
		carryOverHP += 100.0f;
		if (carryOverHP > maxHP)
			carryOverHP = maxHP;
	}
	else
	{
		float totalHP = playerHP + 100.0f;
		if (totalHP > maxHP)
		{
			carryOverHP += (totalHP - maxHP);
			if (carryOverHP > maxHP)
				carryOverHP = maxHP;
			playerHP = maxHP;
		}
		else
		{
			playerHP = totalHP;
		}
	}
	damageReductionTimer = 4.0f;
	playerLives = static_cast<int>(ceil(playerHP / enemyHitDamage));
}

void applyTimeDilationPickup(float& timeDilationTimer)
{
	timeDilationTimer = 7.0f;
}

void applyDoubleJumpPickup(float& doubleJumpEnergy, float gain, float maxEnergy)
{
	doubleJumpEnergy += gain;
	if (doubleJumpEnergy > maxEnergy)
		doubleJumpEnergy = maxEnergy;
}

void applyPlayerDamage(float rawDamage, float& playerHP, float damageReductionTimer,
	int& playerLives, float enemyHitDamage, bool& playerAlive, bool cheatGodMode = false)
{
	if (cheatGodMode)
		return;
	float actualDamage = (damageReductionTimer > 0.f) ? (rawDamage * 0.25f) : rawDamage;
	playerHP -= actualDamage;
	if (playerHP <= 0.f)
	{
		playerHP = 0.f;
		playerLives = 0;
		playerAlive = false;
	}
	else
	{
		playerLives = static_cast<int>(ceil(playerHP / enemyHitDamage));
	}
}

int getActiveShotDamage(int baseDamage, float magnumDamageBoostTimer)
{
	return (magnumDamageBoostTimer > 0.f) ? (baseDamage * 2) : baseDamage;
}

float getTimeDilationScale(float timeDilationTimer)
{
	return (timeDilationTimer > 0.f) ? 0.5f : 1.0f;
}

void updatePowerups(char** lvl, int rows, int cols, int cellSize, float dt,
	float hitleft, float hitTop, float hitWidth, float hitHeight,
	bool& ammoActive, float& ammoX, float& ammoY, float& ammoLifeTimer, Sprite& ammoSprite,
	int& magnumAmmo, float& magnumDamageBoostTimer,
	bool& meatActive, float& meatX, float& meatY, float& meatSpawnTimer, float& meatLifeTimer, Sprite& meatSprite,
	float& playerHP, float maxHP, float& carryOverHP, float& damageReductionTimer, int& playerLives, float enemyHitDamage,
	bool& clockActive, float& clockX, float& clockY, float& clockSpawnTimer, float& clockLifeTimer, Sprite& clockSprite,
	float& timeDilationTimer,
	bool& djActive, float& djX, float& djY, float& djSpawnTimer, float& djLifeTimer, Sprite& djSprite,
	float& doubleJumpEnergy, float djPickupGain, float djMaxEnergy)
{
	const float itemSize = static_cast<float>(cellSize);

	// Tick active buff durations
	if (magnumDamageBoostTimer > 0.f)
	{
		magnumDamageBoostTimer -= dt;
		if (magnumDamageBoostTimer < 0.f) magnumDamageBoostTimer = 0.f;
	}
	if (damageReductionTimer > 0.f)
	{
		damageReductionTimer -= dt;
		if (damageReductionTimer < 0.f) damageReductionTimer = 0.f;
	}
	if (timeDilationTimer > 0.f)
	{
		timeDilationTimer -= dt;
		if (timeDilationTimer < 0.f) timeDilationTimer = 0.f;
	}

	// Health Regeneration (Meat): spawns every 25s, disappears after 6s if not collected
	meatSpawnTimer += dt;
	if (!meatActive && meatSpawnTimer >= 25.0f)
	{
		meatSpawnTimer = 0.f;
		if (findRandomPowerupSpawn(lvl, rows, cols, cellSize, meatX, meatY))
		{
			meatActive = true;
			meatLifeTimer = 6.0f;
			meatSprite.setPosition(meatX, meatY);
		}
	}
	if (meatActive)
	{
		meatLifeTimer -= dt;
		if (hitboxoverlap(hitleft, hitTop, hitWidth, hitHeight, meatX, meatY, itemSize, itemSize))
		{
			applyHealthRegenPickup(playerHP, maxHP, carryOverHP, damageReductionTimer, playerLives, enemyHitDamage);
			meatActive = false;
			meatLifeTimer = 0.f;
		}
		else if (meatLifeTimer <= 0.f)
		{
			meatActive = false;
			meatLifeTimer = 0.f;
		}
	}

	// Time Dilation (Clock): spawns periodically, lasts 7s when collected
	clockSpawnTimer += dt;
	if (!clockActive && clockSpawnTimer >= 20.0f)
	{
		clockSpawnTimer = 0.f;
		if (findRandomPowerupSpawn(lvl, rows, cols, cellSize, clockX, clockY))
		{
			clockActive = true;
			clockLifeTimer = 8.0f;
			clockSprite.setPosition(clockX, clockY);
		}
	}
	if (clockActive)
	{
		clockLifeTimer -= dt;
		if (hitboxoverlap(hitleft, hitTop, hitWidth, hitHeight, clockX, clockY, itemSize, itemSize))
		{
			applyTimeDilationPickup(timeDilationTimer);
			clockActive = false;
			clockLifeTimer = 0.f;
		}
		else if (clockLifeTimer <= 0.f)
		{
			clockActive = false;
			clockLifeTimer = 0.f;
		}
	}

	// Double Jump (Up Arrow): increases kinetic energy starting from 0
	djSpawnTimer += dt;
	if (!djActive && djSpawnTimer >= 18.0f)
	{
		djSpawnTimer = 0.f;
		if (findRandomPowerupSpawn(lvl, rows, cols, cellSize, djX, djY))
		{
			djActive = true;
			djLifeTimer = 8.0f;
			djSprite.setPosition(djX, djY);
		}
	}
	if (djActive)
	{
		djLifeTimer -= dt;
		if (hitboxoverlap(hitleft, hitTop, hitWidth, hitHeight, djX, djY, itemSize, itemSize))
		{
			applyDoubleJumpPickup(doubleJumpEnergy, djPickupGain, djMaxEnergy);
			djActive = false;
			djLifeTimer = 0.f;
		}
		else if (djLifeTimer <= 0.f)
		{
			djActive = false;
			djLifeTimer = 0.f;
		}
	}

	// Ammo Drop / Refill (from killed Spiked Crawler)
	if (ammoActive)
	{
		ammoLifeTimer -= dt;
		if (hitboxoverlap(hitleft, hitTop, hitWidth, hitHeight, ammoX, ammoY, itemSize, itemSize))
		{
			applyAmmoDropPickup(magnumAmmo, magnumDamageBoostTimer);
			ammoActive = false;
			ammoLifeTimer = 0.f;
		}
		else if (ammoLifeTimer <= 0.f)
		{
			ammoActive = false;
			ammoLifeTimer = 0.f;
		}
	}
}

void drawPowerups(RenderWindow& window,
	bool ammoActive, float ammoX, float ammoY, float ammoLifeTimer, Sprite& ammoSprite,
	bool meatActive, float meatX, float meatY, float meatLifeTimer, Sprite& meatSprite,
	bool clockActive, float clockX, float clockY, float clockLifeTimer, Sprite& clockSprite,
	bool djActive, float djX, float djY, float djLifeTimer, Sprite& djSprite,
	float gameScale, float gameOffsetX, float gameOffsetY)
{
	if (ammoActive && !(ammoLifeTimer < 1.5f && (static_cast<int>(ammoLifeTimer * 10.f) % 2 == 0)))
		drawGameSpritePos(window, ammoSprite, ammoX, ammoY, gameScale, gameOffsetX, gameOffsetY);
	if (meatActive && !(meatLifeTimer < 1.5f && (static_cast<int>(meatLifeTimer * 10.f) % 2 == 0)))
		drawGameSpritePos(window, meatSprite, meatX, meatY, gameScale, gameOffsetX, gameOffsetY);
	if (clockActive && !(clockLifeTimer < 1.5f && (static_cast<int>(clockLifeTimer * 10.f) % 2 == 0)))
		drawGameSpritePos(window, clockSprite, clockX, clockY, gameScale, gameOffsetX, gameOffsetY);
	if (djActive && !(djLifeTimer < 1.5f && (static_cast<int>(djLifeTimer * 10.f) % 2 == 0)))
		drawGameSpritePos(window, djSprite, djX, djY, gameScale, gameOffsetX, gameOffsetY);
}



bool loadSwordAttack(Texture standFrames[4], Texture crouchFrames[4], Texture jumpFrames[4])
{
	const char* standPaths[4] = { "Data/attack2.png", "Data/attack3.png", "Data/attack4.png", "Data/attack5.png" };
	const char* crouchPaths[4] = { "Data/crouch_attack2.png", "Data/crouch_attack3.png", "Data/crouch_attack4.png", "Data/crouch_attack5.png" };
	const char* jumpPaths[4] = { "Data/jump_attack2.png", "Data/jump_attack3.png", "Data/jump_attack4.png", "Data/jump_attack5.png" };
	for (int i = 0; i < 4; i += 1)
	{
		if (!standFrames[i].loadFromFile(standPaths[i]) ||
			!crouchFrames[i].loadFromFile(crouchPaths[i]) ||
			!jumpFrames[i].loadFromFile(jumpPaths[i]))
		{
			return false;
		}
	}
	return true;
}

void startSwordAttack(bool& active, bool& hitDone, int& frame, float& elapsed)
{
	active = true;
	hitDone = false;
	frame = 0;
	elapsed = 0.0f;
}

void updateSwordAttackInput(bool& active, bool& keyHeld, bool& hitDone, int& frame, float& elapsed,
	bool keyPressed, bool justAirborne)
{
	if (keyPressed && !active && (!keyHeld || justAirborne))
	{
		startSwordAttack(active, hitDone, frame, elapsed);
	}
	keyHeld = keyPressed;
}

void updateSwordAttack(bool& active, bool& hitDone, int& frame, float& elapsed,
	float dt, float frameDuration = 0.08f)
{
	if (!active)
	{
		return;
	}

	elapsed += dt;
	int nextFrame = static_cast<int>(elapsed / frameDuration);
	if (nextFrame >= 4)
	{
		active = false;
		hitDone = true;
		frame = 0;
		elapsed = 0.0f;
		return;
	}
	frame = nextFrame;
}

bool swordHitActive(bool active, bool hitDone, int frame)
{
	return active && !hitDone && frame >= 1 && frame <= 2;
}

void getSwordHitbox(float player_x, float player_y, int playerWidth, int playerHeight,
	bool isCrouching, int facingDir,
	float& swordLeft, float& swordTop, float& swordWidth, float& swordHeight)
{
	const int activeHeight = isCrouching ? 36 : playerHeight;

	swordWidth = static_cast<float>(playerWidth) / 3.f;
	swordHeight = static_cast<float>(activeHeight) * 2.f / 3.f;
	swordTop = player_y + static_cast<float>(playerHeight - activeHeight) +
		(static_cast<float>(activeHeight) - swordHeight) * 0.5f;

	if (facingDir < 0)
		swordLeft = player_x - swordWidth;
	else
		swordLeft = player_x + static_cast<float>(playerWidth);
}

void damageEnemy(int index, int damage, int enHP[], bool enAlive[], bool enActive[])
{
	enHP[index] -= damage;
	if (enHP[index] <= 0)
	{
		enAlive[index] = false;
		enActive[index] = false;
	}
}

void getShotSpawn(float player_x, float player_y, int playerWidth, int playerHeight,
	bool isCrouching, int facingDir, int shotWidth, int shotHeight,
	float& shotX, float& shotY)
{
	const int activeHeight = isCrouching ? 36 : playerHeight;
	const float activeTop = player_y + static_cast<float>(playerHeight - activeHeight);

	if (facingDir < 0)
		shotX = player_x - static_cast<float>(shotWidth);
	else
		shotX = player_x + static_cast<float>(playerWidth);

	shotY = activeTop + (static_cast<float>(activeHeight) - static_cast<float>(shotHeight)) * 0.5f;
}

void positionProjectileSprite(Sprite& projectileSprite, float x, float y,
	int dir, int projectileWidth, float projectileScale)
{
	projectileSprite.setScale(static_cast<float>(dir) * projectileScale, projectileScale);
	projectileSprite.setPosition(dir < 0 ? x + static_cast<float>(projectileWidth) : x, y);
}

void spawnBlueShot(bool& shotActive, float& shotX, float& shotY, float& shotTraveled,
	int& shotDir, int facingDir, float spawnX, float spawnY,
	float& storedMaxDistance, float maxDistance, int shotWidth,
	float shotScale, Sprite& shotSprite)
{
	shotActive = true;
	shotX = spawnX;
	shotY = spawnY;
	shotTraveled = 0.f;
	shotDir = facingDir;
	storedMaxDistance = maxDistance;
	positionProjectileSprite(shotSprite, shotX, shotY, shotDir, shotWidth, shotScale);
}

bool updateBlueShot(bool& shotActive, float& shotX, float shotY, float& shotTraveled,
	int shotDir, float shotSpeed, float maxDistance, float dt,
	int screenWidth, int shotWidth, float shotScale, Sprite& shotSprite)
{
	if (!shotActive)
		return false;

	float remaining = maxDistance - shotTraveled;
	if (remaining <= 0.f)
	{
		shotActive = false;
		return true;
	}

	float step = shotSpeed * dt;
	if (step > remaining)
		step = remaining;

	shotX += static_cast<float>(shotDir) * step;
	shotTraveled += step;
	positionProjectileSprite(shotSprite, shotX, shotY, shotDir, shotWidth, shotScale);

	return (shotTraveled >= maxDistance ||
		shotX + static_cast<float>(shotWidth) < 0.f ||
		shotX > static_cast<float>(screenWidth));
}

bool loadThrowTextures(Texture standFrames[4], Texture jumpFrames[4])
{
	const char* standPaths[4] = { "Data/throw1.png", "Data/throw2.png", "Data/throw3.png", "Data/throw4.png" };
	const char* jumpPaths[4] = { "Data/jump_throw1.png", "Data/jump_throw2.png", "Data/jump_throw3.png", "Data/jump_throw4.png" };
	for (int i = 0; i < 4; i += 1)
	{
		if (!standFrames[i].loadFromFile(standPaths[i]) ||
			!jumpFrames[i].loadFromFile(jumpPaths[i]))
		{
			return false;
		}
	}
	return true;
}

void spawnGrenade(bool& grenadeActive, float& grenadeX, float& grenadeY,
	float& grenadeVelX, float& grenadeVelY, int facingDir,
	float spawnX, float spawnY, float throwSpeed, int grenadeWidth,
	float grenadeScale, Sprite& grenadeSprite)
{
	const float diagonalSpeed = throwSpeed / sqrt(2.f);
	grenadeActive = true;
	grenadeX = spawnX;
	grenadeY = spawnY;
	grenadeVelX = static_cast<float>(facingDir) * diagonalSpeed;
	grenadeVelY = -diagonalSpeed;
	positionProjectileSprite(grenadeSprite, grenadeX, grenadeY,
		facingDir, grenadeWidth, grenadeScale);
}

bool grenadeHitsLevel(char** lvl, int rows, int cols, int cellSize,
	float left, float top, float width, float height, bool electricActive = false)
{
	int startCol = static_cast<int>(floor(left / static_cast<float>(cellSize)));
	int endCol = static_cast<int>(floor((left + width - 1.f) / static_cast<float>(cellSize)));
	int startRow = static_cast<int>(floor(top / static_cast<float>(cellSize)));
	int endRow = static_cast<int>(floor((top + height - 1.f) / static_cast<float>(cellSize)));

	if (endCol < 0 || startCol >= cols || endRow < 0 || startRow >= rows)
		return false;

	if (startCol < 0) startCol = 0;
	if (startRow < 0) startRow = 0;
	if (endCol >= cols) endCol = cols - 1;
	if (endRow >= rows) endRow = rows - 1;

	for (int r = startRow; r <= endRow; r += 1)
	{
		for (int c = startCol; c <= endCol; c += 1)
		{
			if (isSolidTile(lvl[r][c]) || (electricActive && lvl[r][c] == 'E'))
				return true;
		}
	}
	return false;
}

bool updateGrenade(bool& grenadeActive, float& grenadeX, float& grenadeY,
	float& grenadeVelX, float& grenadeVelY, float gravity, float dt,
	int grenadeWidth, int grenadeHeight, float grenadeScale,
	int screenWidth, int screenHeight, Sprite& grenadeSprite)
{
	if (!grenadeActive)
		return false;

	grenadeVelY += gravity * dt;
	grenadeX += grenadeVelX * dt;
	grenadeY += grenadeVelY * dt;
	positionProjectileSprite(grenadeSprite, grenadeX, grenadeY,
		grenadeVelX < 0.f ? -1 : 1, grenadeWidth, grenadeScale);

	return (grenadeX + static_cast<float>(grenadeWidth) < 0.f ||
		grenadeX > static_cast<float>(screenWidth) ||
		grenadeY + static_cast<float>(grenadeHeight) < 0.f ||
		grenadeY > static_cast<float>(screenHeight));
}

bool loadJumpTexture(Texture& jumpTexture)
{
	return jumpTexture.loadFromFile("Data/jump.png");
}

bool loadRunTextures(Texture runFrames[4])
{
	const char* paths[4] = { "Data/run1.png", "Data/run2.png", "Data/run3.png", "Data/run4.png" };
	for (int i = 0; i < 4; i += 1)
	{
		if (!runFrames[i].loadFromFile(paths[i]))
		{
			return false;
		}
	}
	return true;
}

bool loadCrouchTextures(Texture& crouchTexture, Texture walkFrames[4])
{
	if (!crouchTexture.loadFromFile("Data/crouch.png"))
	{
		return false;
	}

	const char* paths[4] = { "Data/crouch_walk1.png", "Data/crouch_walk2.png", "Data/crouch_walk3.png", "Data/crouch_walk4.png" };
	for (int i = 0; i < 4; i += 1)
	{
		if (!walkFrames[i].loadFromFile(paths[i]))
		{
			return false;
		}
	}
	return true;
}

void updateMovementFrame(int& frame, float& elapsed, bool moving, bool attacking, float dt)
{
	if (!moving || attacking)
	{
		frame = 0;
		elapsed = 0.0f;
		return;
	}

	const float frameDuration = 0.10f;
	const float cycleDuration = frameDuration * 4.0f;
	elapsed += dt;
	if (elapsed >= cycleDuration)
	{
		elapsed -= cycleDuration;
	}
	frame = static_cast<int>(elapsed / frameDuration);
}

void applyPlayerFacing(Sprite& playerSprite, float player_x, float player_y, int facing, int playerWidth)
{
	if (facing < 0)
	{
		playerSprite.setScale(-1.f, 1.f);
		playerSprite.setPosition(player_x + static_cast<float>(playerWidth), player_y);
	}
	else
	{
		playerSprite.setScale(1.f, 1.f);
		playerSprite.setPosition(player_x, player_y);
	}
}

void resetBreakableBlocks(int breakState[][18], float breakTimer[][18], int rows, int cols,
	bool fallActive[], int maxFalling)
{
	for (int r = 0; r < rows; r += 1)
	{
		for (int c = 0; c < cols; c += 1)
		{
			breakState[r][c] = 0;
			breakTimer[r][c] = 0.f;
		}
	}
	for (int i = 0; i < maxFalling; i += 1)
	{
		fallActive[i] = false;
	}
}

void updateBreakableBlocks(char** lvl, int rows, int cols, int cell_size, int screen_y,
	float player_x, float player_y, int playerWidth, int playerHeight, bool onGround,
	int breakState[][18], float breakTimer[][18],
	bool fallActive[], float fallX[], float fallY[], float fallTimer[], int maxFalling,
	float dt)
{
	const float breakDelay = 0.5f;     // Waits 0.5s before dropping
	const float fallStepDelay = 0.15f;

	//"Triggers" any 'B' tile directly under the player's feet
	if (onGround)
	{
		int footRow = static_cast<int>(player_y + static_cast<float>(playerHeight)) / cell_size;
		int colLeft = static_cast<int>(player_x) / cell_size;
		int colRight = static_cast<int>(player_x + static_cast<float>(playerWidth) - 1.f) / cell_size;

		if (colLeft < 0) colLeft = 0;
		if (colRight >= cols) colRight = cols - 1;

		if (footRow >= 0 && footRow < rows)
		{
			for (int c = colLeft; c <= colRight; c += 1)
			{
				if (lvl[footRow][c] == 'B' && breakState[footRow][c] == 0)
				{
					breakState[footRow][c] = 1;
					breakTimer[footRow][c] = 0.f;
				}
			}
		}
	}

	//This ithe Count down triggered in 'B' tiles
	for (int r = 0; r < rows; r += 1)
	{
		for (int c = 0; c < cols; c += 1)
		{
			if (breakState[r][c] == 1)
			{
				breakTimer[r][c] += dt;
				if (breakTimer[r][c] >= breakDelay)
				{
					// Removes solid tile from grid
					lvl[r][c] = '.';
					breakState[r][c] = 0;
					breakTimer[r][c] = 0.f;

					//Spawns falling block visual 
					for (int i = 0; i < maxFalling; i += 1)
					{
						if (!fallActive[i])
						{
							fallActive[i] = true;
							fallX[i] = static_cast<float>(c * cell_size);
							fallY[i] = static_cast<float>((r + 1) * cell_size);
							fallTimer[i] = 0.f;
							break;
						}
					}
				}
			}
		}
	}

	//so from what i saw from the video in the rubrics the blocks didnt disapepar they slowley "crawled" off screen so I tried to mimic that
	for (int i = 0; i < maxFalling; i += 1)
	{
		if (!fallActive[i])
			continue;

		fallTimer[i] += dt;
		if (fallTimer[i] >= fallStepDelay)
		{
			fallTimer[i] -= fallStepDelay;
			fallY[i] += static_cast<float>(cell_size); // Jump down 64px

			if (fallY[i] >= static_cast<float>(screen_y))
			{
				fallActive[i] = false;
			}
		}
	}
}

void drawFallingBlocks(RenderWindow& window, Sprite& breakableSprite,
	bool fallActive[], float fallX[], float fallY[], int maxFalling,
	float gameScale, float gameOffsetX, float gameOffsetY)
{
	for (int i = 0; i < maxFalling; i += 1)
	{
		if (fallActive[i])
		{
			drawGameSpritePos(window, breakableSprite, fallX[i], fallY[i],
				gameScale, gameOffsetX, gameOffsetY);
		}
	}
}

bool isPhase2Level(int levelNum)
{
	return levelNum == 4 || levelNum == 5;
}

int getTotalScreens(int levelNum)
{
	if (levelNum == 1)
		return 6;
	if (levelNum == 2)
		return 5;
	if (levelNum == 3)
		return 6; // Part 1: Stages 1-3, Part 2: Stages 4-6 (expand once Part 3 is added)
	if (levelNum == 4)
		return 2; // Phase 2 Level 0 (Training)
	if (levelNum == 5)
		return 4; // Phase 2 Level X (Bio-Tech Lab: Start, Waterfall, Stepped Currents, Electric/Conveyor)
	return 1;
}

void get_screen_spawn(int levelNum, int screenNum, int cell_size, int playerHeight, float& spawnX, float& spawnY)
{
	if (levelNum == 4)
	{
		spawnX = 64.f;
		spawnY = 13.f * cell_size - static_cast<float>(playerHeight);
		return;
	}

	if (levelNum == 5)
	{
		if (screenNum == 2)
		{
			spawnX = 64.f;
			spawnY = 10.f * cell_size - static_cast<float>(playerHeight);
		}
		else if (screenNum == 3)
		{
			spawnX = 64.f;
			spawnY = 12.f * cell_size - static_cast<float>(playerHeight);
		}
		else if (screenNum == 4)
		{
			spawnX = 64.f;
			spawnY = 13.f * cell_size - static_cast<float>(playerHeight);
		}
		else
		{
			spawnX = 2.f * cell_size;
			spawnY = 13.f * cell_size - static_cast<float>(playerHeight);
		}
		return;
	}

	if (levelNum == 3)
	{
		spawnX = (screenNum == 1) ? 64.f : 0.f;
		if (screenNum == 1)
			spawnY = static_cast<float>(6 * cell_size - playerHeight);
		else if (screenNum == 4 || screenNum == 6)
			spawnY = static_cast<float>(11 * cell_size - playerHeight);
		else if (screenNum == 5)
			spawnY = static_cast<float>(12 * cell_size - playerHeight);
		else
			spawnY = static_cast<float>(10 * cell_size - playerHeight);
		return;
	}

	if (levelNum == 2)
	{
		spawnX = (screenNum == 1) ? 64.f : 0.f;
		if (screenNum == 3)
			spawnY = static_cast<float>(7 * cell_size - playerHeight);
		else if (screenNum == 4)
			spawnY = static_cast<float>(10 * cell_size - playerHeight);
		else
			spawnY = static_cast<float>(12 * cell_size - playerHeight);
		return;
	}

	spawnX = (screenNum == 4 || screenNum == 5) ? 0.f : 64.f;
	if (screenNum == 1 || screenNum == 3)
		spawnY = static_cast<float>(11 * cell_size - playerHeight);
	else if (screenNum == 2)
		spawnY = static_cast<float>(12 * cell_size - playerHeight);
	else if (screenNum == 4 || screenNum == 5 || screenNum == 6)
		spawnY = static_cast<float>(13 * cell_size - playerHeight);
	else
		spawnY = static_cast<float>(11 * cell_size - playerHeight);
}

void get_screen_right_spawn(int levelNum, int screenNum, int cell_size, int playerHeight, float& spawnX, float& spawnY)
{
	if (levelNum == 4)
	{
		spawnX = 16.f * cell_size;
		spawnY = 13.f * cell_size - static_cast<float>(playerHeight);
		return;
	}

	if (levelNum == 5)
	{
		spawnX = 16.f * cell_size;
		if (screenNum == 2)
			spawnY = 10.f * cell_size - static_cast<float>(playerHeight);
		else if (screenNum == 3)
			spawnY = 6.f * cell_size - static_cast<float>(playerHeight);
		else
			spawnY = 13.f * cell_size - static_cast<float>(playerHeight);
		return;
	}

	if (levelNum == 3)
	{
		spawnX = static_cast<float>(17 * cell_size);
		if (screenNum == 1)
			spawnY = static_cast<float>(10 * cell_size - playerHeight);
		else if (screenNum == 2)
			spawnY = static_cast<float>(9 * cell_size - playerHeight);
		else if (screenNum == 3)
			spawnY = static_cast<float>(7 * cell_size - playerHeight);
		else if (screenNum == 5)
			spawnY = static_cast<float>(12 * cell_size - playerHeight);
		else
			spawnY = static_cast<float>(11 * cell_size - playerHeight);
		return;
	}

	if (levelNum == 2)
	{
		spawnX = static_cast<float>(17 * cell_size);
		if (screenNum == 4)
			spawnY = static_cast<float>(7 * cell_size - playerHeight);
		else if (screenNum == 5)
			spawnY = static_cast<float>(8 * cell_size - playerHeight);
		else
			spawnY = static_cast<float>(12 * cell_size - playerHeight);
		return;
	}
	if (screenNum == 1)
	{
		spawnX = static_cast<float>(17 * cell_size);
		spawnY = static_cast<float>(12 * cell_size - playerHeight);
	}
	else if (screenNum == 2)
	{
		spawnX = static_cast<float>(17 * cell_size);
		spawnY = static_cast<float>(11 * cell_size - playerHeight);
	}
	else if (screenNum == 3)
	{
		spawnX = static_cast<float>(14 * cell_size);
		spawnY = static_cast<float>(11 * cell_size - playerHeight);
	}
	else if (screenNum == 4)
	{
		spawnX = static_cast<float>(15 * cell_size);
		spawnY = static_cast<float>(12 * cell_size - playerHeight);
	}
	else if (screenNum == 5)
	{
		spawnX = static_cast<float>(17 * cell_size);
		spawnY = static_cast<float>(13 * cell_size - playerHeight);
	}
	else
	{
		spawnX = static_cast<float>(17 * cell_size);
		spawnY = static_cast<float>(11 * cell_size - playerHeight);
	}
}
void load_screen(char** lvl, int rows, int cols, int levelNum, int screenNum)
{
	for (int i = 0; i < rows; i += 1)
	{
		for (int j = 0; j < cols; j += 1)
		{
			lvl[i][j] = '.';
		}
	}

	if (levelNum == 4)
	{
		// Phase 2 Level 0 tutorial: flat floor, practice platforms, exit gate.
		for (int j = 0; j < cols; j += 1)
			lvl[13][j] = '#';

		if (screenNum == 1)
		{
			for (int j = 2; j <= 6; j += 1)
				lvl[9][j] = 'S';
			for (int j = 11; j <= 15; j += 1)
				lvl[9][j] = 'S';
		}
		else
		{
			for (int j = 4; j <= 8; j += 1)
				lvl[9][j] = 'S';
			lvl[9][6] = 'L';
			for (int j = 11; j <= 15; j += 1)
				lvl[7][j] = 'S';
			lvl[10][6] = 'L';
			lvl[11][6] = 'L';
			lvl[12][6] = 'L';
		}

		for (int r = 0; r < rows - 1; r += 1)
			lvl[r][17] = '#';
		return;
	}

	if (levelNum == 5)
	{
		if (screenNum == 1)
		{
			// Screen 1: Bio-Tech Lab Starting Room + overhead/sideways pipes
			for (int j = 0; j < cols; j += 1)
				lvl[13][j] = '#';
			for (int j = 2; j <= 6; j += 1)
				lvl[6][j] = 'S';
			for (int j = 11; j <= 15; j += 1)
				lvl[6][j] = 'S';
			for (int r = 7; r <= 12; r += 1)
				lvl[r][4] = 'L';
			// Pipes matching Bio-Tech Lab ceiling/sideways layout
			for (int r = 0; r <= 3; r += 1)
				lvl[r][10] = 'p';
			lvl[4][10] = 'r';
			for (int j = 11; j <= 14; j += 1)
				lvl[4][j] = 'q';
			lvl[4][15] = 'r';
			for (int r = 0; r <= 3; r += 1)
				lvl[r][15] = 'p';
		}
		else if (screenNum == 2)
		{
			// Screen 2: Waterfall & Directional Current Basin + feeder pipes
			for (int r = 10; r < rows; r += 1)
			{
				for (int j = 0; j <= 3; j += 1)
					lvl[r][j] = '#';
				for (int j = 14; j < cols; j += 1)
					lvl[r][j] = '#';
			}
			for (int j = 4; j <= 13; j += 1)
				lvl[13][j] = '#';
			for (int j = 12; j <= 16; j += 1)
				lvl[6][j] = 'S';
			for (int r = 7; r <= 9; r += 1)
				lvl[r][13] = 'L';
			// Sideways pipe + turn into vertical waterfall at col 4
			for (int j = 0; j <= 2; j += 1)
				lvl[2][j] = 'q';
			lvl[2][3] = 'r';
			lvl[0][4] = 'p';
			lvl[1][4] = 'p';
			lvl[2][4] = 'p';
			for (int r = 3; r <= 12; r += 1)
				lvl[r][4] = 'v';
			for (int r = 6; r <= 9; r += 1)
				lvl[r][14] = 'v';
			for (int j = 5; j <= 12; j += 1)
				lvl[12][j] = '>';
			lvl[12][13] = 'd'; // water turns downward toward right
			lvl[9][14] = 'a';  // water turns downward toward left
			for (int j = 15; j < cols; j += 1)
				lvl[9][j] = '<';
		}
		else if (screenNum == 3)
		{
			// Screen 3: Multi-Tiered Stepped Waterfalls & Currents
			for (int r = 12; r < rows; r += 1)
				for (int j = 0; j <= 4; j += 1) lvl[r][j] = '#';
			for (int r = 10; r < rows; r += 1)
				for (int j = 5; j <= 8; j += 1) lvl[r][j] = '#';
			for (int r = 8; r < rows; r += 1)
				for (int j = 9; j <= 12; j += 1) lvl[r][j] = '#';
			for (int r = 6; r < rows; r += 1)
				for (int j = 13; j < cols; j += 1) lvl[r][j] = '#';

			for (int j = 0; j <= 3; j += 1) lvl[11][j] = '<';
			lvl[9][5] = 'a';
			for (int j = 6; j <= 8; j += 1) lvl[9][j] = '<';
			lvl[7][9] = 'a';
			for (int j = 10; j <= 12; j += 1) lvl[7][j] = '<';
			lvl[5][13] = 'a';
			for (int j = 14; j < cols; j += 1) lvl[5][j] = '<';

			lvl[0][12] = 'p';
			lvl[1][12] = 'p';
			for (int r = 8; r <= 11; r += 1) lvl[r][4] = 'v';
			for (int r = 6; r <= 9; r += 1) lvl[r][8] = 'v';
			for (int r = 2; r <= 5; r += 1) lvl[r][12] = 'v';

			lvl[10][5] = 'L'; lvl[11][5] = 'L';
			lvl[8][9] = 'L'; lvl[9][9] = 'L';
			lvl[6][13] = 'L'; lvl[7][13] = 'L';

			for (int j = 2; j <= 9; j += 1) lvl[3][j] = 'S';
			for (int r = 4; r <= 7; r += 1) lvl[r][9] = 'L';
		}
		else
		{
			// Screen 4: Currents, Conveyor Belts, Pipes & Patterned Electric Hazards
			for (int j = 0; j < cols; j += 1)
				lvl[13][j] = '#';
			for (int j = 0; j <= 2; j += 1)
				lvl[6][j] = 'S';
			for (int j = 11; j < cols; j += 1)
				lvl[6][j] = 'S';
			for (int r = 7; r <= 12; r += 1)
			{
				lvl[r][1] = 'L';
				lvl[r][15] = 'L';
			}
			for (int j = 4; j <= 9; j += 1)
				lvl[6][j] = 'E';
			for (int r = 10; r <= 12; r += 1)
				lvl[r][10] = 'E';
			for (int j = 2; j <= 5; j += 1)
				lvl[12][j] = '>';
			lvl[12][6] = 'd';
			for (int j = 7; j <= 9; j += 1)
				lvl[12][j] = '=';
			for (int j = 12; j <= 13; j += 1)
				lvl[12][j] = '-';
			lvl[0][14] = 'p';
			lvl[1][14] = 'p';
			lvl[2][14] = 'r';
			lvl[2][15] = 'q';
			lvl[2][16] = 'q';
			for (int r = 3; r <= 12; r += 1)
				lvl[r][14] = 'v';
		}
		return;
	}

	if (levelNum == 3)
	{
		if (screenNum == 1)
		{
			// Stage 1: Descending stepped rock cliff, tall 3-tile animated waterfall, right exit ledge
			for (int j = 0; j <= 6; j += 1)
			{
				lvl[6][j] = 'U';
				for (int i = 7; i < rows; i += 1)
					lvl[i][j] = 'R';
			}
			for (int j = 7; j <= 8; j += 1)
			{
				lvl[8][j] = 'U';
				for (int i = 9; i < rows; i += 1)
					lvl[i][j] = 'R';
			}
			for (int j = 9; j <= 11; j += 1)
			{
				lvl[9][j] = 'U';
				for (int i = 10; i < rows; i += 1)
					lvl[i][j] = 'R';
			}
			for (int i = 0; i < rows; i += 1)
			{
				for (int j = 12; j <= 14; j += 1)
					lvl[i][j] = 'W';
			}
			for (int j = 15; j < cols; j += 1)
			{
				lvl[10][j] = 'U';
				for (int i = 11; i < rows; i += 1)
					lvl[i][j] = 'R';
			}
		}
		else if (screenNum == 2)
		{
			// Stage 2: Entry step -> flat cavern floor -> destructible rock wall under overhanging filler ceiling
			for (int j = 0; j <= 2; j += 1)
			{
				lvl[10][j] = 'U';
				for (int i = 11; i < rows; i += 1)
					lvl[i][j] = 'R';
			}
			for (int j = 3; j < cols; j += 1)
			{
				lvl[9][j] = 'U';
				for (int i = 10; i < rows; i += 1)
					lvl[i][j] = 'R';
			}

			// Overhanging display-only filler_rock ceiling ('F', strictly out of jump reach)
			for (int i = 0; i <= 1; i += 1)
				lvl[i][10] = 'F';
			for (int j = 11; j <= 13; j += 1)
			{
				for (int i = 0; i <= 3; i += 1)
					lvl[i][j] = 'F';
			}
			for (int i = 0; i <= 2; i += 1)
				lvl[i][14] = 'F';
			for (int j = 15; j <= 16; j += 1)
			{
				for (int i = 0; i <= 1; i += 1)
					lvl[i][j] = 'F';
			}

			// Destructible rock wall ('D' = broken solely by player sword, shotgun, or grenades)
			for (int i = 2; i <= 8; i += 1)
				lvl[i][10] = 'D';
			for (int j = 11; j <= 13; j += 1)
			{
				for (int i = 4; i <= 8; i += 1)
					lvl[i][j] = 'D';
			}
		}
		else if (screenNum == 3)
		{
			// Stage 3: Giant waterfall crossing across 3 -> 2 -> 2 -> 2 platforms into right exit ledge
			for (int i = 0; i < rows; i += 1)
			{
				for (int j = 3; j <= 14; j += 1)
					lvl[i][j] = 'W';
			}

			// Starting ledge (3 tiles)
			for (int j = 0; j <= 2; j += 1)
			{
				lvl[10][j] = 'U';
				for (int i = 11; i < rows; i += 1)
					lvl[i][j] = 'R';
			}

			// Three ascending 2-tile platforms across the waterfall (green markers)
			lvl[9][5] = 'U';
			lvl[9][6] = 'U';

			lvl[8][9] = 'U';
			lvl[8][10] = 'U';

			lvl[7][13] = 'U';
			lvl[7][14] = 'U';

			// Right exit ledge leading to Stage 4 (red vertical wall omitted)
			for (int j = 15; j < cols; j += 1)
			{
				lvl[7][j] = 'U';
				lvl[8][j] = 'R';
			}
		}
		else if (screenNum == 4)
		{
			// Stage 4 (Level 3 Part 2): Jungle riverbank with underwater blocks, stump, swinging vine, and regrowing breakable vines
			// Left dry bank ('G' ground + aesthetic 'g' grass on top)
			for (int j = 0; j <= 3; j += 1)
			{
				lvl[10][j] = 'g';
				lvl[11][j] = 'G';
			}

			// Underwater blocks ('A') along the waterline (rows 12..13) on left bank and under the stump
			for (int j = 0; j <= 7; j += 1)
			{
				lvl[12][j] = 'A';
				lvl[13][j] = 'A';
			}

			// Tree stump ('M' = 3x3 one-way platform, cols 5..7, rows 9..11, roots resting on row 12 waterline)
			lvl[9][5] = 'M';

			// Hanging climbable + swingable vine ('V') over the water chasm (cols 8..12)
			for (int i = 4; i <= 8; i += 1)
				lvl[i][10] = 'V';

			// Right jungle bank ('G' ground + underwater 'A' foundation + aesthetic 'g' grass)
			for (int j = 13; j < cols; j += 1)
			{
				lvl[11][j] = 'G';
				lvl[12][j] = 'A';
				lvl[13][j] = 'A';
			}
			lvl[10][13] = 'g';
			lvl[10][14] = 'g';
			lvl[10][16] = 'g';
			lvl[10][17] = 'g';

			// Breakable vines ('X' = broken by player attacks, regrows after 1s)
			for (int i = 8; i <= 10; i += 1)
				lvl[i][15] = 'X';
		}
		else if (screenNum == 5)
		{
			// Stage 5 (Level 3 Part 2 - Stage 2): Dense hanging breakable vines canopy & vertical regrowing vine wall
			// Flat jungle ground across entire bottom (rows 12..13)
			for (int j = 0; j < cols; j += 1)
			{
				lvl[12][j] = 'G';
				lvl[13][j] = 'G';
			}

			// Aesthetic grass on left and right stretches
			for (int j = 0; j <= 4; j += 1)
				lvl[11][j] = 'g';
			for (int j = 13; j < cols; j += 1)
				lvl[11][j] = 'g';

			// Overhanging breakable vines canopy across upper jungle
			for (int i = 0; i <= 1; i += 1)
				lvl[i][0] = 'X';
			for (int i = 0; i <= 2; i += 1)
				lvl[i][1] = 'X';
			for (int i = 0; i <= 3; i += 1)
				lvl[i][2] = 'X';
			for (int i = 0; i <= 4; i += 1)
				lvl[i][3] = 'X';
			for (int j = 4; j <= 9; j += 1)
			{
				for (int i = 0; i <= 7; i += 1)
					lvl[i][j] = 'X';
			}

			// Thick vertical regrowing breakable vines wall blocking passage (cols 10..12, rows 0..11)
			for (int j = 10; j <= 12; j += 1)
			{
				for (int i = 0; i <= 11; i += 1)
					lvl[i][j] = 'X';
			}

			// Tapering canopy on the right side
			for (int i = 0; i <= 5; i += 1)
				lvl[i][13] = 'X';
			for (int i = 0; i <= 4; i += 1)
				lvl[i][14] = 'X';
			for (int j = 15; j <= 16; j += 1)
			{
				for (int i = 0; i <= 3; i += 1)
					lvl[i][j] = 'X';
			}
			for (int i = 0; i <= 1; i += 1)
				lvl[i][17] = 'X';
		}
		else if (screenNum == 6)
		{
			// Stage 6 (Level 3 Part 2 - Stage 3): Grassy bank -> vine swing over water -> raised island -> stump exit
			// Left grassy ledge (cols 0..4)
			for (int j = 0; j <= 4; j += 1)
			{
				lvl[10][j] = 'g';
				lvl[11][j] = 'G';
				lvl[12][j] = 'A';
				lvl[13][j] = 'A';
			}

			// Hanging climbable + swingable vine in the water gap (cols 5..8)
			for (int i = 4; i <= 9; i += 1)
				lvl[i][6] = 'V';

			// Raised central grassy island (cols 9..13)
			for (int j = 9; j <= 13; j += 1)
			{
				lvl[9][j] = 'g';
				lvl[10][j] = 'G';
				lvl[11][j] = 'G';
				lvl[12][j] = 'A';
				lvl[13][j] = 'A';
			}

			// Lower right bank with grass tuft and 3x3 one-way tree stump (cols 14..17)
			for (int j = 14; j < cols; j += 1)
			{
				lvl[11][j] = 'G';
				lvl[12][j] = 'A';
				lvl[13][j] = 'A';
			}
			lvl[10][14] = 'g';
			lvl[8][15] = 'M';
		}
		return;
	}

	if (levelNum == 2)
	{
		if (screenNum == 1)
		{
			for (int j = 0; j < cols; j += 1)
				lvl[12][j] = 'S';
		}
		else if (screenNum == 2)
		{
			for (int j = 0; j <= 7; j += 1)
				lvl[12][j] = 'S';
			for (int j = 11; j < cols; j += 1)
				lvl[12][j] = 'S';
			lvl[10][1] = 'K';
			lvl[9][13] = 'C';
		}
		else if (screenNum == 3)
		{
			for (int j = 0; j <= 7; j += 1)
				lvl[7][j] = 'S';
			for (int j = 4; j <= 9; j += 1)
				lvl[9][j] = 'S';
			for (int j = 11; j < cols; j += 1)
				lvl[12][j] = 'S';
			lvl[9][13] = 'C';
		}
		else if (screenNum == 4)
		{
			lvl[5][0] = 'S';
			lvl[5][1] = 'S';
			for (int j = 0; j <= 4; j += 1)
				lvl[10][j] = 'S';
			for (int j = 4; j <= 14; j += 1)
				lvl[12][j] = 'S';
			lvl[9][8] = 'C';
			for (int j = 13; j < cols; j += 1)
				lvl[7][j] = 'S';
		}
		else if (screenNum == 5)
		{
			for (int j = 0; j <= 13; j += 1)
				lvl[12][j] = 'S';
			lvl[10][7] = 'K';
			lvl[10][10] = 'K';
			for (int j = 15; j < cols; j += 1)
				lvl[8][j] = 'S';
		}
		return;
	}

	if (screenNum == 1)
	{
		for (int j = 0; j <= 4; j += 1)
			lvl[11][j] = '#';


		for (int j = 7; j <= 11; j += 1)
			lvl[13][j] = '#';

		lvl[12][12] = 'B';
		lvl[12][13] = 'B';
		for (int j = 14; j <= 17; j += 1)
			lvl[12][j] = '#';
	}
	else if (screenNum == 2)
	{
		for (int j = 0; j <= 5; j += 1)
			lvl[12][j] = '#';

		for (int j = 7; j <= 14; j += 1)
			lvl[11][j] = '#';
		lvl[11][15] = 'B';
		lvl[11][16] = '#';
		lvl[11][17] = '#';
	}
	else if (screenNum == 3)
	{

		for (int j = 0; j <= 4; j += 1)
			lvl[11][j] = '#';

		for (int j = 7; j <= 10; j += 1)
			lvl[12][j] = '#';

		for (int j = 11; j <= 14; j += 1)
			lvl[11][j] = '#';
	}
	else if (screenNum == 4)
	{
		lvl[13][0] = '#';
		for (int j = 1; j <= 3; j += 1)
			lvl[13][j] = 'B';

		for (int j = 4; j <= 9; j += 1)
			lvl[11][j] = 'B';

		for (int j = 12; j <= 15; j += 1)
			lvl[12][j] = 'B';
	}
	else if (screenNum == 5)
	{

		lvl[13][0] = '#';
		for (int j = 1; j <= 3; j += 1)
			lvl[13][j] = 'B';

		for (int j = 6; j <= 8; j += 1)
			lvl[11][j] = 'B';

		for (int j = 9; j <= 10; j += 1)
			lvl[12][j] = 'B';

		for (int j = 13; j <= 17; j += 1)
			lvl[13][j] = 'B';
	}
	else if (screenNum == 6)
	{
		for (int j = 0; j <= 2; j += 1)
			lvl[13][j] = '#';

		lvl[12][4] = 'B';
		for (int j = 5; j <= 7; j += 1)
			lvl[11][j] = 'B';

		for (int j = 10; j <= 12; j += 1)
			lvl[13][j] = '#';

		lvl[11][14] = 'L';
		lvl[12][14] = 'L';
		lvl[13][14] = 'L';

		for (int j = 15; j <= 17; j += 1)
			lvl[11][j] = '#';
	}
}

void computePlayerVerticalRows(float player_y, int playerHeight, bool isCrouching,
	int cellSize, int rows, int& topRow, int& botRow)
{
	int activeH = isCrouching ? 36 : playerHeight;
	topRow = static_cast<int>(floor(((player_y + static_cast<float>(playerHeight)) - static_cast<float>(activeH)) / static_cast<float>(cellSize)));
	botRow = static_cast<int>(floor((player_y + static_cast<float>(playerHeight) - 1.f) / static_cast<float>(cellSize)));
	if (topRow < 0) topRow = 0;
	if (topRow >= rows) topRow = rows - 1;
	if (botRow < 0) botRow = 0;
	if (botRow >= rows) botRow = rows - 1;
}

void player_gravity(char** lvl, float& offset_y, float& velocityY, bool& onGround,
	const float& gravity, float& terminal_Velocity, float& player_x,
	float& player_y, const int cell_size, int& Pheight, int& Pwidth,
	bool dropThrough = false)
{
	const int maxRow = 13;
	const int maxCol = 17;

	offset_y = player_y + velocityY;

	int colLeft = static_cast<int>(floor(player_x / static_cast<float>(cell_size)));
	int colMid = static_cast<int>(floor((player_x + static_cast<float>(Pwidth) * 0.5f) / static_cast<float>(cell_size)));
	int colRight = static_cast<int>(floor((player_x + static_cast<float>(Pwidth) - 1.0f) / static_cast<float>(cell_size)));

	if (colLeft < 0) colLeft = 0;
	if (colLeft > maxCol) colLeft = maxCol;
	if (colMid < 0) colMid = 0;
	if (colMid > maxCol) colMid = maxCol;
	if (colRight < 0) colRight = 0;
	if (colRight > maxCol) colRight = maxCol;

	// Ceiling collision when rising upward
	if (velocityY < 0.f)
	{
		int headRow = static_cast<int>(floor(offset_y / static_cast<float>(cell_size)));
		if (headRow >= 0 && headRow <= maxRow &&
			(isSolidTile(lvl[headRow][colLeft]) || isSolidTile(lvl[headRow][colMid]) || isSolidTile(lvl[headRow][colRight])))
		{
			player_y = static_cast<float>((headRow + 1) * cell_size);
			velocityY = 0.f;
			onGround = false;
			velocityY += gravity;
			if (velocityY >= terminal_Velocity)
				velocityY = terminal_Velocity;
			return;
		}
	}

	float prevBottom = player_y + static_cast<float>(Pheight);
	float nextBottom = offset_y + static_cast<float>(Pheight);
	int row = static_cast<int>(floor(nextBottom / static_cast<float>(cell_size)));

	bool landedOnSolid = false;
	bool landedOnLadderTop = false;
	if (velocityY >= 0.f && row >= 0 && row <= maxRow)
	{
		float tileTop = static_cast<float>(row * cell_size);
		if (prevBottom <= tileTop + 4.f)
		{
			char bottom_left_down = lvl[row][colLeft];
			char bottom_mid_down = lvl[row][colMid];
			char bottom_right_down = lvl[row][colRight];

			landedOnSolid = (isSolidTile(bottom_left_down) || isSolidTile(bottom_mid_down) || isSolidTile(bottom_right_down));
			landedOnLadderTop = (prevBottom <= tileTop) &&
				(isLadderTop(lvl, row, colLeft) || isLadderTop(lvl, row, colMid) || isLadderTop(lvl, row, colRight));
		}
	}

	float oneWayTopY = 0.f;
	bool landedOnOneWayTop = false;
	if (velocityY >= 0.f)
	{
		int colsToCheck[3] = { colLeft, colMid, colRight };
		for (int cIdx = 0; cIdx < 3; cIdx += 1)
		{
			float candidateTop = 0.f;
			if (hasOneWayTopAt(lvl, maxRow + 1, maxCol + 1, cell_size,
				prevBottom, nextBottom, colsToCheck[cIdx], candidateTop))
			{
				if (!landedOnOneWayTop || candidateTop < oneWayTopY)
				{
					oneWayTopY = candidateTop;
					landedOnOneWayTop = true;
				}
			}
		}
	}

	if (velocityY >= 0.f && (landedOnSolid || landedOnLadderTop || (landedOnOneWayTop && !dropThrough)))
	{
		if (landedOnOneWayTop && !dropThrough &&
			(!(landedOnSolid || landedOnLadderTop) || oneWayTopY <= static_cast<float>(row * cell_size)))
			player_y = oneWayTopY - static_cast<float>(Pheight);
		else
			player_y = static_cast<float>(row * cell_size - Pheight);
		onGround = true;
	}
	else
	{
		if (landedOnOneWayTop && dropThrough)
			player_y = offset_y + 4.f;
		else
			player_y = offset_y;
		onGround = false;
	}

	if (!onGround)
	{
		velocityY += gravity;
		if (velocityY >= terminal_Velocity)
			velocityY = terminal_Velocity;
	}
	else
	{
		velocityY = 0;
	}
}

bool loadTex(Texture& tex, const char* path)
{
	if (!tex.loadFromFile(path))
	{
		cout << "Could not load " << path << endl;
		return false;
	}
	return true;
}

void updatePlayerKnockback(
	char** lvl, int rows, int cols, int cellSize,
	float& player_x, float player_y,
	int playerWidth, int playerHeight,
	bool& knockbackActive, float& knockbackTimer,
	int& knockbackDirection,
	float knockbackSpeed, float dt)
{
	if (!knockbackActive)
		return;

	float remainingDistance = knockbackSpeed * dt;
	float screenWidth = cols * cellSize;

	while (remainingDistance > 0)
	{
		float step = remainingDistance;

		if (step > 1.f)
			step = 1.f;

		float nextX = player_x + knockbackDirection * step;

		if (nextX<0 || nextX + playerWidth>screenWidth)
			break;

		int firstRow = (int)floor(player_y / cellSize);
		int lastRow = (int)floor((player_y + playerHeight - 1) / cellSize);

		int checkCol;

		if (knockbackDirection == -1)
			checkCol = (int)floor(nextX / cellSize);
		else
			checkCol = (int)floor((nextX + playerWidth - 1) / cellSize);

		bool wallDetected = false;

		for (int i = firstRow;i <= lastRow;i++)
		{
			if (i < 0 || i >= rows || checkCol < 0 || checkCol >= cols)
			{
				wallDetected = true;
				break;
			}

			if (isSolidTile(lvl[i][checkCol]))
			{
				wallDetected = true;
				break;
			}
		}

		if (wallDetected)
			break;

		player_x = nextX;
		remainingDistance -= step;
	}

	knockbackTimer -= dt;

	if (knockbackTimer <= 0)
	{
		knockbackActive = false;
		knockbackTimer = 0;
		knockbackDirection = 0;
	}
}

bool isSpawnTooCloseToPlayer(float spawnX, float spawnY, float playerX, float playerY, float minDist)
{
	float dx = spawnX - playerX;
	float dy = spawnY - playerY;
	return (dx * dx + dy * dy) < (minDist * minDist);
}

bool findSafeEnemySpawn(float origX, float origY, float playerX, float playerY,
	float minX, float maxX, float minDist, float& outX, float& outY)
{
	if (!isSpawnTooCloseToPlayer(origX, origY, playerX, playerY, minDist))
	{
		outX = origX;
		outY = origY;
		return true;
	}

	if (maxX < minX)
		return false;

	int range = static_cast<int>(maxX - minX);
	for (int attempt = 0; attempt < 24; attempt += 1)
	{
		float candX = minX + static_cast<float>(range > 0 ? (rand() % (range + 1)) : 0);
		if (!isSpawnTooCloseToPlayer(candX, origY, playerX, playerY, minDist))
		{
			outX = candX;
			outY = origY;
			return true;
		}
	}

	float distLeft = fabs(minX - playerX);
	float distRight = fabs(maxX - playerX);
	float bestX = (distLeft > distRight) ? minX : maxX;
	if (!isSpawnTooCloseToPlayer(bestX, origY, playerX, playerY, minDist))
	{
		outX = bestX;
		outY = origY;
		return true;
	}

	return false;
}

void spawn_enemy(bool& hasSpawned, bool& enemyActive,
	Clock& spawnClock, float spawnDelay,
	float startX, float startY,
	float& enemy_x, float& enemy_y,
	Sprite& enemySprite)
{
	if (!hasSpawned &&
		spawnClock.getElapsedTime().asSeconds() >= spawnDelay)
	{
		enemyActive = true;
		hasSpawned = true;

		enemy_x = startX;
		enemy_y = startY;

		enemySprite.setPosition(enemy_x, enemy_y);
	}
}

void updateHitAnimation(
	bool knockbackActive,
	float dt,
	Texture hitTextures[],
	int frameCount,
	int& hitFrame,
	float& hitFrameTimer,
	float frameDuration,
	Sprite& playerSprite,
	Texture& normalTexture)
{
	if (!knockbackActive)
	{
		hitFrame = 0;
		hitFrameTimer = 0.f;

		playerSprite.setTexture(normalTexture);
		return;
	}

	hitFrameTimer += dt;

	if (hitFrameTimer >= frameDuration)
	{
		hitFrameTimer -= frameDuration;

		if (hitFrame < frameCount - 1)
			hitFrame++;
	}

	playerSprite.setTexture(hitTextures[hitFrame]);
}

void Crawler_func(bool& enemyActive, float& crawler_x, float& crawler_y,
	float& crawlerVelY, float crawlerSpeed, int& crawlerDir,
	float platformY, float leftPlat, float rightPlat,
	char** lvl, int rows, int cols, int cellSize,
	float dt, int crawlerWidth, int crawlerHeight,
	Texture& crawlerRightTexture, Texture& crawlerLeftTexture,
	Sprite& CrawlerSprite)
{
	int footRow = static_cast<int>(floor((crawler_y + static_cast<float>(crawlerHeight) + 1.f) / static_cast<float>(cellSize)));
	int colL = static_cast<int>(floor(crawler_x / static_cast<float>(cellSize)));
	int colR = static_cast<int>(floor((crawler_x + static_cast<float>(crawlerWidth) - 1.f) / static_cast<float>(cellSize)));
	if (colL < 0) colL = 0;
	if (colL >= cols) colL = cols - 1;
	if (colR < 0) colR = 0;
	if (colR >= cols) colR = cols - 1;

	bool hasGround = (footRow >= 0 && footRow < rows &&
		(isSolidTile(lvl[footRow][colL]) || isSolidTile(lvl[footRow][colR])));

	if (hasGround)
	{
		crawlerVelY = 0.f;
		crawler_y = static_cast<float>(footRow * cellSize - crawlerHeight);

		float nextX = crawler_x + crawlerSpeed * crawlerDir * dt;
		if (nextX <= leftPlat)
		{
			nextX = leftPlat;
			crawlerDir = 1;
		}
		else if (nextX + crawlerWidth >= rightPlat)
		{
			nextX = rightPlat - crawlerWidth;
			crawlerDir = -1;
		}
		else
		{
			float leadX = (crawlerDir < 0) ? nextX : (nextX + static_cast<float>(crawlerWidth) - 1.f);
			int aheadCol = static_cast<int>(floor(leadX / static_cast<float>(cellSize)));
			if (aheadCol >= 0 && aheadCol < cols && !isSolidTile(lvl[footRow][aheadCol]))
			{
				crawlerDir = -crawlerDir;
				nextX = crawler_x;
			}
		}
		crawler_x = nextX;
	}
	else
	{
		crawlerVelY += 1200.f * dt;
		crawler_y += crawlerVelY * dt;
		if (crawler_y > static_cast<float>(rows * cellSize))
		{
			enemyActive = false;
			return;
		}
	}

	if (crawlerDir == 1)
		CrawlerSprite.setTexture(crawlerRightTexture);
	else
		CrawlerSprite.setTexture(crawlerLeftTexture);

	CrawlerSprite.setPosition(crawler_x, crawler_y);
}


void JumpenemyFunc(bool& enemyActive,
	float& enemy_x, float& enemy_y,
	float& velocityX, float& velocityY,
	bool& onGround, int& direction,
	int enemyWidth, int enemyHeight,
	float player_x, int playerWidth,
	char** lvl, int rows, int cols, int cellSize,
	float gravity, float jumpSpeed,
	float horizontalSpeed, float dt,
	Sprite& enemySprite, bool playerAlive)
{
	if (!enemyActive)
		return;

	if (onGround)
	{
		// No edge sense: just face the player and hop toward them.
		if (playerAlive)
		{
			float enemyCenter = enemy_x + enemyWidth / 2.f;
			float playerCenter = player_x + playerWidth / 2.f;

			if (playerCenter < enemyCenter)
				direction = -1;
			else
				direction = 1;
		}

		velocityX = direction * horizontalSpeed;
		velocityY = jumpSpeed;
		onGround = false;
	}

	float oldBottom = enemy_y + enemyHeight;

	enemy_x += velocityX * dt;
	enemy_y += velocityY * dt;

	velocityY += gravity * dt;

	float newBottom = enemy_y + enemyHeight;

	int footRow = (int)(newBottom / cellSize);

	if (velocityY >= 0 && footRow >= 0 && footRow < rows)
	{
		float platformTop = footRow * cellSize;

		if (oldBottom <= platformTop && newBottom >= platformTop)
		{
			// Land only if the jumper's CENTER is over a solid tile
			int centerCol = (int)((enemy_x + enemyWidth / 2.f) / cellSize);

			if (centerCol >= 0 && centerCol < cols && isSolidTile(lvl[footRow][centerCol]))
			{
				enemy_y = platformTop - enemyHeight;

				velocityY = 0;
				velocityX = 0;

				onGround = true;
			}
		}
	}

	float screenWidth = cols * cellSize;
	float screenHeight = rows * cellSize;

	if (enemy_y > screenHeight ||
		enemy_x + enemyWidth < 0 ||
		enemy_x >= screenWidth)
	{
		enemyActive = false;
		return;
	}

	if (direction == -1)
	{
		enemySprite.setScale(1.f, 1.f);
		enemySprite.setPosition(enemy_x, enemy_y);
	}
	else
	{
		enemySprite.setScale(-1.f, 1.f);
		enemySprite.setPosition(enemy_x + enemyWidth, enemy_y);
	}
}

void FlyingEnemyFunc(bool& enemyActive,
	float& enemy_x, float& enemy_y,
	float& velocityX, float& velocityY,
	int& direction,
	float startY, float riseHeight,
	int enemyWidth, int cols, int cellSize,
	float dt,
	Texture frames[], int frameCount,
	int& frame, float& frameTimer, float frameDuration,
	Sprite& enemySprite)
{
	if (!enemyActive)
		return;

	enemy_x += velocityX * dt;
	enemy_y += velocityY * dt;

	float topY = startY - riseHeight;

	if (enemy_y <= topY)
	{
		enemy_y = topY;
		velocityY = fabs(velocityY);
	}
	else if (enemy_y >= startY)
	{
		enemy_y = startY;
		velocityY = -fabs(velocityY);
	}

	float screenWidth = static_cast<float>(cols * cellSize);

	if (direction == -1 && enemy_x <= 0.f)
	{
		enemy_x = 0.f;
		direction = 1;
		velocityX = fabs(velocityX);
	}
	else if (direction == 1 && enemy_x + enemyWidth >= screenWidth)
	{
		enemy_x = screenWidth - static_cast<float>(enemyWidth);
		direction = -1;
		velocityX = -fabs(velocityX);
	}

	frameTimer += dt;
	if (frameTimer >= frameDuration)
	{
		frameTimer -= frameDuration;
		frame = (frame + 1) % frameCount;
	}
	enemySprite.setTexture(frames[frame]);

	if (direction == -1)
	{
		enemySprite.setScale(1.f, 1.f);
		enemySprite.setPosition(enemy_x, enemy_y);
	}
	else
	{
		enemySprite.setScale(-1.f, 1.f);
		enemySprite.setPosition(enemy_x + enemyWidth, enemy_y);
	}
}

bool ShooterEnemyFunc(float enemy_x, float enemy_y, int& direction,
	float& cooldown, float& poseTimer,
	float player_x, int playerWidth,
	float shootInterval, float poseDuration, float dt,
	Texture& idleTex, Texture& shootTex, Sprite& sprite,
	int enemyWidth)
{
	bool fired = false;

	// always face whichever side the player is on
	float enemyCX = enemy_x + enemyWidth / 2.f;
	float playerCX = player_x + playerWidth / 2.f;
	if (playerCX < enemyCX)
		direction = -1;
	else if (playerCX > enemyCX)
		direction = 1;

	// shoot on a timer, no matter how far the player is
	cooldown += dt;
	if (cooldown >= shootInterval)
	{
		cooldown = 0.f;
		poseTimer = poseDuration;
		fired = true;
	}

	if (poseTimer > 0.f)
	{
		poseTimer -= dt;
		setSpriteTextureFull(sprite, shootTex);
	}
	else
	{
		setSpriteTextureFull(sprite, idleTex);
	}

	
	if (direction == 1)
	{
		sprite.setScale(-1.f, 1.f);
		sprite.setPosition(enemy_x + enemyWidth, enemy_y);
	}
	else
	{
		sprite.setScale(1.f, 1.f);
		sprite.setPosition(enemy_x, enemy_y);
	}

	return fired;
}

// Leopard enemy behavior
void LeopardFunc(bool& enemyActive,
	float& enemy_x, float& enemy_y,
	float& velocityY, bool& onGround, int& direction,
	int enemyWidth, int enemyHeight,
	char** lvl, int rows, int cols, int cellSize,
	float gravity, float jumpSpeed, float runSpeed, float dt,
	Texture runFrames[], int& frame, float& frameTimer, float frameDuration,
	Texture& jumpTex, bool pngFacesRight, Sprite& sprite)
{
	if (!enemyActive)
		return;

	const float screenWidth = static_cast<float>(cols * cellSize);
	const float screenHeight = static_cast<float>(rows * cellSize);

	if (onGround)
	{
		// Check whether there is still ground under the leopard
		int footRow = static_cast<int>((enemy_y + enemyHeight + 1.f) / cellSize);
		int colL = static_cast<int>(enemy_x) / cellSize;
		int colR = static_cast<int>(enemy_x + enemyWidth - 1.f) / cellSize;

		if (colL < 0) colL = 0;
		if (colR >= cols) colR = cols - 1;

		bool supported = footRow >= 0 && footRow < rows &&
			(isSolidTile(lvl[footRow][colL]) || isSolidTile(lvl[footRow][colR]));

		if (!supported)
		{
			onGround = false;
			velocityY = 0.f;
		}
		else
		{
			// Move in the direction assigned to the leopard
			enemy_x += direction * runSpeed * dt;
			if (enemy_x <= 0.f)
			{
				enemy_x = 0.f;
				direction = 1;
			}
			if (enemy_x + enemyWidth >= screenWidth)
			{
				enemy_x = screenWidth - enemyWidth;
				direction = -1;
			}
			// turn around when a '#' block is in the way
			{
				float wallX = (direction < 0) ? enemy_x - 1.f : enemy_x + enemyWidth;
				int wallCol = static_cast<int>(wallX) / cellSize;
				int rowTop = static_cast<int>((enemy_y + 4.f) / cellSize);
				int rowBot = static_cast<int>((enemy_y + enemyHeight - 4.f) / cellSize);

				if (wallCol >= 0 && wallCol < cols &&
					((rowTop >= 0 && rowTop < rows && isSolidTile(lvl[rowTop][wallCol])) ||
						(rowBot >= 0 && rowBot < rows && isSolidTile(lvl[rowBot][wallCol]))))
				{
					direction = -direction;
				}
			}

			// Check for the edge of the platform
			float leadX = (direction < 0)
				? enemy_x
				: enemy_x + enemyWidth - 1.f;

			int aheadCol = static_cast<int>((leadX + direction * 4.f) / cellSize);

			if (aheadCol >= 0 && aheadCol < cols &&
				!isSolidTile(lvl[footRow][aheadCol]))
			{
				velocityY = jumpSpeed;
				onGround = false;
			}
		}
	}
	else
	{
		float oldBottom = enemy_y + enemyHeight;

		enemy_x += direction * runSpeed * dt;
		enemy_y += velocityY * dt;
		velocityY += gravity * dt;

		if (enemy_x <= 0.f)
		{
			enemy_x = 0.f;
			direction = 1;
		}
		if (enemy_x + enemyWidth >= screenWidth)
		{
			enemy_x = screenWidth - enemyWidth;
			direction = -1;
		}

		float newBottom = enemy_y + enemyHeight;

		// Check landing while falling
		if (velocityY >= 0.f)
		{
			int footRow = static_cast<int>(newBottom / cellSize);

			if (footRow >= 0 && footRow < rows)
			{
				float platformTop = static_cast<float>(footRow * cellSize);

				if (oldBottom <= platformTop && newBottom >= platformTop)
				{
					int firstCol = static_cast<int>(enemy_x) / cellSize;
					int lastCol = static_cast<int>(enemy_x + enemyWidth - 1.f) / cellSize;

					if (firstCol < 0) firstCol = 0;
					if (lastCol >= cols) lastCol = cols - 1;

					for (int c = firstCol; c <= lastCol; c += 1)
					{
						if (isSolidTile(lvl[footRow][c]))
						{
							enemy_y = platformTop - enemyHeight;
							velocityY = 0.f;
							onGround = true;
							break;
						}
					}
				}
			}
		}
	}

	// Deactivate if the leopard falls below the screen
	if (enemy_y > screenHeight)
	{
		enemyActive = false;
		return;
	}

	// Animation: 2 running frames on ground, jump frame in air
	if (onGround)
	{
		frameTimer += dt;

		if (frameTimer >= frameDuration)
		{
			frameTimer -= frameDuration;
			frame = (frame + 1) % 2;
		}

		setSpriteTextureFull(sprite, runFrames[frame]);
	}
	else
	{
		setSpriteTextureFull(sprite, jumpTex);
	}

	// Flip according to the direction and the PNG's original facing
	bool flip = pngFacesRight ? (direction == -1) : (direction == 1);

	if (!flip)
	{
		sprite.setScale(1.f, 1.f);
		sprite.setPosition(enemy_x, enemy_y);
	}
	else
	{
		sprite.setScale(-1.f, 1.f);
		sprite.setPosition(enemy_x + enemyWidth, enemy_y);
	}
}

// Tribal warrior enemy behavior
void TribalWarriorFunc(bool& enemyActive,
	float& enemy_x, float& enemy_y,
	float& velocityY, bool& onGround, int& direction, bool& chasing,
	int enemyWidth, int enemyHeight,
	float player_x, float player_y, int playerWidth, int playerHeight, bool playerAlive,
	char** lvl, int rows, int cols, int cellSize,
	float gravity, float patrolSpeed, float chaseSpeed, float detectRange, float dt,
	Texture patrolFrames[], Texture chaseFrames[], int& frame, float& frameTimer,
	float patrolFrameDuration, float chaseFrameDuration,
	bool pngFacesRight, Sprite& sprite)
{
	if (!enemyActive)
		return;

	const float screenWidth = static_cast<float>(cols * cellSize);
	const float screenHeight = static_cast<float>(rows * cellSize);

	// ---- Detection: the rush direction is chosen ONCE here, then locked ----
	if (!chasing && playerAlive)
	{
		float enemyCX = enemy_x + enemyWidth / 2.f;
		float playerCX = player_x + playerWidth / 2.f;
		float dx = fabs(playerCX - enemyCX);
		float dy = fabs((player_y + playerHeight) - (enemy_y + enemyHeight));

		// in range horizontally AND roughly on the same level
		if (dx <= detectRange && dy < enemyHeight)
		{
			chasing = true;
			direction = (playerCX < enemyCX) ? -1 : 1;
		}
	}

	// ---- Ground check ----
	int footRow = static_cast<int>((enemy_y + enemyHeight + 1.f) / cellSize);
	int colL = static_cast<int>(enemy_x) / cellSize;
	int colR = static_cast<int>(enemy_x + enemyWidth - 1.f) / cellSize;
	if (colL < 0) colL = 0;
	if (colL >= cols) colL = cols - 1;
	if (colR < 0) colR = 0;
	if (colR >= cols) colR = cols - 1;

	bool supported = footRow >= 0 && footRow < rows &&
		(isSolidTile(lvl[footRow][colL]) || isSolidTile(lvl[footRow][colR]));

	if (onGround && !supported)
	{
		onGround = false;
		velocityY = 0.f;
	}

	// ---- Horizontal movement (patrol only on ground, rush also continues in air) ----
	if (onGround || chasing)
	{
		float speed = chasing ? chaseSpeed : patrolSpeed;
		float newX = enemy_x + direction * speed * dt;
		float leadX = (direction < 0) ? newX : newX + enemyWidth - 1.f;

		bool screenEdge = (leadX < 0.f || leadX >= screenWidth);
		bool wall = false;
		bool ledge = false;

		if (!screenEdge)
		{
			int aheadCol = static_cast<int>(leadX) / cellSize;
			int rowTop = static_cast<int>((enemy_y + 4.f) / cellSize);
			int rowBot = static_cast<int>((enemy_y + enemyHeight - 4.f) / cellSize);

			if (rowTop >= 0 && rowTop < rows && isSolidTile(lvl[rowTop][aheadCol]))
				wall = true;
			if (rowBot >= 0 && rowBot < rows && isSolidTile(lvl[rowBot][aheadCol]))
				wall = true;
			if (footRow >= 0 && footRow < rows && !isSolidTile(lvl[footRow][aheadCol]))
				ledge = true;
		}

		if (!chasing)
		{
			// patrol: turn around at walls, screen edges and platform ends
			if (screenEdge || wall || ledge)
				direction = -direction;
			else
				enemy_x = newX;
		}
		else
		{
			// rush: keeps going straight, off ledges and off the screen
			if (!wall)
				enemy_x = newX;
			else if (onGround)
				direction = -direction;   // bounce off a wall and keep rushing
		}
	}

	// ---- Falling ----
	if (!onGround)
	{
		float oldBottom = enemy_y + enemyHeight;
		enemy_y += velocityY * dt;
		velocityY += gravity * dt;
		float newBottom = enemy_y + enemyHeight;

		if (velocityY >= 0.f)
		{
			int landRow = static_cast<int>(newBottom / cellSize);
			if (landRow >= 0 && landRow < rows)
			{
				float platformTop = static_cast<float>(landRow * cellSize);
				if (oldBottom <= platformTop && newBottom >= platformTop)
				{
					int firstCol = static_cast<int>(enemy_x) / cellSize;
					int lastCol = static_cast<int>(enemy_x + enemyWidth - 1.f) / cellSize;
					if (firstCol < 0) firstCol = 0;
					if (lastCol >= cols) lastCol = cols - 1;

					for (int c = firstCol; c <= lastCol; c += 1)
					{
						if (isSolidTile(lvl[landRow][c]))
						{
							enemy_y = platformTop - enemyHeight;
							velocityY = 0.f;
							onGround = true;
							break;
						}
					}
				}
			}
		}
	}

	// ---- Gone once fully off the screen ----
	if (enemy_y > screenHeight ||
		enemy_x + enemyWidth < 0.f ||
		enemy_x > screenWidth)
	{
		enemyActive = false;
		return;
	}

	// ---- Animation: warrior1/2 while patrolling, warrior3/4 while rushing ----
	Texture* frames = chasing ? chaseFrames : patrolFrames;
	float frameDur = chasing ? chaseFrameDuration : patrolFrameDuration;

	frameTimer += dt;
	if (frameTimer >= frameDur)
	{
		frameTimer -= frameDur;
		frame = (frame + 1) % 2;
	}
	setSpriteTextureFull(sprite, frames[frame]);

	// ---- Flip to face the direction of travel ----
	bool flip = pngFacesRight ? (direction == -1) : (direction == 1);
	if (!flip)
	{
		sprite.setScale(1.f, 1.f);
		sprite.setPosition(enemy_x, enemy_y);
	}
	else
	{
		sprite.setScale(-1.f, 1.f);
		sprite.setPosition(enemy_x + enemyWidth, enemy_y);
	}
}

// Fish enemy behavior (state: 0=submerged, 1=rising, 2=hovering, 3=sinking)
bool FishFunc(bool& enemyActive,
	float& enemy_y, float& velocityY, int& state, float& timer,
	float waterY, float jumpHeight, float restTime,
	float gravity, float fallSpeed, float hoverTime, float dt,
	Texture& riseTex, Texture& peakTex, Texture& fallTex,
	float enemy_x, Sprite& sprite)
{
	bool fired = false;

	if (!enemyActive)
		return false;

	if (state == 0)                       // hidden in the water
	{
		enemy_y = waterY;
		timer += dt;
		if (timer >= restTime)
		{
			// launch speed that makes the fish stop exactly at jumpHeight
			velocityY = -sqrt(2.f * gravity * jumpHeight);
			state = 1;
			timer = 0.f;
		}
	}
	else if (state == 1)                  // rising (slows down as it climbs)
	{
		enemy_y += velocityY * dt;
		velocityY += gravity * dt;

		if (velocityY >= 0.f || enemy_y <= waterY - jumpHeight)
		{
			enemy_y = waterY - jumpHeight;
			velocityY = 0.f;
			state = 2;
			timer = 0.f;
		}
	}
	else if (state == 2)                  // hanging at the top
	{
		timer += dt;
		if (timer >= hoverTime)
		{
			state = 3;
			timer = 0.f;
			fired = true;                 // shoot as it starts to go down
		}
	}

	else                                  // sinking: exact mirror of the rise
	{
		velocityY += gravity * dt;        // same gravity as the rise
		enemy_y += velocityY * dt;

		if (enemy_y >= waterY)
		{
			enemy_y = waterY;
			velocityY = 0.f;
			enemyActive = false;          // fish is done: it dies here and never comes back
			return false;
		}
	}

	if (state == 1)
		setSpriteTextureFull(sprite, riseTex);   // fish1
	else if (state == 2)
		setSpriteTextureFull(sprite, peakTex);   // fish2
	else
		setSpriteTextureFull(sprite, fallTex);   // fish3 (also used while hidden)

	sprite.setScale(1.f, 1.f);
	sprite.setPosition(enemy_x, enemy_y);
	return fired;
}

// Snow projectile helpers
void spawnSnowBalls(bool snowActive[], float snowX[], float snowY[],
	float snowVelX[], float snowVelY[], int maxSnow,
	float centerX, float startY, int snowWidth,
	float sideSpeed, float fallSpeed)
{
	// 3 fireballs: left, straight down, right
	const float vx[3] = { -sideSpeed, 0.f, sideSpeed };
	int spawned = 0;

	for (int i = 0; i < maxSnow && spawned < 3; i += 1)
	{
		if (snowActive[i])
			continue;

		snowActive[i] = true;
		snowX[i] = centerX - static_cast<float>(snowWidth) / 2.f;
		snowY[i] = startY;
		snowVelX[i] = vx[spawned];
		snowVelY[i] = fallSpeed;
		spawned += 1;
	}
}

void updateSnowBalls(bool snowActive[], float snowX[], float snowY[],
	float snowVelX[], float snowVelY[], int maxSnow, float dt,
	int snowWidth, int snowHeight, int screenWidth, int screenHeight,
	char** lvl, int rows, int cols, int cellSize)
{
	for (int i = 0; i < maxSnow; i += 1)
	{
		if (!snowActive[i])
			continue;

		snowX[i] += snowVelX[i] * dt;
		snowY[i] += snowVelY[i] * dt;

		if (snowY[i] > static_cast<float>(screenHeight) ||
			snowX[i] + static_cast<float>(snowWidth) < 0.f ||
			snowX[i] > static_cast<float>(screenWidth) ||
			grenadeHitsLevel(lvl, rows, cols, cellSize,
				snowX[i], snowY[i], static_cast<float>(snowWidth), static_cast<float>(snowHeight)))
		{
			snowActive[i] = false;
		}
	}
}

void drawSnowBalls(RenderWindow& window, Sprite& snowSprite,
	bool snowActive[], float snowX[], float snowY[], int maxSnow,
	float gameScale, float gameOffsetX, float gameOffsetY)
{
	for (int i = 0; i < maxSnow; i += 1)
	{
		if (!snowActive[i])
			continue;
		drawGameSpritePos(window, snowSprite, snowX[i], snowY[i],
			gameScale, gameOffsetX, gameOffsetY);
	}
}

void clearSnowBalls(bool snowActive[], int maxSnow)
{
	for (int i = 0; i < maxSnow; i += 1)
		snowActive[i] = false;
}

void spawnEnemyBolt(bool boltActive[], float boltX[], float boltY[], int boltDir[], float boltTraveled[],
	int maxBolts, float enemy_x, float enemy_y, int enemyWidth,
	int dir, int boltWidth, int boltHeight,
	float muzzleInsetX, float muzzleY)
{
	for (int i = 0; i < maxBolts; i += 1)
	{
		if (!boltActive[i])
		{
			boltActive[i] = true;
			boltDir[i] = dir;
			boltTraveled[i] = 0.f;

			// start slightly INSIDE the sprite so it looks like it leaves the barrel
			if (dir > 0)
				boltX[i] = enemy_x + static_cast<float>(enemyWidth) - muzzleInsetX;
			else
				boltX[i] = enemy_x + muzzleInsetX - static_cast<float>(boltWidth);

			boltY[i] = enemy_y + muzzleY - static_cast<float>(boltHeight) / 2.f;
			return;
		}
	}
}

void updateEnemyBolts(bool boltActive[], float boltX[], float boltY[], int boltDir[], float boltTraveled[],
	int maxBolts, float speed, float maxDistance, float dt,
	int boltWidth, int boltHeight, int screenWidth,
	char** lvl, int rows, int cols, int cellSize)
{
	for (int i = 0; i < maxBolts; i += 1)
	{
		if (!boltActive[i])
			continue;

		float step = speed * dt;
		boltX[i] += static_cast<float>(boltDir[i]) * step;
		boltTraveled[i] += step;

		if (boltTraveled[i] >= maxDistance ||
			boltX[i] + static_cast<float>(boltWidth) < 0.f ||
			boltX[i] > static_cast<float>(screenWidth) ||
			grenadeHitsLevel(lvl, rows, cols, cellSize,
				boltX[i], boltY[i], static_cast<float>(boltWidth), static_cast<float>(boltHeight)))
		{
			boltActive[i] = false;
		}
	}
}


void drawEnemyBolts(RenderWindow& window, Sprite& boltSprite,
	bool boltActive[], float boltX[], float boltY[], int boltDir[],
	int maxBolts, int boltWidth,
	float gameScale, float gameOffsetX, float gameOffsetY)
{
	for (int i = 0; i < maxBolts; i += 1)
	{
		if (!boltActive[i])
			continue;
		// assumes bolt PNG faces RIGHT; flip horizontally for left
		float drawX = (boltDir[i] < 0) ? (boltX[i] + static_cast<float>(boltWidth)) : boltX[i];
		drawGameSprite(window, boltSprite, drawX, boltY[i],
			static_cast<float>(boltDir[i]), 1.f,
			gameScale, gameOffsetX, gameOffsetY);
	}
}

void clearEnemyBolts(bool boltActive[], int maxBolts)
{
	for (int i = 0; i < maxBolts; i += 1)
		boltActive[i] = false;
}
void resetEnemies(int enemyCount,
	int enKind[], bool enAlive[], bool enSpawned[], bool enActive[],
	int enHP[], int maxHP,
	float enX[], float enY[], float enStartX[], float enStartY[],
	float enVelX[], float enVelY[], int enDir[], int enStartDir[],
	bool enOnGround[], int enFrame[], float enFrameTimer[],
	Sprite enSprite[],
	int crawlerKind, int jumperKind, int insectKind,
	float insectSpeedX, float insectSpeedY,
	Texture& crawlerRightTexture, Texture& crawlerLeftTexture,
	Texture& jumperAirTexture, Texture& insectFirstTexture)
{
	for (int i = 0; i < enemyCount; i += 1)
	{
		enAlive[i] = true;
		enSpawned[i] = false;
		enActive[i] = false;
		enHP[i] = maxHP;
		enX[i] = enStartX[i];
		enY[i] = enStartY[i];
		enDir[i] = enStartDir[i];
		enOnGround[i] = true;
		enFrame[i] = 0;
		enFrameTimer[i] = 0.f;

		enSprite[i].setScale(1.f, 1.f);
		if (enKind[i] == insectKind)
		{
			enVelX[i] = static_cast<float>(enStartDir[i]) * insectSpeedX;
			enVelY[i] = -insectSpeedY;
			enSprite[i].setTexture(insectFirstTexture);
		}
		else if (enKind[i] == jumperKind)
		{
			enVelX[i] = 0.f;
			enVelY[i] = 0.f;
			enSprite[i].setTexture(jumperAirTexture);
		}
		else if (enKind[i] == crawlerKind)
		{
			enVelX[i] = 0.f;
			enVelY[i] = 0.f;
			enSprite[i].setTexture(enStartDir[i] == 1 ? crawlerRightTexture : crawlerLeftTexture);
		}

		enSprite[i].setPosition(enStartX[i], enStartY[i]);
	}
}

void display_level(RenderWindow& window, char** lvl, Texture& bgTex, Sprite& bgSprite,
	Texture& blockTexture, Sprite& blockSprite, Sprite& breakableSprite,
	Sprite& ladderSprite, Sprite& steelSprite, Sprite& chainsSprite, Sprite& containerSprite,
	Sprite& upperRockSprite, Sprite& fillerRockSprite, Sprite& waterfallSprite, Sprite& destructibleSprite,
	Sprite& groundSprite, Sprite& underwaterSprite, Sprite& grassSprite, Sprite& stumpSprite,
	Sprite& breakableVineSprite, Sprite& vineSprite,
	int activeVineCol, int activeVineTopRow, int activeVineBotRow, float vineSwingOffset,
	const int height, const int width, const int cell_size,
	float gameScale, float gameOffsetX, float gameOffsetY)
{
	drawGameSpritePos(window, bgSprite, 0.f, 0.f, gameScale, gameOffsetX, gameOffsetY);

	for (int i = 0; i < height; i += 1)
	{
		for (int j = 0; j < width; j += 1)
		{
			float tileX = static_cast<float>(j * cell_size);
			float tileY = static_cast<float>(i * cell_size);
			if (lvl[i][j] == '#')
				drawGameSpritePos(window, blockSprite, tileX, tileY, gameScale, gameOffsetX, gameOffsetY);
			else if (lvl[i][j] == 'B')
				drawGameSpritePos(window, breakableSprite, tileX, tileY, gameScale, gameOffsetX, gameOffsetY);
			else if (lvl[i][j] == 'L')
				drawGameSpritePos(window, ladderSprite, tileX, tileY, gameScale, gameOffsetX, gameOffsetY);
			else if (lvl[i][j] == 'S')
				drawGameSpritePos(window, steelSprite, tileX, tileY, gameScale, gameOffsetX, gameOffsetY);
			else if (lvl[i][j] == 'C')
				drawGameSpritePos(window, chainsSprite, tileX, tileY, gameScale, gameOffsetX, gameOffsetY);
			else if (lvl[i][j] == 'K')
				drawGameSpritePos(window, containerSprite, tileX, tileY, gameScale, gameOffsetX, gameOffsetY);
			else if (lvl[i][j] == 'U')
				drawGameSpritePos(window, upperRockSprite, tileX, tileY, gameScale, gameOffsetX, gameOffsetY);
			else if (lvl[i][j] == 'F' || lvl[i][j] == 'R')
				drawGameSpritePos(window, fillerRockSprite, tileX, tileY, gameScale, gameOffsetX, gameOffsetY);
			else if (lvl[i][j] == 'W')
				drawGameSpritePos(window, waterfallSprite, tileX, tileY, gameScale, gameOffsetX, gameOffsetY);
			else if (lvl[i][j] == 'D')
				drawGameSpritePos(window, destructibleSprite, tileX, tileY, gameScale, gameOffsetX, gameOffsetY);
			else if (lvl[i][j] == 'G')
				drawGameSpritePos(window, groundSprite, tileX, tileY, gameScale, gameOffsetX, gameOffsetY);
			else if (lvl[i][j] == 'A')
				drawGameSpritePos(window, underwaterSprite, tileX, tileY, gameScale, gameOffsetX, gameOffsetY);
			else if (lvl[i][j] == 'g')
				drawGameSpritePos(window, grassSprite, tileX, tileY, gameScale, gameOffsetX, gameOffsetY);
			else if (lvl[i][j] == 'M')
				drawGameSpritePos(window, stumpSprite, tileX, tileY, gameScale, gameOffsetX, gameOffsetY);
			else if (lvl[i][j] == 'X')
				drawGameSpritePos(window, breakableVineSprite, tileX, tileY, gameScale, gameOffsetX, gameOffsetY);
			else if (lvl[i][j] == 'V')
			{
				float offsetX = 0.f;
				if (j == activeVineCol && i >= activeVineTopRow && i <= activeVineBotRow)
				{
					int span = activeVineBotRow - activeVineTopRow;
					float frac = (span > 0) ? static_cast<float>(i - activeVineTopRow) / static_cast<float>(span) : 1.f;
					offsetX = vineSwingOffset * frac;
				}
				drawGameSpritePos(window, vineSprite, tileX + offsetX, tileY, gameScale, gameOffsetX, gameOffsetY);
			}
		}
	}
}

// ============================================================================
// PHASE 2: RUNTIME (DYNAMIC) ENEMY SYSTEM & HUD/SCORING HELPERS
// Remapped to enemy kinds 7..11 (P2_BRUTE..P2_LEAPER) and levels 4 (Level 0)
// and 5 (Level X) so they never collide with Phase 1 Levels 1-3 or enemies 0..6.
// ============================================================================

float p2_default_fire_interval(int type)
{
	const int P2_BRUTE = 7;
	const int P2_JACK = 8;
	const int P2_ORB = 9;
	const int P2_RAT = 10;
	if (type == P2_BRUTE) return 1.6f;
	if (type == P2_JACK) return 2.4f;
	if (type == P2_ORB) return 3.0f;
	if (type == P2_RAT) return 1.8f;
	return 2.0f;
}

float p2_enemy_hitbox_width(int type)
{
	(void)type;
	return 64.f;
}

float p2_enemy_hitbox_height(int type)
{
	const int P2_ORB = 9;
	return (type == P2_ORB) ? 128.f : 64.f;
}

void p2_code(int type, char out[3])
{
	const int P2_BRUTE = 7;
	const int P2_JACK = 8;
	const int P2_ORB = 9;
	const int P2_RAT = 10;
	if (type == P2_BRUTE) { out[0] = 'B'; out[1] = 'R'; }
	else if (type == P2_JACK) { out[0] = 'J'; out[1] = 'A'; }
	else if (type == P2_ORB) { out[0] = 'O'; out[1] = 'B'; }
	else if (type == P2_RAT) { out[0] = 'S'; out[1] = 'R'; }
	else { out[0] = 'P'; out[1] = 'L'; }
	out[2] = '\0';
}

// "BR=" when facing right, "=BR" when facing left. The '=' is the gun barrel.
void p2_build_label(char buffer[8], const char code[3], int facing)
{
	int n = 0;
	if (facing < 0) { buffer[n] = '='; n += 1; }
	buffer[n] = code[0]; n += 1;
	buffer[n] = code[1]; n += 1;
	if (facing >= 0) { buffer[n] = '='; n += 1; }
	buffer[n] = '\0';
}

bool loadPhase2OrbTextures(Texture p2OrbTextures[4], bool& p2OrbTexturesLoaded,
	Texture& p2OrbProjectileTexture, bool& p2OrbProjectileLoaded)
{
	const char* paths[4] = {
		"Data/thrower1.png", "Data/thrower2.png",
		"Data/thrower3.png", "Data/thrower4.png"
	};
	for (int i = 0; i < 4; i += 1)
	{
		if (!p2OrbTextures[i].loadFromFile(paths[i]))
			return false;
	}
	p2OrbProjectileLoaded = p2OrbProjectileTexture.loadFromFile("Data/thrower_projectile.png");
	p2OrbTexturesLoaded = true;
	return true;
}

int p2_spawn_enemy(int type,
	int level, int screen, float x, float y, const Font& font, float fireInterval,
	float gameScale, int maxEnemies,
	int& p2EnemyCount,
	int**& p2EnemyInts, float**& p2EnemyFloats, bool**& p2EnemyOnGround,
	Sprite**& p2EnemySprite, Text**& p2EnemyLabel,
	const Texture p2OrbTextures[4], bool p2OrbTexturesLoaded)
{
	const int P2_BRUTE = 7;
	const int P2_JACK = 8;
	const int P2_ORB = 9;
	const int P2_RAT = 10;

	if (p2EnemyCount >= maxEnemies)
		return -1;

	int newCount = p2EnemyCount + 1;
	int** nextInts = new int* [newCount];
	float** nextFloats = new float* [newCount];
	bool** nextOnGround = new bool* [newCount];
	Sprite** nextSprite = new Sprite* [newCount];
	Text** nextLabel = new Text* [newCount];

	for (int i = 0; i < p2EnemyCount; i += 1)
	{
		nextInts[i] = p2EnemyInts[i];
		nextFloats[i] = p2EnemyFloats[i];
		nextOnGround[i] = p2EnemyOnGround[i];
		nextSprite[i] = p2EnemySprite[i];
		nextLabel[i] = p2EnemyLabel[i];
	}

	delete[] p2EnemyInts;
	delete[] p2EnemyFloats;
	delete[] p2EnemyOnGround;
	delete[] p2EnemySprite;
	delete[] p2EnemyLabel;

	p2EnemyInts = nextInts;
	p2EnemyFloats = nextFloats;
	p2EnemyOnGround = nextOnGround;
	p2EnemySprite = nextSprite;
	p2EnemyLabel = nextLabel;

	int slot = p2EnemyCount;
	p2EnemyCount = newCount;

	// Dynamic per-enemy state: ints[7] = {type, level, screen, hp, facing, state, frame}
	// floats[10] = {x, y, velX, velY, baseY, orbitAngle, stateTimer, fireTimer, fireInterval, frameTimer}
	p2EnemyInts[slot] = new int[7];
	p2EnemyFloats[slot] = new float[10];
	p2EnemyOnGround[slot] = new bool(true);
	p2EnemySprite[slot] = 0;
	p2EnemyLabel[slot] = 0;

	p2EnemyInts[slot][0] = type;
	p2EnemyInts[slot][1] = level;
	p2EnemyInts[slot][2] = screen;
	p2EnemyInts[slot][3] = (type == P2_ORB) ? 3 : 1;
	p2EnemyInts[slot][4] = -1;
	p2EnemyInts[slot][5] = 0;
	p2EnemyInts[slot][6] = 0;

	p2EnemyFloats[slot][0] = x;
	p2EnemyFloats[slot][1] = y;
	p2EnemyFloats[slot][2] = 0.f;
	p2EnemyFloats[slot][3] = 0.f;
	p2EnemyFloats[slot][4] = y;
	p2EnemyFloats[slot][5] = 0.f;
	p2EnemyFloats[slot][6] = 0.f;
	p2EnemyFloats[slot][7] = 0.f;
	p2EnemyFloats[slot][8] = fireInterval;
	p2EnemyFloats[slot][9] = 0.f;

	if (type == P2_ORB && p2OrbTexturesLoaded)
	{
		p2EnemySprite[slot] = new Sprite();
		(*p2EnemySprite[slot]).setTexture(p2OrbTextures[0]);
	}
	else
	{
		char code[3];
		p2_code(type, code);
		char labelBuf[8];
		p2_build_label(labelBuf, code, p2EnemyInts[slot][4]);

		p2EnemyLabel[slot] = new Text();
		(*p2EnemyLabel[slot]).setFont(font);
		(*p2EnemyLabel[slot]).setString(labelBuf);
		unsigned int labelCharSize = static_cast<unsigned int>(26.f * gameScale);
		if (labelCharSize < 12) labelCharSize = 12;
		(*p2EnemyLabel[slot]).setCharacterSize(labelCharSize);
		if (type == P2_BRUTE) (*p2EnemyLabel[slot]).setFillColor(Color(255, 90, 90));
		else if (type == P2_JACK) (*p2EnemyLabel[slot]).setFillColor(Color(190, 80, 255));
		else if (type == P2_ORB) (*p2EnemyLabel[slot]).setFillColor(Color(255, 220, 0));
		else if (type == P2_RAT) (*p2EnemyLabel[slot]).setFillColor(Color(90, 255, 90));
		else (*p2EnemyLabel[slot]).setFillColor(Color(0, 200, 255));
		(*p2EnemyLabel[slot]).setPosition(x, y);
	}

	return slot;
}

void p2_remove_enemy(int idx, int& p2EnemyCount,
	int**& p2EnemyInts, float**& p2EnemyFloats, bool**& p2EnemyOnGround,
	Sprite**& p2EnemySprite, Text**& p2EnemyLabel)
{
	if (idx < 0 || idx >= p2EnemyCount)
		return;

	delete[] p2EnemyInts[idx];
	delete[] p2EnemyFloats[idx];
	delete p2EnemyOnGround[idx];
	delete p2EnemySprite[idx];
	delete p2EnemyLabel[idx];

	int newCount = p2EnemyCount - 1;
	if (newCount == 0)
	{
		delete[] p2EnemyInts;
		delete[] p2EnemyFloats;
		delete[] p2EnemyOnGround;
		delete[] p2EnemySprite;
		delete[] p2EnemyLabel;
		p2EnemyInts = 0;
		p2EnemyFloats = 0;
		p2EnemyOnGround = 0;
		p2EnemySprite = 0;
		p2EnemyLabel = 0;
		p2EnemyCount = 0;
		return;
	}

	int** nextInts = new int* [newCount];
	float** nextFloats = new float* [newCount];
	bool** nextOnGround = new bool* [newCount];
	Sprite** nextSprite = new Sprite* [newCount];
	Text** nextLabel = new Text* [newCount];
	int writeIdx = 0;
	for (int i = 0; i < p2EnemyCount; i += 1)
	{
		if (i == idx)
			continue;
		nextInts[writeIdx] = p2EnemyInts[i];
		nextFloats[writeIdx] = p2EnemyFloats[i];
		nextOnGround[writeIdx] = p2EnemyOnGround[i];
		nextSprite[writeIdx] = p2EnemySprite[i];
		nextLabel[writeIdx] = p2EnemyLabel[i];
		writeIdx += 1;
	}

	delete[] p2EnemyInts;
	delete[] p2EnemyFloats;
	delete[] p2EnemyOnGround;
	delete[] p2EnemySprite;
	delete[] p2EnemyLabel;

	p2EnemyInts = nextInts;
	p2EnemyFloats = nextFloats;
	p2EnemyOnGround = nextOnGround;
	p2EnemySprite = nextSprite;
	p2EnemyLabel = nextLabel;
	p2EnemyCount = newCount;
}

void p2_clear_enemies(int& p2EnemyCount,
	int**& p2EnemyInts, float**& p2EnemyFloats, bool**& p2EnemyOnGround,
	Sprite**& p2EnemySprite, Text**& p2EnemyLabel)
{
	for (int i = 0; i < p2EnemyCount; i += 1)
	{
		delete[] p2EnemyInts[i];
		delete[] p2EnemyFloats[i];
		delete p2EnemyOnGround[i];
		delete p2EnemySprite[i];
		delete p2EnemyLabel[i];
	}
	delete[] p2EnemyInts;
	delete[] p2EnemyFloats;
	delete[] p2EnemyOnGround;
	delete[] p2EnemySprite;
	delete[] p2EnemyLabel;
	p2EnemyInts = 0;
	p2EnemyFloats = 0;
	p2EnemyOnGround = 0;
	p2EnemySprite = 0;
	p2EnemyLabel = 0;
	p2EnemyCount = 0;
}

int p2_spawn_pipe(float x, float y, int dir, const Font& font, int sourceType,
	float gameScale, int maxPipes,
	int& p2PipeCount,
	float**& p2PipeFloats, bool**& p2PipeIsOrb,
	Sprite**& p2PipeSprite, Text**& p2PipeLabel,
	const Texture& p2OrbProjectileTexture, bool p2OrbProjectileLoaded)
{
	const int P2_ORB = 9;

	if (p2PipeCount >= maxPipes)
		return -1;

	int newCount = p2PipeCount + 1;
	float** nextFloats = new float* [newCount];
	bool** nextIsOrb = new bool* [newCount];
	Sprite** nextSprite = new Sprite* [newCount];
	Text** nextLabel = new Text* [newCount];

	for (int i = 0; i < p2PipeCount; i += 1)
	{
		nextFloats[i] = p2PipeFloats[i];
		nextIsOrb[i] = p2PipeIsOrb[i];
		nextSprite[i] = p2PipeSprite[i];
		nextLabel[i] = p2PipeLabel[i];
	}

	delete[] p2PipeFloats;
	delete[] p2PipeIsOrb;
	delete[] p2PipeSprite;
	delete[] p2PipeLabel;

	p2PipeFloats = nextFloats;
	p2PipeIsOrb = nextIsOrb;
	p2PipeSprite = nextSprite;
	p2PipeLabel = nextLabel;

	int slot = p2PipeCount;
	p2PipeCount = newCount;

	// Dynamic per-projectile state: floats[5] = {x, y, vx, vy, life}
	bool isOrbShot = (sourceType == P2_ORB && p2OrbProjectileLoaded);
	p2PipeFloats[slot] = new float[5];
	p2PipeIsOrb[slot] = new bool(isOrbShot);
	p2PipeSprite[slot] = 0;
	p2PipeLabel[slot] = 0;

	p2PipeFloats[slot][0] = x;
	p2PipeFloats[slot][1] = y;
	p2PipeFloats[slot][2] = static_cast<float>(dir) * 420.f;
	p2PipeFloats[slot][3] = 0.f;
	p2PipeFloats[slot][4] = 6.f;

	if (isOrbShot)
	{
		p2PipeSprite[slot] = new Sprite();
		(*p2PipeSprite[slot]).setTexture(p2OrbProjectileTexture);
		(*p2PipeSprite[slot]).setPosition(x, y);
	}
	else
	{
		p2PipeLabel[slot] = new Text();
		(*p2PipeLabel[slot]).setFont(font);
		(*p2PipeLabel[slot]).setString("o");
		unsigned int pipeCharSize = static_cast<unsigned int>(22.f * gameScale);
		if (pipeCharSize < 10) pipeCharSize = 10;
		(*p2PipeLabel[slot]).setCharacterSize(pipeCharSize);
		(*p2PipeLabel[slot]).setFillColor(Color(255, 255, 120));
		(*p2PipeLabel[slot]).setPosition(x, y);
	}

	return slot;
}

void p2_remove_pipe(int idx, int& p2PipeCount,
	float**& p2PipeFloats, bool**& p2PipeIsOrb,
	Sprite**& p2PipeSprite, Text**& p2PipeLabel)
{
	if (idx < 0 || idx >= p2PipeCount)
		return;

	delete[] p2PipeFloats[idx];
	delete p2PipeIsOrb[idx];
	delete p2PipeSprite[idx];
	delete p2PipeLabel[idx];

	int newCount = p2PipeCount - 1;
	if (newCount == 0)
	{
		delete[] p2PipeFloats;
		delete[] p2PipeIsOrb;
		delete[] p2PipeSprite;
		delete[] p2PipeLabel;
		p2PipeFloats = 0;
		p2PipeIsOrb = 0;
		p2PipeSprite = 0;
		p2PipeLabel = 0;
		p2PipeCount = 0;
		return;
	}

	float** nextFloats = new float* [newCount];
	bool** nextIsOrb = new bool* [newCount];
	Sprite** nextSprite = new Sprite* [newCount];
	Text** nextLabel = new Text* [newCount];
	int writeIdx = 0;
	for (int i = 0; i < p2PipeCount; i += 1)
	{
		if (i == idx)
			continue;
		nextFloats[writeIdx] = p2PipeFloats[i];
		nextIsOrb[writeIdx] = p2PipeIsOrb[i];
		nextSprite[writeIdx] = p2PipeSprite[i];
		nextLabel[writeIdx] = p2PipeLabel[i];
		writeIdx += 1;
	}

	delete[] p2PipeFloats;
	delete[] p2PipeIsOrb;
	delete[] p2PipeSprite;
	delete[] p2PipeLabel;

	p2PipeFloats = nextFloats;
	p2PipeIsOrb = nextIsOrb;
	p2PipeSprite = nextSprite;
	p2PipeLabel = nextLabel;
	p2PipeCount = newCount;
}

void p2_clear_pipes(int& p2PipeCount,
	float**& p2PipeFloats, bool**& p2PipeIsOrb,
	Sprite**& p2PipeSprite, Text**& p2PipeLabel)
{
	for (int i = 0; i < p2PipeCount; i += 1)
	{
		delete[] p2PipeFloats[i];
		delete p2PipeIsOrb[i];
		delete p2PipeSprite[i];
		delete p2PipeLabel[i];
	}
	delete[] p2PipeFloats;
	delete[] p2PipeIsOrb;
	delete[] p2PipeSprite;
	delete[] p2PipeLabel;
	p2PipeFloats = 0;
	p2PipeIsOrb = 0;
	p2PipeSprite = 0;
	p2PipeLabel = 0;
	p2PipeCount = 0;
}

void randomizePhase2SpawnOrder(int enemyCount, const int enLevel[], const int enScreen[],
	float enDelay[], float spawnGap)
{
	if (enemyCount <= 0)
		return;

	const int CAP = 128;
	if (enemyCount > CAP)
		enemyCount = CAP;

	bool visited[CAP];
	int groupIdx[CAP];
	for (int i = 0; i < enemyCount; i += 1)
		visited[i] = false;

	for (int i = 0; i < enemyCount; i += 1)
	{
		if (visited[i] || !isPhase2Level(enLevel[i]))
			continue;

		int targetLevel = enLevel[i];
		int targetScreen = enScreen[i];
		int groupCount = 0;

		for (int j = i; j < enemyCount; j += 1)
		{
			if (!visited[j] && enLevel[j] == targetLevel && enScreen[j] == targetScreen)
			{
				visited[j] = true;
				groupIdx[groupCount] = j;
				groupCount += 1;
			}
		}

		for (int s = groupCount - 1; s > 0; s -= 1)
		{
			int pick = rand() % (s + 1);
			int temp = groupIdx[s];
			groupIdx[s] = groupIdx[pick];
			groupIdx[pick] = temp;
		}
		for (int s = 0; s < groupCount; s += 1)
		{
			enDelay[groupIdx[s]] = static_cast<float>(s) * spawnGap;
		}
	}
}

void hudAppendStr(char buf[], int& pos, int maxLen, const char src[])
{
	int i = 0;
	while (src[i] != '\0' && pos < maxLen - 1)
	{
		buf[pos] = src[i];
		pos += 1;
		i += 1;
	}
	buf[pos] = '\0';
}

void hudAppendInt(char buf[], int& pos, int maxLen, int val)
{
	if (val < 0)
	{
		if (pos < maxLen - 1)
		{
			buf[pos] = '-';
			pos += 1;
		}
		val = -val;
	}
	char digits[16];
	int count = 0;
	if (val == 0)
	{
		digits[count] = '0';
		count += 1;
	}
	else
	{
		while (val > 0 && count < 16)
		{
			digits[count] = static_cast<char>('0' + (val % 10));
			count += 1;
			val /= 10;
		}
	}
	for (int i = count - 1; i >= 0 && pos < maxLen - 1; i -= 1)
	{
		buf[pos] = digits[i];
		pos += 1;
	}
	buf[pos] = '\0';
}

void hudFormatInt(char buf[], int maxLen, int val)
{
	int pos = 0;
	hudAppendInt(buf, pos, maxLen, val);
}

void hudFormatLabelInt(char buf[], int maxLen, const char label[], int val)
{
	int pos = 0;
	hudAppendStr(buf, pos, maxLen, label);
	hudAppendInt(buf, pos, maxLen, val);
}

void hudFormatLevelStage(char buf[], int maxLen, int level, int stage)
{
	int pos = 0;
	if (level == 5)
		hudAppendStr(buf, pos, maxLen, "X");
	else if (level == 4)
		hudAppendStr(buf, pos, maxLen, "0");
	else
		hudAppendInt(buf, pos, maxLen, level);
	hudAppendStr(buf, pos, maxLen, " : ");
	hudAppendInt(buf, pos, maxLen, stage);
}

void hudFormatHealth(char buf[], int maxLen, int hp, int maxHp, int carryHp)
{
	int pos = 0;
	hudAppendStr(buf, pos, maxLen, "HP ");
	hudAppendInt(buf, pos, maxLen, hp);
	hudAppendStr(buf, pos, maxLen, "/");
	hudAppendInt(buf, pos, maxLen, maxHp);
	if (carryHp > 0)
	{
		hudAppendStr(buf, pos, maxLen, " (+");
		hudAppendInt(buf, pos, maxLen, carryHp);
		hudAppendStr(buf, pos, maxLen, ")");
	}
}

int p1_enemy_score(int kind)
{
	if (kind == 0) return 50;  // CRAWLER
	if (kind == 1 || kind == 2) return 75; // JUMPER / INSECT
	return 100;                // SHOOTER / LEOPARD / TRIBAL / FISH
}

int p2_enemy_score(int type)
{
	const int P2_BRUTE = 7;
	const int P2_JACK = 8;
	const int P2_ORB = 9;
	const int P2_RAT = 10;
	if (type == P2_BRUTE) return 100;
	if (type == P2_JACK) return 125;
	if (type == P2_ORB) return 175;
	if (type == P2_RAT) return 80;
	return 150; // P2_LEAPER
}

void lxRecordKill(float nowSec, int type, float killTimes[], int killTypes[], int& killCount, int maxCap)
{
	int writeIdx = 0;
	for (int i = 0; i < killCount; i += 1)
	{
		if ((nowSec - killTimes[i]) <= 120.f)
		{
			killTimes[writeIdx] = killTimes[i];
			killTypes[writeIdx] = killTypes[i];
			writeIdx += 1;
		}
	}
	killCount = writeIdx;
	if (killCount < maxCap)
	{
		killTimes[killCount] = nowSec;
		killTypes[killCount] = type;
		killCount += 1;
	}
	else if (maxCap > 0)
	{
		for (int i = 1; i < maxCap; i += 1)
		{
			killTimes[i - 1] = killTimes[i];
			killTypes[i - 1] = killTypes[i];
		}
		killTimes[maxCap - 1] = nowSec;
		killTypes[maxCap - 1] = type;
	}
}

bool lxCheckBossCondition(float nowSec, const float killTimes[], const int killTypes[], int killCount)
{
	const int P2_BRUTE = 7;
	const int P2_JACK = 8;
	const int P2_ORB = 9;
	const int P2_RAT = 10;
	const int P2_LEAPER = 11;
	int brutes = 0;
	int jacks = 0;
	int rats = 0;
	int orbs = 0;
	int leapers = 0;
	for (int i = 0; i < killCount; i += 1)
	{
		if ((nowSec - killTimes[i]) > 120.f)
			continue;
		if (killTypes[i] == P2_BRUTE) brutes += 1;
		else if (killTypes[i] == P2_JACK) jacks += 1;
		else if (killTypes[i] == P2_RAT) rats += 1;
		else if (killTypes[i] == P2_ORB) orbs += 1;
		else if (killTypes[i] == P2_LEAPER) leapers += 1;
	}
	return (brutes >= 2 && jacks >= 3 && rats >= 3 && orbs >= 4 && leapers >= 2);
}

float lxFindFloorYForCol(char** lvl, int rows, int cols, int cell_size, int col, float enemyH)
{
	if (col < 0) col = 0;
	if (col >= cols) col = cols - 1;
	for (int r = rows - 1; r >= 0; r -= 1)
	{
		if (lvl[r][col] == '#' && (r == 0 || lvl[r - 1][col] != '#'))
			return static_cast<float>(r * cell_size) - enemyH;
	}
	return static_cast<float>((rows - 1) * cell_size) - enemyH;
}

bool p2BlockedHoriz(char** lvl, int rows, int cols, int cellSize,
	float nextX, float y, float w, float h, int moveDir, bool electricActive)
{
	float checkX = (moveDir < 0) ? nextX : (nextX + w - 1.f);
	int col = static_cast<int>(floor(checkX / static_cast<float>(cellSize)));
	if (col < 0 || col >= cols)
		return true;
	int topR = static_cast<int>(floor((y + 4.f) / static_cast<float>(cellSize)));
	int botR = static_cast<int>(floor((y + h - 5.f) / static_cast<float>(cellSize)));
	if (topR < 0) topR = 0;
	if (botR >= rows) botR = rows - 1;
	for (int r = topR; r <= botR; r += 1)
	{
		if (isSolidTile(lvl[r][col]) || (electricActive && lvl[r][col] == 'E'))
			return true;
	}
	return false;
}

bool p2BlockedCeiling(char** lvl, int rows, int cols, int cellSize,
	float x, float nextY, float w, bool electricActive)
{
	int headR = static_cast<int>(floor(nextY / static_cast<float>(cellSize)));
	if (headR < 0 || headR >= rows)
		return false;
	int colL = static_cast<int>(floor((x + 4.f) / static_cast<float>(cellSize)));
	int colR = static_cast<int>(floor((x + w - 5.f) / static_cast<float>(cellSize)));
	if (colL < 0) colL = 0;
	if (colR >= cols) colR = cols - 1;
	for (int c = colL; c <= colR; c += 1)
	{
		if (isSolidTile(lvl[headR][c]) || (electricActive && lvl[headR][c] == 'E'))
			return true;
	}
	return false;
}

void p2_damage_enemy(int idx, int damage, int currentLevel,
	int& playerScore,
	float lxElapsed, float lxKillTimes[], int lxKillTypes[], int& lxKillCount, int lxKillCap,
	int& p2EnemyCount,
	int**& p2EnemyInts, float**& p2EnemyFloats, bool**& p2EnemyOnGround,
	Sprite**& p2EnemySprite, Text**& p2EnemyLabel)
{
	if (idx < 0 || idx >= p2EnemyCount)
		return;

	p2EnemyInts[idx][3] -= damage;
	if (p2EnemyInts[idx][3] <= 0)
	{
		int type = p2EnemyInts[idx][0];
		playerScore += p2_enemy_score(type);
		if (currentLevel == 5)
			lxRecordKill(lxElapsed, type, lxKillTimes, lxKillTypes, lxKillCount, lxKillCap);
		p2_remove_enemy(idx, p2EnemyCount,
			p2EnemyInts, p2EnemyFloats, p2EnemyOnGround,
			p2EnemySprite, p2EnemyLabel);
	}
}

void p2_update_enemies(
	int currentLevel, int currentScreen,
	char** lvl, int rows, int cols, int cellSize, bool electricActive,
	float playerX, float playerY, int playerWidth, int playerHeight, bool playerAlive,
	float screenW, float screenH, float dt,
	const Font& font, int& playerScore, float gameScale,
	float lxElapsed, float lxKillTimes[], int lxKillTypes[], int& lxKillCount, int lxKillCap,
	int& p2EnemyCount,
	int**& p2EnemyInts, float**& p2EnemyFloats, bool**& p2EnemyOnGround,
	Sprite**& p2EnemySprite, Text**& p2EnemyLabel,
	int maxPipes, int& p2PipeCount,
	float**& p2PipeFloats, bool**& p2PipeIsOrb,
	Sprite**& p2PipeSprite, Text**& p2PipeLabel,
	const Texture& p2OrbProjectileTexture, bool p2OrbProjectileLoaded)
{
	const int P2_BRUTE = 7;
	const int P2_JACK = 8;
	const int P2_ORB = 9;
	const int P2_RAT = 10;

	int i = 0;
	while (i < p2EnemyCount)
	{
		if (p2EnemyInts[i][1] != currentLevel || p2EnemyInts[i][2] != currentScreen)
		{
			i += 1;
			continue;
		}

		int type = p2EnemyInts[i][0];
		if (p2EnemyInts[i][3] <= 0)
		{
			playerScore += p2_enemy_score(type);
			if (currentLevel == 5)
				lxRecordKill(lxElapsed, type, lxKillTimes, lxKillTypes, lxKillCount, lxKillCap);
			p2_remove_enemy(i, p2EnemyCount,
				p2EnemyInts, p2EnemyFloats, p2EnemyOnGround,
				p2EnemySprite, p2EnemyLabel);
			continue;
		}

		float x = p2EnemyFloats[i][0];
		float y = p2EnemyFloats[i][1];
		float velX = p2EnemyFloats[i][2];
		float velY = p2EnemyFloats[i][3];
		float baseY = p2EnemyFloats[i][4];
		float orbitAngle = p2EnemyFloats[i][5];
		int hp = p2EnemyInts[i][3];
		int facing = p2EnemyInts[i][4];
		int state = p2EnemyInts[i][5];
		float stateTimer = p2EnemyFloats[i][6];
		float fireTimer = p2EnemyFloats[i][7];
		float fireInterval = p2EnemyFloats[i][8];
		bool onGround = *p2EnemyOnGround[i];
		int frame = p2EnemyInts[i][6];
		float frameTimer = p2EnemyFloats[i][9];

		float hitW = p2_enemy_hitbox_width(type);
		float hitH = p2_enemy_hitbox_height(type);
		float enemyCenter = x + hitW * 0.5f;
		float playerCenter = playerX + static_cast<float>(playerWidth) * 0.5f;
		int dirToPlayer = (playerCenter < enemyCenter) ? -1 : 1;
		facing = dirToPlayer;

		if (type == P2_BRUTE)
		{
			float nextX = x + static_cast<float>(dirToPlayer) * 60.f * dt;
			if (!p2BlockedHoriz(lvl, rows, cols, cellSize, nextX, y, hitW, hitH, dirToPlayer, electricActive))
				x = nextX;
			if (onGround)
			{
				stateTimer += dt;
				if (stateTimer >= 0.9f)
				{
					velY = -560.f;
					onGround = false;
					stateTimer = 0.f;
				}
			}
			else
			{
				velY += 1800.f * dt;
				float nextY = y + velY * dt;
				if (velY < 0.f && p2BlockedCeiling(lvl, rows, cols, cellSize, x, nextY, hitW, electricActive))
				{
					int headR = static_cast<int>(floor(nextY / static_cast<float>(cellSize)));
					y = static_cast<float>((headR + 1) * cellSize);
					velY = 0.f;
				}
				else
				{
					y = nextY;
				}
				if (y >= baseY)
				{
					y = baseY;
					velY = 0.f;
					onGround = true;
				}
			}
		}
		else if (type == P2_JACK)
		{
			float nextX = x + static_cast<float>(dirToPlayer) * 90.f * dt;
			if (!p2BlockedHoriz(lvl, rows, cols, cellSize, nextX, y, hitW, hitH, dirToPlayer, electricActive))
				x = nextX;
			if (!onGround)
			{
				velY += 1600.f * dt;
				float nextY = y + velY * dt;
				if (velY < 0.f && p2BlockedCeiling(lvl, rows, cols, cellSize, x, nextY, hitW, electricActive))
				{
					int headR = static_cast<int>(floor(nextY / static_cast<float>(cellSize)));
					y = static_cast<float>((headR + 1) * cellSize);
					velY = 0.f;
				}
				else
				{
					y = nextY;
				}
				if (y >= baseY)
				{
					y = baseY;
					velY = 0.f;
					onGround = true;
				}
			}
			else if (playerAlive &&
				fabs(playerCenter - enemyCenter) < 56.f &&
				(playerY + static_cast<float>(playerHeight)) <= y + 8.f)
			{
				velY = -650.f;
				onGround = false;
			}
		}
		else if (type == P2_ORB)
		{
			float nextX = x + static_cast<float>(dirToPlayer) * 35.f * dt;
			if (!p2BlockedHoriz(lvl, rows, cols, cellSize, nextX, y, hitW, hitH, dirToPlayer, electricActive))
				x = nextX;
			orbitAngle += dt * 2.f;
			y = (baseY - 100.f) + sin(orbitAngle) * 28.f;
			frameTimer += dt;
			if (frameTimer >= 0.12f)
			{
				frameTimer -= 0.12f;
				frame = (frame + 1) % 4;
			}
		}
		else if (type == P2_RAT)
		{
			float nextX = x + static_cast<float>(dirToPlayer) * 180.f * dt;
			if (!p2BlockedHoriz(lvl, rows, cols, cellSize, nextX, y, hitW, hitH, dirToPlayer, electricActive))
				x = nextX;
			stateTimer += dt;
			if (!onGround)
			{
				velY += 1600.f * dt;
				float nextY = y + velY * dt;
				if (velY < 0.f && p2BlockedCeiling(lvl, rows, cols, cellSize, x, nextY, hitW, electricActive))
				{
					int headR = static_cast<int>(floor(nextY / static_cast<float>(cellSize)));
					y = static_cast<float>((headR + 1) * cellSize);
					velY = 0.f;
				}
				else
				{
					y = nextY;
				}
				if (y >= baseY)
				{
					y = baseY;
					velY = 0.f;
					onGround = true;
				}
			}
			else if (stateTimer >= 1.2f)
			{
				velY = -420.f;
				onGround = false;
				stateTimer = 0.f;
			}
		}
		else // P2_LEAPER
		{
			if (onGround)
			{
				stateTimer += dt;
				velX = 0.f;
				if (stateTimer >= 1.0f && playerAlive)
				{
					velX = static_cast<float>(dirToPlayer) * 260.f;
					velY = -520.f;
					onGround = false;
					stateTimer = 0.f;
				}
			}
			else
			{
				velY += 1800.f * dt;
				float nextX = x + velX * dt;
				int leapDir = (velX < 0.f) ? -1 : 1;
				if (velX != 0.f && p2BlockedHoriz(lvl, rows, cols, cellSize, nextX, y, hitW, hitH, leapDir, electricActive))
					velX = 0.f;
				else
					x = nextX;

				float nextY = y + velY * dt;
				if (velY < 0.f && p2BlockedCeiling(lvl, rows, cols, cellSize, x, nextY, hitW, electricActive))
				{
					int headR = static_cast<int>(floor(nextY / static_cast<float>(cellSize)));
					y = static_cast<float>((headR + 1) * cellSize);
					velY = 0.f;
				}
				else
				{
					y = nextY;
				}
				if (y >= baseY)
				{
					y = baseY;
					velY = 0.f;
					velX = 0.f;
					onGround = true;
				}
			}
		}

		if (x < 0.f) x = 0.f;
		if (x > screenW - hitW) x = screenW - hitW;
		if (y < 0.f) y = 0.f;
		if (y > screenH - hitH) y = screenH - hitH;

		// Linear (purely horizontal) gunfire aimed at the player's side.
		// Orbs only fire when the player is standing on the same floor row.
		fireTimer += dt;
		if (fireTimer >= fireInterval)
		{
			bool canFire = true;
			float muzzleY = y + 18.f;
			if (type == P2_ORB)
			{
				float playerFeetY = playerY + static_cast<float>(playerHeight);
				float orbFloorY = baseY + 64.f;
				canFire = fabs(playerFeetY - orbFloorY) <= 32.f;
				muzzleY = y + 64.f;
			}

			if (canFire)
			{
				fireTimer = 0.f;
				float muzzleX = (dirToPlayer < 0) ? (x - 10.f) : (x + 58.f);
				p2_spawn_pipe(muzzleX, muzzleY, dirToPlayer, font, type,
					gameScale, maxPipes, p2PipeCount,
					p2PipeFloats, p2PipeIsOrb,
					p2PipeSprite, p2PipeLabel,
					p2OrbProjectileTexture, p2OrbProjectileLoaded);
			}
			else
			{
				fireTimer = fireInterval;
			}
		}

		p2EnemyFloats[i][0] = x;
		p2EnemyFloats[i][1] = y;
		p2EnemyFloats[i][2] = velX;
		p2EnemyFloats[i][3] = velY;
		p2EnemyFloats[i][5] = orbitAngle;
		p2EnemyInts[i][3] = hp;
		p2EnemyInts[i][4] = facing;
		p2EnemyInts[i][5] = state;
		p2EnemyFloats[i][6] = stateTimer;
		p2EnemyFloats[i][7] = fireTimer;
		*p2EnemyOnGround[i] = onGround;
		p2EnemyInts[i][6] = frame;
		p2EnemyFloats[i][9] = frameTimer;

		if (p2EnemyLabel[i] != 0)
		{
			char code[3];
			char labelBuf[8];
			p2_code(type, code);
			p2_build_label(labelBuf, code, facing);
			(*p2EnemyLabel[i]).setString(labelBuf);
			(*p2EnemyLabel[i]).setPosition(x, y);
		}

		bool escaped = (x < -120.f || x > screenW + 120.f || y > screenH + 160.f);
		if (hp <= 0 || escaped)
		{
			p2_remove_enemy(i, p2EnemyCount,
				p2EnemyInts, p2EnemyFloats, p2EnemyOnGround,
				p2EnemySprite, p2EnemyLabel);
			continue;
		}
		i += 1;
	}
}

void p2_update_pipes(float dt, float screenW, float screenH,
	char** lvl, int rows, int cols, int cellSize, bool electricActive,
	int& p2PipeCount,
	float**& p2PipeFloats, bool**& p2PipeIsOrb,
	Sprite**& p2PipeSprite, Text**& p2PipeLabel)
{
	int i = 0;
	while (i < p2PipeCount)
	{
		p2PipeFloats[i][0] += p2PipeFloats[i][2] * dt;
		p2PipeFloats[i][1] += p2PipeFloats[i][3] * dt;
		p2PipeFloats[i][4] -= dt;

		float px = p2PipeFloats[i][0];
		float py = p2PipeFloats[i][1];
		float pipeSize = (*p2PipeIsOrb[i]) ? 40.f : 18.f;

		if (p2PipeLabel[i] != 0)
			(*p2PipeLabel[i]).setPosition(px, py);
		if (p2PipeSprite[i] != 0)
			(*p2PipeSprite[i]).setPosition(px, py);

		bool hitWall = grenadeHitsLevel(lvl, rows, cols, cellSize,
			px, py, pipeSize, pipeSize, electricActive);

		if (p2PipeFloats[i][4] <= 0.f || hitWall ||
			px < -40.f || px > screenW + 40.f || py > screenH + 40.f)
		{
			p2_remove_pipe(i, p2PipeCount,
				p2PipeFloats, p2PipeIsOrb,
				p2PipeSprite, p2PipeLabel);
			continue;
		}
		i += 1;
	}
}

bool p2_screen_clear(int p2EnemyCount, int* const p2EnemyInts[], int level, int screen)
{
	for (int i = 0; i < p2EnemyCount; i += 1)
	{
		if (p2EnemyInts[i][1] == level && p2EnemyInts[i][2] == screen)
			return false;
	}
	return true;
}

bool p2_screen_spawned(int enemyCount, const int enLevel[], const int enScreen[],
	const int enKind[], const bool enSpawned[], int level, int screen)
{
	const int P2_BRUTE = 7;
	for (int i = 0; i < enemyCount; i += 1)
	{
		if (enLevel[i] == level && enScreen[i] == screen &&
			enKind[i] >= P2_BRUTE && !enSpawned[i])
			return false;
	}
	return true;
}

void initLevelEnemies(int MAX_ENEMIES, float cell_size, float enemyHeight, float screen_x, float screen_y,
	int ENEMY_HP, float insectSpeedX, float insectSpeedY,
	int& enemyCount,
	int enKind[], int enLevel[], int enScreen[],
	bool enAlive[], bool enSpawned[], bool enActive[],
	float enX[], float enY[], float enVelX[], float enVelY[],
	int enDir[], int enStartDir[], bool enOnGround[],
	float enStartX[], float enStartY[], float enDelay[],
	float enPatrolL[], float enPatrolR[], float enRise[],
	int enFrame[], float enFrameTimer[], int enHP[],
	float enPoseTimer[], bool enChasing[], Sprite enSprite[],
	const Texture& crawlerRightTexture, const Texture& jumperAirTexture,
	const Texture insectTextures[], const Texture& shooterIdleTexture,
	const Texture leopardRunTextures[], const Texture warriorPatrolTex[],
	const Texture& fishFallTex)
{
	const int CRAWLER = 0;
	const int JUMPER = 1;
	const int INSECT = 2;
	const int SHOOTER = 3;
	const int LEOPARD = 4;
	const int TRIBAL = 5;
	const int FISH = 6;
	const int P2_BRUTE = 7;
	const int P2_JACK = 8;
	const int P2_RAT = 10;
	const int P2_LEAPER = 11;
	enemyCount = 0;
	for (int i = 0; i < MAX_ENEMIES; i += 1)
	{
		enStartDir[i] = -1;
		enKind[i] = CRAWLER;
		enLevel[i] = 1;
		enScreen[i] = 1;
		enAlive[i] = false;
		enSpawned[i] = false;
		enActive[i] = false;
		enX[i] = 0;
		enY[i] = 0;
		enVelX[i] = 0;
		enVelY[i] = 0;
		enDir[i] = -1;
		enOnGround[i] = true;
		enStartX[i] = 0;
		enStartY[i] = 0;
		enDelay[i] = 0;
		enPatrolL[i] = 0;
		enPatrolR[i] = 0;
		enRise[i] = 0;
		enFrame[i] = 0;
		enFrameTimer[i] = 0;
		enHP[i] = 0;
		enPoseTimer[i] = 0;
		enChasing[i] = false;
	}

	int k = enemyCount++;
	enKind[k] = CRAWLER;
	enStartX[k] = 14 * cell_size;
	enStartY[k] = 12 * cell_size - enemyHeight;
	enDelay[k] = 0.0f;   // spawn delay (seconds)
	enDir[k] = 1;
	enPatrolL[k] = 14 * cell_size;
	enPatrolR[k] = 18 * cell_size;
	enAlive[k] = true;
	enHP[k] = ENEMY_HP;

	k = enemyCount++;
	enKind[k] = JUMPER;
	enStartX[k] = 9 * cell_size;
	enStartY[k] = 10 * cell_size - enemyHeight;
	enDelay[k] = 1.0f;   // spawn delay (seconds)
	enDir[k] = -1;
	enAlive[k] = true;
	enHP[k] = ENEMY_HP;

	k = enemyCount++;
	enKind[k] = JUMPER;
	enStartX[k] = 17 * cell_size;
	enStartY[k] = 10 * cell_size - enemyHeight;
	enDelay[k] = 2.0f;   // spawn delay (seconds)
	enDir[k] = -1;
	enAlive[k] = true;
	enHP[k] = ENEMY_HP;

	//k = enemyCount++;
	//enKind[k] = INSECT;
	//enStartX[k] = screen_x;
	//enStartY[k] = 600;
	//enDelay[k] = 2.0f;   // spawn delay (seconds)
	//enDir[k] = -1;
	//enRise[k] = 192;
	//enVelX[k] = -insectSpeedX;
	//enVelY[k] = -insectSpeedY;
	//enAlive[k] = true;
	//enHP[k] = ENEMY_HP;

	//k = enemyCount++;
	//enKind[k] = INSECT;
	//enStartX[k] = screen_x;
	//enStartY[k] = 520;
	//enDelay[k] = 1.0f;   // spawn delay (seconds)
	//enDir[k] = -1;
	//enRise[k] = 128;
	//enVelX[k] = -insectSpeedX;
	//enVelY[k] = -insectSpeedY;
	//enAlive[k] = true;
	//enHP[k] = ENEMY_HP;

	//Screen 2 enemies
	k = enemyCount++;
	enKind[k] = CRAWLER;
	enScreen[k] = 2;
	enStartX[k] = 10 * cell_size;
	enStartY[k] = 11 * cell_size - enemyHeight;
	enDelay[k] = 1.0f;   // spawn delay (seconds)
	enDir[k] = 1;
	enPatrolL[k] = 7 * cell_size;
	enPatrolR[k] = 15 * cell_size;
	enAlive[k] = true;
	enHP[k] = ENEMY_HP;

	k = enemyCount++;
	enKind[k] = JUMPER;
	enScreen[k] = 2;
	enStartX[k] = 4* cell_size;
	enStartY[k] = 12 * cell_size - enemyHeight;
	enDelay[k] = 0.0f;   // spawn delay (seconds)
	enDir[k] = -1;
	enAlive[k] = true;
	enHP[k] = ENEMY_HP;

	k = enemyCount++;
	enKind[k] = INSECT;
	enScreen[k] = 2;
	enStartX[k] = screen_x;
	enStartY[k] = 580;
	enDelay[k] = 0.0f;   // spawn delay (seconds)
	enDir[k] = -1;
	enRise[k] = 160;
	enVelX[k] = -insectSpeedX;
	enVelY[k] = -insectSpeedY;
	enAlive[k] = true;
	enHP[k] = ENEMY_HP;

	//Screen 3 enemies
	k = enemyCount++;
	enKind[k] = CRAWLER;
	enScreen[k] = 3;
	enStartX[k] = 12 * cell_size;
	enStartY[k] = 11 * cell_size - enemyHeight;
	enDelay[k] = 1.0f;   // spawn delay (seconds)
	enDir[k] = -1;
	enPatrolL[k] = 11 * cell_size;
	enPatrolR[k] = 15 * cell_size;
	enAlive[k] = true;
	enHP[k] = ENEMY_HP;

	k = enemyCount++;
	enKind[k] = JUMPER;
	enScreen[k] = 3;
	enStartX[k] = 9 * cell_size;
	enStartY[k] = 12 * cell_size - enemyHeight;
	enDelay[k] = 0.0f;   // spawn delay (seconds)
	enDir[k] = -1;
	enAlive[k] = true;
	enHP[k] = ENEMY_HP;

	//Screen 4 enemies




	k = enemyCount++;
	enKind[k] = INSECT;
	enScreen[k] = 4;
	enStartX[k] = screen_x;
	enStartY[k] = 720;                    // was 600 -> flies low over the breakable platforms
	enDelay[k] = 0.0f;
	enDir[k] = -1;
	enRise[k] = 150;                      // flies between y=570 and y=720
	enVelX[k] = -insectSpeedX;
	enVelY[k] = -insectSpeedY;
	enAlive[k] = true;
	enHP[k] = ENEMY_HP;

	k = enemyCount++;
	enKind[k] = INSECT;
	enScreen[k] = 4;
	enStartX[k] = screen_x;
	enStartY[k] = 660;                    // was 520
	enDelay[k] = 1.0f;
	enDir[k] = -1;
	enRise[k] = 100;                      // flies between y=560 and y=660
	enVelX[k] = -insectSpeedX;
	enVelY[k] = -insectSpeedY;
	enAlive[k] = true;
	enHP[k] = ENEMY_HP;

	//Screen 5 enemies
	k = enemyCount++;
	enKind[k] = INSECT;
	enScreen[k] = 5;
	enStartX[k] = 9 * cell_size;
	enStartY[k] = 690;
	enDelay[k] = 0.0f;   // spawn delay (seconds)
	enDir[k] = -1;
	enRise[k] = 120;
	enVelX[k] = -insectSpeedX;
	enVelY[k] = -insectSpeedY;
	enAlive[k] = true;
	enHP[k] = ENEMY_HP;

	//Screen 6 enemies
	k = enemyCount++;
	enKind[k] = CRAWLER;
	enScreen[k] = 6;
	enStartX[k] = 11 * cell_size;
	enStartY[k] = 13 * cell_size - enemyHeight;
	enDelay[k] = 0.0f;
	enDir[k] = 1;
	enPatrolL[k] = 10 * cell_size;
	enPatrolR[k] = 13 * cell_size;
	enAlive[k] = true;
	enHP[k] = ENEMY_HP;


	k = enemyCount++;
	enKind[k] = INSECT;
	enScreen[k] = 6;
	enStartX[k] = screen_x;
	enStartY[k] = 600;
	enDelay[k] = 1.0f;   // spawn delay (seconds)
	enDir[k] = -1;
	enRise[k] = 160;
	enVelX[k] = -insectSpeedX;
	enVelY[k] = -insectSpeedY;
	enAlive[k] = true;
	enHP[k] = ENEMY_HP;

	k = enemyCount++;
	enKind[k] = INSECT;
	enScreen[k] = 6;
	enStartX[k] = screen_x;
	enStartY[k] = 520;
	enDelay[k] = 2.5f;   // spawn delay (seconds)
	enDir[k] = -1;
	enRise[k] = 140;
	enVelX[k] = -insectSpeedX;
	enVelY[k] = -insectSpeedY;
	enAlive[k] = true;
	enHP[k] = ENEMY_HP;

	k = enemyCount++;
	enKind[k] = JUMPER;
	enScreen[k] = 6;
	enStartX[k] = 16 * cell_size;
	enStartY[k] = 11 * cell_size - enemyHeight;
	enDelay[k] = 2.0f;
	enDir[k] = -1;
	enAlive[k] = true;
	enHP[k] = ENEMY_HP;

	// ==================== LEVEL 2 ENEMIES ====================
	// Rubric total: 10 Leopards (2/stage), 4 Green Shooters (Stages 2-5), 8 Tribal Warriors (1, 2, 2, 2, 1)

	// Level 2 - Stage 1 (2 Leopards, 0 Shooters, 1 Tribal Warrior)
	k = enemyCount++;
	enKind[k] = TRIBAL;
	enLevel[k] = 2;
	enScreen[k] = 1;
	enStartX[k] = 10 * cell_size;
	enStartY[k] = 12 * cell_size - enemyHeight;
	enDelay[k] = 1.0f;
	enDir[k] = -1;
	enAlive[k] = true;
	enHP[k] = ENEMY_HP;

	k = enemyCount++;
	enKind[k] = LEOPARD;
	enLevel[k] = 2;
	enScreen[k] = 1;
	enStartX[k] = 13 * cell_size;
	enStartY[k] = 12 * cell_size - enemyHeight;
	enDelay[k] = 1.5f;
	enDir[k] = -1;
	enAlive[k] = true;
	enHP[k] = ENEMY_HP;

	k = enemyCount++;
	enKind[k] = LEOPARD;
	enLevel[k] = 2;
	enScreen[k] = 1;
	enStartX[k] = 16 * cell_size;
	enStartY[k] = 12 * cell_size - enemyHeight;
	enDelay[k] = 3.5f;
	enDir[k] = -1;
	enAlive[k] = true;
	enHP[k] = ENEMY_HP;

	// Level 2 - Stage 2 (2 Leopards, 1 Green Shooter, 2 Tribal Warriors)
	k = enemyCount++;
	enKind[k] = TRIBAL;
	enLevel[k] = 2;
	enScreen[k] = 2;
	enStartX[k] = 6 * cell_size;
	enStartY[k] = 12 * cell_size - enemyHeight;
	enDelay[k] = 0.8f;
	enDir[k] = -1;
	enAlive[k] = true;
	enHP[k] = ENEMY_HP;

	k = enemyCount++;
	enKind[k] = SHOOTER;
	enLevel[k] = 2;
	enScreen[k] = 2;
	enStartX[k] = 14 * cell_size;
	enStartY[k] = 9 * cell_size - enemyHeight;   // atop Chains ('C') at row 9, cols 13-15
	enDelay[k] = 1.0f;
	enDir[k] = -1;
	enAlive[k] = true;
	enHP[k] = ENEMY_HP;

	k = enemyCount++;
	enKind[k] = LEOPARD;
	enLevel[k] = 2;
	enScreen[k] = 2;
	enStartX[k] = 12 * cell_size;
	enStartY[k] = 12 * cell_size - enemyHeight;
	enDelay[k] = 1.5f;
	enDir[k] = -1;
	enAlive[k] = true;
	enHP[k] = ENEMY_HP;

	k = enemyCount++;
	enKind[k] = TRIBAL;
	enLevel[k] = 2;
	enScreen[k] = 2;
	enStartX[k] = 14 * cell_size;
	enStartY[k] = 12 * cell_size - enemyHeight;
	enDelay[k] = 2.0f;
	enDir[k] = -1;
	enAlive[k] = true;
	enHP[k] = ENEMY_HP;

	k = enemyCount++;
	enKind[k] = LEOPARD;
	enLevel[k] = 2;
	enScreen[k] = 2;
	enStartX[k] = 16 * cell_size;
	enStartY[k] = 12 * cell_size - enemyHeight;
	enDelay[k] = 3.5f;
	enDir[k] = -1;
	enAlive[k] = true;
	enHP[k] = ENEMY_HP;

	// Level 2 - Stage 3 (2 Leopards, 1 Green Shooter, 2 Tribal Warriors)
	k = enemyCount++;
	enKind[k] = TRIBAL;
	enLevel[k] = 2;
	enScreen[k] = 3;
	enStartX[k] = 6 * cell_size;
	enStartY[k] = 7 * cell_size - enemyHeight;   // upper left steel ledge
	enDelay[k] = 0.8f;
	enDir[k] = -1;
	enAlive[k] = true;
	enHP[k] = ENEMY_HP;

	k = enemyCount++;
	enKind[k] = SHOOTER;
	enLevel[k] = 2;
	enScreen[k] = 3;
	enStartX[k] = 14 * cell_size;
	enStartY[k] = 9 * cell_size - enemyHeight;   // atop Chains ('C') at row 9, cols 13-15
	enDelay[k] = 1.0f;
	enDir[k] = -1;
	enAlive[k] = true;
	enHP[k] = ENEMY_HP;

	k = enemyCount++;
	enKind[k] = TRIBAL;
	enLevel[k] = 2;
	enScreen[k] = 3;
	enStartX[k] = 8 * cell_size;
	enStartY[k] = 9 * cell_size - enemyHeight;   // mid steel ledge
	enDelay[k] = 1.2f;
	enDir[k] = -1;
	enAlive[k] = true;
	enHP[k] = ENEMY_HP;

	k = enemyCount++;
	enKind[k] = LEOPARD;
	enLevel[k] = 2;
	enScreen[k] = 3;
	enStartX[k] = 5 * cell_size;
	enStartY[k] = 9 * cell_size - enemyHeight;   // mid steel ledge -> leaps onto lower floor
	enDelay[k] = 2.0f;
	enDir[k] = 1;
	enAlive[k] = true;
	enHP[k] = ENEMY_HP;

	k = enemyCount++;
	enKind[k] = LEOPARD;
	enLevel[k] = 2;
	enScreen[k] = 3;
	enStartX[k] = 16 * cell_size;
	enStartY[k] = 12 * cell_size - enemyHeight;  // lower right steel floor
	enDelay[k] = 3.0f;
	enDir[k] = -1;
	enAlive[k] = true;
	enHP[k] = ENEMY_HP;

	// Level 2 - Stage 4 (2 Leopards, 1 Green Shooter, 2 Tribal Warriors)
	k = enemyCount++;
	enKind[k] = TRIBAL;
	enLevel[k] = 2;
	enScreen[k] = 4;
	enStartX[k] = 8 * cell_size;
	enStartY[k] = 12 * cell_size - enemyHeight;  // central steel floor
	enDelay[k] = 1.0f;
	enDir[k] = -1;
	enAlive[k] = true;
	enHP[k] = ENEMY_HP;

	k = enemyCount++;
	enKind[k] = SHOOTER;
	enLevel[k] = 2;
	enScreen[k] = 4;
	enStartX[k] = 9 * cell_size;
	enStartY[k] = 9 * cell_size - enemyHeight;   // atop Chains ('C') at row 9, cols 8-10
	enDelay[k] = 1.0f;
	enDir[k] = -1;
	enAlive[k] = true;
	enHP[k] = ENEMY_HP;

	k = enemyCount++;
	enKind[k] = LEOPARD;
	enLevel[k] = 2;
	enScreen[k] = 4;
	enStartX[k] = 12 * cell_size;
	enStartY[k] = 12 * cell_size - enemyHeight;  // central steel floor
	enDelay[k] = 1.5f;
	enDir[k] = -1;
	enAlive[k] = true;
	enHP[k] = ENEMY_HP;

	k = enemyCount++;
	enKind[k] = TRIBAL;
	enLevel[k] = 2;
	enScreen[k] = 4;
	enStartX[k] = 15 * cell_size;
	enStartY[k] = 7 * cell_size - enemyHeight;   // high right steel ledge
	enDelay[k] = 1.5f;
	enDir[k] = -1;
	enAlive[k] = true;
	enHP[k] = ENEMY_HP;

	k = enemyCount++;
	enKind[k] = LEOPARD;
	enLevel[k] = 2;
	enScreen[k] = 4;
	enStartX[k] = 16 * cell_size;
	enStartY[k] = 7 * cell_size - enemyHeight;   // high right steel ledge -> leaps onto central floor
	enDelay[k] = 2.8f;
	enDir[k] = -1;
	enAlive[k] = true;
	enHP[k] = ENEMY_HP;

	// Level 2 - Stage 5 (2 Leopards, 1 Green Shooter, 1 Tribal Warrior)
	k = enemyCount++;
	enKind[k] = TRIBAL;
	enLevel[k] = 2;
	enScreen[k] = 5;
	enStartX[k] = 9 * cell_size;
	enStartY[k] = 12 * cell_size - enemyHeight;  // main steel floor
	enDelay[k] = 1.0f;
	enDir[k] = -1;
	enAlive[k] = true;
	enHP[k] = ENEMY_HP;

	k = enemyCount++;
	enKind[k] = SHOOTER;
	enLevel[k] = 2;
	enScreen[k] = 5;
	enStartX[k] = 11 * cell_size;
	enStartY[k] = 10 * cell_size - enemyHeight;  // atop Container ('K') at row 10, cols 10-12
	enDelay[k] = 1.0f;
	enDir[k] = -1;
	enAlive[k] = true;
	enHP[k] = ENEMY_HP;

	k = enemyCount++;
	enKind[k] = LEOPARD;
	enLevel[k] = 2;
	enScreen[k] = 5;
	enStartX[k] = 12 * cell_size;
	enStartY[k] = 12 * cell_size - enemyHeight;  // main steel floor
	enDelay[k] = 1.5f;
	enDir[k] = -1;
	enAlive[k] = true;
	enHP[k] = ENEMY_HP;

	k = enemyCount++;
	enKind[k] = LEOPARD;
	enLevel[k] = 2;
	enScreen[k] = 5;
	enStartX[k] = 16 * cell_size;
	enStartY[k] = 8 * cell_size - enemyHeight;   // high right exit ledge -> leaps onto main floor
	enDelay[k] = 3.2f;
	enDir[k] = -1;
	enAlive[k] = true;
	enHP[k] = ENEMY_HP;

	// ==================== LEVEL 3 ENEMIES ====================
	// Rubric total: 10 Flying Fish (Jungle Stages 4 & 6 only), 8 Tribal Warriors, 10 Leopards, 7 Flying Insects, 5 Blue Jumpers

	// Level 3 - Stage 1 (Cavern Cliff & Waterfall: 1 Tribal, 2 Leopards, 2 Insects, 1 Jumper)
	k = enemyCount++;
	enKind[k] = TRIBAL;
	enLevel[k] = 3;
	enScreen[k] = 1;
	enStartX[k] = 5 * cell_size;
	enStartY[k] = 6 * cell_size - enemyHeight;   // upper cliff top (cols 0-6)
	enDelay[k] = 1.0f;
	enDir[k] = -1;
	enAlive[k] = true;
	enHP[k] = ENEMY_HP;

	k = enemyCount++;
	enKind[k] = JUMPER;
	enLevel[k] = 3;
	enScreen[k] = 1;
	enStartX[k] = 10 * cell_size;
	enStartY[k] = 9 * cell_size - enemyHeight;   // lower cliff step before waterfall (cols 9-11)
	enDelay[k] = 1.2f;
	enDir[k] = -1;
	enAlive[k] = true;
	enHP[k] = ENEMY_HP;

	k = enemyCount++;
	enKind[k] = LEOPARD;
	enLevel[k] = 3;
	enScreen[k] = 1;
	enStartX[k] = 9 * cell_size;
	enStartY[k] = 9 * cell_size - enemyHeight;   // leaps across waterfall chasm onto exit ledge
	enDelay[k] = 1.5f;
	enDir[k] = 1;
	enAlive[k] = true;
	enHP[k] = ENEMY_HP;

	k = enemyCount++;
	enKind[k] = INSECT;
	enLevel[k] = 3;
	enScreen[k] = 1;
	enStartX[k] = screen_x;
	enStartY[k] = 440;
	enDelay[k] = 1.5f;
	enDir[k] = -1;
	enRise[k] = 160;
	enVelX[k] = -insectSpeedX;
	enVelY[k] = -insectSpeedY;
	enAlive[k] = true;
	enHP[k] = ENEMY_HP;

	k = enemyCount++;
	enKind[k] = LEOPARD;
	enLevel[k] = 3;
	enScreen[k] = 1;
	enStartX[k] = 16 * cell_size;
	enStartY[k] = 10 * cell_size - enemyHeight;  // right exit ledge (cols 15-17)
	enDelay[k] = 2.5f;
	enDir[k] = -1;
	enAlive[k] = true;
	enHP[k] = ENEMY_HP;

	k = enemyCount++;
	enKind[k] = INSECT;
	enLevel[k] = 3;
	enScreen[k] = 1;
	enStartX[k] = screen_x;
	enStartY[k] = 560;
	enDelay[k] = 3.5f;
	enDir[k] = -1;
	enRise[k] = 140;
	enVelX[k] = -insectSpeedX;
	enVelY[k] = -insectSpeedY;
	enAlive[k] = true;
	enHP[k] = ENEMY_HP;

	// Level 3 - Stage 2 (Cavern Floor & Destructible Rock Wall: 2 Tribals, 2 Leopards, 1 Insect, 2 Jumpers)
	k = enemyCount++;
	enKind[k] = TRIBAL;
	enLevel[k] = 3;
	enScreen[k] = 2;
	enStartX[k] = 6 * cell_size;
	enStartY[k] = 9 * cell_size - enemyHeight;   // front cavern arena (cols 3-9)
	enDelay[k] = 0.8f;
	enDir[k] = -1;
	enAlive[k] = true;
	enHP[k] = ENEMY_HP;

	k = enemyCount++;
	enKind[k] = JUMPER;
	enLevel[k] = 3;
	enScreen[k] = 2;
	enStartX[k] = 8 * cell_size;
	enStartY[k] = 9 * cell_size - enemyHeight;   // front cavern arena
	enDelay[k] = 1.2f;
	enDir[k] = -1;
	enAlive[k] = true;
	enHP[k] = ENEMY_HP;

	k = enemyCount++;
	enKind[k] = LEOPARD;
	enLevel[k] = 3;
	enScreen[k] = 2;
	enStartX[k] = 9 * cell_size;
	enStartY[k] = 9 * cell_size - enemyHeight;   // front cavern arena
	enDelay[k] = 1.8f;
	enDir[k] = -1;
	enAlive[k] = true;
	enHP[k] = ENEMY_HP;

	k = enemyCount++;
	enKind[k] = INSECT;
	enLevel[k] = 3;
	enScreen[k] = 2;
	enStartX[k] = screen_x;
	enStartY[k] = 500;
	enDelay[k] = 2.0f;
	enDir[k] = -1;
	enRise[k] = 150;
	enVelX[k] = -insectSpeedX;
	enVelY[k] = -insectSpeedY;
	enAlive[k] = true;
	enHP[k] = ENEMY_HP;

	k = enemyCount++;
	enKind[k] = TRIBAL;
	enLevel[k] = 3;
	enScreen[k] = 2;
	enStartX[k] = 15 * cell_size;
	enStartY[k] = 9 * cell_size - enemyHeight;   // back chamber behind destructible wall (cols 14-17)
	enDelay[k] = 1.0f;
	enDir[k] = -1;
	enAlive[k] = true;
	enHP[k] = ENEMY_HP;

	k = enemyCount++;
	enKind[k] = JUMPER;
	enLevel[k] = 3;
	enScreen[k] = 2;
	enStartX[k] = 16 * cell_size;
	enStartY[k] = 9 * cell_size - enemyHeight;   // back chamber
	enDelay[k] = 1.8f;
	enDir[k] = -1;
	enAlive[k] = true;
	enHP[k] = ENEMY_HP;

	k = enemyCount++;
	enKind[k] = LEOPARD;
	enLevel[k] = 3;
	enScreen[k] = 2;
	enStartX[k] = 17 * cell_size;
	enStartY[k] = 9 * cell_size - enemyHeight;   // back chamber
	enDelay[k] = 2.8f;
	enDir[k] = -1;
	enAlive[k] = true;
	enHP[k] = ENEMY_HP;

	// Level 3 - Stage 3 (Giant Waterfall Crossing: 1 Tribal, 1 Leopard, 3 Insects)
	k = enemyCount++;
	enKind[k] = INSECT;
	enLevel[k] = 3;
	enScreen[k] = 3;
	enStartX[k] = screen_x;
	enStartY[k] = 560;
	enDelay[k] = 1.0f;
	enDir[k] = -1;
	enRise[k] = 150;
	enVelX[k] = -insectSpeedX;
	enVelY[k] = -insectSpeedY;
	enAlive[k] = true;
	enHP[k] = ENEMY_HP;

	k = enemyCount++;
	enKind[k] = TRIBAL;
	enLevel[k] = 3;
	enScreen[k] = 3;
	enStartX[k] = 14 * cell_size;
	enStartY[k] = 7 * cell_size - enemyHeight;   // upper exit ledge (cols 13-17)
	enDelay[k] = 1.0f;
	enDir[k] = -1;
	enAlive[k] = true;
	enHP[k] = ENEMY_HP;

	k = enemyCount++;
	enKind[k] = LEOPARD;
	enLevel[k] = 3;
	enScreen[k] = 3;
	enStartX[k] = 16 * cell_size;
	enStartY[k] = 7 * cell_size - enemyHeight;   // upper exit ledge
	enDelay[k] = 2.2f;
	enDir[k] = -1;
	enAlive[k] = true;
	enHP[k] = ENEMY_HP;

	k = enemyCount++;
	enKind[k] = INSECT;
	enLevel[k] = 3;
	enScreen[k] = 3;
	enStartX[k] = screen_x;
	enStartY[k] = 460;
	enDelay[k] = 2.5f;
	enDir[k] = -1;
	enRise[k] = 160;
	enVelX[k] = -insectSpeedX;
	enVelY[k] = -insectSpeedY;
	enAlive[k] = true;
	enHP[k] = ENEMY_HP;

	k = enemyCount++;
	enKind[k] = INSECT;
	enLevel[k] = 3;
	enScreen[k] = 3;
	enStartX[k] = screen_x;
	enStartY[k] = 380;
	enDelay[k] = 4.0f;
	enDir[k] = -1;
	enRise[k] = 140;
	enVelX[k] = -insectSpeedX;
	enVelY[k] = -insectSpeedY;
	enAlive[k] = true;
	enHP[k] = ENEMY_HP;

	// Level 3 - Stage 4 (Jungle Riverbank & Vine Swing: 5 Fish in water chasm, 1 Tribal, 1 Leopard, 1 Insect)
	k = enemyCount++;
	enKind[k] = FISH;
	enLevel[k] = 3;
	enScreen[k] = 4;
	enStartX[k] = 8 * cell_size;                 // water chasm (cols 8-12)
	enStartY[k] = screen_y;
	enRise[k] = 560;
	enPatrolL[k] = 0.4f;
	enDelay[k] = 0.6f;
	enDir[k] = -1;
	enAlive[k] = true;
	enHP[k] = ENEMY_HP;

	k = enemyCount++;
	enKind[k] = FISH;
	enLevel[k] = 3;
	enScreen[k] = 4;
	enStartX[k] = 10 * cell_size;
	enStartY[k] = screen_y;
	enRise[k] = 640;
	enPatrolL[k] = 0.5f;
	enDelay[k] = 1.8f;
	enDir[k] = -1;
	enAlive[k] = true;
	enHP[k] = ENEMY_HP;

	k = enemyCount++;
	enKind[k] = FISH;
	enLevel[k] = 3;
	enScreen[k] = 4;
	enStartX[k] = 12 * cell_size;
	enStartY[k] = screen_y;
	enRise[k] = 540;
	enPatrolL[k] = 0.5f;
	enDelay[k] = 3.0f;
	enDir[k] = -1;
	enAlive[k] = true;
	enHP[k] = ENEMY_HP;

	k = enemyCount++;
	enKind[k] = FISH;
	enLevel[k] = 3;
	enScreen[k] = 4;
	enStartX[k] = 9 * cell_size;
	enStartY[k] = screen_y;
	enRise[k] = 600;
	enPatrolL[k] = 0.5f;
	enDelay[k] = 4.2f;
	enDir[k] = -1;
	enAlive[k] = true;
	enHP[k] = ENEMY_HP;

	k = enemyCount++;
	enKind[k] = FISH;
	enLevel[k] = 3;
	enScreen[k] = 4;
	enStartX[k] = 11 * cell_size;
	enStartY[k] = screen_y;
	enRise[k] = 580;
	enPatrolL[k] = 0.5f;
	enDelay[k] = 5.4f;
	enDir[k] = -1;
	enAlive[k] = true;
	enHP[k] = ENEMY_HP;

	k = enemyCount++;
	enKind[k] = TRIBAL;
	enLevel[k] = 3;
	enScreen[k] = 4;
	enStartX[k] = 14 * cell_size;
	enStartY[k] = 11 * cell_size - enemyHeight;  // right jungle bank landing zone (cols 13-14)
	enDelay[k] = 1.0f;
	enDir[k] = -1;
	enAlive[k] = true;
	enHP[k] = ENEMY_HP;

	k = enemyCount++;
	enKind[k] = LEOPARD;
	enLevel[k] = 3;
	enScreen[k] = 4;
	enStartX[k] = 17 * cell_size;
	enStartY[k] = 11 * cell_size - enemyHeight;  // right bank behind breakable vines (cols 16-17)
	enDelay[k] = 1.8f;
	enDir[k] = -1;
	enAlive[k] = true;
	enHP[k] = ENEMY_HP;

	k = enemyCount++;
	enKind[k] = INSECT;
	enLevel[k] = 3;
	enScreen[k] = 4;
	enStartX[k] = screen_x;
	enStartY[k] = 480;
	enDelay[k] = 2.2f;
	enDir[k] = -1;
	enRise[k] = 150;
	enVelX[k] = -insectSpeedX;
	enVelY[k] = -insectSpeedY;
	enAlive[k] = true;
	enHP[k] = ENEMY_HP;

	// Level 3 - Stage 5 (Jungle Canopy & Breakable Vine Wall: 2 Tribals, 3 Leopards, 1 Jumper)
	k = enemyCount++;
	enKind[k] = TRIBAL;
	enLevel[k] = 3;
	enScreen[k] = 5;
	enStartX[k] = 6 * cell_size;
	enStartY[k] = 12 * cell_size - enemyHeight;  // front jungle floor (cols 0-9)
	enDelay[k] = 0.8f;
	enDir[k] = -1;
	enAlive[k] = true;
	enHP[k] = ENEMY_HP;

	k = enemyCount++;
	enKind[k] = LEOPARD;
	enLevel[k] = 3;
	enScreen[k] = 5;
	enStartX[k] = 8 * cell_size;
	enStartY[k] = 12 * cell_size - enemyHeight;  // front jungle floor
	enDelay[k] = 1.5f;
	enDir[k] = -1;
	enAlive[k] = true;
	enHP[k] = ENEMY_HP;

	k = enemyCount++;
	enKind[k] = LEOPARD;
	enLevel[k] = 3;
	enScreen[k] = 5;
	enStartX[k] = 9 * cell_size;
	enStartY[k] = 12 * cell_size - enemyHeight;  // front jungle floor second wave
	enDelay[k] = 3.2f;
	enDir[k] = -1;
	enAlive[k] = true;
	enHP[k] = ENEMY_HP;

	k = enemyCount++;
	enKind[k] = TRIBAL;
	enLevel[k] = 3;
	enScreen[k] = 5;
	enStartX[k] = 14 * cell_size;
	enStartY[k] = 12 * cell_size - enemyHeight;  // back jungle floor behind vine wall (cols 13-17)
	enDelay[k] = 1.0f;
	enDir[k] = -1;
	enAlive[k] = true;
	enHP[k] = ENEMY_HP;

	k = enemyCount++;
	enKind[k] = JUMPER;
	enLevel[k] = 3;
	enScreen[k] = 5;
	enStartX[k] = 15 * cell_size;
	enStartY[k] = 12 * cell_size - enemyHeight;  // back jungle floor
	enDelay[k] = 1.6f;
	enDir[k] = -1;
	enAlive[k] = true;
	enHP[k] = ENEMY_HP;

	k = enemyCount++;
	enKind[k] = LEOPARD;
	enLevel[k] = 3;
	enScreen[k] = 5;
	enStartX[k] = 17 * cell_size;
	enStartY[k] = 12 * cell_size - enemyHeight;  // back jungle floor
	enDelay[k] = 2.5f;
	enDir[k] = -1;
	enAlive[k] = true;
	enHP[k] = ENEMY_HP;

	// Level 3 - Stage 6 (Jungle Island, Vine Swing & Stump Exit: 5 Fish in water gap, 1 Tribal, 1 Leopard, 1 Jumper)
	k = enemyCount++;
	enKind[k] = FISH;
	enLevel[k] = 3;
	enScreen[k] = 6;
	enStartX[k] = 5 * cell_size;                 // water gap (cols 5-8)
	enStartY[k] = screen_y;
	enRise[k] = 560;
	enPatrolL[k] = 0.4f;
	enDelay[k] = 0.6f;
	enDir[k] = -1;
	enAlive[k] = true;
	enHP[k] = ENEMY_HP;

	k = enemyCount++;
	enKind[k] = FISH;
	enLevel[k] = 3;
	enScreen[k] = 6;
	enStartX[k] = 7 * cell_size;
	enStartY[k] = screen_y;
	enRise[k] = 620;
	enPatrolL[k] = 0.5f;
	enDelay[k] = 1.8f;
	enDir[k] = -1;
	enAlive[k] = true;
	enHP[k] = ENEMY_HP;

	k = enemyCount++;
	enKind[k] = FISH;
	enLevel[k] = 3;
	enScreen[k] = 6;
	enStartX[k] = 6 * cell_size;
	enStartY[k] = screen_y;
	enRise[k] = 580;
	enPatrolL[k] = 0.5f;
	enDelay[k] = 3.0f;
	enDir[k] = -1;
	enAlive[k] = true;
	enHP[k] = ENEMY_HP;

	k = enemyCount++;
	enKind[k] = FISH;
	enLevel[k] = 3;
	enScreen[k] = 6;
	enStartX[k] = 8 * cell_size;
	enStartY[k] = screen_y;
	enRise[k] = 640;
	enPatrolL[k] = 0.5f;
	enDelay[k] = 4.2f;
	enDir[k] = -1;
	enAlive[k] = true;
	enHP[k] = ENEMY_HP;

	k = enemyCount++;
	enKind[k] = FISH;
	enLevel[k] = 3;
	enScreen[k] = 6;
	enStartX[k] = 5 * cell_size;
	enStartY[k] = screen_y;
	enRise[k] = 600;
	enPatrolL[k] = 0.5f;
	enDelay[k] = 5.4f;
	enDir[k] = -1;
	enAlive[k] = true;
	enHP[k] = ENEMY_HP;

	k = enemyCount++;
	enKind[k] = TRIBAL;
	enLevel[k] = 3;
	enScreen[k] = 6;
	enStartX[k] = 11 * cell_size;
	enStartY[k] = 10 * cell_size - enemyHeight;  // central raised grassy island (cols 9-13)
	enDelay[k] = 1.0f;
	enDir[k] = -1;
	enAlive[k] = true;
	enHP[k] = ENEMY_HP;

	k = enemyCount++;
	enKind[k] = JUMPER;
	enLevel[k] = 3;
	enScreen[k] = 6;
	enStartX[k] = 13 * cell_size;
	enStartY[k] = 10 * cell_size - enemyHeight;  // central raised grassy island
	enDelay[k] = 1.8f;
	enDir[k] = -1;
	enAlive[k] = true;
	enHP[k] = ENEMY_HP;

	k = enemyCount++;
	enKind[k] = LEOPARD;
	enLevel[k] = 3;
	enScreen[k] = 6;
	enStartX[k] = 16 * cell_size;
	enStartY[k] = 11 * cell_size - enemyHeight;  // lower right bank before stump exit (cols 14-17)
	enDelay[k] = 2.2f;
	enDir[k] = -1;
	enAlive[k] = true;
	enHP[k] = ENEMY_HP;

	// ==================== PHASE 2 ENEMIES (Level 0 = 4, Level X = 5) ====================
	// Phase 2 Level 0 tutorial enemies (screen 1)
	k = enemyCount++;
	enKind[k] = P2_BRUTE;
	enLevel[k] = 4;
	enScreen[k] = 1;
	enStartX[k] = 12 * cell_size;
	enStartY[k] = 13 * cell_size - enemyHeight;
	enDir[k] = -1;
	enAlive[k] = true;
	enHP[k] = ENEMY_HP;

	k = enemyCount++;
	enKind[k] = P2_JACK;
	enLevel[k] = 4;
	enScreen[k] = 1;
	enStartX[k] = 15 * cell_size;
	enStartY[k] = 13 * cell_size - enemyHeight;
	enDir[k] = -1;
	enAlive[k] = true;
	enHP[k] = ENEMY_HP;

	// Phase 2 Level 0 tutorial enemies (screen 2)
	k = enemyCount++;
	enKind[k] = P2_RAT;
	enLevel[k] = 4;
	enScreen[k] = 2;
	enStartX[k] = 8 * cell_size;
	enStartY[k] = 13 * cell_size - enemyHeight;
	enDir[k] = -1;
	enAlive[k] = true;
	enHP[k] = ENEMY_HP;

	k = enemyCount++;
	enKind[k] = P2_LEAPER;
	enLevel[k] = 4;
	enScreen[k] = 2;
	enStartX[k] = 11 * cell_size;
	enStartY[k] = 13 * cell_size - enemyHeight;
	enDir[k] = -1;
	enAlive[k] = true;
	enHP[k] = ENEMY_HP;

	k = enemyCount++;
	enKind[k] = P2_BRUTE;
	enLevel[k] = 4;
	enScreen[k] = 2;
	enStartX[k] = 14 * cell_size;
	enStartY[k] = 13 * cell_size - enemyHeight;
	enDir[k] = -1;
	enAlive[k] = true;
	enHP[k] = ENEMY_HP;

	// Level X Bio-Tech Lab (enLevel = 5) uses pure runtime dynamic spawning with no pre-filled static array entries.



	for (int i = 0; i < enemyCount; i += 1)
	{
		enStartDir[i] = enDir[i];
		if (enKind[i] == CRAWLER)
			enSprite[i].setTexture(crawlerRightTexture);
		else if (enKind[i] == JUMPER)
			enSprite[i].setTexture(jumperAirTexture);
		else if (enKind[i] == INSECT)
			enSprite[i].setTexture(insectTextures[0]);
		else if (enKind[i] == SHOOTER)
			enSprite[i].setTexture(shooterIdleTexture);
		else if (enKind[i] == LEOPARD)
			enSprite[i].setTexture(leopardRunTextures[0]);
		else if (enKind[i] == TRIBAL)
			enSprite[i].setTexture(warriorPatrolTex[0]);
		else if (enKind[i] == FISH)
			enSprite[i].setTexture(fishFallTex);
	}
}

void resetPhase1SpecialEnemies(int enemyCount, const int enKind[],
	float enPoseTimer[], bool enChasing[], float enVelY[], Sprite enSprite[],
	const Texture& shooterIdleTexture, const Texture leopardRunTextures[],
	const Texture warriorPatrolTex[], const Texture& fishFallTex)
{
	const int SHOOTER = 3;
	const int LEOPARD = 4;
	const int TRIBAL = 5;
	const int FISH = 6;
	for (int i = 0; i < enemyCount; i += 1)
	{
		enPoseTimer[i] = 0.f;
		enChasing[i] = false;
		if (enKind[i] == SHOOTER)
		{
			enSprite[i].setTexture(shooterIdleTexture);
		}
		else if (enKind[i] == LEOPARD)
		{
			enVelY[i] = 0.f;
			enSprite[i].setTexture(leopardRunTextures[0]);
		}
		else if (enKind[i] == TRIBAL)
		{
			enVelY[i] = 0.f;
			enSprite[i].setTexture(warriorPatrolTex[0]);
		}
		else if (enKind[i] == FISH)
		{
			enVelY[i] = 0.f;
			enSprite[i].setTexture(fishFallTex);
		}
	}
}

void resetPlayerTransitionState(float player_y, float& offset_y, float& velocityY,
	bool& onGround, bool& wasAirborne, bool& isCrouching, int& facingDir,
	bool& onLadder, bool& onVine, int& activeVineCol, float& vineSwingOffset,
	int& ladderClimbFrame, float& ladderClimbElapsed,
	bool& ladderShootActive, int& ladderShootFrame, float& ladderShootElapsed,
	bool& attackActive, bool& attackHitDone, int& attackFrame, float& attackElapsed,
	bool& shotActive, float& shotTraveled, bool& grenadeActive,
	bool& playerKnockbackActive, float& playerKnockbackTimer, int& playerKnockbackDirection,
	bool landedOnGround)
{
	offset_y = player_y;
	velocityY = 0.f;
	onGround = landedOnGround;
	wasAirborne = false;
	isCrouching = false;
	facingDir = 1;
	onLadder = false;
	onVine = false;
	activeVineCol = -1;
	vineSwingOffset = 0.f;
	ladderClimbFrame = 0;
	ladderClimbElapsed = 0.f;
	ladderShootActive = false;
	ladderShootFrame = 0;
	ladderShootElapsed = 0.f;
	attackActive = false;
	attackHitDone = true;
	attackFrame = 0;
	attackElapsed = 0.f;
	shotActive = false;
	shotTraveled = 0.f;
	grenadeActive = false;
	playerKnockbackActive = false;
	playerKnockbackTimer = 0.f;
	playerKnockbackDirection = 0;
}

int updatePauseMenu(RenderWindow& window, Clock& stepClock,
	bool& paused, int& pauseSelection, bool& cheatEntryActive,
	char cheatInput[], int& cheatInputLen, int cheatMaxLen, bool cheatKeyHeld[37],
	char pauseMessage[], int pauseMessageMaxLen,
	bool& pKeyHeld, bool& pauseUpHeld, bool& pauseDownHeld,
	bool& pauseEnterHeld, bool& pauseEscHeld)
{
	// Return codes: 0 = none, 1 = load saved state, 2 = submit cheat code
	int action = 0;
	bool pPressed = Keyboard::isKeyPressed(Keyboard::P);
	bool pauseUpPressed = Keyboard::isKeyPressed(Keyboard::Up);
	bool pauseDownPressed = Keyboard::isKeyPressed(Keyboard::Down);
	bool pauseEnterPressed = Keyboard::isKeyPressed(Keyboard::Enter);
	bool pauseEscPressed = Keyboard::isKeyPressed(Keyboard::Escape);

	if (paused && cheatEntryActive)
	{
		if (pauseEscPressed && !pauseEscHeld)
		{
			cheatEntryActive = false;
			cheatInputLen = 0;
			cheatInput[0] = '\0';
			pauseMessage[0] = '\0';
		}
		else if (pauseEnterPressed && !pauseEnterHeld)
		{
			action = 2;
		}
		else
		{
			// Poll A-Z, 0-9, BackSpace via Keyboard::isKeyPressed only
			bool keys[37] = {
				Keyboard::isKeyPressed(Keyboard::A), Keyboard::isKeyPressed(Keyboard::B),
				Keyboard::isKeyPressed(Keyboard::C), Keyboard::isKeyPressed(Keyboard::D),
				Keyboard::isKeyPressed(Keyboard::E), Keyboard::isKeyPressed(Keyboard::F),
				Keyboard::isKeyPressed(Keyboard::G), Keyboard::isKeyPressed(Keyboard::H),
				Keyboard::isKeyPressed(Keyboard::I), Keyboard::isKeyPressed(Keyboard::J),
				Keyboard::isKeyPressed(Keyboard::K), Keyboard::isKeyPressed(Keyboard::L),
				Keyboard::isKeyPressed(Keyboard::M), Keyboard::isKeyPressed(Keyboard::N),
				Keyboard::isKeyPressed(Keyboard::O), Keyboard::isKeyPressed(Keyboard::P),
				Keyboard::isKeyPressed(Keyboard::Q), Keyboard::isKeyPressed(Keyboard::R),
				Keyboard::isKeyPressed(Keyboard::S), Keyboard::isKeyPressed(Keyboard::T),
				Keyboard::isKeyPressed(Keyboard::U), Keyboard::isKeyPressed(Keyboard::V),
				Keyboard::isKeyPressed(Keyboard::W), Keyboard::isKeyPressed(Keyboard::X),
				Keyboard::isKeyPressed(Keyboard::Y), Keyboard::isKeyPressed(Keyboard::Z),
				Keyboard::isKeyPressed(Keyboard::Num0), Keyboard::isKeyPressed(Keyboard::Num1),
				Keyboard::isKeyPressed(Keyboard::Num2), Keyboard::isKeyPressed(Keyboard::Num3),
				Keyboard::isKeyPressed(Keyboard::Num4), Keyboard::isKeyPressed(Keyboard::Num5),
				Keyboard::isKeyPressed(Keyboard::Num6), Keyboard::isKeyPressed(Keyboard::Num7),
				Keyboard::isKeyPressed(Keyboard::Num8), Keyboard::isKeyPressed(Keyboard::Num9),
				Keyboard::isKeyPressed(Keyboard::BackSpace)
			};
			for (int k = 0; k < 26; k += 1)
			{
				if (keys[k] && !cheatKeyHeld[k] && cheatInputLen < cheatMaxLen - 1)
				{
					cheatInput[cheatInputLen] = static_cast<char>('A' + k);
					cheatInputLen += 1;
					cheatInput[cheatInputLen] = '\0';
				}
				cheatKeyHeld[k] = keys[k];
			}
			for (int d = 0; d < 10; d += 1)
			{
				int idx = 26 + d;
				if (keys[idx] && !cheatKeyHeld[idx] && cheatInputLen < cheatMaxLen - 1)
				{
					cheatInput[cheatInputLen] = static_cast<char>('0' + d);
					cheatInputLen += 1;
					cheatInput[cheatInputLen] = '\0';
				}
				cheatKeyHeld[idx] = keys[idx];
			}
			if (keys[36] && !cheatKeyHeld[36] && cheatInputLen > 0)
			{
				cheatInputLen -= 1;
				cheatInput[cheatInputLen] = '\0';
			}
			cheatKeyHeld[36] = keys[36];
		}

		pKeyHeld = pPressed;
		pauseUpHeld = pauseUpPressed;
		pauseDownHeld = pauseDownPressed;
		pauseEnterHeld = pauseEnterPressed;
		pauseEscHeld = pauseEscPressed;
		return action;
	}

	if (pPressed && !pKeyHeld)
	{
		paused = !paused;
		pauseSelection = 0;
		cheatEntryActive = false;
		pauseMessage[0] = '\0';
		if (paused)
			stepClock.restart();
	}
	pKeyHeld = pPressed;

	if (pauseEscPressed && !pauseEscHeld)
	{
		if (paused)
		{
			paused = false;
			cheatEntryActive = false;
			stepClock.restart();
		}
		else
		{
			window.close();
		}
	}

	if (paused)
	{
		const int PAUSE_OPTION_COUNT = 4;
		if (pauseUpPressed && !pauseUpHeld)
			pauseSelection = (pauseSelection + PAUSE_OPTION_COUNT - 1) % PAUSE_OPTION_COUNT;
		if (pauseDownPressed && !pauseDownHeld)
			pauseSelection = (pauseSelection + 1) % PAUSE_OPTION_COUNT;
		if (pauseEnterPressed && !pauseEnterHeld)
		{
			if (pauseSelection == 0)
			{
				paused = false;
				stepClock.restart();
			}
			else if (pauseSelection == 1)
			{
				action = 1;
			}
			else if (pauseSelection == 2)
			{
				cheatEntryActive = true;
				cheatInputLen = 0;
				cheatInput[0] = '\0';
				pauseMessage[0] = '\0';
				for (int k = 0; k < 37; k += 1)
					cheatKeyHeld[k] = true;
			}
			else
			{
				window.close();
			}
		}
	}

	pauseUpHeld = pauseUpPressed;
	pauseDownHeld = pauseDownPressed;
	pauseEnterHeld = pauseEnterPressed;
	pauseEscHeld = pauseEscPressed;
	return action;
}

void applyPlayerKnockbackHit(float damage, float& playerHP, float damageReductionTimer,
	int& playerLives, float hpPerLife, bool& playerAlive, bool cheatGodMode,
	float& invulnTimer, float invulnDuration,
	bool& playerKnockbackActive, float& playerKnockbackTimer, float knockbackDuration,
	int& playerKnockbackDirection, int knockDir,
	int& hitFrame, float& hitFrameTimer,
	bool& onLadder, bool& onVine, bool& ladderShootActive,
	float& velocityY, float knockbackPop, bool& onGround)
{
	if (cheatGodMode)
		return;
	applyPlayerDamage(damage, playerHP, damageReductionTimer, playerLives, hpPerLife, playerAlive, cheatGodMode);
	invulnTimer = invulnDuration;
	playerKnockbackActive = true;
	onLadder = false;
	onVine = false;
	ladderShootActive = false;
	playerKnockbackTimer = knockbackDuration;
	hitFrame = 0;
	hitFrameTimer = 0.f;
	playerKnockbackDirection = knockDir;
	velocityY = knockbackPop;
	onGround = false;
}

void updatePlayerSpriteVisual(Sprite& playerSprite, float player_x, float player_y,
	int playerWidth, int facingDir, bool onGround, float velocityY, bool isCrouching,
	bool onLadder, bool movingStanding, bool movingCrouch,
	bool attackActive, bool ladderShootActive, int currentWeapon,
	int attackFrame, int ladderClimbFrame, int ladderShootFrame,
	int runFrame, int crouchWalkFrame,
	bool& playerKnockbackActive, float dt, int& hitFrame, float& hitFrameTimer, float hitFrameDuration,
	Texture& playerTexture, Texture& jumpTexture, Texture& crouchTexture,
	Texture runTextures[], Texture crouchWalkTextures[],
	Texture attackStandTextures[], Texture attackCrouchTextures[], Texture attackJumpTextures[],
	Texture throwTextures[], Texture jumpThrowTextures[], Texture& crouchThrowTexture,
	Texture ladderClimbTextures[], Texture ladderAttackTextures[],
	Texture ladderShootTextures[], Texture ladderThrowTextures[],
	Texture playerHitTextures[])
{
	const int SWORD_WEAPON = 0;
	const int BLUE_SHOTGUN = 1;
	const int GRENADE_WEAPON = 2;

	if (onLadder)
	{
		if (attackActive && currentWeapon == SWORD_WEAPON)
			setSpriteTextureFull(playerSprite, ladderAttackTextures[attackFrame]);
		else if (ladderShootActive && currentWeapon == BLUE_SHOTGUN)
			setSpriteTextureFull(playerSprite, ladderShootTextures[ladderShootFrame]);
		else if (attackActive && currentWeapon == GRENADE_WEAPON)
			setSpriteTextureFull(playerSprite, ladderThrowTextures[attackFrame]);
		else
			setSpriteTextureFull(playerSprite, ladderClimbTextures[ladderClimbFrame]);
	}
	else
	{
		Texture* baseTexture = &playerTexture;
		if (!onGround)
			baseTexture = &jumpTexture;
		else if (isCrouching)
			baseTexture = movingCrouch ? &crouchWalkTextures[crouchWalkFrame] : &crouchTexture;
		else if (movingStanding)
			baseTexture = &runTextures[runFrame];

		if (attackActive && currentWeapon == SWORD_WEAPON)
		{
			Texture* attackFrames = attackStandTextures;
			if (!onGround || velocityY < 0.f)
				attackFrames = attackJumpTextures;
			else if (isCrouching)
				attackFrames = attackCrouchTextures;
			setSpriteTextureFull(playerSprite, attackFrames[attackFrame]);
		}
		else if (attackActive && currentWeapon == GRENADE_WEAPON)
		{
			if (!onGround || velocityY < 0.f)
				setSpriteTextureFull(playerSprite, jumpThrowTextures[attackFrame]);
			else if (isCrouching)
				setSpriteTextureFull(playerSprite, crouchThrowTexture);
			else
				setSpriteTextureFull(playerSprite, throwTextures[attackFrame]);
		}
		else
		{
			setSpriteTextureFull(playerSprite, *baseTexture);
		}
	}

	if (playerKnockbackActive)
	{
		updateHitAnimation(
			playerKnockbackActive, dt,
			playerHitTextures, 2,
			hitFrame, hitFrameTimer, hitFrameDuration,
			playerSprite, playerTexture);
	}
	applyPlayerFacing(playerSprite, player_x, player_y, facingDir, playerWidth);
}

void renderLevelXZones(RenderWindow& window, char** lvl, int height, int width, int cell_size,
	bool electricOn,
	Texture& pipeTexture, Texture& pipeSidewaysTexture, Texture& pipeTurnTexture,
	Texture& lxWaterfall2Texture, Texture& lxWaterFlowTexture,
	Texture& lxWaterImpactTexture, Texture& lxWaterTurnDownTexture,
	Sprite& lxPipeSprite, Sprite& lxWaterSprite, Sprite& zoneSprite,
	float hitboxTexW, float hitboxTexH,
	bool p2FontLoaded, Text& zoneText,
	float gameScale, float gameOffsetX, float gameOffsetY)
{
	for (int r = 0; r < height; r += 1)
	{
		for (int c = 0; c < width; c += 1)
		{
			char zone = lvl[r][c];
			float tileX = static_cast<float>(c * cell_size);
			float tileY = static_cast<float>(r * cell_size);

			if (zone == 'p' || zone == 'q' || zone == 'r')
			{
				Texture& pTex = (zone == 'p') ? pipeTexture
					: ((zone == 'q') ? pipeSidewaysTexture : pipeTurnTexture);
				float tw = pTex.getSize().x > 0 ? static_cast<float>(pTex.getSize().x) : 64.f;
				float th = pTex.getSize().y > 0 ? static_cast<float>(pTex.getSize().y) : 64.f;
				setSpriteTextureFull(lxPipeSprite, pTex);
				drawGameSprite(window, lxPipeSprite, tileX, tileY,
					static_cast<float>(cell_size) / tw, static_cast<float>(cell_size) / th,
					gameScale, gameOffsetX, gameOffsetY);
				continue;
			}

			if (zone == 'v')
			{
				bool isImpact = (r == height - 1 || lvl[r + 1][c] != 'v');
				Texture& wTex = isImpact ? lxWaterImpactTexture : lxWaterfall2Texture;
				float tw = wTex.getSize().x > 0 ? static_cast<float>(wTex.getSize().x) : 64.f;
				float th = wTex.getSize().y > 0 ? static_cast<float>(wTex.getSize().y) : 64.f;
				setSpriteTextureFull(lxWaterSprite, wTex);
				drawGameSprite(window, lxWaterSprite, tileX, tileY,
					static_cast<float>(cell_size) / tw, static_cast<float>(cell_size) / th,
					gameScale, gameOffsetX, gameOffsetY);
				continue;
			}

			if (zone == '>' || zone == '<')
			{
				float tw = lxWaterFlowTexture.getSize().x > 0 ? static_cast<float>(lxWaterFlowTexture.getSize().x) : 64.f;
				float th = lxWaterFlowTexture.getSize().y > 0 ? static_cast<float>(lxWaterFlowTexture.getSize().y) : 64.f;
				setSpriteTextureFull(lxWaterSprite, lxWaterFlowTexture);
				if (zone == '<')
				{
					drawGameSprite(window, lxWaterSprite, tileX + static_cast<float>(cell_size), tileY,
						-static_cast<float>(cell_size) / tw, static_cast<float>(cell_size) / th,
						gameScale, gameOffsetX, gameOffsetY);
				}
				else
				{
					drawGameSprite(window, lxWaterSprite, tileX, tileY,
						static_cast<float>(cell_size) / tw, static_cast<float>(cell_size) / th,
						gameScale, gameOffsetX, gameOffsetY);
				}
				continue;
			}

			if (zone == 'd' || zone == 'a')
			{
				float tw = lxWaterTurnDownTexture.getSize().x > 0 ? static_cast<float>(lxWaterTurnDownTexture.getSize().x) : 64.f;
				float th = lxWaterTurnDownTexture.getSize().y > 0 ? static_cast<float>(lxWaterTurnDownTexture.getSize().y) : 64.f;
				setSpriteTextureFull(lxWaterSprite, lxWaterTurnDownTexture);
				if (zone == 'a')
				{
					drawGameSprite(window, lxWaterSprite, tileX + static_cast<float>(cell_size), tileY,
						-static_cast<float>(cell_size) / tw, static_cast<float>(cell_size) / th,
						gameScale, gameOffsetX, gameOffsetY);
				}
				else
				{
					drawGameSprite(window, lxWaterSprite, tileX, tileY,
						static_cast<float>(cell_size) / tw, static_cast<float>(cell_size) / th,
						gameScale, gameOffsetX, gameOffsetY);
				}
				continue;
			}

			if (zone != '=' && zone != '-' && zone != 'E')
				continue;

			if (zone != 'E' || electricOn)
			{
				drawGameSprite(window, zoneSprite, tileX, tileY,
					static_cast<float>(cell_size) / hitboxTexW,
					static_cast<float>(cell_size) / hitboxTexH,
					gameScale, gameOffsetX, gameOffsetY);
			}

			if (p2FontLoaded)
			{
				char symbol[2];
				symbol[0] = zone;
				symbol[1] = '\0';
				zoneText.setString(symbol);
				drawGameText(window, zoneText, tileX + 20.f, tileY + 14.f,
					gameScale, gameOffsetX, gameOffsetY);
			}
		}
	}
}

void renderHud(RenderWindow& window, bool p2FontLoaded,
	int playerScore, int magnumAmmo, int grenadeAmmo,
	int currentLevel, int currentScreen, int timeRemaining,
	float doubleJumpEnergy, float magnumDamageBoostTimer,
	float damageReductionTimer, float timeDilationTimer,
	bool cheatGodMode, bool cheatUnlimitedAmmo, bool cheatNoGravity, bool helperActive,
	float playerHP, float playerMaxHP, float carryOverHP,
	Text& hudScoreLabelText, Text& hudScoreValueText, Text& hudStageLabelText,
	Text& hudMagText, Text& hudGrenadeText, Text& hudLevelStageText,
	Text& hudTimeLabelText, Text& hudTimeValueText, Text& hudDjText,
	Text& hudBuffsText, Text& hudHealthText,
	Sprite& hudHealthBarSprite, float hudBarMaxW, float hudBarH,
	float hitboxTexW, float hitboxTexH)
{
	if (p2FontLoaded)
	{
		char scoreBuf[24];
		char magBuf[24];
		char grnBuf[24];
		char lvlStageBuf[24];
		char timeBuf[24];
		char djBuf[32];
		char hpBuf[32];

		hudFormatInt(scoreBuf, 24, playerScore);
		hudScoreValueText.setString(scoreBuf);

		if (cheatUnlimitedAmmo)
		{
			hudMagText.setString("MAG  INF");
			hudGrenadeText.setString("GRN  INF");
		}
		else
		{
			hudFormatLabelInt(magBuf, 24, "MAG  ", magnumAmmo);
			hudMagText.setString(magBuf);

			hudFormatLabelInt(grnBuf, 24, "GRN  ", grenadeAmmo);
			hudGrenadeText.setString(grnBuf);
		}

		hudFormatLevelStage(lvlStageBuf, 24, currentLevel, currentScreen);
		hudLevelStageText.setString(lvlStageBuf);

		hudFormatInt(timeBuf, 24, timeRemaining);
		hudTimeValueText.setString(timeRemaining < 0 ? "INFINITY" : timeBuf);

		hudFormatLabelInt(djBuf, 32, "DJ   ", static_cast<int>(doubleJumpEnergy));
		hudDjText.setString(djBuf);

		char buffsBuf[128];
		int buffsPos = 0;
		buffsBuf[0] = '\0';
		if (magnumDamageBoostTimer > 0.f)
		{
			hudAppendStr(buffsBuf, buffsPos, 128, "2xDMG:");
			hudAppendInt(buffsBuf, buffsPos, 128, static_cast<int>(ceil(magnumDamageBoostTimer)));
			hudAppendStr(buffsBuf, buffsPos, 128, "s ");
		}
		if (damageReductionTimer > 0.f)
		{
			hudAppendStr(buffsBuf, buffsPos, 128, "DEF:");
			hudAppendInt(buffsBuf, buffsPos, 128, static_cast<int>(ceil(damageReductionTimer)));
			hudAppendStr(buffsBuf, buffsPos, 128, "s ");
		}
		if (timeDilationTimer > 0.f)
		{
			hudAppendStr(buffsBuf, buffsPos, 128, "SLOW:");
			hudAppendInt(buffsBuf, buffsPos, 128, static_cast<int>(ceil(timeDilationTimer)));
			hudAppendStr(buffsBuf, buffsPos, 128, "s ");
		}
		if (cheatGodMode)
			hudAppendStr(buffsBuf, buffsPos, 128, "GOD ");
		if (cheatUnlimitedAmmo)
			hudAppendStr(buffsBuf, buffsPos, 128, "INF ");
		if (cheatNoGravity)
			hudAppendStr(buffsBuf, buffsPos, 128, "FLY ");
		if (helperActive)
			hudAppendStr(buffsBuf, buffsPos, 128, "ALLY");
		hudBuffsText.setString(buffsBuf);

		int hpInt = static_cast<int>(ceil(playerHP));
		int carryInt = static_cast<int>(carryOverHP);
		hudFormatHealth(hpBuf, 32, hpInt, static_cast<int>(playerMaxHP), carryInt);
		hudHealthText.setString(hpBuf);

		window.draw(hudScoreLabelText);
		window.draw(hudScoreValueText);
		window.draw(hudStageLabelText);
		window.draw(hudMagText);
		window.draw(hudGrenadeText);
		window.draw(hudLevelStageText);
		window.draw(hudTimeLabelText);
		window.draw(hudTimeValueText);
		window.draw(hudDjText);
		if (buffsBuf[0] != '\0')
			window.draw(hudBuffsText);
		window.draw(hudHealthText);
	}

	float hpRatio = playerHP / playerMaxHP;
	if (hpRatio < 0.f) hpRatio = 0.f;
	if (hpRatio > 1.f) hpRatio = 1.f;
	hudHealthBarSprite.setScale((hudBarMaxW * hpRatio) / hitboxTexW, hudBarH / hitboxTexH);
	if (playerHP > 0.f)
		window.draw(hudHealthBarSprite);
}

void renderPauseMenu(RenderWindow& window,
	Sprite& pauseDimSprite, Sprite& pausePanelSprite, Sprite& pausePanelEdgeSprite,
	bool hasFont, int pauseSelection, bool cheatEntryActive,
	const char cheatInput[], int cheatInputLen, const char pauseMessage[],
	float pausePanelX, float pausePanelY, float pausePanelW, float pausePanelH,
	Text& pauseTitleText, Text pauseOptionText[4], Text& pauseCursorText,
	Text& pauseHintText, Text& pauseCheatInputText, Text& pauseStatusText)
{
	window.draw(pauseDimSprite);
	window.draw(pausePanelSprite);
	window.draw(pausePanelEdgeSprite);
	if (hasFont)
	{
		if (cheatEntryActive)
		{
			pauseTitleText.setString("ENTER CHEAT CODE");
			window.draw(pauseTitleText);

			char cheatDisplay[40];
			int cd = 0;
			cheatDisplay[cd++] = '>';
			cheatDisplay[cd++] = ' ';
			for (int i = 0; i < cheatInputLen && cd < 37; i += 1)
				cheatDisplay[cd++] = cheatInput[i];
			cheatDisplay[cd++] = '_';
			cheatDisplay[cd] = '\0';
			pauseCheatInputText.setString(cheatDisplay);
			window.draw(pauseCheatInputText);

			if (pauseMessage[0] != '\0')
			{
				pauseStatusText.setString(pauseMessage);
				window.draw(pauseStatusText);
			}

			pauseHintText.setString(
				"TYPE CODE  ENTER APPLY  BACKSPACE DEL  ESC BACK\n"
				"IDDQD(GOD)  AMMO(INF)  NOGRAV(FLY)  HELPER(ALLY)");
			window.draw(pauseHintText);
		}
		else
		{
			pauseTitleText.setString("GAME PAUSED");
			window.draw(pauseTitleText);

			const char* pauseOptionLabels[4] = { "CONTINUE", "LOAD SAVE", "CHEAT CODE", "EXIT GAME" };
			for (int i = 0; i < 4; i += 1)
			{
				pauseOptionText[i].setString(pauseOptionLabels[i]);
				pauseOptionText[i].setFillColor(i == pauseSelection
					? Color(255, 220, 80) : Color::White);
				window.draw(pauseOptionText[i]);
			}
			pauseCursorText.setPosition(pausePanelX + pausePanelW * 0.09f,
				pausePanelY + pausePanelH * (0.28f + static_cast<float>(pauseSelection) * 0.12f));
			window.draw(pauseCursorText);

			if (pauseMessage[0] != '\0')
			{
				pauseStatusText.setString(pauseMessage);
				window.draw(pauseStatusText);
			}

			pauseHintText.setString("UP/DOWN SELECT  ENTER CONFIRM  S SAVE  L LOAD  ESC RESUME");
			window.draw(pauseHintText);
		}
	}
}

void renderStartLeaderboardScreen(RenderWindow& window,
	Sprite& pauseDimSprite, Sprite& pausePanelSprite, Sprite& pausePanelEdgeSprite,
	bool hasFont, const char playerName[], bool saveExists,
	char lbNames[][16], const int lbScores[], int lbCount,
	float pausePanelX, float pausePanelY, float pausePanelW, float pausePanelH,
	Text& titleText, Text& lineText, Text& hintText)
{
	window.draw(pauseDimSprite);
	window.draw(pausePanelSprite);
	window.draw(pausePanelEdgeSprite);
	if (!hasFont)
		return;

	titleText.setString("LEADERBOARD");
	titleText.setPosition(pausePanelX + pausePanelW * 0.08f, pausePanelY + pausePanelH * 0.07f);
	window.draw(titleText);

	char playerLine[48];
	int pp = 0;
	hudAppendStr(playerLine, pp, 48, "PLAYER: ");
	hudAppendStr(playerLine, pp, 48, playerName);
	lineText.setFillColor(Color(120, 220, 255));
	lineText.setString(playerLine);
	lineText.setPosition(pausePanelX + pausePanelW * 0.08f, pausePanelY + pausePanelH * 0.20f);
	window.draw(lineText);

	if (lbCount == 0)
	{
		lineText.setFillColor(Color(190, 200, 215));
		lineText.setString("NO SCORES YET - START PLAYING!");
		lineText.setPosition(pausePanelX + pausePanelW * 0.08f, pausePanelY + pausePanelH * 0.34f);
		window.draw(lineText);
	}
	else
	{
		int showCount = (lbCount < 6) ? lbCount : 6;
		for (int i = 0; i < showCount; i += 1)
		{
			char rowBuf[48];
			int rp = 0;
			hudAppendStr(rowBuf, rp, 48, "#");
			hudAppendInt(rowBuf, rp, 48, i + 1);
			hudAppendStr(rowBuf, rp, 48, "  ");
			hudAppendStr(rowBuf, rp, 48, lbNames[i]);
			while (rp < 18 && rp < 46)
			{
				rowBuf[rp] = ' ';
				rp += 1;
			}
			rowBuf[rp] = '\0';
			hudAppendInt(rowBuf, rp, 48, lbScores[i]);

			lineText.setFillColor(i == 0 ? Color(255, 220, 80) : Color::White);
			lineText.setString(rowBuf);
			lineText.setPosition(pausePanelX + pausePanelW * 0.08f,
				pausePanelY + pausePanelH * (0.31f + static_cast<float>(i) * 0.075f));
			window.draw(lineText);
		}
	}

	hintText.setString(saveExists
		? "ENTER START GAME   L LOAD SAVED STATE   ESC QUIT"
		: "ENTER START GAME   S SAVE IN-GAME   P PAUSE/CHEATS");
	window.draw(hintText);
}

void copyCString(char dst[], int maxLen, const char src[])
{
	int i = 0;
	while (src[i] != '\0' && i < maxLen - 1)
	{
		dst[i] = src[i];
		i += 1;
	}
	dst[i] = '\0';
}

void sanitizePlayerName(char name[], int maxLen)
{
	char clean[16];
	int len = 0;
	for (int i = 0; name[i] != '\0' && len < maxLen - 1 && len < 12; i += 1)
	{
		char ch = name[i];
		if ((ch >= 'A' && ch <= 'Z') || (ch >= 'a' && ch <= 'z') ||
			(ch >= '0' && ch <= '9') || ch == '_' || ch == '-')
		{
			if (ch >= 'a' && ch <= 'z')
				ch = static_cast<char>(ch - 'a' + 'A');
			clean[len] = ch;
			len += 1;
		}
		else if (ch == ' ' && len > 0 && clean[len - 1] != '_')
		{
			clean[len] = '_';
			len += 1;
		}
	}
	clean[len] = '\0';
	if (len == 0)
		copyCString(name, maxLen, "HART");
	else
		copyCString(name, maxLen, clean);
}

void sortLeaderboardDesc(char names[][16], int scores[], int count)
{
	for (int i = 0; i < count - 1; i += 1)
	{
		int best = i;
		for (int j = i + 1; j < count; j += 1)
		{
			if (scores[j] > scores[best])
				best = j;
		}
		if (best != i)
		{
			int tmpScore = scores[i];
			scores[i] = scores[best];
			scores[best] = tmpScore;

			char tmpName[16];
			copyCString(tmpName, 16, names[i]);
			copyCString(names[i], 16, names[best]);
			copyCString(names[best], 16, tmpName);
		}
	}
}

int loadLeaderboard(const char filename[], char names[][16], int scores[], int maxEntries)
{
	ifstream fin(filename);
	if (!fin.is_open())
		return 0;

	int count = 0;
	char rawName[32];
	int rawScore = 0;
	while (count < maxEntries && (fin >> rawName >> rawScore))
	{
		if (rawScore < 0)
			continue;
		copyCString(names[count], 16, rawName);
		sanitizePlayerName(names[count], 16);
		scores[count] = rawScore;
		count += 1;
	}
	fin.close();
	sortLeaderboardDesc(names, scores, count);
	return count;
}

void saveLeaderboard(const char filename[], char names[][16], const int scores[], int count)
{
	ofstream fout(filename);
	if (!fout.is_open())
		return;
	for (int i = 0; i < count; i += 1)
		fout << names[i] << " " << scores[i] << "\n";
	fout.close();
}

void insertLeaderboardScore(const char filename[], const char playerName[], int score)
{
	if (score <= 0)
		return;
	const int MAX_LB = 10;
	char names[MAX_LB][16];
	int scores[MAX_LB];
	int count = loadLeaderboard(filename, names, scores, MAX_LB);

	char safeName[16];
	copyCString(safeName, 16, playerName);
	sanitizePlayerName(safeName, 16);

	if (count < MAX_LB)
	{
		copyCString(names[count], 16, safeName);
		scores[count] = score;
		count += 1;
	}
	else if (score > scores[MAX_LB - 1])
	{
		copyCString(names[MAX_LB - 1], 16, safeName);
		scores[MAX_LB - 1] = score;
	}
	else
	{
		return;
	}

	sortLeaderboardDesc(names, scores, count);
	saveLeaderboard(filename, names, scores, count);
}

bool hasSaveState(const char filename[])
{
	ifstream fin(filename);
	if (!fin.is_open())
		return false;
	char header[32];
	header[0] = '\0';
	fin >> header;
	fin.close();

	const char expected[] = "VPD_SAVE_V1";
	int i = 0;
	while (header[i] != '\0' && expected[i] != '\0')
	{
		if (header[i] != expected[i])
			return false;
		i += 1;
	}
	return header[i] == '\0' && expected[i] == '\0';
}

bool cheatCodeEquals(const char input[], const char code[])
{
	int i = 0;
	while (input[i] != '\0' && code[i] != '\0')
	{
		if (input[i] != code[i])
			return false;
		i += 1;
	}
	return input[i] == '\0' && code[i] == '\0';
}

void destroyHelperAlly(bool& helperActive,
	float*& helperFloats, int*& helperInts, bool*& helperProjActive,
	Sprite*& helperSprite, Sprite*& helperProjSprite)
{
	delete[] helperFloats;
	delete[] helperInts;
	delete helperProjActive;
	delete helperSprite;
	delete helperProjSprite;
	helperFloats = 0;
	helperInts = 0;
	helperProjActive = 0;
	helperSprite = 0;
	helperProjSprite = 0;
	helperActive = false;
}

void spawnHelperAlly(float startX, float startY, int facing,
	bool& helperActive,
	float*& helperFloats, int*& helperInts, bool*& helperProjActive,
	Sprite*& helperSprite, Sprite*& helperProjSprite,
	const Texture p2OrbTextures[4], bool p2OrbTexturesLoaded,
	const Texture& crawlerRightTexture,
	const Texture& p2OrbProjectileTexture, bool p2OrbProjectileLoaded,
	const Texture& blueBallTexture)
{
	destroyHelperAlly(helperActive, helperFloats, helperInts, helperProjActive, helperSprite, helperProjSprite);

	// Dynamic per-entity memory for Helper Ally:
	// helperFloats[8] = {x, y, fireTimer, animTimer, projX, projY, projVX, projVY}
	// helperInts[2]   = {facing, frame}
	helperFloats = new float[8];
	helperInts = new int[2];
	helperProjActive = new bool(false);
	helperSprite = new Sprite();
	helperProjSprite = new Sprite();

	helperFloats[0] = startX;
	helperFloats[1] = startY;
	helperFloats[2] = 0.f;
	helperFloats[3] = 0.f;
	helperFloats[4] = 0.f;
	helperFloats[5] = 0.f;
	helperFloats[6] = 0.f;
	helperFloats[7] = 0.f;
	helperInts[0] = (facing < 0) ? -1 : 1;
	helperInts[1] = 0;

	if (p2OrbTexturesLoaded)
		setSpriteTextureFull(*helperSprite, p2OrbTextures[0]);
	else
		setSpriteTextureFull(*helperSprite, crawlerRightTexture);

	if (p2OrbProjectileLoaded)
		setSpriteTextureFull(*helperProjSprite, p2OrbProjectileTexture);
	else
	{
		(*helperProjSprite).setTexture(blueBallTexture);
		(*helperProjSprite).setTextureRect(IntRect(7, 9, 10, 7));
	}

	helperActive = true;
}

void updateHelperAlly(bool helperActive,
	float* helperFloats, int* helperInts, bool* helperProjActive,
	float player_x, float player_y, int facingDir, int screen_x, int screen_y,
	float dt, char** lvl, int rows, int cols, int cell_size, bool electricActive,
	int currentLevel, int currentScreen,
	int enemyCount, const int enKind[], const int enLevel[], const int enScreen[],
	bool enAlive[], bool enActive[], int enHP[], const float enX[], const float enY[],
	int enemyWidth, int enemyHeight, int crawlerKind,
	bool& ammoDropActive, float& ammoDropX, float& ammoDropY,
	float& ammoDropLifeTimer, Sprite& ammoPickupSprite,
	int& playerScore,
	float lxElapsed, float lxKillTimes[], int lxKillTypes[], int& lxKillCount, int lxKillCap,
	int& p2EnemyCount, int**& p2EnemyInts, float**& p2EnemyFloats,
	bool**& p2EnemyOnGround, Sprite**& p2EnemySprite, Text**& p2EnemyLabel)
{
	if (!helperActive || helperFloats == 0 || helperInts == 0 || helperProjActive == 0)
		return;

	const float helperSize = 64.f;
	float targetX = player_x - static_cast<float>(facingDir) * 64.f;
	float targetY = player_y - 36.f;
	if (targetX < 0.f) targetX = 0.f;
	if (targetX > static_cast<float>(screen_x) - helperSize) targetX = static_cast<float>(screen_x) - helperSize;
	if (targetY < 0.f) targetY = 0.f;
	if (targetY > static_cast<float>(screen_y) - helperSize) targetY = static_cast<float>(screen_y) - helperSize;

	float followRate = dt * 5.5f;
	if (followRate > 1.f) followRate = 1.f;
	helperFloats[0] += (targetX - helperFloats[0]) * followRate;
	helperFloats[1] += (targetY - helperFloats[1]) * followRate;

	helperFloats[3] += dt;
	if (helperFloats[3] >= 0.12f)
	{
		helperFloats[3] -= 0.12f;
		helperInts[1] = (helperInts[1] + 1) % 4;
	}

	// Locate nearest living enemy on the current screen (Phase 1 or Phase 2)
	float hx = helperFloats[0] + helperSize * 0.5f;
	float hy = helperFloats[1] + helperSize * 0.5f;
	bool foundTarget = false;
	float bestDistSq = 1e12f;
	float aimX = hx;
	float aimY = hy;

	for (int i = 0; i < enemyCount; i += 1)
	{
		if (!enAlive[i] || !enActive[i] || enLevel[i] != currentLevel || enScreen[i] != currentScreen)
			continue;
		float tx = enX[i] + static_cast<float>(enemyWidth) * 0.5f;
		float ty = enY[i] + static_cast<float>(enemyHeight) * 0.5f;
		float dx = tx - hx;
		float dy = ty - hy;
		float dSq = dx * dx + dy * dy;
		if (dSq < bestDistSq)
		{
			bestDistSq = dSq;
			aimX = tx;
			aimY = ty;
			foundTarget = true;
		}
	}
	for (int i = 0; i < p2EnemyCount; i += 1)
	{
		if (p2EnemyInts[i][1] != currentLevel || p2EnemyInts[i][2] != currentScreen)
			continue;
		float ew = p2_enemy_hitbox_width(p2EnemyInts[i][0]);
		float eh = p2_enemy_hitbox_height(p2EnemyInts[i][0]);
		float tx = p2EnemyFloats[i][0] + ew * 0.5f;
		float ty = p2EnemyFloats[i][1] + eh * 0.5f;
		float dx = tx - hx;
		float dy = ty - hy;
		float dSq = dx * dx + dy * dy;
		if (dSq < bestDistSq)
		{
			bestDistSq = dSq;
			aimX = tx;
			aimY = ty;
			foundTarget = true;
		}
	}

	helperInts[0] = foundTarget ? ((aimX < hx) ? -1 : 1) : facingDir;

	helperFloats[2] += dt;
	if (foundTarget && !(*helperProjActive) && helperFloats[2] >= 0.65f)
	{
		float dx = aimX - hx;
		float dy = aimY - hy;
		float dist = sqrt(dx * dx + dy * dy);
		if (dist > 1.f)
		{
			const float projSpeed = 680.f;
			helperFloats[2] = 0.f;
			helperFloats[4] = hx - 14.f;
			helperFloats[5] = hy - 14.f;
			helperFloats[6] = (dx / dist) * projSpeed;
			helperFloats[7] = (dy / dist) * projSpeed;
			*helperProjActive = true;
		}
	}

	if (*helperProjActive)
	{
		helperFloats[4] += helperFloats[6] * dt;
		helperFloats[5] += helperFloats[7] * dt;
		float px = helperFloats[4];
		float py = helperFloats[5];
		const float projSize = 28.f;

		for (int i = 0; i < enemyCount && *helperProjActive; i += 1)
		{
			if (!enAlive[i] || !enActive[i] || enLevel[i] != currentLevel || enScreen[i] != currentScreen)
				continue;
			if (hitboxoverlap(px, py, projSize, projSize, enX[i], enY[i],
				static_cast<float>(enemyWidth), static_cast<float>(enemyHeight)))
			{
				damageEnemy(i, 1, enHP, enAlive, enActive);
				if (!enAlive[i])
					playerScore += p1_enemy_score(enKind[i]);
				trySpawnCrawlerAmmoDrop(enKind[i], crawlerKind, enAlive[i], enX[i], enY[i],
					ammoDropActive, ammoDropX, ammoDropY, ammoDropLifeTimer, ammoPickupSprite);
				*helperProjActive = false;
			}
		}

		if (*helperProjActive && isPhase2Level(currentLevel))
		{
			for (int i = 0; i < p2EnemyCount; i += 1)
			{
				if (p2EnemyInts[i][1] != currentLevel || p2EnemyInts[i][2] != currentScreen)
					continue;
				if (hitboxoverlap(px, py, projSize, projSize,
					p2EnemyFloats[i][0], p2EnemyFloats[i][1],
					p2_enemy_hitbox_width(p2EnemyInts[i][0]), p2_enemy_hitbox_height(p2EnemyInts[i][0])))
				{
					p2_damage_enemy(i, 1, currentLevel, playerScore,
						lxElapsed, lxKillTimes, lxKillTypes, lxKillCount, lxKillCap,
						p2EnemyCount, p2EnemyInts, p2EnemyFloats, p2EnemyOnGround,
						p2EnemySprite, p2EnemyLabel);
					*helperProjActive = false;
					break;
				}
			}
		}

		if (*helperProjActive)
		{
			bool outOfScreen = (px + projSize < 0.f || px > static_cast<float>(screen_x) ||
				py + projSize < 0.f || py > static_cast<float>(screen_y));
			bool hitWall = grenadeHitsLevel(lvl, rows, cols, cell_size, px, py, projSize, projSize, electricActive);
			if (outOfScreen || hitWall)
				*helperProjActive = false;
		}
	}
}

void drawHelperAlly(RenderWindow& window, bool helperActive,
	const float* helperFloats, const int* helperInts, const bool* helperProjActive,
	Sprite* helperSprite, Sprite* helperProjSprite,
	const Texture p2OrbTextures[4], bool p2OrbTexturesLoaded,
	const Texture& p2OrbProjectileTexture, bool p2OrbProjectileLoaded,
	float gameScale, float gameOffsetX, float gameOffsetY)
{
	if (!helperActive || helperFloats == 0 || helperInts == 0 || helperSprite == 0)
		return;

	float drawW = 64.f;
	float scaleFactorX = 1.f;
	float scaleFactorY = 1.f;
	if (p2OrbTexturesLoaded)
	{
		const Texture& orbTex = p2OrbTextures[helperInts[1]];
		setSpriteTextureFull(*helperSprite, orbTex);
		float tw = orbTex.getSize().x > 0 ? static_cast<float>(orbTex.getSize().x) : 64.f;
		float th = orbTex.getSize().y > 0 ? static_cast<float>(orbTex.getSize().y) : 64.f;
		scaleFactorX = drawW / tw;
		scaleFactorY = drawW / th;
	}

	if (helperInts[0] < 0)
	{
		drawGameSprite(window, *helperSprite, helperFloats[0] + drawW, helperFloats[1],
			-scaleFactorX, scaleFactorY, gameScale, gameOffsetX, gameOffsetY);
	}
	else
	{
		drawGameSprite(window, *helperSprite, helperFloats[0], helperFloats[1],
			scaleFactorX, scaleFactorY, gameScale, gameOffsetX, gameOffsetY);
	}

	if (helperProjActive != 0 && *helperProjActive && helperProjSprite != 0)
	{
		float pScaleX = p2OrbProjectileLoaded ? 0.7f : 2.8f;
		float pScaleY = p2OrbProjectileLoaded ? 0.7f : 2.8f;
		float pw = p2OrbProjectileLoaded
			? (p2OrbProjectileTexture.getSize().x > 0 ? static_cast<float>(p2OrbProjectileTexture.getSize().x) * pScaleX : 28.f)
			: 28.f;
		if (helperFloats[6] < 0.f)
		{
			drawGameSprite(window, *helperProjSprite, helperFloats[4] + pw, helperFloats[5],
				-pScaleX, pScaleY, gameScale, gameOffsetX, gameOffsetY);
		}
		else
		{
			drawGameSprite(window, *helperProjSprite, helperFloats[4], helperFloats[5],
				pScaleX, pScaleY, gameScale, gameOffsetX, gameOffsetY);
		}
	}
}

void applyCheatCode(const char cheatInput[],
	bool& cheatGodMode, bool& cheatUnlimitedAmmo, bool& cheatNoGravity,
	bool& helperActive, float*& helperFloats, int*& helperInts, bool*& helperProjActive,
	Sprite*& helperSprite, Sprite*& helperProjSprite,
	float player_x, float player_y, int facingDir,
	float& playerHP, float playerMaxHP, int& playerLives, float enemyHitDamage,
	int& magnumAmmo, int& grenadeAmmo, int& playerScore,
	float& magnumDamageBoostTimer, float& damageReductionTimer,
	float& timeDilationTimer, float& doubleJumpEnergy,
	const Texture p2OrbTextures[4], bool p2OrbTexturesLoaded,
	const Texture& crawlerRightTexture,
	const Texture& p2OrbProjectileTexture, bool p2OrbProjectileLoaded,
	const Texture& blueBallTexture,
	char outMessage[], int outMaxLen)
{
	if (cheatCodeEquals(cheatInput, "IDDQD") || cheatCodeEquals(cheatInput, "GOD"))
	{
		cheatGodMode = !cheatGodMode;
		copyCString(outMessage, outMaxLen, cheatGodMode ? "INVINCIBILITY ON" : "INVINCIBILITY OFF");
	}
	else if (cheatCodeEquals(cheatInput, "AMMO"))
	{
		cheatUnlimitedAmmo = !cheatUnlimitedAmmo;
		copyCString(outMessage, outMaxLen, cheatUnlimitedAmmo ? "UNLIMITED AMMO ON" : "UNLIMITED AMMO OFF");
	}
	else if (cheatCodeEquals(cheatInput, "IDKFA"))
	{
		cheatUnlimitedAmmo = true;
		if (magnumAmmo < 99) magnumAmmo = 99;
		if (grenadeAmmo < 9) grenadeAmmo = 9;
		if (playerHP < playerMaxHP) playerHP = playerMaxHP;
		playerLives = static_cast<int>(ceil(playerHP / enemyHitDamage));
		copyCString(outMessage, outMaxLen, "UNLIMITED AMMO + FULL HP!");
	}
	else if (cheatCodeEquals(cheatInput, "NOGRAV") || cheatCodeEquals(cheatInput, "FLY"))
	{
		cheatNoGravity = !cheatNoGravity;
		copyCString(outMessage, outMaxLen, cheatNoGravity ? "NO GRAVITY ON (W/UP/DOWN)" : "NO GRAVITY OFF");
	}
	else if (cheatCodeEquals(cheatInput, "HELPER") || cheatCodeEquals(cheatInput, "ALLY"))
	{
		if (helperActive)
		{
			destroyHelperAlly(helperActive, helperFloats, helperInts, helperProjActive, helperSprite, helperProjSprite);
			copyCString(outMessage, outMaxLen, "HELPER ALLY DISMISSED");
		}
		else
		{
			spawnHelperAlly(player_x - static_cast<float>(facingDir) * 60.f, player_y - 32.f, facingDir,
				helperActive, helperFloats, helperInts, helperProjActive, helperSprite, helperProjSprite,
				p2OrbTextures, p2OrbTexturesLoaded, crawlerRightTexture,
				p2OrbProjectileTexture, p2OrbProjectileLoaded, blueBallTexture);
			copyCString(outMessage, outMaxLen, "HELPER ALLY SPAWNED!");
		}
	}
	else if (cheatCodeEquals(cheatInput, "HEAL"))
	{
		if (playerHP < playerMaxHP) playerHP = playerMaxHP;
		playerLives = static_cast<int>(ceil(playerHP / enemyHitDamage));
		copyCString(outMessage, outMaxLen, "HEALTH RESTORED");
	}
	else if (cheatCodeEquals(cheatInput, "BUFF"))
	{
		magnumDamageBoostTimer = 8.f;
		damageReductionTimer = 8.f;
		timeDilationTimer = 8.f;
		doubleJumpEnergy = 100.f;
		copyCString(outMessage, outMaxLen, "ALL POWERUP BUFFS ACTIVE");
	}
	else if (cheatCodeEquals(cheatInput, "SCORE"))
	{
		playerScore += 500;
		copyCString(outMessage, outMaxLen, "+500 SCORE ADDED");
	}
	else
	{
		copyCString(outMessage, outMaxLen, "UNKNOWN CHEAT CODE");
	}
}

bool saveGameState(const char filename[],
	int currentLevel, int currentScreen,
	float player_x, float player_y, float offset_y, float velocityY,
	bool onGround, bool wasAirborne, bool isCrouching, int facingDir,
	bool playerAlive, float playerHP, float carryOverHP, int playerLives, float invulnTimer,
	bool onLadder, bool onVine, int ladderCol, int activeVineCol,
	int activeVineTopRow, int activeVineBotRow, float vineSwingOffset,
	int currentWeapon, int magnumAmmo, int grenadeAmmo, int playerScore, int timeRemaining,
	float magnumDamageBoostTimer, float damageReductionTimer, float timeDilationTimer,
	float doubleJumpEnergy, bool doubleJumpUsed,
	bool cheatGodMode, bool cheatUnlimitedAmmo, bool cheatNoGravity,
	bool helperActive, const float* helperFloats, const int* helperInts,
	char** lvl, int height, int width,
	int enemyCount, const bool enAlive[], const bool enSpawned[], const bool enActive[],
	const int enHP[], const float enX[], const float enY[],
	const float enVelX[], const float enVelY[], const int enDir[], const bool enOnGround[],
	const int enFrame[], const float enFrameTimer[], const float enPoseTimer[], const bool enChasing[],
	float lxElapsed, float lxSpawnTimer, int lxSpawnCycle, int lxBurstPerType, int lxTypeIdx,
	int lxKillCount, const float lxKillTimes[], const int lxKillTypes[],
	int p2EnemyCount, int* const p2EnemyInts[], float* const p2EnemyFloats[], bool* const p2EnemyOnGround[])
{
	ofstream fout(filename);
	if (!fout.is_open())
		return false;

	fout << "VPD_SAVE_V1\n";
	fout << currentLevel << " " << currentScreen << "\n";
	fout << player_x << " " << player_y << " " << offset_y << " " << velocityY << " "
		<< (onGround ? 1 : 0) << " " << (wasAirborne ? 1 : 0) << " "
		<< (isCrouching ? 1 : 0) << " " << facingDir << "\n";
	fout << (playerAlive ? 1 : 0) << " " << playerHP << " " << carryOverHP << " "
		<< playerLives << " " << invulnTimer << "\n";
	fout << (onLadder ? 1 : 0) << " " << (onVine ? 1 : 0) << " " << ladderCol << " "
		<< activeVineCol << " " << activeVineTopRow << " " << activeVineBotRow << " "
		<< vineSwingOffset << "\n";
	fout << currentWeapon << " " << magnumAmmo << " " << grenadeAmmo << " "
		<< playerScore << " " << timeRemaining << "\n";
	fout << magnumDamageBoostTimer << " " << damageReductionTimer << " "
		<< timeDilationTimer << " " << doubleJumpEnergy << " " << (doubleJumpUsed ? 1 : 0) << "\n";
	fout << (cheatGodMode ? 1 : 0) << " " << (cheatUnlimitedAmmo ? 1 : 0) << " "
		<< (cheatNoGravity ? 1 : 0) << " " << (helperActive ? 1 : 0) << " "
		<< ((helperActive && helperFloats != 0) ? helperFloats[0] : 0.f) << " "
		<< ((helperActive && helperFloats != 0) ? helperFloats[1] : 0.f) << " "
		<< ((helperActive && helperInts != 0) ? helperInts[0] : 1) << "\n";

	fout << height << " " << width << "\n";
	for (int r = 0; r < height; r += 1)
	{
		for (int c = 0; c < width; c += 1)
			fout << lvl[r][c];
		fout << "\n";
	}

	fout << enemyCount << "\n";
	for (int i = 0; i < enemyCount; i += 1)
	{
		fout << (enAlive[i] ? 1 : 0) << " " << (enSpawned[i] ? 1 : 0) << " "
			<< (enActive[i] ? 1 : 0) << " " << enHP[i] << " "
			<< enX[i] << " " << enY[i] << " " << enVelX[i] << " " << enVelY[i] << " "
			<< enDir[i] << " " << (enOnGround[i] ? 1 : 0) << " "
			<< enFrame[i] << " " << enFrameTimer[i] << " "
			<< enPoseTimer[i] << " " << (enChasing[i] ? 1 : 0) << "\n";
	}

	fout << lxElapsed << " " << lxSpawnTimer << " " << lxSpawnCycle << " "
		<< lxBurstPerType << " " << lxTypeIdx << " " << lxKillCount << "\n";
	for (int i = 0; i < lxKillCount; i += 1)
		fout << lxKillTimes[i] << " " << lxKillTypes[i] << "\n";

	fout << p2EnemyCount << "\n";
	for (int i = 0; i < p2EnemyCount; i += 1)
	{
		for (int j = 0; j < 7; j += 1)
			fout << p2EnemyInts[i][j] << " ";
		for (int j = 0; j < 10; j += 1)
			fout << p2EnemyFloats[i][j] << " ";
		fout << ((*p2EnemyOnGround[i]) ? 1 : 0) << "\n";
	}

	fout.close();
	return true;
}

bool loadGameState(const char filename[],
	int& currentLevel, int& currentScreen,
	float& player_x, float& player_y, float& offset_y, float& velocityY,
	bool& onGround, bool& wasAirborne, bool& isCrouching, int& facingDir,
	bool& playerAlive, float& playerHP, float& carryOverHP, int& playerLives, float& invulnTimer,
	bool& onLadder, bool& onVine, int& ladderCol, int& activeVineCol,
	int& activeVineTopRow, int& activeVineBotRow, float& vineSwingOffset,
	int& currentWeapon, int& magnumAmmo, int& grenadeAmmo, int& playerScore, int& timeRemaining,
	float& magnumDamageBoostTimer, float& damageReductionTimer, float& timeDilationTimer,
	float& doubleJumpEnergy, bool& doubleJumpUsed,
	bool& cheatGodMode, bool& cheatUnlimitedAmmo, bool& cheatNoGravity,
	bool& helperActive, float*& helperFloats, int*& helperInts, bool*& helperProjActive,
	Sprite*& helperSprite, Sprite*& helperProjSprite,
	char** lvl, int height, int width,
	int enemyCount, const int enKind[], bool enAlive[], bool enSpawned[], bool enActive[],
	int enHP[], float enX[], float enY[],
	float enVelX[], float enVelY[], int enDir[], bool enOnGround[],
	int enFrame[], float enFrameTimer[], float enPoseTimer[], bool enChasing[],
	Sprite enSprite[],
	const Texture& crawlerRightTexture, const Texture& crawlerLeftTexture,
	const Texture& jumperAirTexture, const Texture& jumperCrouchTexture,
	const Texture insectTextures[], const Texture& shooterIdleTexture,
	const Texture leopardRunTextures[], const Texture warriorPatrolTex[],
	const Texture& fishFallTex,
	float& lxElapsed, float& lxSpawnTimer, int& lxSpawnCycle, int& lxBurstPerType, int& lxTypeIdx,
	int& lxKillCount, float lxKillTimes[], int lxKillTypes[], int lxKillCap,
	const Font& p2Font, float gameScale, int maxP2Enemies,
	int& p2EnemyCount, int**& p2EnemyInts, float**& p2EnemyFloats,
	bool**& p2EnemyOnGround, Sprite**& p2EnemySprite, Text**& p2EnemyLabel,
	int& p2PipeCount, float**& p2PipeFloats, bool**& p2PipeIsOrb,
	Sprite**& p2PipeSprite, Text**& p2PipeLabel,
	const Texture p2OrbTextures[4], bool p2OrbTexturesLoaded,
	const Texture& p2OrbProjectileTexture, bool p2OrbProjectileLoaded,
	const Texture& blueBallTexture)
{
	ifstream fin(filename);
	if (!fin.is_open())
		return false;

	char header[32];
	header[0] = '\0';
	fin >> header;
	if (!cheatCodeEquals(header, "VPD_SAVE_V1"))
	{
		fin.close();
		return false;
	}

	int bOnGround = 0, bWasAir = 0, bCrouch = 0, bAlive = 1;
	int bLadder = 0, bVine = 0, bDjUsed = 0;
	int bGod = 0, bInf = 0, bNoGrav = 0, bHelper = 0, hFacing = 1;
	float hX = 0.f, hY = 0.f;

	if (!(fin >> currentLevel >> currentScreen)) { fin.close(); return false; }
	if (!(fin >> player_x >> player_y >> offset_y >> velocityY >> bOnGround >> bWasAir >> bCrouch >> facingDir)) { fin.close(); return false; }
	if (!(fin >> bAlive >> playerHP >> carryOverHP >> playerLives >> invulnTimer)) { fin.close(); return false; }
	if (!(fin >> bLadder >> bVine >> ladderCol >> activeVineCol >> activeVineTopRow >> activeVineBotRow >> vineSwingOffset)) { fin.close(); return false; }
	if (!(fin >> currentWeapon >> magnumAmmo >> grenadeAmmo >> playerScore >> timeRemaining)) { fin.close(); return false; }
	if (!(fin >> magnumDamageBoostTimer >> damageReductionTimer >> timeDilationTimer >> doubleJumpEnergy >> bDjUsed)) { fin.close(); return false; }
	if (!(fin >> bGod >> bInf >> bNoGrav >> bHelper >> hX >> hY >> hFacing)) { fin.close(); return false; }

	int savedH = 0, savedW = 0;
	if (!(fin >> savedH >> savedW) || savedH != height || savedW != width)
	{
		fin.close();
		return false;
	}

	load_screen(lvl, height, width, currentLevel, currentScreen);
	for (int r = 0; r < height; r += 1)
	{
		char rowLine[64];
		if (!(fin >> rowLine))
		{
			fin.close();
			return false;
		}
		for (int c = 0; c < width && rowLine[c] != '\0'; c += 1)
			lvl[r][c] = rowLine[c];
	}

	int savedEnCount = 0;
	if (!(fin >> savedEnCount)) { fin.close(); return false; }
	const int CRAWLER = 0, JUMPER = 1, INSECT = 2, SHOOTER = 3, LEOPARD = 4, TRIBAL = 5, FISH = 6;
	for (int i = 0; i < savedEnCount; i += 1)
	{
		int a = 0, sp = 0, act = 0, hp = 0, dir = -1, og = 1, fr = 0, ch = 0;
		float x = 0.f, y = 0.f, vx = 0.f, vy = 0.f, ft = 0.f, pt = 0.f;
		if (!(fin >> a >> sp >> act >> hp >> x >> y >> vx >> vy >> dir >> og >> fr >> ft >> pt >> ch))
		{
			fin.close();
			return false;
		}
		if (i < enemyCount)
		{
			enAlive[i] = (a != 0);
			enSpawned[i] = (sp != 0);
			enActive[i] = (act != 0);
			enHP[i] = hp;
			enX[i] = x;
			enY[i] = y;
			enVelX[i] = vx;
			enVelY[i] = vy;
			enDir[i] = dir;
			enOnGround[i] = (og != 0);
			enFrame[i] = fr;
			enFrameTimer[i] = ft;
			enPoseTimer[i] = pt;
			enChasing[i] = (ch != 0);
			if (enKind[i] == CRAWLER)
				enSprite[i].setTexture(dir >= 0 ? crawlerRightTexture : crawlerLeftTexture);
			else if (enKind[i] == JUMPER)
				enSprite[i].setTexture(enOnGround[i] ? jumperCrouchTexture : jumperAirTexture);
			else if (enKind[i] == INSECT)
				enSprite[i].setTexture(insectTextures[fr % 2]);
			else if (enKind[i] == SHOOTER)
				enSprite[i].setTexture(shooterIdleTexture);
			else if (enKind[i] == LEOPARD)
				enSprite[i].setTexture(leopardRunTextures[fr % 2]);
			else if (enKind[i] == TRIBAL)
				enSprite[i].setTexture(warriorPatrolTex[fr % 2]);
			else if (enKind[i] == FISH)
				enSprite[i].setTexture(fishFallTex);
			enSprite[i].setPosition(enX[i], enY[i]);
		}
	}

	int savedKillCount = 0;
	if (!(fin >> lxElapsed >> lxSpawnTimer >> lxSpawnCycle >> lxBurstPerType >> lxTypeIdx >> savedKillCount))
	{
		fin.close();
		return false;
	}
	lxKillCount = 0;
	for (int i = 0; i < savedKillCount; i += 1)
	{
		float kt = 0.f;
		int ktype = 0;
		if (!(fin >> kt >> ktype)) { fin.close(); return false; }
		if (lxKillCount < lxKillCap)
		{
			lxKillTimes[lxKillCount] = kt;
			lxKillTypes[lxKillCount] = ktype;
			lxKillCount += 1;
		}
	}

	p2_clear_enemies(p2EnemyCount, p2EnemyInts, p2EnemyFloats, p2EnemyOnGround, p2EnemySprite, p2EnemyLabel);
	p2_clear_pipes(p2PipeCount, p2PipeFloats, p2PipeIsOrb, p2PipeSprite, p2PipeLabel);

	int savedP2Count = 0;
	if (!(fin >> savedP2Count)) { fin.close(); return false; }
	for (int i = 0; i < savedP2Count; i += 1)
	{
		int iv[7];
		float fv[10];
		int og = 1;
		for (int j = 0; j < 7; j += 1)
			if (!(fin >> iv[j])) { fin.close(); return false; }
		for (int j = 0; j < 10; j += 1)
			if (!(fin >> fv[j])) { fin.close(); return false; }
		if (!(fin >> og)) { fin.close(); return false; }

		int slot = p2_spawn_enemy(iv[0], iv[1], iv[2], fv[0], fv[1], p2Font, fv[8],
			gameScale, maxP2Enemies, p2EnemyCount,
			p2EnemyInts, p2EnemyFloats, p2EnemyOnGround, p2EnemySprite, p2EnemyLabel,
			p2OrbTextures, p2OrbTexturesLoaded);
		if (slot >= 0)
		{
			for (int j = 0; j < 7; j += 1)
				p2EnemyInts[slot][j] = iv[j];
			for (int j = 0; j < 10; j += 1)
				p2EnemyFloats[slot][j] = fv[j];
			*p2EnemyOnGround[slot] = (og != 0);
			if (p2EnemyLabel[slot] != 0)
			{
				char code[3];
				char labelBuf[8];
				p2_code(iv[0], code);
				p2_build_label(labelBuf, code, iv[4]);
				(*p2EnemyLabel[slot]).setString(labelBuf);
				(*p2EnemyLabel[slot]).setPosition(fv[0], fv[1]);
			}
		}
	}
	fin.close();

	onGround = (bOnGround != 0);
	wasAirborne = (bWasAir != 0);
	isCrouching = (bCrouch != 0);
	playerAlive = (bAlive != 0);
	onLadder = (bLadder != 0);
	onVine = (bVine != 0);
	doubleJumpUsed = (bDjUsed != 0);
	cheatGodMode = (bGod != 0);
	cheatUnlimitedAmmo = (bInf != 0);
	cheatNoGravity = (bNoGrav != 0);

	if (bHelper != 0)
	{
		spawnHelperAlly(hX, hY, hFacing, helperActive,
			helperFloats, helperInts, helperProjActive, helperSprite, helperProjSprite,
			p2OrbTextures, p2OrbTexturesLoaded, crawlerRightTexture,
			p2OrbProjectileTexture, p2OrbProjectileLoaded, blueBallTexture);
	}
	else
	{
		destroyHelperAlly(helperActive, helperFloats, helperInts, helperProjActive, helperSprite, helperProjSprite);
	}

	return true;
}

int runGame(int startLevel, bool loadFromSave, const char playerName[])
{
	int screen_x = 1152;
	int screen_y = 896;
	bool returnToMenu = false;

	RenderWindow window(VideoMode(screen_x, screen_y), "VICE: Project Doom");
	float winW = static_cast<float>(screen_x);
	float winH = static_cast<float>(screen_y);
	float hudHeight = 134.f;
	float hudTop = winH - hudHeight;
	float scaleX = winW / static_cast<float>(screen_x);
	float scaleY = hudTop / static_cast<float>(screen_y);
	float gameScale = (scaleX < scaleY) ? scaleX : scaleY;
	float gameW = static_cast<float>(screen_x) * gameScale;
	float gameH = static_cast<float>(screen_y) * gameScale;
	float gameOffsetX = (winW - gameW) * 0.5f;
	float gameOffsetY = (hudTop - gameH) * 0.5f;

	Texture solidTextures[12];
	loadSolidColorTextures(solidTextures);

	// Fixed-step clock alternative to framerate limit (60 steps/sec)
	Clock stepClock;
	const float stepInterval = 1.f / 60.f;

	// Level specifics (14 rows x 18 cols of 64x64 tiles = 1152 x 896)
	const int cell_size = 64;
	const int height = 14;
	const int width = 18;
	char** lvl;

	// Player data (all frames and hitboxes standardized to 64x64) //changed this
	float player_x = 1;
	float player_y = 300;
	const float gravity = 1;
	const float moveSpeed = 5.0f;
	const float jumpSpeed = -18.0f;
	bool isCrouching = false;
	int facingDir = 1;
	player_x = 100.f;
	player_y = 640.f;

	// level and background textuures
	Texture bgTex;
	Sprite bgSprite;
	Texture blockTexture;
	Sprite blockSprite;
	bgTex.loadFromFile("Data/Backgrounds/night_city.png");
	bgSprite.setTexture(bgTex);
	bgSprite.setTextureRect(IntRect(0, 0, screen_x, screen_y));
	bgSprite.setScale(gameScale, gameScale);
	bgSprite.setPosition(0, 0);
	blockTexture.loadFromFile("Data/bb.png");
	blockSprite.setTexture(blockTexture);
	blockSprite.setScale(gameScale, gameScale);
	Texture breakableTexture;
	Sprite breakableSprite;
	breakableTexture.loadFromFile("Data/breakablebb.png");
	breakableSprite.setTexture(breakableTexture);
	if (breakableTexture.getSize().x > 0 && breakableTexture.getSize().y > 0)
	{
		breakableSprite.setScale(
			(static_cast<float>(cell_size) / static_cast<float>(breakableTexture.getSize().x)) * gameScale,
			(static_cast<float>(cell_size) / static_cast<float>(breakableTexture.getSize().y)) * gameScale
		);
	}
	Texture ladderTexture;
	Sprite ladderSprite;
	loadTex(ladderTexture, "Data/ladder.png");
	ladderSprite.setTexture(ladderTexture);
	ladderSprite.setScale(gameScale, gameScale);
	Texture ladderClimbTextures[3];
	Texture ladderAttackTextures[4];
	Texture ladderShootTextures[2];
	Texture ladderThrowTextures[4];
	if (!loadLadderTextures(ladderClimbTextures, ladderAttackTextures, ladderShootTextures, ladderThrowTextures))
	{
		return 0;
	}
	Texture bg2Tex;
	Sprite bg2Sprite;
	if (!loadTex(bg2Tex, "Data/bb34.png"))
	{
		return 0;
	}
	bg2Sprite.setTexture(bg2Tex);
	bg2Sprite.setPosition(0, 0);
	if (bg2Tex.getSize().x > 0 && bg2Tex.getSize().y > 0)
	{
		bg2Sprite.setScale(
			(static_cast<float>(screen_x) / static_cast<float>(bg2Tex.getSize().x)) * gameScale,
			(static_cast<float>(screen_y) / static_cast<float>(bg2Tex.getSize().y)) * gameScale
		);
	}

	Texture steelTexture;
	Sprite steelSprite;
	if (!loadTex(steelTexture, "Data/steel_block.png"))
	{
		return 0;
	}
	Texture pipeTexture;
	Texture pipeSidewaysTexture;
	Texture pipeTurnTexture;
	Texture lxWaterfall2Texture;
	Texture lxWaterFlowTexture;
	Texture lxWaterImpactTexture;
	Texture lxWaterTurnDownTexture;
	if (!loadTex(pipeTexture, "Data/pipe.png") ||
		!loadTex(pipeSidewaysTexture, "Data/pipe_sideways.png") ||
		!loadTex(pipeTurnTexture, "Data/pipe_turn.png") ||
		!loadTex(lxWaterfall2Texture, "Data/waterfall2.png") ||
		!loadTex(lxWaterFlowTexture, "Data/water_flow.png") ||
		!loadTex(lxWaterImpactTexture, "Data/water_impact.png") ||
		!loadTex(lxWaterTurnDownTexture, "Data/water_turn_down.png"))
	{
		return 0;
	}
	Sprite lxPipeSprite;
	Sprite lxWaterSprite;
	steelSprite.setTexture(steelTexture);
	if (steelTexture.getSize().x > 0 && steelTexture.getSize().y > 0)
	{
		steelSprite.setScale(
			(static_cast<float>(cell_size) / static_cast<float>(steelTexture.getSize().x)) * gameScale,
			(static_cast<float>(cell_size) / static_cast<float>(steelTexture.getSize().y)) * gameScale
		);
	}
	Texture chainsTexture;
	Sprite chainsSprite;
	if (!loadTex(chainsTexture, "Data/chains.png"))
	{
		return 0;
	}
	chainsSprite.setTexture(chainsTexture);
	if (chainsTexture.getSize().x > 0 && chainsTexture.getSize().y > 0)
	{
		// 3x3 tiles = 192x192 at 64px per tile (handles 576x576 source cleanly)
		chainsSprite.setScale(
			(static_cast<float>(3 * cell_size) / static_cast<float>(chainsTexture.getSize().x)) * gameScale,
			(static_cast<float>(3 * cell_size) / static_cast<float>(chainsTexture.getSize().y)) * gameScale
		);
	}

	Texture containerTexture;
	Sprite containerSprite;
	if (!loadTex(containerTexture, "Data/container.png"))
	{
		return 0;
	}
	containerSprite.setTexture(containerTexture);
	if (containerTexture.getSize().x > 0 && containerTexture.getSize().y > 0)
	{
		// 3x2 tiles = 192x128 at 64px per tile (handles 192x128 source cleanly)
		containerSprite.setScale(
			(static_cast<float>(3 * cell_size) / static_cast<float>(containerTexture.getSize().x)) * gameScale,
			(static_cast<float>(2 * cell_size) / static_cast<float>(containerTexture.getSize().y)) * gameScale
		);
	}

	// Level 3 Part 1 background and cavern tiles
	Texture bg3Tex;
	Sprite bg3Sprite;
	if (!loadTex(bg3Tex, "Data/bb35.png"))
	{
		return 0;
	}
	bg3Sprite.setTexture(bg3Tex);
	bg3Sprite.setPosition(0, 0);
	if (bg3Tex.getSize().x > 0 && bg3Tex.getSize().y > 0)
	{
		bg3Sprite.setScale(
			(static_cast<float>(screen_x) / static_cast<float>(bg3Tex.getSize().x)) * gameScale,
			(static_cast<float>(screen_y) / static_cast<float>(bg3Tex.getSize().y)) * gameScale
		);
	}

	Texture upperRockTexture;
	Sprite upperRockSprite;
	if (!loadTex(upperRockTexture, "Data/upper_rock.png"))
	{
		return 0;
	}
	upperRockSprite.setTexture(upperRockTexture);
	if (upperRockTexture.getSize().x > 0 && upperRockTexture.getSize().y > 0)
	{
		upperRockSprite.setScale(
			(static_cast<float>(cell_size) / static_cast<float>(upperRockTexture.getSize().x)) * gameScale,
			(static_cast<float>(cell_size) / static_cast<float>(upperRockTexture.getSize().y)) * gameScale
		);
	}

	Texture fillerRockTexture;
	Sprite fillerRockSprite;
	if (!loadTex(fillerRockTexture, "Data/filler_rock.png"))
	{
		return 0;
	}
	fillerRockSprite.setTexture(fillerRockTexture);
	if (fillerRockTexture.getSize().x > 0 && fillerRockTexture.getSize().y > 0)
	{
		fillerRockSprite.setScale(
			(static_cast<float>(cell_size) / static_cast<float>(fillerRockTexture.getSize().x)) * gameScale,
			(static_cast<float>(cell_size) / static_cast<float>(fillerRockTexture.getSize().y)) * gameScale
		);
	}

	Texture waterfallTexture;
	Sprite waterfallSprite;
	if (!loadTex(waterfallTexture, "Data/waterfall.png"))
	{
		return 0;
	}
	waterfallSprite.setTexture(waterfallTexture);
	if (waterfallTexture.getSize().x > 0 && waterfallTexture.getSize().y > 0)
	{
		waterfallSprite.setScale(
			(static_cast<float>(cell_size) / static_cast<float>(waterfallTexture.getSize().x)) * gameScale,
			(static_cast<float>(cell_size) / static_cast<float>(waterfallTexture.getSize().y)) * gameScale
		);
	}
	float waterfallScroll = 0.f;
	const float waterfallScrollSpeed = 180.f;

	Texture destructibleTexture;
	Sprite destructibleSprite;
	if (!loadTex(destructibleTexture, "Data/destructable.png"))
	{
		return 0;
	}
	destructibleSprite.setTexture(destructibleTexture);
	if (destructibleTexture.getSize().x > 0 && destructibleTexture.getSize().y > 0)
	{
		destructibleSprite.setScale(
			(static_cast<float>(cell_size) / static_cast<float>(destructibleTexture.getSize().x)) * gameScale,
			(static_cast<float>(cell_size) / static_cast<float>(destructibleTexture.getSize().y)) * gameScale
		);
	}

	// Level 3 Part 2 background and jungle tiles
	Texture bg3Part2Tex;
	Sprite bg3Part2Sprite;
	if (!loadTex(bg3Part2Tex, "Data/bb36.png"))
	{
		return 0;
	}
	bg3Part2Sprite.setTexture(bg3Part2Tex);
	bg3Part2Sprite.setPosition(0, 0);
	if (bg3Part2Tex.getSize().x > 0 && bg3Part2Tex.getSize().y > 0)
	{
		bg3Part2Sprite.setScale(
			(static_cast<float>(screen_x) / static_cast<float>(bg3Part2Tex.getSize().x)) * gameScale,
			(static_cast<float>(screen_y) / static_cast<float>(bg3Part2Tex.getSize().y)) * gameScale
		);
	}

	Texture groundTexture;
	Sprite groundSprite;
	if (!loadTex(groundTexture, "Data/ground.png"))
	{
		return 0;
	}
	groundSprite.setTexture(groundTexture);
	if (groundTexture.getSize().x > 0 && groundTexture.getSize().y > 0)
	{
		groundSprite.setScale(
			(static_cast<float>(cell_size) / static_cast<float>(groundTexture.getSize().x)) * gameScale,
			(static_cast<float>(cell_size) / static_cast<float>(groundTexture.getSize().y)) * gameScale
		);
	}

	Texture underwaterTexture;
	Sprite underwaterSprite;
	if (!loadTex(underwaterTexture, "Data/underwater_block.png"))
	{
		return 0;
	}
	underwaterSprite.setTexture(underwaterTexture);
	if (underwaterTexture.getSize().x > 0 && underwaterTexture.getSize().y > 0)
	{
		underwaterSprite.setScale(
			(static_cast<float>(cell_size) / static_cast<float>(underwaterTexture.getSize().x)) * gameScale,
			(static_cast<float>(cell_size) / static_cast<float>(underwaterTexture.getSize().y)) * gameScale
		);
	}

	Texture grassTexture;
	Sprite grassSprite;
	if (!loadTex(grassTexture, "Data/grass.png"))
	{
		return 0;
	}
	grassSprite.setTexture(grassTexture);
	if (grassTexture.getSize().x > 0 && grassTexture.getSize().y > 0)
	{
		grassSprite.setScale(
			(static_cast<float>(cell_size) / static_cast<float>(grassTexture.getSize().x)) * gameScale,
			(static_cast<float>(cell_size) / static_cast<float>(grassTexture.getSize().y)) * gameScale
		);
	}

	Texture stumpTexture;
	Sprite stumpSprite;
	if (!loadTex(stumpTexture, "Data/stump.png"))
	{
		return 0;
	}
	stumpSprite.setTexture(stumpTexture);
	if (stumpTexture.getSize().x > 0 && stumpTexture.getSize().y > 0)
	{
		// 3x3 tiles = 192x192 at 64px per tile (same one-way footprint as chains)
		stumpSprite.setScale(
			(static_cast<float>(3 * cell_size) / static_cast<float>(stumpTexture.getSize().x)) * gameScale,
			(static_cast<float>(3 * cell_size) / static_cast<float>(stumpTexture.getSize().y)) * gameScale
		);
	}

	Texture breakableVineTexture;
	Sprite breakableVineSprite;
	if (!loadTex(breakableVineTexture, "Data/breakable_vines.png"))
	{
		return 0;
	}
	breakableVineSprite.setTexture(breakableVineTexture);
	if (breakableVineTexture.getSize().x > 0 && breakableVineTexture.getSize().y > 0)
	{
		breakableVineSprite.setScale(
			(static_cast<float>(cell_size) / static_cast<float>(breakableVineTexture.getSize().x)) * gameScale,
			(static_cast<float>(cell_size) / static_cast<float>(breakableVineTexture.getSize().y)) * gameScale
		);
	}

	Texture vineTexture;
	Sprite vineSprite;
	if (!loadTex(vineTexture, "Data/vines.png"))
	{
		return 0;
	}
	vineSprite.setTexture(vineTexture);
	if (vineTexture.getSize().x > 0 && vineTexture.getSize().y > 0)
	{
		vineSprite.setScale(
			(static_cast<float>(cell_size) / static_cast<float>(vineTexture.getSize().x)) * gameScale,
			(static_cast<float>(cell_size) / static_cast<float>(vineTexture.getSize().y)) * gameScale
		);
	}

	bool onLadder = false;
	bool onVine = false;
	int ladderCol = 0;
	int activeVineCol = -1;
	int activeVineTopRow = 0;
	int activeVineBotRow = 0;
	float vineSwingOffset = 0.f;
	const float vineSwingMax = 64.f;
	const float vineSwingSpeed = 240.f;
	const float vineReturnSpeed = 200.f;
	bool vineBroken[14][18] = {};
	float vineRegrowTimer[14][18] = {};
	const float ladderSpeed = 4.0f;
	int ladderClimbFrame = 0;
	float ladderClimbElapsed = 0.f;
	bool ladderShootActive = false;
	int ladderShootFrame = 0;
	float ladderShootElapsed = 0.f;

	const int MAX_FALLING = 32;
	int breakState[14][18] = {};
	float breakTimer[14][18] = {};
	bool fallActive[MAX_FALLING] = {};
	float fallX[MAX_FALLING] = {};
	float fallY[MAX_FALLING] = {};
	float fallTimer[MAX_FALLING] = {};

	// Music initialisation
	Music lvlMusic;
	lvlMusic.openFromFile("Data/Music/mus.ogg");
	lvlMusic.setVolume(20);
	lvlMusic.play();
	lvlMusic.setLoop(true);

	float hitleft = 0.0f;
	float hitTop = 0.0f;
	float hitWidth = 0.0f;
	float hitHeight = 0.0f;
	bool showDebugHitbox = false;  //keep
	bool toggledkeyHeld = false; //keep 
	const Color playerDebugFill(0, 255, 0, 70);
	const Color playerDebugOutline(0, 255, 0, 255);
	const Color swordDebugFill(255, 0, 0, 70);
	const Color swordDebugOutline(255, 0, 0, 255);
	const Color enemyDebugFill(170, 0, 255, 70);
	const Color enemyDebugOutline(170, 0, 255, 255);
	const Color shotDebugFill(0, 180, 255, 70);
	const Color shotDebugOutline(0, 180, 255, 255);
	const Color grenadeDebugFill(139, 69, 19, 70);
	const Color grenadeDebugOutline(139, 69, 19, 255);


	Texture PlayerTexture;
	Sprite PlayerSprite;

	bool onGround = false;
	bool wasAirborne = false;

	float offset_y = 0;
	float velocityY = 0;

	float terminal_Velocity = 20;

	int PlayerHeight = 64;
	int PlayerWidth = 64;

	PlayerTexture.loadFromFile("Data/idle.png");
	PlayerSprite.setTexture(PlayerTexture);
	PlayerSprite.setPosition(player_x, player_y);

	Texture attackStandTextures[4];
	Texture attackCrouchTextures[4];
	Texture attackJumpTextures[4];
	bool attackActive = false;
	bool attackKeyHeld = false;
	bool attackHitDone = false;
	int attackFrame = 0;
	float attackElapsed = 0.0f;
	const int SWORD_WEAPON = 0;
	const int BLUE_SHOTGUN = 1;
	const int GRENADE_WEAPON = 2;
	int currentWeapon = SWORD_WEAPON;
	bool tKeyHeld = false;

	Texture blueBallTexture;
	Sprite blueBallSprite;
	if (!loadTex(blueBallTexture, "Data/blue_ball.png"))
	{
		return 0;
	}
	blueBallSprite.setTexture(blueBallTexture);
	const IntRect blueBallVisibleRect(7, 9, 10, 7);
	const float blueBallScale = 3.f;
	blueBallSprite.setTextureRect(blueBallVisibleRect);
	blueBallSprite.setScale(blueBallScale, blueBallScale);
	const int shotWidth = static_cast<int>(static_cast<float>(blueBallVisibleRect.width) * blueBallScale);
	const int shotHeight = static_cast<int>(static_cast<float>(blueBallVisibleRect.height) * blueBallScale);
	const int SHOT_DAMAGE = 1;
	const int SWORD_DAMAGE = 1;
	const float shotSpeed = 1200.f;
	bool shotActive = false;
	float shotX = 0.f;
	float shotY = 0.f;
	float shotTraveled = 0.f;
	float shotMaxDistance = 0.f;
	int shotDir = 1;

	Texture throwTextures[4];
	Texture jumpThrowTextures[4];
	Texture crouchThrowTexture;
	if (!loadThrowTextures(throwTextures, jumpThrowTextures))
	{
		return 0;
	}
	if (!loadTex(crouchThrowTexture, "Data/crouch_attack1.png"))
	{
		return 0;
	}

	Texture blackBallTexture;
	Sprite blackBallSprite;
	if (!loadTex(blackBallTexture, "Data/black_ball.png"))
	{
		return 0;
	}
	blackBallSprite.setTexture(blackBallTexture);
	const float grenadeScale = 2.f;
	blackBallSprite.setTextureRect(blueBallVisibleRect);
	blackBallSprite.setScale(grenadeScale, grenadeScale);
	const int grenadeWidth = static_cast<int>(static_cast<float>(blueBallVisibleRect.width) * grenadeScale);
	const int grenadeHeight = static_cast<int>(static_cast<float>(blueBallVisibleRect.height) * grenadeScale);
	const float GRENADE_SPEED = 900.f;
	const float GRENADE_GRAVITY = 2600.f;
	const int GRENADE_DAMAGE = 1;
	bool grenadeActive = false;
	float grenadeX = 0.f;
	float grenadeY = 0.f;
	float grenadeVelX = 0.f;
	float grenadeVelY = 0.f;

	if (!loadSwordAttack(attackStandTextures, attackCrouchTextures, attackJumpTextures))
	{
		return 0;
	}

	Texture jumpTexture;
	if (!loadJumpTexture(jumpTexture))
	{
		return 0;
	}

	Texture runTextures[4];
	if (!loadRunTextures(runTextures))
	{
		return 0;
	}
	int runFrame = 0;
	float runElapsed = 0.0f;

	Texture crouchTexture;
	Texture crouchWalkTextures[4];
	if (!loadCrouchTextures(crouchTexture, crouchWalkTextures))
	{
		return 0;
	}
	int crouchWalkFrame = 0;
	float crouchWalkElapsed = 0.0f;

	bool playerAlive = true;
	const float PLAYER_MAX_HP = 100.0f;
	const float ENEMY_HIT_DAMAGE = 10.0f; // 10 hits at 100 HP (75% reduced = 2.5 dmg/hit during Meat buff)
	float playerHP = PLAYER_MAX_HP;
	float carryOverHP = 0.f;
	int playerLives = static_cast<int>(PLAYER_MAX_HP / ENEMY_HIT_DAMAGE);

	// Powerup textures, pickup state, and active buff state
	Texture ammoPickupTex, meatPickupTex, clockPickupTex, doubleJumpPickupTex;
	Sprite ammoPickupSprite, meatPickupSprite, clockPickupSprite, doubleJumpPickupSprite;
	if (!loadPowerupTextures(ammoPickupTex, ammoPickupSprite,
		meatPickupTex, meatPickupSprite,
		clockPickupTex, clockPickupSprite,
		doubleJumpPickupTex, doubleJumpPickupSprite, cell_size, gameScale))
	{
		return 0;
	}
	bool ammoDropActive = false;
	float ammoDropX = 0.f, ammoDropY = 0.f, ammoDropLifeTimer = 0.f;
	const int STARTING_MAGNUM_AMMO = 20;
	int magnumAmmo = STARTING_MAGNUM_AMMO;
	const int MAX_GRENADE_AMMO = 3;
	int grenadeAmmo = MAX_GRENADE_AMMO;
	int playerScore = 0;
	int timeRemaining = -1; // negative = infinite time
	float waterfallTimer = 0.f;
	float magnumDamageBoostTimer = 0.f;

	bool meatPickupActive = false;
	float meatPickupX = 0.f, meatPickupY = 0.f, meatSpawnTimer = 0.f, meatLifeTimer = 0.f;
	float damageReductionTimer = 0.f;

	bool clockPickupActive = false;
	float clockPickupX = 0.f, clockPickupY = 0.f, clockSpawnTimer = 0.f, clockLifeTimer = 0.f;
	float timeDilationTimer = 0.f;

	bool doubleJumpPickupActive = false;
	float doubleJumpPickupX = 0.f, doubleJumpPickupY = 0.f, doubleJumpSpawnTimer = 0.f, doubleJumpLifeTimer = 0.f;
	float doubleJumpEnergy = 0.f;
	const float DOUBLE_JUMP_COST = 25.f;
	const float DOUBLE_JUMP_PICKUP_GAIN = 50.f;
	const float DOUBLE_JUMP_MAX_ENERGY = 100.f;
	bool doubleJumpUsed = false;
	bool jumpKeyHeld = false;
	float invulnTimer = 0.f;
	const float invulnDuration = 1.f;
	const float playerStartX = player_x;
	const float playerStartY = player_y;
	bool rKeyHeld = false;
	bool playerKnockbackActive = false;
	float playerKnockbackTimer = 0.f;
	int playerKnockbackDirection = 0;
	int hitFrame = 0;
	float hitFrameTimer = 0.f;
	const float hitFrameDuration = 0.12f;
	const float knockbackDuration = 0.25f;
	const float knockbackSpeed = 300.f;
	const float knockbackPop = -10.f;
	float enemyCollisionY = player_y;

	Texture playerHitTextures[2];
	loadTex(playerHitTextures[0], "Data/hurt1.png");
	loadTex(playerHitTextures[1], "Data/hurt2.png");

	Font lifeLostFont;
	Font respawnFont;
	bool messageFontLoaded = lifeLostFont.loadFromFile("Data/Fonts/vcr_osd_mono.ttf") &&
		respawnFont.loadFromFile("Data/Fonts/poppins-bold.ttf");
	Text lifeLostText;
	Text respawnText;
	if (messageFontLoaded)
	{
		unsigned int lifeLostSize = static_cast<unsigned int>(64.f * gameScale);
		if (lifeLostSize < 24) lifeLostSize = 24;
		lifeLostText.setFont(lifeLostFont);
		lifeLostText.setString("Life Lost 0 HP");
		lifeLostText.setCharacterSize(lifeLostSize);
		lifeLostText.setFillColor(Color::White);

		unsigned int respawnSize = static_cast<unsigned int>(28.f * gameScale);
		if (respawnSize < 14) respawnSize = 14;
		respawnText.setFont(respawnFont);
		respawnText.setString("Press R to respawn");
		respawnText.setCharacterSize(respawnSize);
		respawnText.setFillColor(Color::White);
	}
	Sprite deathOverlay;
	setSpriteTextureFull(deathOverlay, selectSolidColorTexture(solidTextures, Color(0, 0, 0, 150)));
	deathOverlay.setScale(static_cast<float>(screen_x) * gameScale, static_cast<float>(screen_y) * gameScale);

	// --- HUD background, sidebars, and Phase 2 scaffolding ---
	Texture hitboxTexture;
	if (!loadTex(hitboxTexture, "Data/hitbox.png"))
	{
		return 0;
	}
	float hitboxTexW = hitboxTexture.getSize().x > 0 ? static_cast<float>(hitboxTexture.getSize().x) : 64.f;
	float hitboxTexH = hitboxTexture.getSize().y > 0 ? static_cast<float>(hitboxTexture.getSize().y) : 64.f;

	Sprite hudBgSprite;
	setSpriteTextureFull(hudBgSprite, selectSolidColorTexture(solidTextures, Color::Black));
	hudBgSprite.setPosition(0.f, hudTop);
	hudBgSprite.setScale(winW, hudHeight);

	float gameRight = gameOffsetX + gameW;
	float gameBottom = gameOffsetY + gameH;

	Sprite padTopSprite;
	setSpriteTextureFull(padTopSprite, selectSolidColorTexture(solidTextures, Color::Black));
	padTopSprite.setPosition(0.f, 0.f);
	padTopSprite.setScale(winW, gameOffsetY);

	Sprite padBottomSprite;
	setSpriteTextureFull(padBottomSprite, selectSolidColorTexture(solidTextures, Color::Black));
	padBottomSprite.setPosition(0.f, gameBottom);
	padBottomSprite.setScale(winW, hudTop - gameBottom);

	Sprite padLeftSprite;
	setSpriteTextureFull(padLeftSprite, selectSolidColorTexture(solidTextures, Color::Black));
	padLeftSprite.setPosition(0.f, gameOffsetY);
	padLeftSprite.setScale(gameOffsetX, gameH);

	Sprite padRightSprite;
	setSpriteTextureFull(padRightSprite, selectSolidColorTexture(solidTextures, Color::Black));
	padRightSprite.setPosition(gameRight, gameOffsetY);
	padRightSprite.setScale(winW - gameRight, gameH);

	const int P2_BRUTE = 7;
	const int P2_JACK = 8;
	const int P2_ORB = 9;
	const int P2_RAT = 10;
	const int P2_LEAPER = 11;
	const int P2_MAX_ENEMIES = 24;
	const int P2_MAX_PIPES = 64;
	const bool P2_ORB_PNG_FACES_RIGHT = true;

	Texture p2OrbTextures[4];
	bool p2OrbTexturesLoaded = false;
	Texture p2OrbProjectileTexture;
	bool p2OrbProjectileLoaded = false;

	int p2EnemyCount = 0;
	int** p2EnemyInts = 0;
	float** p2EnemyFloats = 0;
	bool** p2EnemyOnGround = 0;
	Sprite** p2EnemySprite = 0;
	Text** p2EnemyLabel = 0;

	int p2PipeCount = 0;
	float** p2PipeFloats = 0;
	bool** p2PipeIsOrb = 0;
	Sprite** p2PipeSprite = 0;
	Text** p2PipeLabel = 0;

	Font p2Font;
	bool p2FontLoaded = p2Font.loadFromFile("Data/Fonts/vcr_osd_mono.ttf");

	Text gateText;
	if (p2FontLoaded)
	{
		unsigned int gateSize = static_cast<unsigned int>(20.f * gameScale);
		if (gateSize < 12) gateSize = 12;
		gateText.setFont(p2Font);
		gateText.setCharacterSize(gateSize);
		gateText.setPosition(20.f, 16.f);
	}

	Sprite zoneSprite;
	zoneSprite.setTexture(hitboxTexture);
	Text zoneText;
	if (p2FontLoaded)
	{
		unsigned int zoneSize = static_cast<unsigned int>(20.f * gameScale);
		if (zoneSize < 12) zoneSize = 12;
		zoneText.setFont(p2Font);
		zoneText.setCharacterSize(zoneSize);
		zoneText.setFillColor(Color::White);
	}

	// --- Bottom 15% 4-Column HUD Setup ---
	float hudColW = winW / 4.f;
	float hudPadX = hudColW * 0.08f;
	float hudRow1Y = hudTop + hudHeight * 0.10f;
	float hudRow2Y = hudTop + hudHeight * 0.39f;
	float hudRow3Y = hudTop + hudHeight * 0.68f;
	unsigned int hudTextSize = static_cast<unsigned int>(hudHeight * 0.20f);
	if (hudTextSize < 14) hudTextSize = 14;
	unsigned int hudSmallTextSize = static_cast<unsigned int>(hudHeight * 0.15f);
	if (hudSmallTextSize < 12) hudSmallTextSize = 12;

	Text hudScoreLabelText;
	Text hudScoreValueText;
	Text hudStageLabelText;
	Text hudMagText;
	Text hudGrenadeText;
	Text hudLevelStageText;
	Text hudTimeLabelText;
	Text hudTimeValueText;
	Text hudDjText;
	Text hudBuffsText;
	Text hudHealthText;

	if (p2FontLoaded)
	{
		// Column 1: SCORE label, player score, STAGE label
		hudScoreLabelText.setFont(p2Font);
		hudScoreLabelText.setCharacterSize(hudTextSize);
		hudScoreLabelText.setFillColor(Color(255, 220, 80));
		hudScoreLabelText.setString("SCORE");
		hudScoreLabelText.setPosition(hudPadX, hudRow1Y);

		hudScoreValueText.setFont(p2Font);
		hudScoreValueText.setCharacterSize(hudTextSize);
		hudScoreValueText.setFillColor(Color::White);
		hudScoreValueText.setPosition(hudPadX, hudRow2Y);

		hudStageLabelText.setFont(p2Font);
		hudStageLabelText.setCharacterSize(hudTextSize);
		hudStageLabelText.setFillColor(Color(120, 220, 255));
		hudStageLabelText.setString("STAGE");
		hudStageLabelText.setPosition(hudPadX, hudRow3Y);

		// Column 2: MAG + count, GRN + count, Level : Stage
		hudMagText.setFont(p2Font);
		hudMagText.setCharacterSize(hudTextSize);
		hudMagText.setFillColor(Color::White);
		hudMagText.setPosition(hudColW + hudPadX, hudRow1Y);

		hudGrenadeText.setFont(p2Font);
		hudGrenadeText.setCharacterSize(hudTextSize);
		hudGrenadeText.setFillColor(Color::White);
		hudGrenadeText.setPosition(hudColW + hudPadX, hudRow2Y);

		hudLevelStageText.setFont(p2Font);
		hudLevelStageText.setCharacterSize(hudTextSize);
		hudLevelStageText.setFillColor(Color(120, 220, 255));
		hudLevelStageText.setPosition(hudColW + hudPadX, hudRow3Y);

		// Column 3: TIME, Double-Jump Energy, and active powerup buff timers
		hudTimeLabelText.setFont(p2Font);
		hudTimeLabelText.setCharacterSize(hudTextSize);
		hudTimeLabelText.setFillColor(Color(255, 220, 80));
		hudTimeLabelText.setString("TIME");
		hudTimeLabelText.setPosition(hudColW * 2.f + hudPadX, hudRow1Y);

		hudTimeValueText.setFont(p2Font);
		hudTimeValueText.setCharacterSize(hudTextSize);
		hudTimeValueText.setFillColor(Color::White);
		hudTimeValueText.setPosition(hudColW * 2.f + hudPadX + hudColW * 0.36f, hudRow1Y);

		hudDjText.setFont(p2Font);
		hudDjText.setCharacterSize(hudSmallTextSize);
		hudDjText.setFillColor(Color(150, 235, 255));
		hudDjText.setPosition(hudColW * 2.f + hudPadX, hudRow2Y);

		hudBuffsText.setFont(p2Font);
		hudBuffsText.setCharacterSize(hudSmallTextSize);
		hudBuffsText.setFillColor(Color(255, 210, 120));
		hudBuffsText.setPosition(hudColW * 2.f + hudPadX, hudRow3Y);

		// Column 4: Health label & bar
		hudHealthText.setFont(p2Font);
		hudHealthText.setCharacterSize(hudTextSize);
		hudHealthText.setFillColor(Color(120, 255, 120));
		hudHealthText.setPosition(hudColW * 3.f + hudPadX, hudRow1Y);
	}

	float hudBarX = hudColW * 3.f + hudPadX;
	float hudBarY = hudRow2Y + hudHeight * 0.05f;
	float hudBarMaxW = hudColW - hudPadX * 2.f;
	float hudBarH = hudHeight * 0.26f;

	Sprite hudHealthBarSprite;
	hudHealthBarSprite.setTexture(hitboxTexture);
	hudHealthBarSprite.setPosition(hudBarX, hudBarY);
	hudHealthBarSprite.setScale(hudBarMaxW / hitboxTexW, hudBarH / hitboxTexH);

	Sprite pauseDimSprite;
	setSpriteTextureFull(pauseDimSprite, selectSolidColorTexture(solidTextures, Color(0, 0, 0, 180)));
	pauseDimSprite.setPosition(0.f, 0.f);
	pauseDimSprite.setScale(winW, winH);

	float pausePanelW = winW * 0.46f;
	if (pausePanelW < 480.f) pausePanelW = 480.f;
	if (pausePanelW > winW * 0.84f) pausePanelW = winW * 0.84f;
	float pausePanelH = winH * 0.52f;
	if (pausePanelH < 340.f) pausePanelH = 340.f;
	if (pausePanelH > winH * 0.84f) pausePanelH = winH * 0.84f;
	float pausePanelX = (winW - pausePanelW) * 0.5f;
	float pausePanelY = (winH - pausePanelH) * 0.5f;

	Sprite pausePanelSprite;
	setSpriteTextureFull(pausePanelSprite, selectSolidColorTexture(solidTextures, Color(18, 22, 32)));
	pausePanelSprite.setPosition(pausePanelX, pausePanelY);
	pausePanelSprite.setScale(pausePanelW, pausePanelH);

	Sprite pausePanelEdgeSprite;
	setSpriteTextureFull(pausePanelEdgeSprite, selectSolidColorTexture(solidTextures, Color(120, 220, 255)));
	pausePanelEdgeSprite.setPosition(pausePanelX, pausePanelY);
	pausePanelEdgeSprite.setScale(pausePanelW, 3.f);

	unsigned int pauseTitleSize = static_cast<unsigned int>(pausePanelH * 0.10f);
	if (pauseTitleSize < 24) pauseTitleSize = 24;
	unsigned int pauseOptionSize = static_cast<unsigned int>(pausePanelH * 0.075f);
	if (pauseOptionSize < 18) pauseOptionSize = 18;
	unsigned int pauseHintSize = static_cast<unsigned int>(pausePanelH * 0.05f);
	if (pauseHintSize < 13) pauseHintSize = 13;

	Font* pauseFontPtr = messageFontLoaded ? &respawnFont : (p2FontLoaded ? &p2Font : 0);
	Text pauseTitleText;
	Text pauseOptionText[4];
	Text pauseCursorText;
	Text pauseHintText;
	Text pauseCheatInputText;
	Text pauseStatusText;
	Text startLbLineText;
	Text statusToastText;
	if (pauseFontPtr != 0)
	{
		pauseTitleText.setFont(*pauseFontPtr);
		pauseTitleText.setCharacterSize(pauseTitleSize);
		pauseTitleText.setFillColor(Color(120, 220, 255));
		pauseTitleText.setPosition(pausePanelX + pausePanelW * 0.08f, pausePanelY + pausePanelH * 0.08f);

		for (int i = 0; i < 4; i += 1)
		{
			pauseOptionText[i].setFont(*pauseFontPtr);
			pauseOptionText[i].setCharacterSize(pauseOptionSize);
			pauseOptionText[i].setPosition(pausePanelX + pausePanelW * 0.16f,
				pausePanelY + pausePanelH * (0.28f + static_cast<float>(i) * 0.12f));
		}

		pauseCursorText.setFont(*pauseFontPtr);
		pauseCursorText.setCharacterSize(pauseOptionSize);
		pauseCursorText.setFillColor(Color(255, 220, 80));
		pauseCursorText.setString(">");
		pauseCursorText.setPosition(pausePanelX + pausePanelW * 0.09f,
			pausePanelY + pausePanelH * 0.28f);

		pauseCheatInputText.setFont(*pauseFontPtr);
		unsigned int cheatInputSize = static_cast<unsigned int>(pauseOptionSize * 1.25f);
		if (cheatInputSize < 22) cheatInputSize = 22;
		pauseCheatInputText.setCharacterSize(cheatInputSize);
		pauseCheatInputText.setFillColor(Color(255, 220, 80));
		pauseCheatInputText.setPosition(pausePanelX + pausePanelW * 0.10f, pausePanelY + pausePanelH * 0.38f);

		pauseStatusText.setFont(*pauseFontPtr);
		pauseStatusText.setCharacterSize(pauseHintSize + 2);
		pauseStatusText.setFillColor(Color(120, 255, 140));
		pauseStatusText.setPosition(pausePanelX + pausePanelW * 0.08f, pausePanelY + pausePanelH * 0.72f);

		pauseHintText.setFont(*pauseFontPtr);
		pauseHintText.setCharacterSize(pauseHintSize);
		pauseHintText.setFillColor(Color(170, 180, 195));
		pauseHintText.setPosition(pausePanelX + pausePanelW * 0.08f, pausePanelY + pausePanelH * 0.82f);

		startLbLineText.setFont(p2FontLoaded ? p2Font : *pauseFontPtr);
		unsigned int lbLineSize = static_cast<unsigned int>(pauseOptionSize * 0.85f);
		if (lbLineSize < 16) lbLineSize = 16;
		startLbLineText.setCharacterSize(lbLineSize);
		startLbLineText.setFillColor(Color::White);

		statusToastText.setFont(p2FontLoaded ? p2Font : *pauseFontPtr);
		unsigned int toastSize = static_cast<unsigned int>(22.f * gameScale);
		if (toastSize < 14) toastSize = 14;
		statusToastText.setCharacterSize(toastSize);
		statusToastText.setFillColor(Color(255, 230, 90));
	}

	Texture crawlerRightTexture;
	Texture crawlerLeftTexture;
	loadTex(crawlerRightTexture, "Data/crawler_right.png");
	loadTex(crawlerLeftTexture, "Data/crawler_left.png");

	Texture jumperAirTexture;
	Texture jumperCrouchTexture;
	loadTex(jumperAirTexture, "Data/jiangshi1_left.png");
	loadTex(jumperCrouchTexture, "Data/jiangshi2_left.png");

	const int insectFrameCount = 2;
	Texture insectTextures[2];
	loadTex(insectTextures[0], "Data/bird_left.png");
	loadTex(insectTextures[1], "Data/bird_right.png");

	const int enemyWidth = 64;
	const int enemyHeight = 64;
	const int LX_KILL_CAP = 64;
	float lxKillTimes[LX_KILL_CAP] = {};
	int lxKillTypes[LX_KILL_CAP] = {};
	int lxKillCount = 0;
	float lxElapsed = 0.f;
	float lxSpawnTimer = 0.f;
	const float lxSpawnInterval = 4.0f;
	int lxSpawnCycle = 0;
	int lxBurstPerType = 1;
	int lxTypeIdx = 0;
	const int ENEMY_HP = 1;
	const float crawlerSpeed = 200.f;
	const float jumperGravity = 1200.f;
	const float jumperJumpSpeed = -400.f;
	const float jumperHorizontalSpeed = 50.f;
	const float jumperCrouchTime = 0.4f;
	const float insectSpeedX = 150.f;
	const float insectSpeedY = 110.f;
	const float insectFrameDuration = 0.15f;
	// Shooter enemy textures and projectile parameters
	Texture shooterIdleTexture;
	Texture shooterShootTexture;
	Texture shooterBoltTexture;
	Sprite shooterBoltSprite;
	loadTex(shooterIdleTexture, "Data/shooter1.png");
	loadTex(shooterShootTexture, "Data/shooter2.png");
	loadTex(shooterBoltTexture, "Data/bolt.png");
	shooterBoltSprite.setTexture(shooterBoltTexture);
	const int boltWidth = static_cast<int>(shooterBoltTexture.getSize().x);
	const int boltHeight = static_cast<int>(shooterBoltTexture.getSize().y);

	const float MUZZLE_INSET_X = 26.f;  // how far inside the sprite edge the bolt starts
	const float MUZZLE_Y = 28.f;        // pixels down from the TOP of the shooter PNG to its gun
	const float SHOOTER_INTERVAL = 1.5f;         // seconds between shots
	const float SHOOTER_POSE_TIME = 0.3f;        // how long the shoot PNG shows
	const float BOLT_SPEED = 400.f;
	const float BOLT_MAX_DISTANCE = 640.f;

	// Leopard enemy textures and parameters
	Texture leopardRunTextures[2];
	Texture leopardJumpTexture;
	loadTex(leopardRunTextures[0], "Data/leopard1.png");
	loadTex(leopardRunTextures[1], "Data/leopard2.png");
	loadTex(leopardJumpTexture, "Data/leopard3.png");

	const float LEOPARD_SPEED = 320.f;        // run speed (player is 300)
	const float LEOPARD_GRAVITY = 1200.f;
	const float LEOPARD_JUMP_SPEED = -450.f;  // jump strength
	const float LEOPARD_FRAME_TIME = 0.1f;    // seconds per run frame
	const bool LEOPARD_PNG_FACES_RIGHT = true;

	// Tribal warrior enemy textures and parameters
	Texture warriorPatrolTex[2];
	Texture warriorChaseTex[2];
	loadTex(warriorPatrolTex[0], "Data/warrior1.png");
	loadTex(warriorPatrolTex[1], "Data/warrior2.png");
	loadTex(warriorChaseTex[0], "Data/warrior3.png");
	loadTex(warriorChaseTex[1], "Data/warrior4.png");

	const float WARRIOR_PATROL_SPEED = 60.f;
	const float WARRIOR_CHASE_SPEED = 280.f;
	const float WARRIOR_DETECT_RANGE = 350.f;
	const float WARRIOR_GRAVITY = 1200.f;
	const float WARRIOR_PATROL_FRAME = 0.25f;
	const float WARRIOR_CHASE_FRAME = 0.10f;
	const bool  WARRIOR_PNG_FACES_RIGHT = false;

	// Fish enemy and snow projectile textures
	Texture fishRiseTex, fishPeakTex, fishFallTex, snowTexture;
	loadTex(fishRiseTex, "Data/fish1.png");
	loadTex(fishPeakTex, "Data/fish2.png");
	loadTex(fishFallTex, "Data/fish3.png");
	loadTex(snowTexture, "Data/snoww.png");

	loadPhase2OrbTextures(p2OrbTextures, p2OrbTexturesLoaded,
		p2OrbProjectileTexture, p2OrbProjectileLoaded);

	Sprite snowSprite;
	snowSprite.setTexture(snowTexture);
	snowSprite.setScale(gameScale, gameScale);
	const int snowWidth = static_cast<int>(snowTexture.getSize().x);
	const int snowHeight = static_cast<int>(snowTexture.getSize().y);

	const float FISH_GRAVITY = 1500.f;
	const float FISH_FALL_SPEED = 180.f;
	const float FISH_HOVER_TIME = 0.25f;
	const float SNOW_FALL_SPEED = 130.f;
	const float SNOW_SIDE_SPEED = 90.f;
	const int MAX_SNOW = 30;
	bool snowActive[MAX_SNOW] = {};
	float snowX[MAX_SNOW] = {};
	float snowY[MAX_SNOW] = {};
	float snowVelX[MAX_SNOW] = {};
	float snowVelY[MAX_SNOW] = {};


	const int MAX_ENEMIES = 128;
	const int CRAWLER = 0;
	const int JUMPER = 1;
	const int INSECT = 2;
	const int SHOOTER = 3;
	const int LEOPARD = 4;
	const int TRIBAL = 5;
	const int FISH = 6;
	int enemyCount = 0;
	int enKind[MAX_ENEMIES];
	int enLevel[MAX_ENEMIES];
	int enScreen[MAX_ENEMIES];
	bool enAlive[MAX_ENEMIES];
	bool enSpawned[MAX_ENEMIES];
	bool enActive[MAX_ENEMIES];
	float enX[MAX_ENEMIES];
	float enY[MAX_ENEMIES];
	float enVelX[MAX_ENEMIES];
	float enVelY[MAX_ENEMIES];
	int enDir[MAX_ENEMIES];
	int enStartDir[MAX_ENEMIES];
	bool enOnGround[MAX_ENEMIES];
	float enStartX[MAX_ENEMIES];
	float enStartY[MAX_ENEMIES];
	float enDelay[MAX_ENEMIES];
	float enPatrolL[MAX_ENEMIES];
	float enPatrolR[MAX_ENEMIES];
	float enRise[MAX_ENEMIES];
	int enFrame[MAX_ENEMIES];
	float enFrameTimer[MAX_ENEMIES];
	int enHP[MAX_ENEMIES];
	float enPoseTimer[MAX_ENEMIES];

	const int MAX_BOLTS = 20;
	bool boltActive[MAX_BOLTS] = {};
	float boltX[MAX_BOLTS] = {};
	float boltY[MAX_BOLTS] = {};
	int boltDir[MAX_BOLTS] = {};
	float boltTraveled[MAX_BOLTS] = {};
	bool enChasing[MAX_ENEMIES];


	Sprite enSprite[MAX_ENEMIES];
	int currentLevel = startLevel;
	int currentScreen = 1;
	const float phase2SpawnGap = 2.0f;
	Clock screenClock;

	initLevelEnemies(MAX_ENEMIES, static_cast<float>(cell_size), static_cast<float>(enemyHeight),
		static_cast<float>(screen_x), static_cast<float>(screen_y),
		ENEMY_HP, insectSpeedX, insectSpeedY,
		enemyCount,
		enKind, enLevel, enScreen,
		enAlive, enSpawned, enActive,
		enX, enY, enVelX, enVelY,
		enDir, enStartDir, enOnGround,
		enStartX, enStartY, enDelay,
		enPatrolL, enPatrolR, enRise,
		enFrame, enFrameTimer, enHP,
		enPoseTimer, enChasing, enSprite,
		crawlerRightTexture, jumperAirTexture,
		insectTextures, shooterIdleTexture,
		leopardRunTextures, warriorPatrolTex,
		fishFallTex);
	randomizePhase2SpawnOrder(enemyCount, enLevel, enScreen, enDelay, phase2SpawnGap);
	screenClock.restart();
	lvl = new char* [height];
	for (int i = 0; i < height; i += 1)
	{
		lvl[i] = new char[width];
		for (int j = 0; j < width; j += 1)
		{
			lvl[i][j] = '.';
		}
	}
	load_screen(lvl, height, width, currentLevel, currentScreen);
	get_screen_spawn(currentLevel, currentScreen, cell_size, PlayerHeight, player_x, player_y);
	PlayerSprite.setPosition(player_x, player_y);

	Event ev;
	bool paused = false;
	int pauseSelection = 0;
	bool cheatEntryActive = false;
	char cheatInput[24] = "";
	int cheatInputLen = 0;
	bool cheatKeyHeld[37] = {};
	char pauseMessage[64] = "";
	bool pKeyHeld = false;
	bool pauseUpHeld = false;
	bool pauseDownHeld = false;
	bool pauseEnterHeld = false;
	bool pauseEscHeld = false;

	bool cheatGodMode = false;
	bool cheatUnlimitedAmmo = false;
	bool cheatNoGravity = false;
	bool helperActive = false;
	float* helperFloats = 0;
	int* helperInts = 0;
	bool* helperProjActive = 0;
	Sprite* helperSprite = 0;
	Sprite* helperProjSprite = 0;

	bool sSaveKeyHeld = false;
	bool lLoadKeyHeld = false;
	char statusToastMsg[64] = "";
	float statusToastTimer = 0.f;

	char startLbNames[10][16];
	int startLbScores[10];
	int startLbCount = loadLeaderboard("Data/leaderboard.txt", startLbNames, startLbScores, 10);
	bool startSaveExists = hasSaveState("Data/savestate.txt");
	bool showStartLeaderboard = !loadFromSave;
	bool startEnterHeld = true;
	bool startLHeld = true;
	bool startEscHeld = true;

	if (loadFromSave)
	{
		if (loadGameState("Data/savestate.txt",
			currentLevel, currentScreen,
			player_x, player_y, offset_y, velocityY,
			onGround, wasAirborne, isCrouching, facingDir,
			playerAlive, playerHP, carryOverHP, playerLives, invulnTimer,
			onLadder, onVine, ladderCol, activeVineCol,
			activeVineTopRow, activeVineBotRow, vineSwingOffset,
			currentWeapon, magnumAmmo, grenadeAmmo, playerScore, timeRemaining,
			magnumDamageBoostTimer, damageReductionTimer, timeDilationTimer,
			doubleJumpEnergy, doubleJumpUsed,
			cheatGodMode, cheatUnlimitedAmmo, cheatNoGravity,
			helperActive, helperFloats, helperInts, helperProjActive,
			helperSprite, helperProjSprite,
			lvl, height, width,
			enemyCount, enKind, enAlive, enSpawned, enActive,
			enHP, enX, enY, enVelX, enVelY, enDir, enOnGround,
			enFrame, enFrameTimer, enPoseTimer, enChasing, enSprite,
			crawlerRightTexture, crawlerLeftTexture,
			jumperAirTexture, jumperCrouchTexture,
			insectTextures, shooterIdleTexture,
			leopardRunTextures, warriorPatrolTex, fishFallTex,
			lxElapsed, lxSpawnTimer, lxSpawnCycle, lxBurstPerType, lxTypeIdx,
			lxKillCount, lxKillTimes, lxKillTypes, LX_KILL_CAP,
			p2Font, gameScale, P2_MAX_ENEMIES,
			p2EnemyCount, p2EnemyInts, p2EnemyFloats,
			p2EnemyOnGround, p2EnemySprite, p2EnemyLabel,
			p2PipeCount, p2PipeFloats, p2PipeIsOrb, p2PipeSprite, p2PipeLabel,
			p2OrbTextures, p2OrbTexturesLoaded,
			p2OrbProjectileTexture, p2OrbProjectileLoaded, blueBallTexture))
		{
			clearEnemyBolts(boltActive, MAX_BOLTS);
			clearSnowBalls(snowActive, MAX_SNOW);
			resetBreakableBlocks(breakState, breakTimer, height, width, fallActive, MAX_FALLING);
			resetRegrowingVines(vineBroken, vineRegrowTimer, height, width);
			clearActivePowerupPickups(ammoDropActive, ammoDropLifeTimer,
				meatPickupActive, meatLifeTimer,
				clockPickupActive, clockLifeTimer,
				doubleJumpPickupActive, doubleJumpLifeTimer);
			PlayerSprite.setPosition(player_x, player_y);
			screenClock.restart();
			stepClock.restart();
			copyCString(statusToastMsg, 64, "SAVED STATE LOADED!");
			statusToastTimer = 2.5f;
		}
		else
		{
			showStartLeaderboard = true;
		}
	}

	// Main loop
	while (window.isOpen())
	{
		while (window.pollEvent(ev))
		{
			if (ev.type == Event::Closed)
			{
				window.close();
			}
		}

		if (showStartLeaderboard)
		{
			bool startEnter = Keyboard::isKeyPressed(Keyboard::Enter) || Keyboard::isKeyPressed(Keyboard::Space);
			bool startL = Keyboard::isKeyPressed(Keyboard::L);
			bool startEsc = Keyboard::isKeyPressed(Keyboard::Escape);

			if (startEnter && !startEnterHeld)
			{
				showStartLeaderboard = false;
				pauseEnterHeld = true;
				stepClock.restart();
				screenClock.restart();
			}
			else if (startL && !startLHeld && startSaveExists)
			{
				if (loadGameState("Data/savestate.txt",
					currentLevel, currentScreen,
					player_x, player_y, offset_y, velocityY,
					onGround, wasAirborne, isCrouching, facingDir,
					playerAlive, playerHP, carryOverHP, playerLives, invulnTimer,
					onLadder, onVine, ladderCol, activeVineCol,
					activeVineTopRow, activeVineBotRow, vineSwingOffset,
					currentWeapon, magnumAmmo, grenadeAmmo, playerScore, timeRemaining,
					magnumDamageBoostTimer, damageReductionTimer, timeDilationTimer,
					doubleJumpEnergy, doubleJumpUsed,
					cheatGodMode, cheatUnlimitedAmmo, cheatNoGravity,
					helperActive, helperFloats, helperInts, helperProjActive,
					helperSprite, helperProjSprite,
					lvl, height, width,
					enemyCount, enKind, enAlive, enSpawned, enActive,
					enHP, enX, enY, enVelX, enVelY, enDir, enOnGround,
					enFrame, enFrameTimer, enPoseTimer, enChasing, enSprite,
					crawlerRightTexture, crawlerLeftTexture,
					jumperAirTexture, jumperCrouchTexture,
					insectTextures, shooterIdleTexture,
					leopardRunTextures, warriorPatrolTex, fishFallTex,
					lxElapsed, lxSpawnTimer, lxSpawnCycle, lxBurstPerType, lxTypeIdx,
					lxKillCount, lxKillTimes, lxKillTypes, LX_KILL_CAP,
					p2Font, gameScale, P2_MAX_ENEMIES,
					p2EnemyCount, p2EnemyInts, p2EnemyFloats,
					p2EnemyOnGround, p2EnemySprite, p2EnemyLabel,
					p2PipeCount, p2PipeFloats, p2PipeIsOrb, p2PipeSprite, p2PipeLabel,
					p2OrbTextures, p2OrbTexturesLoaded,
					p2OrbProjectileTexture, p2OrbProjectileLoaded, blueBallTexture))
				{
					clearEnemyBolts(boltActive, MAX_BOLTS);
					clearSnowBalls(snowActive, MAX_SNOW);
					resetBreakableBlocks(breakState, breakTimer, height, width, fallActive, MAX_FALLING);
					resetRegrowingVines(vineBroken, vineRegrowTimer, height, width);
					clearActivePowerupPickups(ammoDropActive, ammoDropLifeTimer,
						meatPickupActive, meatLifeTimer,
						clockPickupActive, clockLifeTimer,
						doubleJumpPickupActive, doubleJumpLifeTimer);
					shotActive = false;
					grenadeActive = false;
					attackActive = false;
					PlayerSprite.setPosition(player_x, player_y);
					copyCString(statusToastMsg, 64, "SAVED STATE LOADED!");
					statusToastTimer = 2.5f;
				}
				showStartLeaderboard = false;
				lLoadKeyHeld = true;
				stepClock.restart();
				screenClock.restart();
			}
			else if (startEsc && !startEscHeld)
			{
				window.close();
			}

			startEnterHeld = startEnter;
			startLHeld = startL;
			startEscHeld = startEsc;
		}
		else
		{
			int pauseAction = updatePauseMenu(window, stepClock, paused, pauseSelection,
				cheatEntryActive, cheatInput, cheatInputLen, 24, cheatKeyHeld,
				pauseMessage, 64,
				pKeyHeld, pauseUpHeld, pauseDownHeld, pauseEnterHeld, pauseEscHeld);

			if (pauseAction == 1)
			{
				if (loadGameState("Data/savestate.txt",
					currentLevel, currentScreen,
					player_x, player_y, offset_y, velocityY,
					onGround, wasAirborne, isCrouching, facingDir,
					playerAlive, playerHP, carryOverHP, playerLives, invulnTimer,
					onLadder, onVine, ladderCol, activeVineCol,
					activeVineTopRow, activeVineBotRow, vineSwingOffset,
					currentWeapon, magnumAmmo, grenadeAmmo, playerScore, timeRemaining,
					magnumDamageBoostTimer, damageReductionTimer, timeDilationTimer,
					doubleJumpEnergy, doubleJumpUsed,
					cheatGodMode, cheatUnlimitedAmmo, cheatNoGravity,
					helperActive, helperFloats, helperInts, helperProjActive,
					helperSprite, helperProjSprite,
					lvl, height, width,
					enemyCount, enKind, enAlive, enSpawned, enActive,
					enHP, enX, enY, enVelX, enVelY, enDir, enOnGround,
					enFrame, enFrameTimer, enPoseTimer, enChasing, enSprite,
					crawlerRightTexture, crawlerLeftTexture,
					jumperAirTexture, jumperCrouchTexture,
					insectTextures, shooterIdleTexture,
					leopardRunTextures, warriorPatrolTex, fishFallTex,
					lxElapsed, lxSpawnTimer, lxSpawnCycle, lxBurstPerType, lxTypeIdx,
					lxKillCount, lxKillTimes, lxKillTypes, LX_KILL_CAP,
					p2Font, gameScale, P2_MAX_ENEMIES,
					p2EnemyCount, p2EnemyInts, p2EnemyFloats,
					p2EnemyOnGround, p2EnemySprite, p2EnemyLabel,
					p2PipeCount, p2PipeFloats, p2PipeIsOrb, p2PipeSprite, p2PipeLabel,
					p2OrbTextures, p2OrbTexturesLoaded,
					p2OrbProjectileTexture, p2OrbProjectileLoaded, blueBallTexture))
				{
					clearEnemyBolts(boltActive, MAX_BOLTS);
					clearSnowBalls(snowActive, MAX_SNOW);
					resetBreakableBlocks(breakState, breakTimer, height, width, fallActive, MAX_FALLING);
					resetRegrowingVines(vineBroken, vineRegrowTimer, height, width);
					clearActivePowerupPickups(ammoDropActive, ammoDropLifeTimer,
						meatPickupActive, meatLifeTimer,
						clockPickupActive, clockLifeTimer,
						doubleJumpPickupActive, doubleJumpLifeTimer);
					shotActive = false;
					grenadeActive = false;
					attackActive = false;
					paused = false;
					pauseMessage[0] = '\0';
					screenClock.restart();
					stepClock.restart();
					copyCString(statusToastMsg, 64, "SAVED STATE LOADED!");
					statusToastTimer = 2.5f;
				}
				else
				{
					copyCString(pauseMessage, 64, "NO SAVED STATE FOUND (PRESS S IN-GAME)");
				}
			}
			else if (pauseAction == 2)
			{
				applyCheatCode(cheatInput,
					cheatGodMode, cheatUnlimitedAmmo, cheatNoGravity,
					helperActive, helperFloats, helperInts, helperProjActive,
					helperSprite, helperProjSprite,
					player_x, player_y, facingDir,
					playerHP, PLAYER_MAX_HP, playerLives, ENEMY_HIT_DAMAGE,
					magnumAmmo, grenadeAmmo, playerScore,
					magnumDamageBoostTimer, damageReductionTimer,
					timeDilationTimer, doubleJumpEnergy,
					p2OrbTextures, p2OrbTexturesLoaded, crawlerRightTexture,
					p2OrbProjectileTexture, p2OrbProjectileLoaded, blueBallTexture,
					pauseMessage, 64);
				copyCString(statusToastMsg, 64, pauseMessage);
				statusToastTimer = 2.5f;
				cheatInputLen = 0;
				cheatInput[0] = '\0';
			}
		}

		if (!showStartLeaderboard && !paused && stepClock.getElapsedTime().asSeconds() >= stepInterval)
		{
			int topRow = 0;
			int botRow = 0;
			computePlayerVerticalRows(player_y, PlayerHeight, isCrouching, cell_size, height, topRow, botRow);

			stepClock.restart();
			float dt = stepInterval;
			if (statusToastTimer > 0.f)
			{
				statusToastTimer -= dt;
				if (statusToastTimer < 0.f) statusToastTimer = 0.f;
			}
			updateWaterfallAnimation(waterfallSprite, waterfallTexture, waterfallScroll, waterfallScrollSpeed, dt);

			// Save State (S) and Quick Load State (L)
			bool sSavePressed = Keyboard::isKeyPressed(Keyboard::S);
			if (playerAlive && sSavePressed && !sSaveKeyHeld)
			{
				if (saveGameState("Data/savestate.txt",
					currentLevel, currentScreen,
					player_x, player_y, offset_y, velocityY,
					onGround, wasAirborne, isCrouching, facingDir,
					playerAlive, playerHP, carryOverHP, playerLives, invulnTimer,
					onLadder, onVine, ladderCol, activeVineCol,
					activeVineTopRow, activeVineBotRow, vineSwingOffset,
					currentWeapon, magnumAmmo, grenadeAmmo, playerScore, timeRemaining,
					magnumDamageBoostTimer, damageReductionTimer, timeDilationTimer,
					doubleJumpEnergy, doubleJumpUsed,
					cheatGodMode, cheatUnlimitedAmmo, cheatNoGravity,
					helperActive, helperFloats, helperInts,
					lvl, height, width,
					enemyCount, enAlive, enSpawned, enActive,
					enHP, enX, enY, enVelX, enVelY, enDir, enOnGround,
					enFrame, enFrameTimer, enPoseTimer, enChasing,
					lxElapsed, lxSpawnTimer, lxSpawnCycle, lxBurstPerType, lxTypeIdx,
					lxKillCount, lxKillTimes, lxKillTypes,
					p2EnemyCount, p2EnemyInts, p2EnemyFloats, p2EnemyOnGround))
				{
					startSaveExists = true;
					copyCString(statusToastMsg, 64, "STATE SAVED! (PRESS L TO LOAD)");
					statusToastTimer = 2.5f;
				}
			}
			sSaveKeyHeld = sSavePressed;

			bool lLoadPressed = Keyboard::isKeyPressed(Keyboard::L);
			if (lLoadPressed && !lLoadKeyHeld)
			{
				if (loadGameState("Data/savestate.txt",
					currentLevel, currentScreen,
					player_x, player_y, offset_y, velocityY,
					onGround, wasAirborne, isCrouching, facingDir,
					playerAlive, playerHP, carryOverHP, playerLives, invulnTimer,
					onLadder, onVine, ladderCol, activeVineCol,
					activeVineTopRow, activeVineBotRow, vineSwingOffset,
					currentWeapon, magnumAmmo, grenadeAmmo, playerScore, timeRemaining,
					magnumDamageBoostTimer, damageReductionTimer, timeDilationTimer,
					doubleJumpEnergy, doubleJumpUsed,
					cheatGodMode, cheatUnlimitedAmmo, cheatNoGravity,
					helperActive, helperFloats, helperInts, helperProjActive,
					helperSprite, helperProjSprite,
					lvl, height, width,
					enemyCount, enKind, enAlive, enSpawned, enActive,
					enHP, enX, enY, enVelX, enVelY, enDir, enOnGround,
					enFrame, enFrameTimer, enPoseTimer, enChasing, enSprite,
					crawlerRightTexture, crawlerLeftTexture,
					jumperAirTexture, jumperCrouchTexture,
					insectTextures, shooterIdleTexture,
					leopardRunTextures, warriorPatrolTex, fishFallTex,
					lxElapsed, lxSpawnTimer, lxSpawnCycle, lxBurstPerType, lxTypeIdx,
					lxKillCount, lxKillTimes, lxKillTypes, LX_KILL_CAP,
					p2Font, gameScale, P2_MAX_ENEMIES,
					p2EnemyCount, p2EnemyInts, p2EnemyFloats,
					p2EnemyOnGround, p2EnemySprite, p2EnemyLabel,
					p2PipeCount, p2PipeFloats, p2PipeIsOrb, p2PipeSprite, p2PipeLabel,
					p2OrbTextures, p2OrbTexturesLoaded,
					p2OrbProjectileTexture, p2OrbProjectileLoaded, blueBallTexture))
				{
					clearEnemyBolts(boltActive, MAX_BOLTS);
					clearSnowBalls(snowActive, MAX_SNOW);
					resetBreakableBlocks(breakState, breakTimer, height, width, fallActive, MAX_FALLING);
					resetRegrowingVines(vineBroken, vineRegrowTimer, height, width);
					clearActivePowerupPickups(ammoDropActive, ammoDropLifeTimer,
						meatPickupActive, meatLifeTimer,
						clockPickupActive, clockLifeTimer,
						doubleJumpPickupActive, doubleJumpLifeTimer);
					shotActive = false;
					grenadeActive = false;
					attackActive = false;
					computePlayerVerticalRows(player_y, PlayerHeight, isCrouching, cell_size, height, topRow, botRow);
					screenClock.restart();
					copyCString(statusToastMsg, 64, "SAVED STATE LOADED!");
					statusToastTimer = 2.5f;
				}
				else
				{
					copyCString(statusToastMsg, 64, "NO SAVED STATE FOUND");
					statusToastTimer = 2.0f;
				}
			}
			lLoadKeyHeld = lLoadPressed;

			bool Rpressed = Keyboard::isKeyPressed(Keyboard::R);
			if (!playerAlive && Rpressed && !rKeyHeld)
			{
				playerAlive = true;
				playerHP = PLAYER_MAX_HP + carryOverHP;
				carryOverHP = 0.f;
				playerLives = static_cast<int>(ceil(playerHP / ENEMY_HIT_DAMAGE));
				magnumAmmo = STARTING_MAGNUM_AMMO;
				grenadeAmmo = MAX_GRENADE_AMMO;
				magnumDamageBoostTimer = 0.f;
				damageReductionTimer = 0.f;
				timeDilationTimer = 0.f;
				doubleJumpEnergy = 0.f;
				doubleJumpUsed = false;
				jumpKeyHeld = false;
				meatSpawnTimer = 0.f;
				clockSpawnTimer = 0.f;
				doubleJumpSpawnTimer = 0.f;
				clearActivePowerupPickups(ammoDropActive, ammoDropLifeTimer,
					meatPickupActive, meatLifeTimer,
					clockPickupActive, clockLifeTimer,
					doubleJumpPickupActive, doubleJumpLifeTimer);
				currentScreen = 1;

				p2_clear_enemies(p2EnemyCount,
					p2EnemyInts, p2EnemyFloats, p2EnemyOnGround,
					p2EnemySprite, p2EnemyLabel);
				p2_clear_pipes(p2PipeCount,
					p2PipeFloats, p2PipeIsOrb,
					p2PipeSprite, p2PipeLabel);
				lxKillCount = 0;
				lxElapsed = 0.f;
				lxSpawnTimer = 0.f;
				lxSpawnCycle = 0;
				lxBurstPerType = 1;
				lxTypeIdx = 0;

				load_screen(lvl, height, width, currentLevel, currentScreen);
				resetBreakableBlocks(breakState, breakTimer, height, width, fallActive, MAX_FALLING);
				resetRegrowingVines(vineBroken, vineRegrowTimer, height, width);
				resetEnemies(enemyCount,
					enKind, enAlive, enSpawned, enActive,
					enHP, ENEMY_HP,
					enX, enY, enStartX, enStartY,
					enVelX, enVelY, enDir, enStartDir,
					enOnGround, enFrame, enFrameTimer,
					enSprite,
					CRAWLER, JUMPER, INSECT,
					insectSpeedX, insectSpeedY,
					crawlerRightTexture, crawlerLeftTexture,
					jumperAirTexture, insectTextures[0]);
				randomizePhase2SpawnOrder(enemyCount, enLevel, enScreen, enDelay, phase2SpawnGap);
				clearEnemyBolts(boltActive, MAX_BOLTS);
				clearSnowBalls(snowActive, MAX_SNOW);
				resetPhase1SpecialEnemies(enemyCount, enKind, enPoseTimer, enChasing, enVelY, enSprite,
					shooterIdleTexture, leopardRunTextures, warriorPatrolTex, fishFallTex);
				screenClock.restart();

				get_screen_spawn(currentLevel, currentScreen, cell_size, PlayerHeight, player_x, player_y);
				resetPlayerTransitionState(player_y, offset_y, velocityY, onGround, wasAirborne,
					isCrouching, facingDir, onLadder, onVine, activeVineCol, vineSwingOffset,
					ladderClimbFrame, ladderClimbElapsed,
					ladderShootActive, ladderShootFrame, ladderShootElapsed,
					attackActive, attackHitDone, attackFrame, attackElapsed,
					shotActive, shotTraveled, grenadeActive,
					playerKnockbackActive, playerKnockbackTimer, playerKnockbackDirection, false);
				attackKeyHeld = false;
				attackHitDone = false;
				invulnTimer = invulnDuration;
				waterfallTimer = 0.f;
				hitFrame = 0;
				hitFrameTimer = 0.f;
				enemyCollisionY = player_y;
				setSpriteTextureFull(PlayerSprite, PlayerTexture);
				applyPlayerFacing(PlayerSprite, player_x, player_y, facingDir, PlayerWidth);
			}
			rKeyHeld = Rpressed;

			if (playerAlive)
			{
				if (invulnTimer > 0.f)
					invulnTimer -= dt;

				float worldTimeScale = getTimeDilationScale(timeDilationTimer);
				float scaledDt = dt * worldTimeScale;

				const float minSafeSpawnDist = 192.f;
				for (int i = 0; i < enemyCount; i += 1)
				{
					if (!enAlive[i] || enLevel[i] != currentLevel || enScreen[i] != currentScreen)
						continue;

					if (enKind[i] >= P2_BRUTE)
					{
						if (!enSpawned[i] &&
							screenClock.getElapsedTime().asSeconds() >= enDelay[i])
						{
							float safeX = enStartX[i];
							float safeY = enStartY[i];
							float maxSpawnX = (currentLevel == 4)
								? static_cast<float>((width - 1) * cell_size - enemyWidth)
								: static_cast<float>(screen_x - enemyWidth);
							if (findSafeEnemySpawn(enStartX[i], enStartY[i], player_x, player_y,
								0.f, maxSpawnX, minSafeSpawnDist, safeX, safeY))
							{
								int spawned = p2_spawn_enemy(
									enKind[i], currentLevel, currentScreen,
									safeX, safeY, p2Font,
									p2_default_fire_interval(enKind[i]),
									gameScale, P2_MAX_ENEMIES,
									p2EnemyCount,
									p2EnemyInts, p2EnemyFloats, p2EnemyOnGround,
									p2EnemySprite, p2EnemyLabel,
									p2OrbTextures, p2OrbTexturesLoaded);
								if (spawned >= 0)
									enSpawned[i] = true;
							}
						}
						continue;
					}

					if (!enSpawned[i] &&
						screenClock.getElapsedTime().asSeconds() >= enDelay[i])
					{
						float safeX = enStartX[i];
						float safeY = enStartY[i];
						bool canSpawnNow = false;
						if (enKind[i] == CRAWLER || enKind[i] == INSECT)
						{
							float minSpawnX = (enKind[i] == CRAWLER) ? enPatrolL[i] : 0.f;
							float maxSpawnX = (enKind[i] == CRAWLER)
								? (enPatrolR[i] - static_cast<float>(enemyWidth))
								: static_cast<float>(screen_x - enemyWidth);
							canSpawnNow = findSafeEnemySpawn(enStartX[i], enStartY[i], player_x, player_y,
								minSpawnX, maxSpawnX, minSafeSpawnDist, safeX, safeY);
						}
						else
						{
							// Platform-bound / water-bound enemies keep their exact platform/chasm X
							canSpawnNow = !isSpawnTooCloseToPlayer(enStartX[i], enStartY[i], player_x, player_y, minSafeSpawnDist);
						}

						if (canSpawnNow)
						{
							spawn_enemy(enSpawned[i], enActive[i],
								screenClock, enDelay[i],
								safeX, safeY,
								enX[i], enY[i], enSprite[i]);
						}
					}

					if (!enActive[i])
						continue;

					if (enKind[i] == CRAWLER)
					{
						Crawler_func(enActive[i], enX[i], enY[i], enVelY[i], crawlerSpeed, enDir[i],
							enStartY[i] + enemyHeight, enPatrolL[i], enPatrolR[i],
							lvl, height, width, cell_size,
							scaledDt, enemyWidth, enemyHeight,
							crawlerRightTexture, crawlerLeftTexture, enSprite[i]);
					}
					else if (enKind[i] == JUMPER)
					{
						if (enOnGround[i])
							enFrameTimer[i] += scaledDt;

						if (!enOnGround[i] || enFrameTimer[i] >= jumperCrouchTime)
						{
							enFrameTimer[i] = 0.f;

							JumpenemyFunc(enActive[i],
								enX[i], enY[i],
								enVelX[i], enVelY[i],
								enOnGround[i], enDir[i],
								enemyWidth, enemyHeight,
								player_x, PlayerWidth,
								lvl, height, width, cell_size,
								jumperGravity, jumperJumpSpeed,
								jumperHorizontalSpeed, scaledDt,
								enSprite[i], playerAlive);
						}

						if (enActive[i])
						{
							if (enOnGround[i])
								enSprite[i].setTexture(jumperCrouchTexture);
							else
								enSprite[i].setTexture(jumperAirTexture);
						}
					}
					else if (enKind[i] == INSECT)
					{
						FlyingEnemyFunc(enActive[i],
							enX[i], enY[i],
							enVelX[i], enVelY[i],
							enDir[i],
							enStartY[i], enRise[i],
							enemyWidth, width, cell_size,
							scaledDt,
							insectTextures, insectFrameCount,
							enFrame[i], enFrameTimer[i], insectFrameDuration,
							enSprite[i]);
					}
					else if (enKind[i] == SHOOTER)
					{
						bool fired = ShooterEnemyFunc(enX[i], enY[i], enDir[i],
							enFrameTimer[i], enPoseTimer[i],
							player_x, PlayerWidth,
							SHOOTER_INTERVAL, SHOOTER_POSE_TIME, scaledDt,
							shooterIdleTexture, shooterShootTexture, enSprite[i],
							enemyWidth);

						if (fired)
							spawnEnemyBolt(boltActive, boltX, boltY, boltDir, boltTraveled, MAX_BOLTS,
								enX[i], enY[i], enemyWidth,
								enDir[i], boltWidth, boltHeight,
								MUZZLE_INSET_X, MUZZLE_Y);
					}
					else if (enKind[i] == LEOPARD)
					{
						LeopardFunc(enActive[i],
							enX[i], enY[i],
							enVelY[i], enOnGround[i], enDir[i],
							enemyWidth, enemyHeight,
							lvl, height, width, cell_size,
							LEOPARD_GRAVITY, LEOPARD_JUMP_SPEED, LEOPARD_SPEED, scaledDt,
							leopardRunTextures, enFrame[i], enFrameTimer[i], LEOPARD_FRAME_TIME,
							leopardJumpTexture, LEOPARD_PNG_FACES_RIGHT, enSprite[i]);
					}
					else if (enKind[i] == TRIBAL)
					{
						TribalWarriorFunc(enActive[i],
							enX[i], enY[i],
							enVelY[i], enOnGround[i], enDir[i], enChasing[i],
							enemyWidth, enemyHeight,
							player_x, player_y, PlayerWidth, PlayerHeight, playerAlive,
							lvl, height, width, cell_size,
							WARRIOR_GRAVITY, WARRIOR_PATROL_SPEED, WARRIOR_CHASE_SPEED,
							WARRIOR_DETECT_RANGE, scaledDt,
							warriorPatrolTex, warriorChaseTex, enFrame[i], enFrameTimer[i],
							WARRIOR_PATROL_FRAME, WARRIOR_CHASE_FRAME,
							WARRIOR_PNG_FACES_RIGHT, enSprite[i]);
					}
					else if (enKind[i] == FISH)
					{
						float restTime = (enPatrolL[i] > 0.f) ? enPatrolL[i] : 1.5f;

						bool fishFired = FishFunc(enActive[i],
							enY[i], enVelY[i], enFrame[i], enFrameTimer[i],
							enStartY[i], enRise[i], restTime,
							FISH_GRAVITY, FISH_FALL_SPEED, FISH_HOVER_TIME, scaledDt,
							fishRiseTex, fishPeakTex, fishFallTex,
							enX[i], enSprite[i]);

						if (fishFired)
							spawnSnowBalls(snowActive, snowX, snowY, snowVelX, snowVelY, MAX_SNOW,
								enX[i] + enemyWidth / 2.f, enY[i] + enemyHeight / 2.f, snowWidth,
								SNOW_SIDE_SPEED, SNOW_FALL_SPEED);
					}

					if (!enActive[i])
						enAlive[i] = false;
				}
				updateEnemyBolts(boltActive, boltX, boltY, boltDir, boltTraveled, MAX_BOLTS,
					BOLT_SPEED, BOLT_MAX_DISTANCE, scaledDt, boltWidth, boltHeight, screen_x,
					lvl, height, width, cell_size);
				updateSnowBalls(snowActive, snowX, snowY, snowVelX, snowVelY, MAX_SNOW, scaledDt,
					snowWidth, snowHeight, screen_x, screen_y,
					lvl, height, width, cell_size);

			}
			if (playerAlive)
			{
				bool movingLeft = Keyboard::isKeyPressed(Keyboard::A) || Keyboard::isKeyPressed(Keyboard::Left);
				bool movingRight = Keyboard::isKeyPressed(Keyboard::D) || Keyboard::isKeyPressed(Keyboard::Right);
				bool pressUp = Keyboard::isKeyPressed(Keyboard::W) || Keyboard::isKeyPressed(Keyboard::Up);
				bool pressDown = Keyboard::isKeyPressed(Keyboard::Down);
				bool pressJump = Keyboard::isKeyPressed(Keyboard::Space);
				bool electricActive = false;
				if (currentLevel == 5)
					electricActive = (static_cast<int>(screenClock.getElapsedTime().asSeconds()) / 3) % 2 == 0;

				if (movingLeft && !movingRight)
					facingDir = -1;
				else if (movingRight && !movingLeft)
					facingDir = 1;

				// Try grabbing a ladder or climbable vine if not currently on one
				if (!onLadder)
				{
					int centerCol = static_cast<int>(player_x + static_cast<float>(PlayerWidth) * 0.5f) / cell_size;
					if (centerCol >= 0 && centerCol < width)
					{
						int bodyTopRow = static_cast<int>(player_y) / cell_size;
						int bodyBotRow = static_cast<int>(player_y + static_cast<float>(PlayerHeight) - 1.f) / cell_size;
						int feetRow = static_cast<int>(player_y + static_cast<float>(PlayerHeight)) / cell_size;

						bool topClimb = (bodyTopRow >= 0 && bodyTopRow < height && isClimbableTile(lvl[bodyTopRow][centerCol]));
						bool botClimb = (bodyBotRow >= 0 && bodyBotRow < height && isClimbableTile(lvl[bodyBotRow][centerCol]));
						bool bodyOnLadder = topClimb || botClimb;
						bool standingOnLadderTop =
							(feetRow >= 0 && feetRow < height && isClimbableTile(lvl[feetRow][centerCol]));

						if ((pressUp && bodyOnLadder) || (pressDown && (bodyOnLadder || standingOnLadderTop)))
						{
							int grabbedRow = botClimb ? bodyBotRow : (topClimb ? bodyTopRow : feetRow);
							bool grabbedVine = (grabbedRow >= 0 && grabbedRow < height && lvl[grabbedRow][centerCol] == 'V');

							onLadder = true;
							onVine = grabbedVine;
							ladderCol = centerCol;
							if (onVine)
							{
								activeVineCol = ladderCol;
								findVineSpan(lvl, height, ladderCol, grabbedRow, activeVineTopRow, activeVineBotRow);
								vineSwingOffset = 0.f;
							}
							player_x = static_cast<float>(ladderCol * cell_size);
							velocityY = 0.f;
							onGround = false;
							isCrouching = false;
							if (pressDown && standingOnLadderTop && !bodyOnLadder)
								player_y += ladderSpeed;
						}
					}
				}

				if (onLadder)
				{
					isCrouching = false;
					velocityY = 0.f;
					onGround = false;

					bool climbingBusy = attackActive || ladderShootActive;

					// Space detaches and jumps off the ladder or vine
					if (pressJump && !climbingBusy)
					{
						onLadder = false;
						onVine = false;
						velocityY = jumpSpeed;
						onGround = false;
					}
					else if (!climbingBusy)
					{
						if (onVine)
						{
							// Swing vine horizontally with A/D (Left/Right)
							if (movingRight && !movingLeft)
							{
								vineSwingOffset += vineSwingSpeed * dt;
								if (vineSwingOffset > vineSwingMax)
									vineSwingOffset = vineSwingMax;
							}
							else if (movingLeft && !movingRight)
							{
								vineSwingOffset -= vineSwingSpeed * dt;
								if (vineSwingOffset < -vineSwingMax)
									vineSwingOffset = -vineSwingMax;
							}
							else
							{
								if (vineSwingOffset > 0.f)
								{
									vineSwingOffset -= vineReturnSpeed * dt;
									if (vineSwingOffset < 0.f) vineSwingOffset = 0.f;
								}
								else if (vineSwingOffset < 0.f)
								{
									vineSwingOffset += vineReturnSpeed * dt;
									if (vineSwingOffset > 0.f) vineSwingOffset = 0.f;
								}
							}

							if (pressUp)
							{
								player_y -= ladderSpeed;
								float minVineY = static_cast<float>(activeVineTopRow * cell_size);
								if (player_y < minVineY)
									player_y = minVineY;
							}
							else if (pressDown)
							{
								player_y += ladderSpeed;
								int belowRow = static_cast<int>(player_y + static_cast<float>(PlayerHeight)) / cell_size;
								if (belowRow < height && isSolidTile(lvl[belowRow][ladderCol]))
								{
									player_y = static_cast<float>(belowRow * cell_size - PlayerHeight);
									onLadder = false;
									onVine = false;
									onGround = true;
								}
								else
								{
									float maxVineY = static_cast<float>(activeVineBotRow * cell_size);
									if (player_y > maxVineY)
										player_y = maxVineY;
								}
							}

							if (onVine)
							{
								float topY = static_cast<float>(activeVineTopRow * cell_size);
								float botY = static_cast<float>(activeVineBotRow * cell_size);
								float pT = (botY > topY) ? (player_y - topY) / (botY - topY) : 1.f;
								if (pT < 0.f) pT = 0.f;
								if (pT > 1.f) pT = 1.f;

								float targetX = static_cast<float>(ladderCol * cell_size) + vineSwingOffset * pT;
								if (targetX < 0.f) targetX = 0.f;
								if (targetX + static_cast<float>(PlayerWidth) > static_cast<float>(screen_x))
									targetX = static_cast<float>(screen_x - PlayerWidth);

								int checkTop = static_cast<int>(player_y) / cell_size;
								int checkBot = static_cast<int>(player_y + static_cast<float>(PlayerHeight) - 1.f) / cell_size;
								int checkCol = (targetX < player_x)
									? static_cast<int>(targetX) / cell_size
									: static_cast<int>(targetX + static_cast<float>(PlayerWidth) - 1.f) / cell_size;
								bool blocked = false;
								if (checkCol >= 0 && checkCol < width)
								{
									if (checkTop < 0) checkTop = 0;
									if (checkBot >= height) checkBot = height - 1;
									for (int r = checkTop; r <= checkBot; r += 1)
									{
										if (isSolidTile(lvl[r][checkCol]))
										{
											blocked = true;
											break;
										}
									}
								}
								if (!blocked)
									player_x = targetX;
							}
						}
						else if (pressUp)
						{
							player_y -= ladderSpeed;
							int feetInsideRow = static_cast<int>(player_y + static_cast<float>(PlayerHeight) - 1.f) / cell_size;
							if (feetInsideRow < 0 || lvl[feetInsideRow][ladderCol] != 'L')
							{
								// Reached the top of the ladder — step back onto the ledge
								player_y = static_cast<float>((feetInsideRow + 1) * cell_size - PlayerHeight);
								onLadder = false;
								onGround = true;
								velocityY = 0.f;
							}
						}
						else if (pressDown)
						{
							player_y += ladderSpeed;
							if (player_y + static_cast<float>(PlayerHeight) >= static_cast<float>(screen_y))
							{
								if (currentLevel == 1 && currentScreen == 6)
								{
									currentLevel = 2;
									currentScreen = 1;
									if (magnumAmmo < STARTING_MAGNUM_AMMO)
										magnumAmmo = STARTING_MAGNUM_AMMO;
									grenadeAmmo = MAX_GRENADE_AMMO;
									load_screen(lvl, height, width, currentLevel, currentScreen);
									resetBreakableBlocks(breakState, breakTimer, height, width, fallActive, MAX_FALLING);
									resetRegrowingVines(vineBroken, vineRegrowTimer, height, width);
									clearActivePowerupPickups(ammoDropActive, ammoDropLifeTimer,
										meatPickupActive, meatLifeTimer,
										clockPickupActive, clockLifeTimer,
										doubleJumpPickupActive, doubleJumpLifeTimer);
									get_screen_spawn(currentLevel, currentScreen, cell_size, PlayerHeight, player_x, player_y);
									resetPlayerTransitionState(player_y, offset_y, velocityY, onGround, wasAirborne,
										isCrouching, facingDir, onLadder, onVine, activeVineCol, vineSwingOffset,
										ladderClimbFrame, ladderClimbElapsed,
										ladderShootActive, ladderShootFrame, ladderShootElapsed,
										attackActive, attackHitDone, attackFrame, attackElapsed,
										shotActive, shotTraveled, grenadeActive,
										playerKnockbackActive, playerKnockbackTimer, playerKnockbackDirection, true);
									clearEnemyBolts(boltActive, MAX_BOLTS);
									clearSnowBalls(snowActive, MAX_SNOW);
									screenClock.restart();
								}
								else
								{
									player_y = static_cast<float>(screen_y - PlayerHeight);
								}
							}
							else
							{
								int belowRow = static_cast<int>(floor((player_y + static_cast<float>(PlayerHeight)) / static_cast<float>(cell_size)));
								if (belowRow >= 0 && belowRow < height && isSolidTile(lvl[belowRow][ladderCol]))
								{
									player_y = static_cast<float>(belowRow * cell_size - PlayerHeight);
									onLadder = false;
									onGround = true;
								}
								else
								{
									int bodyTopR = static_cast<int>(floor(player_y / static_cast<float>(cell_size)));
									int bodyBotR = static_cast<int>(floor((player_y + static_cast<float>(PlayerHeight) - 1.f) / static_cast<float>(cell_size)));
									bool hasLadderTop = (bodyTopR >= 0 && bodyTopR < height && lvl[bodyTopR][ladderCol] == 'L');
									bool hasLadderBot = (bodyBotR >= 0 && bodyBotR < height && lvl[bodyBotR][ladderCol] == 'L');
									if (!hasLadderTop && !hasLadderBot)
									{
										onLadder = false;
										onGround = false;
									}
								}
							}
						}
					}

					updateLadderClimbFrame(ladderClimbFrame, ladderClimbElapsed,
						onLadder && (pressUp || pressDown), climbingBusy, dt);
				}
				else
				{
					// Relax vine swing smoothly back to center after detaching
					if (vineSwingOffset > 0.f)
					{
						vineSwingOffset -= vineReturnSpeed * dt;
						if (vineSwingOffset < 0.f) vineSwingOffset = 0.f;
					}
					else if (vineSwingOffset < 0.f)
					{
						vineSwingOffset += vineReturnSpeed * dt;
						if (vineSwingOffset > 0.f) vineSwingOffset = 0.f;
					}
					// Normal Crouch (Down, C, LShift)
					if (!cheatNoGravity && (pressDown || Keyboard::isKeyPressed(Keyboard::C) || Keyboard::isKeyPressed(Keyboard::LShift)))
						isCrouching = true;
					else
						isCrouching = false;
					computePlayerVerticalRows(player_y, PlayerHeight, isCrouching, cell_size, height, topRow, botRow);

					// Normal Jump & Mid-Air Double Jump (or 4-way flight when No Gravity cheat is active)
					bool jumpInput = (pressUp || pressJump);
					if (cheatNoGravity)
					{
						velocityY = 0.f;
						doubleJumpUsed = false;
						int colL = static_cast<int>(floor(player_x / static_cast<float>(cell_size)));
						int colM = static_cast<int>(floor((player_x + static_cast<float>(PlayerWidth) * 0.5f) / static_cast<float>(cell_size)));
						int colR = static_cast<int>(floor((player_x + static_cast<float>(PlayerWidth) - 1.f) / static_cast<float>(cell_size)));
						if (colL < 0) colL = 0;
						if (colL >= width) colL = width - 1;
						if (colM < 0) colM = 0;
						if (colM >= width) colM = width - 1;
						if (colR < 0) colR = 0;
						if (colR >= width) colR = width - 1;

						if (jumpInput)
						{
							float nextY = player_y - moveSpeed;
							if (nextY < 0.f) nextY = 0.f;
							int headR = static_cast<int>(floor(nextY / static_cast<float>(cell_size)));
							bool blockedUp = (headR >= 0 && headR < height &&
								(isSolidTile(lvl[headR][colL]) || isSolidTile(lvl[headR][colM]) || isSolidTile(lvl[headR][colR]) ||
								(electricActive && (lvl[headR][colL] == 'E' || lvl[headR][colM] == 'E' || lvl[headR][colR] == 'E'))));
							if (!blockedUp)
								player_y = nextY;
						}
						if (pressDown)
						{
							float nextY = player_y + moveSpeed;
							if (nextY + static_cast<float>(PlayerHeight) > static_cast<float>(screen_y))
								nextY = static_cast<float>(screen_y - PlayerHeight);
							int feetR = static_cast<int>(floor((nextY + static_cast<float>(PlayerHeight) - 1.f) / static_cast<float>(cell_size)));
							bool blockedDown = (feetR >= 0 && feetR < height &&
								(isSolidTile(lvl[feetR][colL]) || isSolidTile(lvl[feetR][colM]) || isSolidTile(lvl[feetR][colR]) ||
								(electricActive && (lvl[feetR][colL] == 'E' || lvl[feetR][colM] == 'E' || lvl[feetR][colR] == 'E'))));
							if (!blockedDown)
								player_y = nextY;
						}
						offset_y = player_y;
						int belowR = static_cast<int>(floor((player_y + static_cast<float>(PlayerHeight) + 1.f) / static_cast<float>(cell_size)));
						onGround = (belowR >= 0 && belowR < height &&
							(isSolidTile(lvl[belowR][colL]) || isSolidTile(lvl[belowR][colM]) || isSolidTile(lvl[belowR][colR])));
						computePlayerVerticalRows(player_y, PlayerHeight, isCrouching, cell_size, height, topRow, botRow);
					}
					else
					{
						if (onGround)
							doubleJumpUsed = false;

						if (jumpInput && !jumpKeyHeld && !isCrouching)
						{
							if (onGround)
							{
								velocityY = jumpSpeed;
								onGround = false;
								doubleJumpUsed = false;
							}
							else if (!doubleJumpUsed && doubleJumpEnergy >= DOUBLE_JUMP_COST)
							{
								velocityY = jumpSpeed;
								doubleJumpUsed = true;
								doubleJumpEnergy -= DOUBLE_JUMP_COST;
							}
						}
					}
					jumpKeyHeld = jumpInput;

					// Move Left (A)
					if (movingLeft)
					{
						float nextX = player_x - moveSpeed;
						if (nextX < 0) nextX = 0;

						int leftCol = static_cast<int>(nextX) / cell_size;
						bool blocked = false;
						if (leftCol >= 0 && leftCol <= 17)
						{
							for (int r = topRow; r <= botRow; r++)
							{
								if (isSolidTile(lvl[r][leftCol]) ||
									(electricActive && lvl[r][leftCol] == 'E'))
								{
									blocked = true;
									break;
								}
							}
						}
						if (!blocked) player_x = nextX;
					}

					// Move Right (D)
					if (movingRight)
					{
						float nextX = player_x + moveSpeed;
						if (nextX + PlayerWidth > screen_x) nextX = screen_x - PlayerWidth;

						int rightCol = static_cast<int>(nextX + PlayerWidth - 1) / cell_size;
						bool blocked = false;
						if (rightCol >= 0 && rightCol <= 17)
						{
							for (int r = topRow; r <= botRow; r++)
							{
								if (isSolidTile(lvl[r][rightCol]) ||
									(electricActive && lvl[r][rightCol] == 'E'))
								{
									blocked = true;
									break;
								}
							}
						}
						if (!blocked) player_x = nextX;
					}
				}

				// Level X (currentLevel == 5) environmental hazard zones: conveyors, wind, waterfall crouch
				if (currentLevel == 5 && onGround)
				{
					int bodyRow = static_cast<int>(player_y + PlayerHeight - 1) / cell_size;
					int bodyCol = static_cast<int>(player_x + PlayerWidth * 0.5f) / cell_size;
					if (bodyRow >= 0 && bodyRow < height && bodyCol >= 0 && bodyCol < width)
					{
						char zone = lvl[bodyRow][bodyCol];
						float zonePush = 0.f;
						if (zone == '=') zonePush = 1.2f;
						else if (zone == '-') zonePush = -1.2f;
						else if (zone == '>' || zone == 'd') zonePush = 2.0f;
						else if (zone == '<' || zone == 'a') zonePush = -2.0f;

						if (zonePush != 0.f)
						{
							float nextX = player_x + zonePush;
							if (nextX < 0.f) nextX = 0.f;
							if (nextX + PlayerWidth > screen_x)
								nextX = static_cast<float>(screen_x - PlayerWidth);

							int checkCol = static_cast<int>(zonePush > 0.f
								? (nextX + PlayerWidth - 1.f) : nextX) / cell_size;
							bool blocked = false;
							if (checkCol >= 0 && checkCol < width)
							{
								for (int r = topRow; r <= botRow; r += 1)
								{
									if (isSolidTile(lvl[r][checkCol]) ||
										(electricActive && lvl[r][checkCol] == 'E'))
									{
										blocked = true;
										break;
									}
								}
							}
							if (!blocked)
								player_x = nextX;
						}

						if (zone == 'v' && !movingLeft && !movingRight)
							waterfallTimer += dt;
						else
							waterfallTimer = 0.f;

						if (waterfallTimer >= 2.f)
							isCrouching = true;
					}
					else
					{
						waterfallTimer = 0.f;
					}
				}
				else
				{
					waterfallTimer = 0.f;
				}

				updatePlayerKnockback(
					lvl, height, width, cell_size,
					player_x, player_y,
					PlayerWidth, PlayerHeight,
					playerKnockbackActive, playerKnockbackTimer,
					playerKnockbackDirection,
					knockbackSpeed, dt);

				bool level0GateOpen = true;
				if (currentLevel == 4)
				{
					level0GateOpen =
						p2_screen_spawned(enemyCount, enLevel, enScreen, enKind, enSpawned,
							currentLevel, currentScreen) &&
						p2_screen_clear(p2EnemyCount, p2EnemyInts, currentLevel, currentScreen);
					if (level0GateOpen)
					{
						for (int r = 0; r < height - 1; r += 1)
							lvl[r][17] = '.';
					}
				}

				// Forward transition 
				if (movingRight && player_x + PlayerWidth >= screen_x)
				{
					if (currentLevel == 4 && !level0GateOpen)
					{
						player_x = static_cast<float>(screen_x - PlayerWidth);
					}
					else if (currentScreen < getTotalScreens(currentLevel))
					{
						currentScreen += 1;
						load_screen(lvl, height, width, currentLevel, currentScreen);
						resetBreakableBlocks(breakState, breakTimer, height, width, fallActive, MAX_FALLING);
						resetRegrowingVines(vineBroken, vineRegrowTimer, height, width);
						clearActivePowerupPickups(ammoDropActive, ammoDropLifeTimer,
							meatPickupActive, meatLifeTimer,
							clockPickupActive, clockLifeTimer,
							doubleJumpPickupActive, doubleJumpLifeTimer);
						if (currentLevel >= 2)
						{
							get_screen_spawn(currentLevel, currentScreen, cell_size, PlayerHeight, player_x, player_y);
							offset_y = player_y;
							velocityY = 0.f;
							onGround = true;
						}
						else
						{
							player_x = 0.f;
						}
						if (isPhase2Level(currentLevel))
							p2_clear_pipes(p2PipeCount,
								p2PipeFloats, p2PipeIsOrb,
								p2PipeSprite, p2PipeLabel);
						shotActive = false;
						shotTraveled = 0.f;
						grenadeActive = false;
						onLadder = false;
						onVine = false;
						activeVineCol = -1;
						vineSwingOffset = 0.f;
						ladderShootActive = false;
						clearEnemyBolts(boltActive, MAX_BOLTS);
						clearSnowBalls(snowActive, MAX_SNOW);
						screenClock.restart();
					}
					else if (currentLevel == 2 || currentLevel == 4)
					{
						// Level 2 final stage -> Level 3 Stage 1; Level 0 (4) final stage -> Level 1 Stage 1
						currentLevel = (currentLevel == 2) ? 3 : 1;
						currentScreen = 1;
						if (magnumAmmo < STARTING_MAGNUM_AMMO)
							magnumAmmo = STARTING_MAGNUM_AMMO;
						grenadeAmmo = MAX_GRENADE_AMMO;
						p2_clear_enemies(p2EnemyCount,
							p2EnemyInts, p2EnemyFloats, p2EnemyOnGround,
							p2EnemySprite, p2EnemyLabel);
						p2_clear_pipes(p2PipeCount,
							p2PipeFloats, p2PipeIsOrb,
							p2PipeSprite, p2PipeLabel);
						load_screen(lvl, height, width, currentLevel, currentScreen);
						resetBreakableBlocks(breakState, breakTimer, height, width, fallActive, MAX_FALLING);
						resetRegrowingVines(vineBroken, vineRegrowTimer, height, width);
						clearActivePowerupPickups(ammoDropActive, ammoDropLifeTimer,
							meatPickupActive, meatLifeTimer,
							clockPickupActive, clockLifeTimer,
							doubleJumpPickupActive, doubleJumpLifeTimer);
						if (currentLevel == 1)
						{
							resetEnemies(enemyCount,
								enKind, enAlive, enSpawned, enActive,
								enHP, ENEMY_HP,
								enX, enY, enStartX, enStartY,
								enVelX, enVelY, enDir, enStartDir,
								enOnGround, enFrame, enFrameTimer,
								enSprite,
								CRAWLER, JUMPER, INSECT,
								insectSpeedX, insectSpeedY,
								crawlerRightTexture, crawlerLeftTexture,
								jumperAirTexture, insectTextures[0]);
							randomizePhase2SpawnOrder(enemyCount, enLevel, enScreen, enDelay, phase2SpawnGap);
							resetPhase1SpecialEnemies(enemyCount, enKind, enPoseTimer, enChasing, enVelY, enSprite,
								shooterIdleTexture, leopardRunTextures, warriorPatrolTex, fishFallTex);
						}
						get_screen_spawn(currentLevel, currentScreen, cell_size, PlayerHeight, player_x, player_y);
						resetPlayerTransitionState(player_y, offset_y, velocityY, onGround, wasAirborne,
							isCrouching, facingDir, onLadder, onVine, activeVineCol, vineSwingOffset,
							ladderClimbFrame, ladderClimbElapsed,
							ladderShootActive, ladderShootFrame, ladderShootElapsed,
							attackActive, attackHitDone, attackFrame, attackElapsed,
							shotActive, shotTraveled, grenadeActive,
							playerKnockbackActive, playerKnockbackTimer, playerKnockbackDirection, true);
						clearEnemyBolts(boltActive, MAX_BOLTS);
						clearSnowBalls(snowActive, MAX_SNOW);
						screenClock.restart();
					}
					else if (currentLevel == 3)
					{
						returnToMenu = true;
						window.close();
					}
					else if (currentLevel == 5)
					{
						currentScreen = 1;
						load_screen(lvl, height, width, currentLevel, currentScreen);
						resetBreakableBlocks(breakState, breakTimer, height, width, fallActive, MAX_FALLING);
						get_screen_spawn(currentLevel, currentScreen, cell_size, PlayerHeight, player_x, player_y);
						p2_clear_enemies(p2EnemyCount,
							p2EnemyInts, p2EnemyFloats, p2EnemyOnGround,
							p2EnemySprite, p2EnemyLabel);
						p2_clear_pipes(p2PipeCount,
							p2PipeFloats, p2PipeIsOrb,
							p2PipeSprite, p2PipeLabel);
						resetPlayerTransitionState(player_y, offset_y, velocityY, onGround, wasAirborne,
							isCrouching, facingDir, onLadder, onVine, activeVineCol, vineSwingOffset,
							ladderClimbFrame, ladderClimbElapsed,
							ladderShootActive, ladderShootFrame, ladderShootElapsed,
							attackActive, attackHitDone, attackFrame, attackElapsed,
							shotActive, shotTraveled, grenadeActive,
							playerKnockbackActive, playerKnockbackTimer, playerKnockbackDirection, true);
						screenClock.restart();
					}
					else
					{
						player_x = static_cast<float>(screen_x - PlayerWidth);
					}
				}
				// Backward transition 
				else if (movingLeft && player_x <= 0.f && (currentScreen > 1 || currentLevel == 5))
				{
					currentScreen = (currentScreen > 1) ? (currentScreen - 1) : getTotalScreens(currentLevel);
					load_screen(lvl, height, width, currentLevel, currentScreen);
					resetBreakableBlocks(breakState, breakTimer, height, width, fallActive, MAX_FALLING);
					resetRegrowingVines(vineBroken, vineRegrowTimer, height, width);
					clearActivePowerupPickups(ammoDropActive, ammoDropLifeTimer,
						meatPickupActive, meatLifeTimer,
						clockPickupActive, clockLifeTimer,
						doubleJumpPickupActive, doubleJumpLifeTimer);
					get_screen_right_spawn(currentLevel, currentScreen, cell_size, PlayerHeight, player_x, player_y);
					if (isPhase2Level(currentLevel))
					{
						p2_clear_enemies(p2EnemyCount,
							p2EnemyInts, p2EnemyFloats, p2EnemyOnGround,
							p2EnemySprite, p2EnemyLabel);
						p2_clear_pipes(p2PipeCount,
							p2PipeFloats, p2PipeIsOrb,
							p2PipeSprite, p2PipeLabel);
					}
					resetPlayerTransitionState(player_y, offset_y, velocityY, onGround, wasAirborne,
						isCrouching, facingDir, onLadder, onVine, activeVineCol, vineSwingOffset,
						ladderClimbFrame, ladderClimbElapsed,
						ladderShootActive, ladderShootFrame, ladderShootElapsed,
						attackActive, attackHitDone, attackFrame, attackElapsed,
						shotActive, shotTraveled, grenadeActive,
						playerKnockbackActive, playerKnockbackTimer, playerKnockbackDirection, true);
					facingDir = -1;
					clearEnemyBolts(boltActive, MAX_BOLTS);
					clearSnowBalls(snowActive, MAX_SNOW);
					screenClock.restart();
				}

				bool Gpressed = Keyboard::isKeyPressed(Keyboard::G);
				bool airborne = !onGround || velocityY < 0.f;
				bool Tpressed = Keyboard::isKeyPressed(Keyboard::T);
				if (Tpressed && !tKeyHeld)
				{
					currentWeapon = (currentWeapon + 1) % 3;
					attackActive = false;
					attackKeyHeld = Gpressed;
					attackHitDone = true;
					attackFrame = 0;
					attackElapsed = 0.f;
					shotActive = false;
					shotTraveled = 0.f;
					grenadeActive = false;
					ladderShootActive = false;
					ladderShootFrame = 0;
					ladderShootElapsed = 0.f;
				}
				tKeyHeld = Tpressed;

				if (currentWeapon == SWORD_WEAPON)
				{
					updateSwordAttackInput(attackActive, attackKeyHeld, attackHitDone, attackFrame, attackElapsed,
						Gpressed, airborne && !wasAirborne);
					updateSwordAttack(attackActive, attackHitDone, attackFrame, attackElapsed, stepInterval, 0.04f);
				}
				else if (currentWeapon == BLUE_SHOTGUN)
				{
					attackActive = false;
					attackHitDone = true;
					attackFrame = 0;
					attackElapsed = 0.f;
					if (Gpressed && !attackKeyHeld && !shotActive && (cheatUnlimitedAmmo || magnumAmmo > 0))
					{
						if (!cheatUnlimitedAmmo)
							magnumAmmo -= 1;
						float spawnX = 0.f;
						float spawnY = 0.f;
						getShotSpawn(player_x, player_y, PlayerWidth, PlayerHeight, isCrouching,
							facingDir, shotWidth, shotHeight, spawnX, spawnY);
						spawnBlueShot(shotActive, shotX, shotY, shotTraveled, shotDir, facingDir,
							spawnX, spawnY, shotMaxDistance,
							static_cast<float>(screen_x) / 5.f,
							shotWidth, blueBallScale, blueBallSprite);
						if (onLadder)
						{
							ladderShootActive = true;
							ladderShootFrame = 0;
							ladderShootElapsed = 0.f;
						}
					}
					attackKeyHeld = Gpressed;
				}
				else
				{
					if (Gpressed && !attackKeyHeld && !grenadeActive && (cheatUnlimitedAmmo || grenadeAmmo > 0))
					{
						if (!cheatUnlimitedAmmo)
							grenadeAmmo -= 1;
						float spawnX = 0.f;
						float spawnY = 0.f;
						getShotSpawn(player_x, player_y, PlayerWidth, PlayerHeight, isCrouching,
							facingDir, grenadeWidth, grenadeHeight, spawnX, spawnY);
						spawnGrenade(grenadeActive, grenadeX, grenadeY, grenadeVelX, grenadeVelY,
							facingDir, spawnX, spawnY, GRENADE_SPEED,
							grenadeWidth, grenadeScale, blackBallSprite);
						startSwordAttack(attackActive, attackHitDone, attackFrame, attackElapsed);
					}
					updateSwordAttack(attackActive, attackHitDone, attackFrame, attackElapsed, stepInterval);
					attackKeyHeld = Gpressed;
				}
				wasAirborne = airborne;
				updateLadderShoot(ladderShootActive, ladderShootFrame, ladderShootElapsed, stepInterval);

				bool movingStanding = onGround && !isCrouching && (movingLeft || movingRight);
				bool movingCrouch = isCrouching && onGround && (movingLeft || movingRight);
				updateMovementFrame(runFrame, runElapsed, movingStanding, attackActive, stepInterval);
				updateMovementFrame(crouchWalkFrame, crouchWalkElapsed, movingCrouch, attackActive, stepInterval);

				if (!onLadder && !cheatNoGravity)
				{
					player_gravity(lvl, offset_y, velocityY, onGround, gravity, terminal_Velocity,
						player_x, player_y, cell_size, PlayerHeight, PlayerWidth, pressDown);
					if (onGround)
						doubleJumpUsed = false;
					checkVoidFall(player_x, player_y, screen_y,
						currentLevel, currentScreen, cell_size, PlayerHeight,
						playerLives, playerHP, playerAlive, velocityY, playerKnockbackActive, cheatGodMode);
				}
				else
				{
					doubleJumpUsed = false;
					jumpKeyHeld = (pressUp || pressJump);
				}
				computePlayerVerticalRows(player_y, PlayerHeight, isCrouching, cell_size, height, topRow, botRow);
				updateBreakableBlocks(lvl, height, width, cell_size, screen_y,
					player_x, player_y, PlayerWidth, PlayerHeight, onGround,
					breakState, breakTimer, fallActive, fallX, fallY, fallTimer, MAX_FALLING, dt);
				updateRegrowingVines(lvl, height, width, cell_size,
					player_x, player_y, PlayerWidth, PlayerHeight,
					vineBroken, vineRegrowTimer, dt);
				enemyCollisionY = player_y;
				updatePlayerHitbox(player_x, player_y, PlayerWidth, PlayerHeight, isCrouching,
					hitleft, hitTop, hitWidth, hitHeight);

				updatePowerups(lvl, height, width, cell_size, dt,
					hitleft, hitTop, hitWidth, hitHeight,
					ammoDropActive, ammoDropX, ammoDropY, ammoDropLifeTimer, ammoPickupSprite,
					magnumAmmo, magnumDamageBoostTimer,
					meatPickupActive, meatPickupX, meatPickupY, meatSpawnTimer, meatLifeTimer, meatPickupSprite,
					playerHP, PLAYER_MAX_HP, carryOverHP, damageReductionTimer, playerLives, ENEMY_HIT_DAMAGE,
					clockPickupActive, clockPickupX, clockPickupY, clockSpawnTimer, clockLifeTimer, clockPickupSprite,
					timeDilationTimer,
					doubleJumpPickupActive, doubleJumpPickupX, doubleJumpPickupY, doubleJumpSpawnTimer, doubleJumpLifeTimer, doubleJumpPickupSprite,
					doubleJumpEnergy, DOUBLE_JUMP_PICKUP_GAIN, DOUBLE_JUMP_MAX_ENERGY);

				float worldDt = dt * getTimeDilationScale(timeDilationTimer);
				bool shotExpired = updateBlueShot(shotActive, shotX, shotY, shotTraveled, shotDir, shotSpeed,
					shotMaxDistance, dt, screen_x, shotWidth, blueBallScale, blueBallSprite);
				bool grenadeExpired = updateGrenade(grenadeActive, grenadeX, grenadeY, grenadeVelX, grenadeVelY,
					GRENADE_GRAVITY, dt, grenadeWidth, grenadeHeight, grenadeScale,
					screen_x, screen_y, blackBallSprite);

				// Phase 2 runtime enemies (dynamic new/delete spawning & updates)
				if (isPhase2Level(currentLevel))
				{
					if (currentLevel == 5)
					{
						lxElapsed += dt;
						lxSpawnTimer += dt;
						if (lxSpawnTimer >= lxSpawnInterval)
						{
							lxSpawnTimer = 0.f;
							lxSpawnCycle += 1;
							if (lxSpawnCycle % 3 == 0 && lxBurstPerType < 4)
								lxBurstPerType *= 2;

							const int lxTypes[5] = { P2_BRUTE, P2_JACK, P2_RAT, P2_ORB, P2_LEAPER };
							for (int n = 0; n < lxBurstPerType; n += 1)
							{
								int spawnType = lxTypes[lxTypeIdx % 5];
								lxTypeIdx += 1;
								bool foundSpot = false;
								float candX = 0.f;
								float spawnY = 0.f;
								for (int attempt = 0; attempt < 24; attempt += 1)
								{
									int testCol = rand() % width;
									float testX = static_cast<float>(testCol * cell_size);
									if (fabs(testX - player_x) < 192.f)
										continue;
									float testY = lxFindFloorYForCol(lvl, height, width, cell_size,
										testCol, static_cast<float>(enemyHeight));
									if (grenadeHitsLevel(lvl, height, width, cell_size,
										testX, testY, static_cast<float>(enemyWidth), static_cast<float>(enemyHeight),
										electricActive))
										continue;
									candX = testX;
									spawnY = testY;
									foundSpot = true;
									break;
								}
								if (foundSpot)
								{
									p2_spawn_enemy(
										spawnType, currentLevel, currentScreen,
										candX, spawnY, p2Font,
										p2_default_fire_interval(spawnType),
										gameScale, P2_MAX_ENEMIES,
										p2EnemyCount,
										p2EnemyInts, p2EnemyFloats, p2EnemyOnGround,
										p2EnemySprite, p2EnemyLabel,
										p2OrbTextures, p2OrbTexturesLoaded);
								}
							}
						}
					}

					p2_update_enemies(
						currentLevel, currentScreen,
						lvl, height, width, cell_size, currentLevel == 5 && electricActive,
						player_x, player_y, PlayerWidth, PlayerHeight, playerAlive,
						static_cast<float>(screen_x), static_cast<float>(screen_y), worldDt,
						p2Font, playerScore, gameScale,
						lxElapsed, lxKillTimes, lxKillTypes, lxKillCount, LX_KILL_CAP,
						p2EnemyCount,
						p2EnemyInts, p2EnemyFloats, p2EnemyOnGround,
						p2EnemySprite, p2EnemyLabel,
						P2_MAX_PIPES, p2PipeCount,
						p2PipeFloats, p2PipeIsOrb,
						p2PipeSprite, p2PipeLabel,
						p2OrbProjectileTexture, p2OrbProjectileLoaded);
					p2_update_pipes(worldDt,
						static_cast<float>(screen_x), static_cast<float>(screen_y),
						lvl, height, width, cell_size, currentLevel == 5 && electricActive,
						p2PipeCount,
						p2PipeFloats, p2PipeIsOrb,
						p2PipeSprite, p2PipeLabel);

					if (currentLevel == 5 &&
						lxCheckBossCondition(lxElapsed, lxKillTimes, lxKillTypes, lxKillCount))
					{
						// Boss stage condition met (2 Brutes, 3 Jacks, 3 Rats, 4 Orbs, 2 Leapers in 2 min):
						// Switch to Level 0 (currentLevel = 4) for now instead of Boss Level.
						currentLevel = 4;
						currentScreen = 1;
						lxKillCount = 0;
						lxElapsed = 0.f;
						lxSpawnTimer = 0.f;
						lxSpawnCycle = 0;
						lxBurstPerType = 1;
						lxTypeIdx = 0;
						p2_clear_enemies(p2EnemyCount,
							p2EnemyInts, p2EnemyFloats, p2EnemyOnGround,
							p2EnemySprite, p2EnemyLabel);
						p2_clear_pipes(p2PipeCount,
							p2PipeFloats, p2PipeIsOrb,
							p2PipeSprite, p2PipeLabel);
						load_screen(lvl, height, width, currentLevel, currentScreen);
						resetBreakableBlocks(breakState, breakTimer, height, width, fallActive, MAX_FALLING);
						resetEnemies(enemyCount,
							enKind, enAlive, enSpawned, enActive,
							enHP, ENEMY_HP,
							enX, enY, enStartX, enStartY,
							enVelX, enVelY, enDir, enStartDir,
							enOnGround, enFrame, enFrameTimer,
							enSprite,
							CRAWLER, JUMPER, INSECT,
							insectSpeedX, insectSpeedY,
							crawlerRightTexture, crawlerLeftTexture,
							jumperAirTexture, insectTextures[0]);
						randomizePhase2SpawnOrder(enemyCount, enLevel, enScreen, enDelay, phase2SpawnGap);
						resetPhase1SpecialEnemies(enemyCount, enKind, enPoseTimer, enChasing, enVelY, enSprite,
							shooterIdleTexture, leopardRunTextures, warriorPatrolTex, fishFallTex);
						get_screen_spawn(currentLevel, currentScreen, cell_size, PlayerHeight, player_x, player_y);
						resetPlayerTransitionState(player_y, offset_y, velocityY, onGround, wasAirborne,
							isCrouching, facingDir, onLadder, onVine, activeVineCol, vineSwingOffset,
							ladderClimbFrame, ladderClimbElapsed,
							ladderShootActive, ladderShootFrame, ladderShootElapsed,
							attackActive, attackHitDone, attackFrame, attackElapsed,
							shotActive, shotTraveled, grenadeActive,
							playerKnockbackActive, playerKnockbackTimer, playerKnockbackDirection, true);
						screenClock.restart();
					}

					if (invulnTimer <= 0.f)
					{
						bool hitByP2 = false;
						float hitFromX = player_x;

						for (int i = 0; i < p2EnemyCount && !hitByP2; i += 1)
						{
							if (p2EnemyInts[i][1] != currentLevel || p2EnemyInts[i][2] != currentScreen)
								continue;
							if (hitboxoverlap(hitleft, hitTop, hitWidth, hitHeight,
								p2EnemyFloats[i][0], p2EnemyFloats[i][1],
								p2_enemy_hitbox_width(p2EnemyInts[i][0]), p2_enemy_hitbox_height(p2EnemyInts[i][0])))
							{
								hitByP2 = true;
								hitFromX = p2EnemyFloats[i][0];
							}
						}

						for (int i = 0; i < p2PipeCount && !hitByP2; i += 1)
						{
							float pipeW = (*p2PipeIsOrb[i]) ? 40.f : 18.f;
							float pipeH = pipeW;
							if (hitboxoverlap(hitleft, hitTop, hitWidth, hitHeight,
								p2PipeFloats[i][0], p2PipeFloats[i][1], pipeW, pipeH))
							{
								hitByP2 = true;
								hitFromX = p2PipeFloats[i][0];
								p2_remove_pipe(i, p2PipeCount,
									p2PipeFloats, p2PipeIsOrb,
									p2PipeSprite, p2PipeLabel);
								break;
							}
						}

						if (electricActive && currentLevel == 5 && !hitByP2)
						{
							int electricCol =
								static_cast<int>(floor((player_x + PlayerWidth * 0.5f) / static_cast<float>(cell_size)));
							if (electricCol >= 0 && electricCol < width)
							{
								for (int r = topRow; r <= botRow; r += 1)
								{
									if (r >= 0 && r < height && lvl[r][electricCol] == 'E')
									{
										hitByP2 = true;
										hitFromX = player_x -
											static_cast<float>(facingDir) * 10.f;
										break;
									}
								}
							}
						}

						if (hitByP2)
						{
							float playerCenter = player_x + PlayerWidth * 0.5f;
							int knockDir = (playerCenter < hitFromX) ? -1 : 1;
							applyPlayerKnockbackHit(ENEMY_HIT_DAMAGE, playerHP, damageReductionTimer,
								playerLives, ENEMY_HIT_DAMAGE, playerAlive, cheatGodMode,
								invulnTimer, invulnDuration,
								playerKnockbackActive, playerKnockbackTimer, knockbackDuration,
								playerKnockbackDirection, knockDir,
								hitFrame, hitFrameTimer,
								onLadder, onVine, ladderShootActive,
								velocityY, knockbackPop, onGround);
						}
					}
				}

				if (helperActive)
				{
					updateHelperAlly(helperActive,
						helperFloats, helperInts, helperProjActive,
						player_x, player_y, facingDir, screen_x, screen_y,
						dt, lvl, height, width, cell_size, currentLevel == 5 && electricActive,
						currentLevel, currentScreen,
						enemyCount, enKind, enLevel, enScreen,
						enAlive, enActive, enHP, enX, enY,
						enemyWidth, enemyHeight, CRAWLER,
						ammoDropActive, ammoDropX, ammoDropY, ammoDropLifeTimer, ammoPickupSprite,
						playerScore,
						lxElapsed, lxKillTimes, lxKillTypes, lxKillCount, LX_KILL_CAP,
						p2EnemyCount, p2EnemyInts, p2EnemyFloats,
						p2EnemyOnGround, p2EnemySprite, p2EnemyLabel);
				}

				if (currentWeapon == SWORD_WEAPON && swordHitActive(attackActive, attackHitDone, attackFrame))
				{
					float swordLeft = 0.f;
					float swordTop = 0.f;
					float swordWidth = 0.f;
					float swordHeight = 0.f;
					getSwordHitbox(player_x, player_y, PlayerWidth, PlayerHeight, isCrouching,
						facingDir, swordLeft, swordTop, swordWidth, swordHeight);

					for (int i = 0; i < enemyCount; i += 1)
					{
						if (!enAlive[i] || !enActive[i] ||
							enLevel[i] != currentLevel || enScreen[i] != currentScreen)
							continue;

						if (hitboxoverlap(swordLeft, swordTop, swordWidth, swordHeight,
							enX[i], enY[i], enemyWidth, enemyHeight))
						{
							damageEnemy(i, SWORD_DAMAGE, enHP, enAlive, enActive);
							if (!enAlive[i])
								playerScore += p1_enemy_score(enKind[i]);
							trySpawnCrawlerAmmoDrop(enKind[i], CRAWLER, enAlive[i], enX[i], enY[i],
								ammoDropActive, ammoDropX, ammoDropY, ammoDropLifeTimer, ammoPickupSprite);
							attackHitDone = true;
							break;
						}
					}

					if (!attackHitDone && isPhase2Level(currentLevel))
					{
						for (int i = 0; i < p2EnemyCount; i += 1)
						{
							if (p2EnemyInts[i][1] != currentLevel || p2EnemyInts[i][2] != currentScreen)
								continue;
							if (hitboxoverlap(swordLeft, swordTop, swordWidth, swordHeight,
								p2EnemyFloats[i][0], p2EnemyFloats[i][1],
								p2_enemy_hitbox_width(p2EnemyInts[i][0]), p2_enemy_hitbox_height(p2EnemyInts[i][0])))
							{
								p2_damage_enemy(i, SWORD_DAMAGE, currentLevel, playerScore,
									lxElapsed, lxKillTimes, lxKillTypes, lxKillCount, LX_KILL_CAP,
									p2EnemyCount, p2EnemyInts, p2EnemyFloats, p2EnemyOnGround,
									p2EnemySprite, p2EnemyLabel);
								attackHitDone = true;
								break;
							}
						}
					}

					if (!attackHitDone && destroyDestructibleInRect(lvl, height, width, cell_size,
						swordLeft, swordTop, swordWidth, swordHeight, vineBroken, vineRegrowTimer))
					{
						attackHitDone = true;
					}
				}

				if (shotActive)
				{
					int currentShotDamage = getActiveShotDamage(SHOT_DAMAGE, magnumDamageBoostTimer);
					for (int i = 0; i < enemyCount; i += 1)
					{
						if (!enAlive[i] || !enActive[i] ||
							enLevel[i] != currentLevel || enScreen[i] != currentScreen)
							continue;

						if (hitboxoverlap(shotX, shotY, static_cast<float>(shotWidth), static_cast<float>(shotHeight),
							enX[i], enY[i], enemyWidth, enemyHeight))
						{
							damageEnemy(i, currentShotDamage, enHP, enAlive, enActive);
							if (!enAlive[i])
								playerScore += p1_enemy_score(enKind[i]);
							trySpawnCrawlerAmmoDrop(enKind[i], CRAWLER, enAlive[i], enX[i], enY[i],
								ammoDropActive, ammoDropX, ammoDropY, ammoDropLifeTimer, ammoPickupSprite);
							shotActive = false;
							break;
						}
					}

					if (shotActive && isPhase2Level(currentLevel))
					{
						for (int i = 0; i < p2EnemyCount; i += 1)
						{
							if (p2EnemyInts[i][1] != currentLevel || p2EnemyInts[i][2] != currentScreen)
								continue;
							if (hitboxoverlap(shotX, shotY, static_cast<float>(shotWidth), static_cast<float>(shotHeight),
								p2EnemyFloats[i][0], p2EnemyFloats[i][1],
								p2_enemy_hitbox_width(p2EnemyInts[i][0]), p2_enemy_hitbox_height(p2EnemyInts[i][0])))
							{
								p2_damage_enemy(i, currentShotDamage, currentLevel, playerScore,
									lxElapsed, lxKillTimes, lxKillTypes, lxKillCount, LX_KILL_CAP,
									p2EnemyCount, p2EnemyInts, p2EnemyFloats, p2EnemyOnGround,
									p2EnemySprite, p2EnemyLabel);
								shotActive = false;
								break;
							}
						}
					}

					if (shotActive && destroyDestructibleInRect(lvl, height, width, cell_size,
						shotX, shotY, static_cast<float>(shotWidth), static_cast<float>(shotHeight),
						vineBroken, vineRegrowTimer))
					{
						shotActive = false;
					}
					else if (shotActive && (shotExpired || grenadeHitsLevel(lvl, height, width, cell_size,
						shotX, shotY, static_cast<float>(shotWidth), static_cast<float>(shotHeight),
						currentLevel == 5 && electricActive)))
					{
						shotActive = false;
					}
				}

				if (grenadeActive)
				{
					for (int i = 0; i < enemyCount; i += 1)
					{
						if (!enAlive[i] || !enActive[i] ||
							enLevel[i] != currentLevel || enScreen[i] != currentScreen)
							continue;

						if (hitboxoverlap(grenadeX, grenadeY, static_cast<float>(grenadeWidth),
							static_cast<float>(grenadeHeight), enX[i], enY[i], enemyWidth, enemyHeight))
						{
							damageEnemy(i, GRENADE_DAMAGE, enHP, enAlive, enActive);
							if (!enAlive[i])
								playerScore += p1_enemy_score(enKind[i]);
							trySpawnCrawlerAmmoDrop(enKind[i], CRAWLER, enAlive[i], enX[i], enY[i],
								ammoDropActive, ammoDropX, ammoDropY, ammoDropLifeTimer, ammoPickupSprite);
							grenadeActive = false;
							break;
						}
					}

					if (grenadeActive && isPhase2Level(currentLevel))
					{
						for (int i = 0; i < p2EnemyCount; i += 1)
						{
							if (p2EnemyInts[i][1] != currentLevel || p2EnemyInts[i][2] != currentScreen)
								continue;
							if (hitboxoverlap(grenadeX, grenadeY, static_cast<float>(grenadeWidth),
								static_cast<float>(grenadeHeight), p2EnemyFloats[i][0], p2EnemyFloats[i][1],
								p2_enemy_hitbox_width(p2EnemyInts[i][0]), p2_enemy_hitbox_height(p2EnemyInts[i][0])))
							{
								p2_damage_enemy(i, GRENADE_DAMAGE, currentLevel, playerScore,
									lxElapsed, lxKillTimes, lxKillTypes, lxKillCount, LX_KILL_CAP,
									p2EnemyCount, p2EnemyInts, p2EnemyFloats, p2EnemyOnGround,
									p2EnemySprite, p2EnemyLabel);
								grenadeActive = false;
								break;
							}
						}
					}

					if (grenadeActive && grenadeHitsLevel(lvl, height, width, cell_size,
						grenadeX, grenadeY, static_cast<float>(grenadeWidth), static_cast<float>(grenadeHeight),
						currentLevel == 5 && electricActive))
					{
						destroyDestructibleInRect(lvl, height, width, cell_size,
							grenadeX, grenadeY, static_cast<float>(grenadeWidth), static_cast<float>(grenadeHeight),
							vineBroken, vineRegrowTimer);
						grenadeActive = false;
					}
					else if (grenadeActive && grenadeExpired)
					{
						grenadeActive = false;
					}
				}

				if (playerAlive && invulnTimer <= 0.f)
				{
					for (int i = 0; i < enemyCount; i += 1)
					{
						if (!enAlive[i] || !enActive[i] ||
							enLevel[i] != currentLevel || enScreen[i] != currentScreen)
							continue;

						if (hitboxoverlap(hitleft, hitTop, hitWidth, hitHeight,
							enX[i], enY[i], enemyWidth, enemyHeight))
						{
							float playerCenter = player_x + PlayerWidth * 0.5f;
							float enemyCenter = enX[i] + enemyWidth * 0.5f;
							int knockDir = (playerCenter < enemyCenter) ? -1 : 1;
							applyPlayerKnockbackHit(ENEMY_HIT_DAMAGE, playerHP, damageReductionTimer,
								playerLives, ENEMY_HIT_DAMAGE, playerAlive, cheatGodMode,
								invulnTimer, invulnDuration,
								playerKnockbackActive, playerKnockbackTimer, knockbackDuration,
								playerKnockbackDirection, knockDir,
								hitFrame, hitFrameTimer,
								onLadder, onVine, ladderShootActive,
								velocityY, knockbackPop, onGround);
							enemyCollisionY = enY[i];
							break;
						}
					}
				}
				if (playerAlive && invulnTimer <= 0.f)
				{
					for (int b = 0; b < MAX_BOLTS; b += 1)
					{
						if (!boltActive[b])
							continue;

						if (hitboxoverlap(hitleft, hitTop, hitWidth, hitHeight,
							boltX[b], boltY[b], static_cast<float>(boltWidth), static_cast<float>(boltHeight)))
						{
							boltActive[b] = false;
							applyPlayerKnockbackHit(ENEMY_HIT_DAMAGE, playerHP, damageReductionTimer,
								playerLives, ENEMY_HIT_DAMAGE, playerAlive, cheatGodMode,
								invulnTimer, invulnDuration,
								playerKnockbackActive, playerKnockbackTimer, knockbackDuration,
								playerKnockbackDirection, boltDir[b],
								hitFrame, hitFrameTimer,
								onLadder, onVine, ladderShootActive,
								velocityY, knockbackPop, onGround);
							break;
						}
					}
				}
				if (playerAlive && invulnTimer <= 0.f)
				{
					for (int s = 0; s < MAX_SNOW; s += 1)
					{
						if (!snowActive[s])
							continue;

						if (hitboxoverlap(hitleft, hitTop, hitWidth, hitHeight,
							snowX[s], snowY[s], static_cast<float>(snowWidth), static_cast<float>(snowHeight)))
						{
							snowActive[s] = false;
							int knockDir = 1;
							if (snowVelX[s] < 0.f)
								knockDir = -1;
							else if (snowVelX[s] > 0.f)
								knockDir = 1;
							else
								knockDir = (player_x + PlayerWidth * 0.5f < snowX[s]) ? -1 : 1;
							applyPlayerKnockbackHit(ENEMY_HIT_DAMAGE, playerHP, damageReductionTimer,
								playerLives, ENEMY_HIT_DAMAGE, playerAlive, cheatGodMode,
								invulnTimer, invulnDuration,
								playerKnockbackActive, playerKnockbackTimer, knockbackDuration,
								playerKnockbackDirection, knockDir,
								hitFrame, hitFrameTimer,
								onLadder, onVine, ladderShootActive,
								velocityY, knockbackPop, onGround);
							break;
						}
					}
				}
				updatePlayerSpriteVisual(PlayerSprite, player_x, player_y,
					PlayerWidth, facingDir, onGround, velocityY, isCrouching,
					onLadder, movingStanding, movingCrouch,
					attackActive, ladderShootActive, currentWeapon,
					attackFrame, ladderClimbFrame, ladderShootFrame,
					runFrame, crouchWalkFrame,
					playerKnockbackActive, dt, hitFrame, hitFrameTimer, hitFrameDuration,
					PlayerTexture, jumpTexture, crouchTexture,
					runTextures, crouchWalkTextures,
					attackStandTextures, attackCrouchTextures, attackJumpTextures,
					throwTextures, jumpThrowTextures, crouchThrowTexture,
					ladderClimbTextures, ladderAttackTextures,
					ladderShootTextures, ladderThrowTextures,
					playerHitTextures);

				bool Hpressed = Keyboard::isKeyPressed(Keyboard::H);
				if (Hpressed && !toggledkeyHeld) {
					showDebugHitbox = !showDebugHitbox;
				}
				toggledkeyHeld = Hpressed;
				updatePlayerHitbox(player_x, player_y, PlayerWidth, PlayerHeight, isCrouching,
					hitleft, hitTop, hitWidth, hitHeight);
			}
		}

		window.clear(Color::Black);

		Texture& activeBgTex = (currentLevel == 1) ? bgTex :
			(currentLevel == 3 ? (currentScreen >= 4 ? bg3Part2Tex : bg3Tex) : bg2Tex);
		Sprite& activeBgSprite = (currentLevel == 1) ? bgSprite :
			(currentLevel == 3 ? (currentScreen >= 4 ? bg3Part2Sprite : bg3Sprite) : bg2Sprite);
		display_level(window, lvl,
			activeBgTex, activeBgSprite,
			blockTexture, blockSprite, breakableSprite, ladderSprite, steelSprite,
			chainsSprite, containerSprite,
			upperRockSprite, fillerRockSprite, waterfallSprite, destructibleSprite,
			groundSprite, underwaterSprite, grassSprite, stumpSprite, breakableVineSprite, vineSprite,
			activeVineCol, activeVineTopRow, activeVineBotRow, vineSwingOffset,
			height, width, cell_size,
			gameScale, gameOffsetX, gameOffsetY);
		if (currentLevel == 5)
		{
			bool electricOn =
				(static_cast<int>(screenClock.getElapsedTime().asSeconds()) / 3) % 2 == 0;
			renderLevelXZones(window, lvl, height, width, cell_size, electricOn,
				pipeTexture, pipeSidewaysTexture, pipeTurnTexture,
				lxWaterfall2Texture, lxWaterFlowTexture,
				lxWaterImpactTexture, lxWaterTurnDownTexture,
				lxPipeSprite, lxWaterSprite, zoneSprite,
				hitboxTexW, hitboxTexH, p2FontLoaded, zoneText,
				gameScale, gameOffsetX, gameOffsetY);
		}
		drawFallingBlocks(window, breakableSprite, fallActive, fallX, fallY, MAX_FALLING,
			gameScale, gameOffsetX, gameOffsetY);
		drawPowerups(window,
			ammoDropActive, ammoDropX, ammoDropY, ammoDropLifeTimer, ammoPickupSprite,
			meatPickupActive, meatPickupX, meatPickupY, meatLifeTimer, meatPickupSprite,
			clockPickupActive, clockPickupX, clockPickupY, clockLifeTimer, clockPickupSprite,
			doubleJumpPickupActive, doubleJumpPickupX, doubleJumpPickupY, doubleJumpLifeTimer, doubleJumpPickupSprite,
			gameScale, gameOffsetX, gameOffsetY);
		if (playerAlive && !(invulnTimer > 0.f && ((int)(invulnTimer * 10) % 2 == 0)))
		{
			float pDrawX = (facingDir < 0) ? (player_x + static_cast<float>(PlayerWidth)) : player_x;
			float pScaleX = (facingDir < 0) ? -1.f : 1.f;
			drawGameSprite(window, PlayerSprite, pDrawX, player_y, pScaleX, 1.f,
				gameScale, gameOffsetX, gameOffsetY);
		}
		drawEnemyBolts(window, shooterBoltSprite, boltActive, boltX, boltY, boltDir, MAX_BOLTS, boltWidth,
			gameScale, gameOffsetX, gameOffsetY);
		drawSnowBalls(window, snowSprite, snowActive, snowX, snowY, MAX_SNOW,
			gameScale, gameOffsetX, gameOffsetY);
		for (int i = 0; i < enemyCount; i += 1)
		{
			if (enAlive[i] && enActive[i] &&
				enLevel[i] == currentLevel && enScreen[i] == currentScreen)
			{
				bool flipEn = false;
				if (enKind[i] == JUMPER || enKind[i] == INSECT || enKind[i] == SHOOTER)
					flipEn = (enDir[i] == 1);
				else if (enKind[i] == LEOPARD)
					flipEn = LEOPARD_PNG_FACES_RIGHT ? (enDir[i] == -1) : (enDir[i] == 1);
				else if (enKind[i] == TRIBAL)
					flipEn = WARRIOR_PNG_FACES_RIGHT ? (enDir[i] == -1) : (enDir[i] == 1);

				float eDrawX = flipEn ? (enX[i] + static_cast<float>(enemyWidth)) : enX[i];
				float eScaleX = flipEn ? -1.f : 1.f;
				drawGameSprite(window, enSprite[i], eDrawX, enY[i], eScaleX, 1.f,
					gameScale, gameOffsetX, gameOffsetY);
			}
		}
		if (isPhase2Level(currentLevel))
		{
			for (int i = 0; i < p2EnemyCount; i += 1)
			{
				if (p2EnemyInts[i][1] == currentLevel && p2EnemyInts[i][2] == currentScreen)
				{
					if (p2EnemySprite[i] != 0 && p2OrbTexturesLoaded)
					{
						float orbW = p2_enemy_hitbox_width(p2EnemyInts[i][0]);
						setSpriteTextureFull(*p2EnemySprite[i], p2OrbTextures[p2EnemyInts[i][6]]);
						if ((p2EnemyInts[i][4] < 0) == P2_ORB_PNG_FACES_RIGHT)
						{
							drawGameSprite(window, *p2EnemySprite[i], p2EnemyFloats[i][0] + orbW, p2EnemyFloats[i][1],
								-1.f, 1.f, gameScale, gameOffsetX, gameOffsetY);
						}
						else
						{
							drawGameSprite(window, *p2EnemySprite[i], p2EnemyFloats[i][0], p2EnemyFloats[i][1],
								1.f, 1.f, gameScale, gameOffsetX, gameOffsetY);
						}
					}
					else if (p2EnemyLabel[i] != 0)
					{
						drawGameText(window, *p2EnemyLabel[i], p2EnemyFloats[i][0], p2EnemyFloats[i][1],
							gameScale, gameOffsetX, gameOffsetY);
					}
				}
			}
			for (int i = 0; i < p2PipeCount; i += 1)
			{
				if (*p2PipeIsOrb[i] && p2PipeSprite[i] != 0 && p2OrbProjectileLoaded)
				{
					float pw = p2OrbProjectileTexture.getSize().x > 0
						? static_cast<float>(p2OrbProjectileTexture.getSize().x) : 40.f;
					if (p2PipeFloats[i][2] < 0.f)
					{
						drawGameSprite(window, *p2PipeSprite[i], p2PipeFloats[i][0] + pw, p2PipeFloats[i][1],
							-1.f, 1.f, gameScale, gameOffsetX, gameOffsetY);
					}
					else
					{
						drawGameSprite(window, *p2PipeSprite[i], p2PipeFloats[i][0], p2PipeFloats[i][1],
							1.f, 1.f, gameScale, gameOffsetX, gameOffsetY);
					}
				}
				else if (p2PipeLabel[i] != 0)
				{
					drawGameText(window, *p2PipeLabel[i], p2PipeFloats[i][0], p2PipeFloats[i][1],
						gameScale, gameOffsetX, gameOffsetY);
				}
			}
			if (currentLevel == 4 && p2FontLoaded)
			{
				bool gateOpenNow =
					p2_screen_spawned(enemyCount, enLevel, enScreen, enKind, enSpawned, currentLevel, currentScreen) &&
					p2_screen_clear(p2EnemyCount, p2EnemyInts, currentLevel, currentScreen);
				gateText.setString(gateOpenNow ? "TRAINING GATE OPEN ->" : "CLEAR ENEMIES TO OPEN GATE");
				gateText.setFillColor(gateOpenNow ? Color(120, 255, 140) : Color(255, 200, 90));
				drawGameText(window, gateText, 20.f, 16.f, gameScale, gameOffsetX, gameOffsetY);
			}
		}

		if (shotActive)
		{
			float sDrawX = (shotDir < 0) ? (shotX + static_cast<float>(shotWidth)) : shotX;
			drawGameSprite(window, blueBallSprite, sDrawX, shotY,
				static_cast<float>(shotDir) * blueBallScale, blueBallScale,
				gameScale, gameOffsetX, gameOffsetY);
		}
		if (grenadeActive)
		{
			int gDir = (grenadeVelX < 0.f) ? -1 : 1;
			float gDrawX = (gDir < 0) ? (grenadeX + static_cast<float>(grenadeWidth)) : grenadeX;
			drawGameSprite(window, blackBallSprite, gDrawX, grenadeY,
				static_cast<float>(gDir) * grenadeScale, grenadeScale,
				gameScale, gameOffsetX, gameOffsetY);
		}
		if (helperActive)
		{
			drawHelperAlly(window, helperActive,
				helperFloats, helperInts, helperProjActive,
				helperSprite, helperProjSprite,
				p2OrbTextures, p2OrbTexturesLoaded,
				p2OrbProjectileTexture, p2OrbProjectileLoaded,
				gameScale, gameOffsetX, gameOffsetY);
		}
		if (statusToastTimer > 0.f && pauseFontPtr != 0)
		{
			statusToastText.setString(statusToastMsg);
			drawGameText(window, statusToastText, static_cast<float>(screen_x) * 0.5f - 210.f, 16.f,
				gameScale, gameOffsetX, gameOffsetY);
		}
		if (!playerAlive && messageFontLoaded)
		{
			drawGameSpritePos(window, deathOverlay, 0.f, 0.f, gameScale, gameOffsetX, gameOffsetY);
			drawGameText(window, lifeLostText, screen_x * 0.5f - 265.f, screen_y * 0.5f - 75.f,
				gameScale, gameOffsetX, gameOffsetY);
			drawGameText(window, respawnText, screen_x * 0.5f - 140.f, screen_y * 0.5f + 40.f,
				gameScale, gameOffsetX, gameOffsetY);
		}

		drawDebugRect(window, solidTextures, hitleft, hitTop, hitWidth, hitHeight,
			playerDebugFill, playerDebugOutline, showDebugHitbox,
			gameScale, gameOffsetX, gameOffsetY);
		if (currentWeapon == SWORD_WEAPON)
		{
			float swordDebugLeft = 0.f;
			float swordDebugTop = 0.f;
			float swordDebugWidth = 0.f;
			float swordDebugHeight = 0.f;
			getSwordHitbox(player_x, player_y, PlayerWidth, PlayerHeight, isCrouching,
				facingDir, swordDebugLeft, swordDebugTop, swordDebugWidth, swordDebugHeight);

			drawDebugRect(window, solidTextures, swordDebugLeft, swordDebugTop,
				swordDebugWidth, swordDebugHeight, swordDebugFill, swordDebugOutline, showDebugHitbox,
				gameScale, gameOffsetX, gameOffsetY);
		}
		for (int i = 0; i < enemyCount; i += 1)
		{
			if (enAlive[i] && enActive[i] &&
				enLevel[i] == currentLevel && enScreen[i] == currentScreen)
			{
				drawDebugRect(window, solidTextures, enX[i], enY[i],
					static_cast<float>(enemyWidth), static_cast<float>(enemyHeight),
					enemyDebugFill, enemyDebugOutline, showDebugHitbox,
					gameScale, gameOffsetX, gameOffsetY);
			}
		}
		for (int i = 0; i < p2EnemyCount; i += 1)
		{
			if (p2EnemyInts[i][1] == currentLevel && p2EnemyInts[i][2] == currentScreen)
			{
				drawDebugRect(window, solidTextures, p2EnemyFloats[i][0], p2EnemyFloats[i][1],
					p2_enemy_hitbox_width(p2EnemyInts[i][0]), p2_enemy_hitbox_height(p2EnemyInts[i][0]),
					enemyDebugFill, enemyDebugOutline, showDebugHitbox,
					gameScale, gameOffsetX, gameOffsetY);
			}
		}
		for (int i = 0; i < p2PipeCount; i += 1)
		{
			float pipeSize = (*p2PipeIsOrb[i]) ? 40.f : 18.f;
			drawDebugRect(window, solidTextures, p2PipeFloats[i][0], p2PipeFloats[i][1],
				pipeSize, pipeSize,
				shotDebugFill, shotDebugOutline, showDebugHitbox,
				gameScale, gameOffsetX, gameOffsetY);
		}
		if (shotActive)
		{
			drawDebugRect(window, solidTextures, shotX, shotY,
				static_cast<float>(shotWidth), static_cast<float>(shotHeight),
				shotDebugFill, shotDebugOutline, showDebugHitbox,
				gameScale, gameOffsetX, gameOffsetY);
		}
		if (grenadeActive)
		{
			drawDebugRect(window, solidTextures, grenadeX, grenadeY,
				static_cast<float>(grenadeWidth), static_cast<float>(grenadeHeight),
				grenadeDebugFill, grenadeDebugOutline, showDebugHitbox,
				gameScale, gameOffsetX, gameOffsetY);
		}

		// --- Black letterbox padding, then HUD background and bottom 134px 4-column HUD ---
		if (gameOffsetY > 0.f)
			window.draw(padTopSprite);
		if (hudTop - gameBottom > 0.f)
			window.draw(padBottomSprite);
		if (gameOffsetX > 0.f)
			window.draw(padLeftSprite);
		if (winW - gameRight > 0.f)
			window.draw(padRightSprite);
		window.draw(hudBgSprite);

		renderHud(window, p2FontLoaded,
			playerScore, magnumAmmo, grenadeAmmo,
			currentLevel, currentScreen, timeRemaining,
			doubleJumpEnergy, magnumDamageBoostTimer,
			damageReductionTimer, timeDilationTimer,
			cheatGodMode, cheatUnlimitedAmmo, cheatNoGravity, helperActive,
			playerHP, PLAYER_MAX_HP, carryOverHP,
			hudScoreLabelText, hudScoreValueText, hudStageLabelText,
			hudMagText, hudGrenadeText, hudLevelStageText,
			hudTimeLabelText, hudTimeValueText, hudDjText,
			hudBuffsText, hudHealthText,
			hudHealthBarSprite, hudBarMaxW, hudBarH,
			hitboxTexW, hitboxTexH);

		if (showStartLeaderboard)
		{
			renderStartLeaderboardScreen(window, pauseDimSprite, pausePanelSprite, pausePanelEdgeSprite,
				pauseFontPtr != 0, playerName, startSaveExists,
				startLbNames, startLbScores, startLbCount,
				pausePanelX, pausePanelY, pausePanelW, pausePanelH,
				pauseTitleText, startLbLineText, pauseHintText);
		}
		else if (paused)
		{
			renderPauseMenu(window, pauseDimSprite, pausePanelSprite, pausePanelEdgeSprite,
				pauseFontPtr != 0, pauseSelection, cheatEntryActive,
				cheatInput, cheatInputLen, pauseMessage,
				pausePanelX, pausePanelY, pausePanelW, pausePanelH,
				pauseTitleText, pauseOptionText, pauseCursorText,
				pauseHintText, pauseCheatInputText, pauseStatusText);
		}

		window.display();
	}

	// Recording score to leaderboard and freeing dynamic objects
	insertLeaderboardScore("Data/leaderboard.txt", playerName, playerScore);
	lvlMusic.stop();
	destroyHelperAlly(helperActive, helperFloats, helperInts, helperProjActive, helperSprite, helperProjSprite);
	p2_clear_enemies(p2EnemyCount,
		p2EnemyInts, p2EnemyFloats, p2EnemyOnGround,
		p2EnemySprite, p2EnemyLabel);
	p2_clear_pipes(p2PipeCount,
		p2PipeFloats, p2PipeIsOrb,
		p2PipeSprite, p2PipeLabel);
	for (int i = 0; i < height; i++)
	{
		delete[] lvl[i];
	}
	delete[] lvl;

	return returnToMenu ? 1 : 0;
}

int promptLevelMenu(char playerName[], int maxNameLen)
{
	const char* RESET = "\033[0m";
	const char* CYAN = "\033[96m";
	const char* YELLOW = "\033[93m";
	const char* GREEN = "\033[92m";
	const char* RED = "\033[91m";
	const char* MAGENTA = "\033[95m";
	const char* GREY = "\033[90m";
	const char* WHITE = "\033[97m";

	while (true)
	{
		char lbNames[10][16];
		int lbScores[10];
		int lbCount = loadLeaderboard("Data/leaderboard.txt", lbNames, lbScores, 10);
		bool saveExists = hasSaveState("Data/savestate.txt");

		cout << "\n" << CYAN << "+------------------------------------------------+" << RESET << "\n";
		cout << CYAN << "|" << YELLOW << "             VICE: PROJECT DOOM                 " << CYAN << "|" << RESET << "\n";
		cout << CYAN << "+------------------------------------------------+" << RESET << "\n";
		cout << CYAN << "|" << MAGENTA << "  LEADERBOARD (TOP SCORES)" << WHITE << "                      " << CYAN << "|" << RESET << "\n";
		if (lbCount == 0)
		{
			cout << CYAN << "|" << GREY << "    No scores recorded yet.                     " << CYAN << "|" << RESET << "\n";
		}
		else
		{
			int showCount = (lbCount < 5) ? lbCount : 5;
			for (int i = 0; i < showCount; i += 1)
			{
				cout << CYAN << "|  " << YELLOW << "#" << (i + 1) << " " << WHITE << lbNames[i];
				int nameLen = 0;
				while (lbNames[i][nameLen] != '\0') nameLen += 1;
				for (int sp = nameLen; sp < 16; sp += 1) cout << " ";
				cout << GREEN << lbScores[i] << RESET << "\n";
			}
		}
		cout << CYAN << "+------------------------------------------------+" << RESET << "\n";
		cout << CYAN << "|" << RESET << " Player: " << YELLOW << playerName << RESET << "\n";
		cout << CYAN << "+" << "------------------------------------------------+" << RESET << "\n";
		cout << CYAN << "|" << RESET << " " << MAGENTA << "PHASE 1" << RESET << "                                        " << CYAN << "|" << RESET << "\n";
		cout << CYAN << "|" << RESET << "   " << GREEN << "[1]" << WHITE << " Level 1 - Construction Site              " << CYAN << "|" << RESET << "\n";
		cout << CYAN << "|" << RESET << "   " << GREEN << "[2]" << WHITE << " Level 2 - Ricardo Port                   " << CYAN << "|" << RESET << "\n";
		cout << CYAN << "|" << RESET << "   " << GREEN << "[3]" << WHITE << " Level 3 - Cavern & Jungle                " << CYAN << "|" << RESET << "\n";
		cout << CYAN << "|" << RESET << " " << MAGENTA << "PHASE 2" << RESET << "                                        " << CYAN << "|" << RESET << "\n";
		cout << CYAN << "|" << RESET << "   " << GREEN << "[4]" << WHITE << " Level 0 - Training (controls + enemies)  " << CYAN << "|" << RESET << "\n";
		cout << CYAN << "|" << RESET << "   " << GREEN << "[5]" << WHITE << " Level X - Bio-Tech Lab                   " << CYAN << "|" << RESET << "\n";
		if (saveExists)
			cout << CYAN << "|" << RESET << "   " << YELLOW << "[6]" << WHITE << " Load Saved State (S saves, L loads)    " << CYAN << "|" << RESET << "\n";
		else
			cout << CYAN << "|" << RESET << "   " << GREY << "[6] Load Saved State (no save file yet)      " << CYAN << "|" << RESET << "\n";
		cout << CYAN << "|" << RESET << "   " << CYAN << "[7]" << WHITE << " Change Player Name                       " << CYAN << "|" << RESET << "\n";
		cout << CYAN << "|" << RESET << "   " << RED << "[0]" << WHITE << " Quit                                     " << CYAN << "|" << RESET << "\n";
		cout << CYAN << "+------------------------------------------------+" << RESET << "\n";
		cout << GREY << "In-game: [S] Save State  [L] Load State  [P] Pause & Cheats" << RESET << "\n";
		cout << YELLOW << "Enter choice: " << RESET;

		int choice;
		cin >> choice;
		while (cin.fail() || choice < 0 || choice > 7)
		{
			if (cin.eof())
				return 0;
			cin.clear();
			cin.ignore(10000, '\n');
			cout << RED << "Invalid. Enter 0-7: " << RESET;
			cin >> choice;
		}
		cin.ignore(10000, '\n');

		if (choice == 7)
		{
			cout << YELLOW << "Enter player name (no spaces, max 12 chars): " << RESET;
			char inputName[32];
			cin.getline(inputName, 32);
			copyCString(playerName, maxNameLen, inputName);
			sanitizePlayerName(playerName, maxNameLen);
			continue;
		}
		if (choice == 6 && !saveExists)
		{
			cout << RED << "No saved state found yet. Press S in-game to save first.\n" << RESET;
			continue;
		}
		return choice;
	}
}

int main()
{
	srand(static_cast<unsigned int>(time(0)));
	char playerName[16];
	copyCString(playerName, 16, "HART");

	while (true)
	{
		int choice = promptLevelMenu(playerName, 16);
		if (choice == 0)
			break;

		bool loadFromSave = (choice == 6);
		int startLevel = loadFromSave ? 1 : choice;
		if (runGame(startLevel, loadFromSave, playerName) == 0)
			break;

		cout << "\033[92mRun complete! Back to level select.\033[0m\n";
	}

	return 0;
}
